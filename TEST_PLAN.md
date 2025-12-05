# File Server - Test Plan

## Overview

Comprehensive test suite for the File Server.
**Stage 4**: Multi-threaded TCP server with concurrent client support.

---

## Test Execution

```bash
make test              # Run all tests
./tests/run_tests.sh   # Run directly
```

---

## Architecture

```
                         TCP (port 9090)
┌──────────────┐  ─────────────────────────►  ┌──────────────────────┐
│  Client 1    │        (thread 1)            │                      │
├──────────────┤  ─────────────────────────►  │    fs_server         │
│  Client 2    │        (thread 2)            │    (multi-threaded)  │
├──────────────┤  ─────────────────────────►  │                      │
│  Client N    │        (thread N)            │    ┌─────────────┐   │
└──────────────┘                              │    │ pthread_mutex│   │
                                              │    └──────┬──────┘   │
                                              │           │          │
                                              │    storage/          │
                                              └──────────────────────┘
```

---

## Test Summary

| Category | Tests | Description |
|----------|-------|-------------|
| Core: LIST | 3 | Empty/populated directory |
| Core: WRITE | 4 | Create, overwrite, empty |
| Core: READ | 3 | Normal, multi-line, empty |
| Core: INFO | 2 | Size, modification time |
| Core: DELETE | 5 | Delete and verify |
| Core: HELP | 3 | Show commands |
| Core: Case Insensitivity | 3 | Mixed case commands |
| Error Handling | 7 | Missing files, bad input |
| Security | 5 | Path traversal, hidden files |
| TCP: Workflow | 6 | Create-read-modify-delete |
| Concurrent: Multiple Files | 1 | Sequential file handling |
| Concurrent: Parallel | 1 | Simultaneous client writes |
| Server Shutdown | 3 | QUIT, process exit, detect down |
| **Total** | **46** | |

---

## Test Cases

### Core Commands (T01-T23)

| ID | Test | Expected |
|----|------|----------|
| T01 | LIST empty directory | "no files" |
| T02-T05 | WRITE operations | "wrote file" |
| T06-T07 | LIST with files | Filenames shown |
| T08-T10 | READ operations | File contents |
| T11-T12 | INFO command | "size:", "mtime:" |
| T13-T17 | DELETE operations | "deleted" |
| T18-T20 | HELP command | Commands shown |
| T21-T23 | Case insensitivity | Mixed case works |

### Error Handling (T24-T30)

| ID | Test | Expected |
|----|------|----------|
| T24-T26 | Non-existent file ops | "ERROR" |
| T27 | Invalid command | "invalid" |
| T28-T30 | Missing arguments | "invalid" |

### Security (T31-T35)

| ID | Test | Expected |
|----|------|----------|
| T31-T33 | Path traversal | "invalid" |
| T34-T35 | Hidden files | "invalid" |

### Workflow (T36-T41)

| ID | Test | Expected |
|----|------|----------|
| T36-T41 | Full file lifecycle | Create, read, info, delete |

### Concurrency (T42-T43)

| ID | Test | Expected |
|----|------|----------|
| T42 | Multiple files | All files listed |
| T43 | **Parallel clients** | Both files created simultaneously |

### Shutdown (T44-T46)

| ID | Test | Expected |
|----|------|----------|
| T44 | QUIT command | "Bye" |
| T45 | Server terminates | Process exits |
| T46 | Client detects down | "Cannot connect" |

---

## Threading Model

### Thread Creation
```c
while (server_running) {
    int client_fd = accept(listen_fd, ...);
    pthread_create(&tid, NULL, client_thread_main, (void*)(intptr_t)client_fd);
    pthread_detach(tid);
}
```

### Synchronization
```c
pthread_mutex_t fs_mutex;  // Protects file operations

void handle_command(...) {
    fs_lock();
    // file operation
    fs_unlock();
}
```

### Thread-Local Storage
```c
static __thread int g_response_fd;  // Each thread has own response fd
```

---

## Manual Testing

### Start Server
```bash
./fs_server
# Output: File server started (PID: 12345) on port 9090 [multi-threaded]
```

### Test Concurrent Clients
```bash
# Terminal 1
./fs_client
> write file1.txt
Hello from client 1
EOF

# Terminal 2 (simultaneously)
./fs_client
> write file2.txt
Hello from client 2
EOF
```

---

## OS Concepts Demonstrated

| Concept | Implementation |
|---------|---------------|
| Thread creation | `pthread_create()` |
| Thread detachment | `pthread_detach()` |
| Mutual exclusion | `pthread_mutex_lock/unlock()` |
| Thread-local storage | `__thread` keyword |
| Race condition prevention | Mutex around file ops |
| Concurrent I/O | Multiple clients simultaneously |

---

## Stage History

| Stage | Communication | Threading | Features |
|-------|--------------|-----------|----------|
| 1 | stdin/stdout | Single | Interactive commands |
| 2 | Named pipes | Single | Background server |
| 3 | TCP sockets | Single | Network-accessible |
| **4** | **TCP sockets** | **Multi** | **Concurrent clients, mutex protection** |

---

## Revision History

| Version | Date | Changes |
|---------|------|---------|
| 1.0 | Stage 1 | Initial test plan |
| 2.0 | Stage 2 | FIFO-based, 45 tests |
| 3.0 | Stage 3 | TCP sockets, 45 tests |
| 4.0 | Stage 4 | Multi-threaded, 46 tests |
