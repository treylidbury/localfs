/**
 * server_funcs.h - Server function declarations
 * 
 * Declares server functionality including TCP socket management, multi-threaded
 * client handling, command processing, mutex synchronization, and server lifecycle
 * management functions.
 */

#ifndef SERVER_FUNCS_H
#define SERVER_FUNCS_H

#include "command.h"
#include <sys/types.h>
#include <pthread.h>

/* ============================================================
 * NETWORK CONFIGURATION
 * ============================================================ */

#define SERVER_PORT 9090
#define BACKLOG     10  /* Increased for multi-client support */

/* ============================================================
 * THREAD SYNCHRONIZATION
 * ============================================================ */

/**
 * Initialize the file system mutex.
 * Must be called before any file operations in multi-threaded mode.
 */
void init_fs_lock(void);

/**
 * Destroy the file system mutex.
 * Call during server shutdown.
 */
void destroy_fs_lock(void);

/**
 * Acquire the file system lock.
 * Call before performing file operations.
 */
void fs_lock(void);

/**
 * Release the file system lock.
 * Call after completing file operations.
 */
void fs_unlock(void);

/* ============================================================
 * SOCKET MANAGEMENT
 * ============================================================ */

/**
 * Create and set up the listening socket.
 * Creates socket, sets SO_REUSEADDR, binds to port, and listens.
 * 
 * @return listening socket fd on success, -1 on failure
 */
int setup_server_socket(void);

/**
 * Accept a client connection.
 * 
 * @param listen_fd  The listening socket
 * @return client socket fd on success, -1 on failure
 */
int accept_client(int listen_fd);

/* ============================================================
 * COMMAND HANDLING
 * ============================================================ */

/**
 * Handle a parsed command.
 * 
 * @param cmd       Pointer to the parsed command
 * @param client_fd File descriptor for the client socket (for WRITE input)
 * @return          1 if should continue, 0 if should quit
 */
int handle_command(Command *cmd, int client_fd);

/* ============================================================
 * LINE READING
 * ============================================================ */

/**
 * Read a single line from a file descriptor.
 * 
 * @param fd       File descriptor to read from
 * @param line     Buffer to store the line
 * @param max_len  Maximum length of the buffer
 * @return         Number of bytes read, 0 on EOF, -1 on error
 */
ssize_t read_line_fd(int fd, char *line, size_t max_len);

/* ============================================================
 * CLIENT SESSION (THREADING)
 * ============================================================ */

/**
 * Thread entry point for handling a client.
 * Each client connection runs in its own thread.
 * 
 * @param arg  Client socket fd (cast to void*)
 * @return     NULL
 */
void *client_thread_main(void *arg);

/**
 * Handle a single client session.
 * Reads commands from client, processes them, sends responses.
 * 
 * @param client_fd  The client socket file descriptor
 * @return           0 on normal disconnect, 1 if server should quit
 */
int handle_client_session(int client_fd);

/**
 * Run the server main loop (multi-threaded).
 * Accepts clients and spawns a thread for each.
 * 
 * @param listen_fd  The listening socket
 */
void run_server(int listen_fd);

/* ============================================================
 * DAEMONIZATION
 * ============================================================ */

/**
 * Daemonize the process.
 * Forks and has parent exit, child continues as daemon.
 * 
 * @return 0 on success (in child), -1 on error
 *         Parent process exits and does not return.
 */
int daemonize(void);

#endif /* SERVER_FUNCS_H */
