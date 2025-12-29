/* Test Memory Allocator: Splitting and Merging Free Blocks
 *
 * gcc -O0 -g simple_malloc.c test_split_and_merge.c -o test_split_and_merge.out
 * ./test_split_and_merge.out
 *
 * Debug with GDB if it crashes:
 *   gdb ./test_split_and_merge
 *   (gdb) run
 *   (gdb) bt    # backtrace if it crashes
 */
#include <stdio.h>

void *malloc(size_t size);
void free(void *ptr);

int main() {
    printf("========== SPLIT TESTS ==========\n");

    printf("\n=== Test 1: Initial allocation ===\n");
    char *a = malloc(200);
    printf("a = %p (200 bytes)\n", a);
    // Expected: non-NULL, 16-byte aligned

    printf("\n=== Test 2: Free and reuse with smaller size ===\n");
    free(a);
    char *b = malloc(50);
    printf("b = %p (50 bytes)\n", b);
    // Expected: b == a (reuses freed block)
    // Leftover after b: 200 - 50 - 32 = 118 bytes

    printf("\n=== Test 3: Allocate from leftover ===\n");
    char *c = malloc(50);
    printf("c = %p (50 bytes)\n", c);
    // Expected: c = b + 82 bytes (50 user data + 32 META_SIZE)
    // Leftover after c: 118 - 50 - 32 = 36 bytes

    printf("\n=== Test 4: Another allocation ===\n");
    char *d = malloc(50);
    printf("d = %p (50 bytes)\n", d);
    // Expected: d from sbrk (leftover after c only 36 bytes, too small for 50)

    printf("\n=== Test 5: Free b and reuse exact size ===\n");
    free(b);
    char *e = malloc(50);
    printf("e = %p (50 bytes)\n", e);
    // Expected: e == b (exact fit, no split)

    printf("\n========== MERGE TESTS ==========\n");

    printf("\n=== Test 6: Setup - allocate 3 adjacent blocks ===\n");
    char *m1 = malloc(64);
    char *m2 = malloc(64);
    char *m3 = malloc(64);
    printf("m1 = %p (64 bytes)\n", m1);
    printf("m2 = %p (64 bytes)\n", m2);
    printf("m3 = %p (64 bytes)\n", m3);
    // Expected: m2 = m1 + 96 (64 + 32), m3 = m2 + 96

    printf("\n=== Test 7: Free m2 then m1, should merge ===\n");
    free(m2);
    free(m1);
    // After free(m2): m2 is free (64 bytes), m2->next is m3 (in use), no merge
    // After free(m1): m1->next is m2 (FREE!), merge! m1 now has 64 + 64 + 32 = 160 bytes
    // Note: must free in reverse order for forward-only merging to work

    printf("\n=== Test 8: Allocate 150 bytes, should fit in merged block ===\n");
    char *m4 = malloc(150);
    printf("m4 = %p (150 bytes)\n", m4);
    // Expected: m4 == m1 (reuses merged block of 160 bytes)

    printf("\n=== Test 9: Free m3 and m4, then allocate large block ===\n");
    free(m3);
    // Remember, `m4->next == m3`, therefore, freeing should trigger the memory blocks merging
    free(m4);
    char *m5 = malloc(200);
    printf("m5 = %p (200 bytes)\n", m5);
    // Expected: m5 == m4 == m1 (all merged into one large block)

    printf("\n========== ALL TESTS COMPLETE ==========\n");
    return 0;
}
