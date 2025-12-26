// Based on https://danluu.com/malloc-tutorial/

#include <assert.h>
#include <string.h>
#include <sys/types.h>
#include <unistd.h>

void *malloc(size_t size) {
  // Get the current top of the heap (the "break").
  // Calling sbrk(0) doesn't allocate anything - it just returns where the heap currently ends.
  void *p = sbrk(0);
  // Ask the OS to extend the heap by size bytes.
  // Returns the previous break (where the new memory starts).
  void *request = sbrk(size);

  // Check for sbrk failure
  // sbrk returns `(void*) -1` on failure, which is the integer value -1
  // reinterpreted as a memory address — a bit pattern of all 1s
  // (0xFFFFFFFFFFFFFFFF on 64-bit) that represents an impossible address
  // used as an error sentinel.
  if (request == (void*) -1) {
    return NULL;
  } else {
    // Sanity check: p (old break) should equal request (where new memory starts).
    // This verifies no other thread called sbrk between our two calls.
    assert(p == request); // Not thread safe
    return p;
  }
}
