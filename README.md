# Summer 2026 Operating Systems Projects

Course projects for **COMP 350 (Operating Systems)** covering core OS concepts: shells, process scheduling, concurrency, memory management, and file systems. Each project is self-contained with a `Dockerfile` and `Makefile` so you can build and run it in an isolated Linux environment.

## Projects

| Folder | Topic |
|--------|--------|
| [`unix-shell`](./unix-shell) | Custom Unix shell |
| [`multi-process-task-scheduler`](./multi-process-task-scheduler) | Priority-based multi-process scheduler |
| [`thread-pool-file-processor`](./thread-pool-file-processor) | Concurrent file processor with a thread pool |
| [`memory-allocator`](./memory-allocator) | Custom heap memory allocator |
| [`single-node-file-system`](./single-node-file-system) | Simple single-node file system |

---

### 1. Unix Shell (`unix-shell`)

A basic interactive Unix-like shell written in C++.

**Encompasses:**
- Command parsing and tokenization
- Built-ins such as `cd`, `pwd`, and `exit`
- Process creation with `fork` / `exec`
- Waiting on child processes
- I/O redirection and signal handling (e.g. Ctrl+C)

**Run:**
```bash
cd unix-shell
docker build -t mysh .
docker run -it mysh
```

---

### 2. Multi-Process Task Scheduler (`multi-process-task-scheduler`)

A scheduler that reads tasks from a file and runs them as separate processes according to priority.

**Encompasses:**
- Reading and parsing task lists from files
- Priority ordering and deterministic tie-breaking
- Concurrent / limited-parallelism process execution
- Process lifecycle management (`fork`, `exec`, `wait`)

**Run:**
```bash
cd multi-process-task-scheduler
docker build -t scheduler .
docker run -it scheduler
# or with a task file:
docker run -v ${PWD}/tests:/tests scheduler -j 3 /tests/tasks_priority.txt
```

---

### 3. Thread Pool & Concurrent File Processor (`thread-pool-file-processor`)

A multi-threaded file processor that watches an input directory and processes files with a fixed pool of worker threads.

**Encompasses:**
- Thread pool design and worker lifecycle
- Shared task queue protected by mutexes
- Condition variables for efficient waiting
- Concurrent file I/O and result writing
- Optional Docker Compose setup for generator + processor workflows

**Run:**
```bash
cd thread-pool-file-processor
docker build -t processor .
docker run -v ${PWD}/tests:/test processor -t 2 -n 3 /test/input /test/output
```

---

### 4. Memory Allocator (`memory-allocator`)

A user-space heap allocator that implements allocation and freeing on a fixed-size memory pool (similar to a simplified `malloc` / `free`).

**Encompasses:**
- Block headers, free lists, and 8-byte alignment
- `my_malloc`, `my_free`, and related helpers
- Block splitting and coalescing
- Reallocation and allocator statistics
- A test client covering basic, alignment, reuse, full, coalesce, realloc, and stats cases

**Run:**
```bash
cd memory-allocator
docker build -t allocator .
docker run allocator ./test_client basic
docker run allocator ./test_client coalesce
```

---

### 5. Single-Node File System (`single-node-file-system`)

A simple file system layered on a 1MB disk image, accessed through a shell client.

**Encompasses:**
- Disk layout: superblock, inode table, free-block bitmap, and data blocks
- Inodes for files and directories
- Operations such as `format`, `mkdir`, `create`, `ls`, `write`, `read`, `stat`, and `delete`
- Path resolution and free-space tracking
- Persistence via a disk image file

**Run:**
```bash
cd single-node-file-system
docker build -t fs .
echo "format
mkdir /foo
create /foo/bar.txt
write /foo/bar.txt hello world
read /foo/bar.txt 11 0
ls /foo" | docker run -i -v ${PWD}:/data fs ./fs_shell /data/disk.img
```

---

## Requirements

- [Docker](https://www.docker.com/) (recommended for consistent builds)
- Or a local Linux/WSL environment with `g++` (C++17) and `make`

## Course

These projects were completed as coursework for COMP 350 — Operating Systems (Summer 2026).
