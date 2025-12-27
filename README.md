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

# Compile a test program
gcc -O0 -g test.c -o test

# Debug with your malloc
LD_PRELOAD=./malloc.so gdb ./test
```

> **NOTE:** If the malloc implementation is bugged, the command above (`LD_PRELOAD=./malloc.so gdb ./test`) will crash GDB itself, since GDB also uses malloc/free internally. In that case, use the method below to set `LD_PRELOAD` inside GDB instead.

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
