#include <stdio.h>
#include <stdint.h>
#include <unistd.h>
#include <sys/resource.h>

struct block_meta {
  size_t size;
  struct block_meta *next;
  int free;
  int magic;
};

int main() {
  printf("sizeof(void*) = %zu\n", sizeof(void*));
  printf("sizeof(long double) = %zu\n", sizeof(long double));

  printf("sizeof(size_t) = %zu\n", sizeof(size_t));
  printf("sizeof(int) = %zu\n", sizeof(int));
  printf("sizeof(char *) = %zu\n", sizeof(struct block_meta *));

  printf("struct block_meta size %zu\n", sizeof(size_t) + sizeof(struct block_meta *) + sizeof(int) + sizeof(int));
  printf("META_SIZE = %zu\n", sizeof(struct block_meta));

  printf("SIZE_MAX = %zu\n", SIZE_MAX);

  // struct rlimit limit;
  //
  // // Try different RLIMIT_* constants:
  // // RLIMIT_DATA, RLIMIT_AS, RLIMIT_STACK
  //
  // getrlimit(RLIMIT_STACK, &limit);
  //
  // printf("soft limit = %lu\n", limit.rlim_cur);
  // printf("hard limit = %lu\n", limit.rlim_max);


  return 0;
}
