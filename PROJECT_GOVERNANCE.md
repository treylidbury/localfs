# Project Governance and Management

## Project Information

**Project Name**: Local File Server (localfs)  
**Student**: Trey Lidbury
**Status**: Core Implementation Complete

---

## 1. Design Methodology

### 1.1 Development Approach

This project follows an **iterative, stage-based development approach**:

1. **Stage 1**: Interactive command-line interface (stdin/stdout)
2. **Stage 2**: Named pipes (FIFO) for client-server communication
3. **Stage 3**: TCP socket-based network communication
4. **Stage 4**: Multi-threaded server with concurrent client support

Each stage built upon the previous, adding functionality incrementally while maintaining backward compatibility with core file operations.

### 1.2 Design Principles

- **Modularity**: Code is organized into separate modules (commands, file operations, server functions, client functions, utilities)
- **Separation of Concerns**: Each module has a single, well-defined responsibility
- **Thread Safety**: All shared resources are protected by mutexes
- **Error Handling**: Comprehensive error checking at all system call boundaries
- **System Call Usage**: Direct use of POSIX system calls (`read()`, `write()`, `open()`, etc.) instead of standard library wrappers where appropriate

### 1.3 Architecture Overview

```
┌─────────────────┐
│   fs_client     │  (Client Application)
└────────┬────────┘
         │ TCP/IP (port 9090)
         │
┌────────▼────────┐
│   fs_server     │  (Multi-threaded Server)
│                 │
│  ┌───────────┐  │
│  │ Thread 1  │  │  (Client 1 handler)
│  ├───────────┤  │
│  │ Thread 2  │  │  (Client 2 handler)
│  ├───────────┤  │
│  │ Thread N  │  │  (Client N handler)
│  └─────┬─────┘  │
│        │        │
│  ┌─────▼─────┐  │
│  │  Mutex    │  │  (File system lock)
│  └─────┬─────┘  │
│        │        │
└────────▼────────┘
         │
    ┌────▼────┐
    │ storage/│  (File storage directory)
    └─────────┘
```

---

## 2. High-Level Design Documents

### 2.1 Module Structure

#### Core Modules

1. **`command.c` / `command.h`**
   - Command parsing and validation
   - Command type enumeration
   - Input line reading

2. **`file_ops.c` / `file_ops.h`**
   - File system operations (list, read, write, delete, info)
   - Storage directory management
   - Path validation

3. **`server_funcs.c` / `server_funcs.h`**
   - Server socket management
   - Thread creation and management
   - Client session handling
   - Mutex synchronization
   - Daemonization

4. **`client_funcs.c` / `client_funcs.h`**
   - Client socket connection
   - Server communication
   - Interactive command loop
   - I/O helpers

5. **`utils.c` / `utils.h`**
   - Utility functions (string operations, I/O helpers)
   - Thread-local storage management
   - System call wrappers

6. **`server.c`**
   - Server main entry point
   - Initialization and startup
   - Command-line argument parsing

7. **`client.c`**
   - Client main entry point
   - Connection establishment
   - Command-line argument parsing

### 2.2 Data Flow

The complete request-response cycle follows these steps:

**Client Side:**
1. User Input
2. Command Parsing (parse_command)
3. Network Send (send_command) → TCP Socket

**Server Side:**
4. Network Receive (read_line_fd) ← TCP Socket
5. Command Parsing (parse_command)
6. Command Handler (handle_command)
7. Mutex Lock (fs_lock)
8. File Operations (list_files, read_file, write_file, delete_file, info_file)
9. Mutex Unlock (fs_unlock)
10. Response Generation (print_str, etc.) → TCP Socket

**Client Side:**
11. Network Receive (read_line_socket) ← TCP Socket
12. Display Response to User

**Special Cases:**
- **WRITE Command**: Client sends command, then sends file content line-by-line until "EOF"
- **Multi-threaded**: Each client connection runs in its own thread on the server
- **Thread Safety**: All file operations are wrapped in mutex lock/unlock pairs

### 2.3 Threading Model

- **Main Thread**: Accepts incoming connections
- **Worker Threads**: One per client connection
- **Synchronization**: Single mutex protects all file operations
- **Thread Lifecycle**: Detached threads for automatic cleanup

---

## 3. Code and Documentation Standards

### 3.1 Coding Standards

#### C Language Standards
- **Standard**: C11 (`-std=c11`)
- **Compiler Flags**: `-Wall -Wextra -pedantic -g`
- **Threading**: POSIX threads (`-pthread`)

#### Code Style
- **Indentation**: 4 spaces (no tabs)
- **Naming Conventions**:
  - Functions: `snake_case`
  - Constants: `UPPER_CASE`
  - Variables: `snake_case`
  - Types: `PascalCase` for structs, `snake_case` for typedefs
- **Comments**: Doxygen-style function headers with parameter descriptions
- **Line Length**: Maximum 80 characters where practical

#### File Organization
- Header guards: `#ifndef MODULE_H` / `#define MODULE_H`
- Function declarations in header files
- Implementation in corresponding `.c` files
- Dependencies clearly documented in Makefile

### 3.2 Documentation Standards

#### Code Documentation
- Every function has a header comment describing:
  - Purpose
  - Parameters
  - Return values
  - Side effects
- Module-level comments describe overall purpose
- Complex algorithms include inline comments

#### External Documentation
- **TEST_PLAN.md**: Comprehensive test plan with 46 test cases
- **PROJECT_FUNCTIONALITY.md**: Detailed functionality specification
- **PROJECT_GOVERNANCE.md**: This document
- **Makefile**: Build instructions and dependencies

### 3.3 Error Handling Standards

- All system calls checked for errors
- Error messages printed to stderr using `print_err()`
- Functions return `-1` on error, `0` on success (or appropriate return type)
- Error messages are descriptive and user-friendly

---

## 4. Development Timeline

### Phase 1: Planning and Design
- [x] Project concept approval
- [x] Requirements analysis
- [x] High-level design
- [x] Module structure planning

### Phase 2: Core Implementation - Stage 1
- [x] Interactive command-line interface
- [x] Basic file operations (LIST, READ, WRITE, DELETE, INFO)
- [x] Command parsing
- [x] Storage directory management

### Phase 3: Client-Server Architecture - Stage 2
- [x] Named pipe (FIFO) implementation
- [x] Server daemonization
- [x] Client-server communication protocol
- [x] Background server operation

### Phase 4: Network Communication - Stage 3
- [x] TCP socket implementation
- [x] Network client and server
- [x] Connection management
- [x] Error handling for network operations

### Phase 5: Concurrency - Stage 4
- [x] Multi-threaded server implementation
- [x] Thread-per-client model
- [x] Mutex synchronization
- [x] Thread-local storage
- [x] Concurrent client testing

### Phase 6: Testing and Documentation
- [x] Comprehensive test suite (46 test cases)
- [x] Test automation
- [x] Documentation completion
- [x] Code review and cleanup

### Phase 7: Final Review
- [x] Final testing
- [x] Documentation review
- [x] Project submission preparation

---

## 5. Division of Labour

### Responsibilities

All aspects of the project were handled individually:
- **Design**: Architecture and module design
- **Implementation**: All code modules
- **Testing**: Test suite development and execution
- **Documentation**: All documentation files
- **Build System**: Makefile creation and maintenance
- **Quality Assurance**: Code review and testing

---

## 6. Project Log and Development Activity

### Development Log

#### Step 1: Project Setup
- Project concept approved
- Initial repository structure created
- Module headers designed

#### Step 2: Stage 1 Implementation
- Implemented basic file operations
- Created command parsing system
- Built interactive CLI

#### Step 3: Stage 2 Implementation
- Implemented FIFO-based communication
- Added server daemonization
- Created client-server protocol

#### Step 4: Stage 3 Implementation
- Migrated to TCP sockets
- Implemented network client and server
- Added connection error handling

#### Step 5: Stage 4 Implementation
- Implemented multi-threading
- Added mutex synchronization
- Created thread-local storage
- Tested concurrent clients

#### Step 6: Testing and Documentation
- Developed comprehensive test suite
- Created test automation script
- Wrote project documentation
- Performed code review

#### Step 7: Finalization
- Final testing and bug fixes
- Documentation review
- Project submission

### Key Milestones

1. **Milestone 1**: Core file operations working (Stage 1 complete)
2. **Milestone 2**: Client-server communication established (Stage 2 complete)
3. **Milestone 3**: Network functionality working (Stage 3 complete)
4. **Milestone 4**: Multi-threading and concurrency working (Stage 4 complete)
5. **Milestone 5**: All tests passing (46/46)
6. **Milestone 6**: Documentation complete

---

## 7. Quality Assurance

### 7.1 Testing Strategy

#### Test Categories
1. **Core Functionality Tests** (23 tests)
   - LIST, READ, WRITE, DELETE, INFO commands
   - HELP command
   - Case insensitivity

2. **Error Handling Tests** (7 tests)
   - Non-existent file operations
   - Invalid commands
   - Missing arguments

3. **Security Tests** (5 tests)
   - Path traversal prevention
   - Hidden file rejection

4. **Workflow Tests** (6 tests)
   - Complete file lifecycle
   - Multiple file operations

5. **Concurrency Tests** (2 tests)
   - Multiple files
   - Parallel client writes

6. **Shutdown Tests** (3 tests)
   - QUIT command
   - Server termination
   - Connection detection

#### Test Execution
- Automated test suite: `./tests/run_tests.sh`
- Makefile integration: `make test`
- All tests must pass before submission

### 7.2 Code Review Process

#### Self-Review Checklist
- [x] All system calls checked for errors
- [x] Memory management correct (no leaks)
- [x] Thread synchronization correct
- [x] No race conditions
- [x] Input validation present
- [x] Security measures in place
- [x] Code follows style guidelines
- [x] Documentation complete

### 7.3 Build and Compilation

#### Build Requirements
- GCC compiler with C11 support
- POSIX threads library
- Linux operating system

#### Build Process
```bash
make              # Build both server and client
make clean        # Remove build artifacts
make test         # Run test suite
```

#### Compilation Flags
- `-Wall -Wextra`: Enable all warnings
- `-pedantic`: Strict ISO C compliance
- `-g`: Debug symbols
- `-pthread`: POSIX threads support

---

## 8. Policies and Procedures

### 8.1 Version Control

**Change Tracking Method**: As an individual project, changes were tracked through:
- **Project Log**: Detailed development activity log maintained in this document (Section 6)
- **Code Comments**: Significant changes documented in code with comments
- **Stage-based Development**: Changes organized by development stages (Stage 1-4)
- **Milestone Tracking**: Major milestones documented in the development timeline (Section 4)

### 8.2 Change Management

- Changes documented in code comments
- Significant changes require testing
- Breaking changes avoided during development

### 8.3 Code Maintenance

- Code is modular for easy maintenance
- Functions are well-documented
- Error handling is consistent
- Thread safety is maintained

### 8.4 Testing Policy

- All new features require tests
- Tests must pass before integration
- Regression tests run before submission
- Manual testing for edge cases

---

## 9. Project Metrics

### 9.1 Code Quality Metrics

- **Compilation**: No warnings with `-Wall -Wextra -pedantic`
- **Test Coverage**: 46 test cases covering all major functionality
- **Error Handling**: All system calls checked
- **Thread Safety**: Mutex protection on all file operations

### 9.2 Performance Metrics

- **Concurrent Clients**: Supports multiple simultaneous connections
- **Response Time**: Immediate for most operations
- **Resource Usage**: Efficient thread management with detached threads

### 9.3 Reliability Metrics

- **Test Pass Rate**: 100% (46/46 tests passing)
- **Error Recovery**: Graceful handling of connection errors
- **Stability**: No crashes observed during testing

---

## 10. Lessons Learned and Future Improvements

### 10.1 What Went Well

- Incremental development approach allowed for steady progress
- Modular design made testing and debugging easier
- Comprehensive test suite caught issues early
- Thread-local storage solved response file descriptor issues

### 10.2 Challenges Overcome

- Thread synchronization required careful mutex placement
- Network I/O needed proper error handling
- Command parsing needed robust input validation
- Daemonization required proper socket setup before forking

### 10.3 Future Enhancements

The following features are considered "nice to have" and may be implemented if time allows:

1. **User Authentication**
   - Basic username/password authentication
   - User-specific file access permissions
   - Session management

2. **File Permissions**
   - Read-only, read-write, and execute permissions
   - User and group-based access control

3. **Local File Upload Command**
   - New `UPLOAD <local_path> <server_filename>` command
   - Allows clients to upload files from their local file system to the server
   - Reads file from client's local machine and transfers to server storage

---

## 11. Project Deliverables

### 11.1 Source Code
- [x] All C source files (`.c`)
- [x] All header files (`.h`)
- [x] Makefile
- [x] Test scripts

### 11.2 Documentation
- [x] README file (build and run instructions)
- [x] PROJECT_FUNCTIONALITY.md
- [x] PROJECT_GOVERNANCE.md
- [x] TEST_PLAN.md
- [x] Code comments and headers

### 11.3 Build Artifacts
- [x] Compiled executables (`fs_server`, `fs_client`)
- [x] Object files (`.o`)

---

## 12. Submission Process

### 12.1 Pre-Submission Checklist

Before submission, the following steps were completed:

1. **README File**
   - [x] Created README file in top-level directory
   - [x] Contains build instructions (`make`)
   - [x] Contains run instructions for server and client
   - [x] Documents project structure and requirements

2. **Code Cleanup**
   - [x] Final rebuild performed (`make clean && make`)
   - [x] All tests passing (46/46)
   - [x] Auto-generated files identified for removal:
     - Object files (`.o` files in `src/` directory)
     - Executable files (`fs_server`, `fs_client`)
     - Editor backup files (if any)

3. **Documentation Review**
   - [x] PROJECT_FUNCTIONALITY.md complete
   - [x] PROJECT_GOVERNANCE.md complete
   - [x] TEST_PLAN.md complete
   - [x] All documents ready for submission

### 12.2 Submission Steps

The submission process follows these steps:

1. **Clean Build Artifacts**
   ```bash
   make clean
   ```
   This removes all `.o` files and executables as required.

2. **Final Verification**
   - Rebuild project: `make`
   - Run test suite: `make test`
   - Verify all functionality works

3. **Create Archive**
   ```bash
   cd ..
   tar cf proj2.tar localfs
   gzip proj2.tar
   ```
   This creates `proj2.tar.gz` containing the project directory.

4. **Upload to D2L**
   - Upload `proj2.tar.gz` (source code archive)
   - Upload `PROJECT_FUNCTIONALITY.md` (functionality specification)
   - Upload `PROJECT_GOVERNANCE.md` (this document)
   - Upload `TEST_PLAN.md` (quality assurance document)

### 12.3 Submission Contents

**Source Code Archive** (`proj2.tar.gz`):
- All source code files (`.c` and `.h`)
- Makefile
- README file
- Test scripts
- Storage directory structure (empty, created at runtime)
- No build artifacts (`.o` files, executables removed)

**Additional Documents** (uploaded separately):
- PROJECT_FUNCTIONALITY.md - Detailed functionality specification
- PROJECT_GOVERNANCE.md - Project governance and management
- TEST_PLAN.md - Comprehensive test plan (quality assurance)

### 12.4 Build Verification

The project can be built on the Linux VM using:

```bash
make
```

This will compile both `fs_server` and `fs_client` executables. The project
uses standard C11 with POSIX threads and should compile on any Linux system
with GCC and pthread support.

---

## 13. Approval and Sign-off

**Project Status**: Complete and ready for submission  
**All Deliverables**: Prepared  
**Test Results**: 46/46 tests passing  
**Documentation**: Complete  
**Build Verification**: Project builds successfully with `make`  
**README**: Complete with build and run instructions

