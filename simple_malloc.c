// Based on https://danluu.com/malloc-tutorial/

#include <assert.h>
#include <string.h>
#include <sys/types.h>
#include <unistd.h>

/*
 * Linked list structure to keep track of the used and free memory blocks.
 *
 * Remember the tutorial said we "squirrel away" metadata just before the returned pointer:
 *
 *                     META_SIZE              size
 *                    ◄────────►    ◄──────────────────────►
 *                   ┌──────────┬──────────────────────────┐
 *                   │ metadata │      user's memory       │
 *                   │ (hidden) │                          │
 *                   └──────────┴──────────────────────────┘
 *                   ▲          ▲
 *                   │          │
 *            sbrk returns    malloc returns
 *              this            this
 *
 * NOTE on alignment: The padding is NOT for the struct's own alignment (which only needs 8 bytes based on its
 * members). It's for the RETURNED POINTER - malloc must return memory aligned for ANY type the user might store.
 *
 * On Linux ARM64, `long double` is 16 bytes and requires 16-byte alignment. If META_SIZE were 24 bytes:
 *   sbrk returns 0x1000 → malloc returns 0x1000 + 24 = 0x1018 → 0x1018 % 16 = 8 (misaligned!)
 * With META_SIZE = 32:
 *   sbrk returns 0x1000 → malloc returns 0x1000 + 32 = 0x1020 → 0x1020 % 16 = 0 (aligned!)
 *
 * The tutorial exercise only requires 8-byte alignment, but we use 16-byte for portability.
 * This matches glibc's malloc guarantee and works on both Linux and macOS ARM64.
 */
struct block_meta {
  size_t size;             // 8
  struct block_meta *next; // 8
  int free;                // 4
  int magic;               // 4 - For debugging only. TODO: remove this in non-debug mode.
  char padding[8];         // 8
};

#define META_SIZE sizeof(struct block_meta)
#define MIN_ALLOC_SIZE 16  // Minimum allocation size to maintain 16-byte alignment

// Head of the linked list of memory blocks.
void *global_base = NULL;

/*
 * For our malloc, we want to re-use free space if possible.
 *
 * The function goes through the linked list of blocks
 * and returns the 1st memory block that is free and large enough.
 *
 * @param last  Output parameter (pointer to pointer). After the function returns,
 *              *last points to the final block in the list. This is needed because
 *              if no suitable free block is found, the caller must append a new block
 *              to the end of the list. Since C functions can only return one value,
 *              we use this double pointer to "return" additional information.
 *              The initial value is ignored; it's write-only.
 * @param size  The requested allocation size in bytes.
 * @return      Pointer to a suitable free block, or NULL if none found.
 */
struct block_meta *find_free_block(struct block_meta **last, size_t size) {
  struct block_meta *current = global_base;
  while (current && !(current->free && current->size >= size)) {
    *last = current;
    current = current->next;
  }

  return current;
}

struct block_meta *request_space(struct block_meta* last, size_t size) {
  struct block_meta *block;
  block = sbrk(0);

  // Grow the heap by metadata size + user's requested size.
  void *request = sbrk(size + META_SIZE);

  // Sanity check - the previous break should equal where our new memory starts.
  // Fails if another thread called sbrk between our two calls.
  assert((void*)block == request); // Not thread safe

  if (request == (void*) -1) {
    return NULL; // sbrk failed.
  }

  if (last) {
    // If there's an existing list, link the new block to the end
    last->next = block;
  }

  block->size = size;
  block->next = NULL;
  block->free = 0;
  block->magic = 0x12345678;
  return block;
}

struct block_meta *get_block_ptr(void *ptr) {
  return (struct block_meta*)ptr - 1;
}

void free(void *ptr) {
  // NOTE: comment this NULL check to trigger a segfault for debugging purposes.
  if (!ptr) {
    return;
  }

  struct block_meta* block_ptr = get_block_ptr(ptr);
  assert(block_ptr->free == 0);
  assert(block_ptr->magic == 0x77777777 || block_ptr->magic == 0x12345678);
  block_ptr->free = 1;
  block_ptr->magic = 0x55555555;

  while (block_ptr->next && block_ptr->next->free) {
    // Merge with next size
    block_ptr->size += block_ptr->next->size + META_SIZE;
    block_ptr->next = block_ptr->next->next;
  }
}

/*
 * Function to allocate memory of given size.
 *
 * Now that we have helper functions to check if we have existing free space
 * and to request space, our malloc is simple.
 * If our global base pointer is NULL, we need to request space and set the base pointer to our new block.
 * If it's not NULL, we check to see if we can re-use any existing space.
 * If we can, then we do; if we can't, then we request space and use the new space.
 */
void *malloc(size_t size) {
  struct block_meta *block;

  if (size <= 0) {
    return NULL;
  }

  if (!global_base) { // First call
    block = request_space(NULL, size);

    if (!block) {
      return NULL;
    }

    global_base = block;
  } else {
    struct block_meta *last = global_base;
    block = find_free_block(&last, size);
    if (!block) { // Failed to find free block
      block = request_space(last, size);
      if (!block) {
        return NULL;
      }
    } else { // Found a free block in the linked list
      size_t original_size = block->size;
      if (original_size >= size + META_SIZE + MIN_ALLOC_SIZE) { // Enough space to split
        // Split creates:
        // ┌──────────┬───────────────────┬──────────┬────────────────┐
        // │  meta    │   user's          │  meta    │  leftover      │
        // │  (32B)   │   request size    │  (32B)   │  (≥16B)        │
        // └──────────┴───────────────────┴──────────┴────────────────┘
        //      ▲                          ▲
        //      └── 16-byte aligned        └── also 16-byte aligned
        //
        size_t size_diff = original_size - size - META_SIZE;
        block->size = size;
        block->free = 0;
        block-> magic = 0x77777777;

        // Then, create a new block for the remaining free space
        // Cast to char* for byte arithmetic, then cast result back
        struct block_meta *new_block = (struct block_meta*)((char*)(block + 1) + size);
        new_block->size = size_diff;
        new_block->free = 1;
        new_block->magic = 0x55555555;
        new_block->next = block->next;

        // And finally, link the new block into the list
        block->next = new_block;
      } else { // The block is too small to split
        block->free = 0;
        block-> magic = 0x77777777;
      }
    }
  }

  // Return block+1 because we want to return a pointer to the region after block_meta.
  // Since block is a pointer of type struct block_meta, +1 increments the address by one sizeof(struct block_meta).
  return (block + 1);
}

/*
 * Re-allocate memory block.
 * It adjusts the size of the memory block pointed to by ptr to size bytes.
 */
void *realloc(void *ptr, size_t size) {
  if (!ptr) {
    // NULL ptr. realloc should act like malloc
    return malloc(size);
  }

  struct block_meta* block_ptr = get_block_ptr(ptr);
  if (block_ptr->size >= size) {
    // We have enough space. Could free some once we implement the split
    return ptr;
  }

  // Need to realloc. Malloc new space and free old space
  void *new_ptr;
  new_ptr = malloc(size);
  if (!new_ptr) {
    // TODO: set errno on failure
    return NULL;
  }

  memcpy(new_ptr, ptr, block_ptr->size);
  free(ptr);
  return new_ptr;
}

/*
 * Allocate memory for an array and initialize all bytes to zero.
 *
 * Unlike malloc, calloc guarantees zero-initialized memory, making it
 * useful for arrays of numbers (initialized to 0) or structs with
 * pointers (initialized to NULL).
 *
 * @param nelem   Number of elements to allocate.
 * @param elsize  Size of each element in bytes.
 * @return        Pointer to zero-initialized memory, or NULL on failure.
 *
 * WARNING: Currently missing overflow check for nelem * elsize.
 *          Large values could overflow, allocating less memory than expected.
 */
void *calloc(size_t nelem, size_t elsize) {
  // TODO: check for overflow
  size_t size = nelem * elsize;

  void *ptr = malloc(size);
  memset(ptr, 0, size);
  return ptr;
}
