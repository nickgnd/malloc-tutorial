# Simple Malloc Implementation

A simple malloc implementation based on [Dan Luu's malloc tutorial](https://danluu.com/malloc-tutorial/).

## Building and debugging with Docker

Since macOS System Integrity Protection (SIP) blocks debugging system binaries, use Docker for a Linux environment with GDB.

### Build the Docker image

```bash
docker build -t malloc-debug .
```

### Run the container

```bash
docker run -it --rm \
    -v $(pwd):/code \
    --cap-add=SYS_PTRACE \
    --security-opt seccomp=unconfined \
    malloc-debug bash
```

**Fish shell:**

```fish
docker run -it --rm \
    -v (pwd):/code \
    --cap-add=SYS_PTRACE \
    --security-opt seccomp=unconfined \
    malloc-debug bash
```

### Docker flags explained

| Flag | Purpose |
|------|---------|
| `-it` | Interactive terminal |
| `--rm` | Remove container on exit |
| `-v $(pwd):/code` | Mount current directory into container |
| `--cap-add=SYS_PTRACE` | Allow debugger to attach to processes |
| `--security-opt seccomp=unconfined` | Allow debug-related syscalls |

### Inside the Docker container

#### Option A: Compile tests with your malloc (recommended for testing)

```bash
# Compile test file with your malloc linked directly
gcc -O0 -g simple_malloc.c test_split_and_merge.c -o test_split_and_merge.out
./test_split_and_merge.out

# Debug if needed
gdb ./test_split_and_merge.out
```

#### Option B: Inject malloc into existing programs (e.g., /bin/ls)

```bash
# Compile as shared library
gcc -O0 -g -W -Wall -Wextra -shared -fPIC simple_malloc.c -o malloc.so

# Run any program with your malloc
LD_PRELOAD=./malloc.so /bin/ls
```

To debug with GDB, set `LD_PRELOAD` **inside GDB**, not in your shell:

```bash
gdb /bin/ls
(gdb) set environment LD_PRELOAD=./malloc.so
(gdb) run
```

> **NOTE:** If you set `LD_PRELOAD` globally (`export LD_PRELOAD=./malloc.so`), then GDB itself would use your malloc implementation and crash too if there is any bug in the custom malloc implementation. By setting it inside GDB, only the debugged program uses your malloc, while GDB continues to use the system malloc.

### Basic GDB commands

| Command | Description |
|---------|-------------|
| `set environment VAR=value` | Set environment variable for debugged program |
| `run` | Start the program |
| `break malloc` | Set breakpoint on malloc |
| `next` / `n` | Step over |
| `step` / `s` | Step into |
| `print var` | Print variable |
| `bt` | Backtrace |
| `continue` / `c` | Continue execution |
| `quit` | Exit GDB |

More here https://users.ece.utexas.edu/~adnan/gdb-refcard.pdf

## Exercises - Test/debugging files

### sizes_check.c

Utility to check type sizes and alignment on different systems. Useful for understanding alignment requirements.

```bash
gcc -O0 -g sizes_check.c -o sizes_check.out
./sizes_check.out
```

### test_split_and_merge.c

Tests for block splitting (when reusing a large free block for a smaller allocation) and block merging (coalescing adjacent free blocks in `free()`).

```bash
gcc -O0 -g simple_malloc.c test_split_and_merge.c -o test_split_and_merge.out
./test_split_and_merge.out
```

## Final Quiz

I went through Dan Luu's tutorial and the final exercises with the help of Claude to better understand some parts and validate my approach. At the end, I asked Claude to quiz me to check if I really understand the concepts.

### Malloc Tutorial Quiz

Answer these questions to test your understanding:

---
Q1: Memory Layout

What's the difference between stack and heap memory in terms of how they're managed?

---
Q2: sbrk

What does sbrk(0) return? What does sbrk(100) return?

---
Q3: Pointer Arithmetic

Given struct block_meta *block = 0x1000, what is the value of block + 1? (Assume sizeof(struct block_meta) is 32 bytes)

---
Q4: Double Pointer

In find_free_block(struct block_meta **last, size_t size), why is last a double pointer instead of a single pointer?

---
Q5: Alignment

Why did we pad struct block_meta to 32 bytes? What would happen if META_SIZE was 24 bytes on Linux ARM64?

---
Q6: Block Splitting

When should we split a free block instead of using the whole thing? What's the minimum leftover size needed?

---
Q7: Block Merging

Why does free(m2); free(m1); merge the blocks, but free(m1); free(m2); does not?

---
Q8: Error Handling

Why does sbrk return (void*) -1 on failure instead of NULL?

---
Q9: Debugging

Why do we set LD_PRELOAD inside GDB rather than in the shell before running GDB?

---
Q10: The Magic Field

What's the purpose of block->magic in the implementation?

---
Take your time. Reply with your answers when ready, and I'll provide feedback.

