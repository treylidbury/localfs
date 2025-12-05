# Project Functionality Specification

## Project Overview

This document describes the functionality of the Local File Server (localfs) project, a multi-threaded TCP-based file server system that allows clients to perform file operations on a centralized storage directory over a network connection.

## Core System Functionality

### 1. Server Architecture

The core system consists of two main components:

#### 1.1 File Server (`fs_server`)
- **Multi-threaded TCP server** that listens on port 9090 (configurable)
- Accepts multiple concurrent client connections
- Each client connection is handled in a separate thread
- Automatically daemonizes (runs in background) by default
- Can run in foreground mode for debugging (`--foreground` flag)
- Thread-safe file operations using pthread mutexes
- Graceful shutdown via SHUTDOWN command

#### 1.2 File Client (`fs_client`)
- Interactive TCP client application
- Connects to the file server over TCP/IP
- Provides command-line interface for file operations
- **Default connection**: `127.0.0.1:9090` (localhost - only works when client and server are on the same machine)
- **Remote connections**: Use the server's IP address as a command-line argument (e.g., `./fs_client <IP_ADDRESS> 9090`)
- **Usage**: `./fs_client [host] [port]` - host and port are optional; defaults to `127.0.0.1:9090` if not specified
- Handles server responses and displays them to the user

### 2. Storage System

- **Storage Directory**: All files are stored in a `./storage` directory relative to the server executable
- **Automatic Initialization**: The storage directory is created automatically if it doesn't exist
- **Isolation**: Files are isolated to the storage directory
- **File Management**: Only regular files are managed; directories and special files are excluded

### 3. Core File Operations

The system supports the following essential file operations:

#### 3.1 LIST Command
- Lists all regular files in the storage directory
- Output format: "OK" followed by one filename per line, or "(no files)" if empty
- Thread-safe operation

#### 3.2 READ Command
- Reads and displays the complete contents of a specified file
- Output format: "OK" followed by file contents
- Returns error if file does not exist
- Thread-safe operation

#### 3.3 WRITE Command
- Writes content to a file (creates if doesn't exist, truncates if exists)
- Reads content from client input until "EOF" line is encountered
- Supports multi-line content
- Output format: "wrote file" on success
- Thread-safe operation

#### 3.4 DELETE Command
- Deletes a specified file from the storage directory
- Output format: "deleted" on success
- Returns error if file does not exist
- Thread-safe operation

#### 3.5 INFO Command
- Displays file metadata: size (in bytes) and modification time
- Output format: "OK\nsize: <bytes>\nmtime: <timestamp>"
- Returns error if file does not exist
- Thread-safe operation

### 4. Command Interface

#### 4.1 Supported Commands
- `LIST` - List all files
- `READ <filename>` - Read file contents
- `WRITE <filename>` - Write content to file
- `DELETE <filename>` - Delete a file
- `INFO <filename>` - Show file information
- `HELP` - Display help message
- `QUIT` - Disconnect client (server continues running)
- `SHUTDOWN` - Shutdown the server (admin command)

#### 4.2 Command Features
- **Case Insensitive**: All commands work regardless of case (e.g., `list`, `LIST`, `List`)
- **Error Handling**: Invalid commands return "ERROR: invalid command"
- **Input Validation**: Path traversal attempts (e.g., `../`) are rejected
- **Help System**: Built-in help command lists all available commands

### 5. Concurrency and Threading

#### 5.1 Multi-Threading Model
- **Thread-per-Client**: Each client connection spawns a new thread
- **Detached Threads**: Client threads are detached for automatic cleanup
- **Thread-Local Storage**: Each thread maintains its own response file descriptor

#### 5.2 Synchronization
- **Mutex Protection**: All file operations are protected by a pthread mutex
- **Race Condition Prevention**: Ensures atomic file operations
- **Thread Safety**: Multiple clients can safely access the file system concurrently

### 6. Network Communication

#### 6.1 Protocol
- **Transport**: TCP/IP sockets
- **Default Port**: 9090
- **Connection Model**: Persistent connections (client stays connected until QUIT)
- **Response Format**: Server responses end with an empty line as a delimiter

#### 6.2 Connection Scenarios
- **Local Connection** (same machine): Use `127.0.0.1` or `localhost`
  - Example: `./fs_client` or `./fs_client 127.0.0.1 9090`
- **Remote Connection** (different machine): Use the server's actual IP address
  - Example: `./fs_client 10.65.255.107 9090` (my VM's IP address)
- **Note**: The default `127.0.0.1` only works when the client and server are running on the same machine. For connections to a VM or remote server, you must specify the server's IP address as a command-line argument.

#### 6.3 Error Handling
- Connection errors are handled gracefully
- Invalid commands return appropriate error messages
- File operation errors are reported to the client

### 7. Security Features

#### 7.1 Path Traversal Prevention
- Filenames containing `../` or absolute paths are rejected
- All file operations are restricted to the storage directory
- Hidden files (starting with `.`) are rejected

#### 7.2 Input Validation
- Command parsing validates input format
- Filename length is limited (MAX_ARG_LEN = 256 characters)
- Line length is limited (MAX_LINE_LEN = 512 characters)

### 8. System Requirements

- **Operating System**: Linux (tested on Linux 5.15.0+)
- **Compiler**: GCC with C11 standard support
- **Libraries**: POSIX threads (pthread), standard C library
- **Build System**: Make

## Optional Features (If Time Permits)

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

## Implementation Notes

- All I/O operations use system calls (`read()`, `write()`) instead of standard library functions
- The server uses daemonization for background operation
- Thread-local storage is used for response file descriptors to avoid race conditions
- The system follows a modular design with separate modules for commands, file operations, server functions, and client functions

## Testing

The project includes a comprehensive test suite with 46 test cases covering:
- Core command functionality
- Error handling
- Security (path traversal, hidden files)
- Concurrent client operations
- Server shutdown procedures

Tests can be run using `make test` or `./tests/run_tests.sh`.
