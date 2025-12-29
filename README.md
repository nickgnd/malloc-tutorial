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

### Inside the container

```bash
# Compile the shared library
gcc -O0 -g -W -Wall -Wextra -shared -fPIC simple_malloc.c -o malloc.so

# Compile a test program and source the simple_malloc.c implementation
gcc -O0 -g simple_malloc.c test.c -o test.out

# Debug with your malloc
LD_PRELOAD=./malloc.so gdb ./test.out
```

> **NOTE:** If the malloc implementation is bugged, the command above (`LD_PRELOAD=./malloc.so gdb ./test.out`) will crash GDB itself, since GDB also uses malloc/free internally. In that case, use the method below to set `LD_PRELOAD` inside GDB instead.

#### Debug inside GDB

When debugging, set `LD_PRELOAD` **inside GDB**, not in your shell:

```bash
$ gdb /bin/ls
(gdb) set environment LD_PRELOAD=./malloc.so
(gdb) run
...
```

Why? If you set `LD_PRELOAD` globally (`export LD_PRELOAD=./malloc.so`), then GDB itself would use your malloc implementation and likely crash. By setting it inside GDB, only the debugged program uses your malloc, while GDB continues to use the system malloc.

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

