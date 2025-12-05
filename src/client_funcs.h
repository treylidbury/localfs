/**
 * client_funcs.h - Client function declarations
 * 
 * Declares client-side functionality including TCP socket connection management,
 * server communication protocols, interactive command handling, and I/O utilities
 * for network communication.
 */

#ifndef CLIENT_FUNCS_H
#define CLIENT_FUNCS_H

#include <sys/types.h>

/* ============================================================
 * NETWORK CONFIGURATION (must match server)
 * ============================================================ */

#define SERVER_PORT 9090
#define SERVER_HOST "127.0.0.1"

/* ============================================================
 * BUFFER SIZES
 * ============================================================ */

#define BUF_SIZE  4096
#define LINE_SIZE 512

/* ============================================================
 * OUTPUT HELPERS
 * ============================================================ */

/**
 * Write all bytes to a file descriptor.
 * @return bytes written on success, -1 on error
 */
ssize_t write_all(int fd, const char *buf, size_t len);

/**
 * Print a string to stdout.
 */
void print_str(const char *str);

/**
 * Print a string to stderr.
 */
void print_err(const char *str);

/* ============================================================
 * LINE READING
 * ============================================================ */

/**
 * Read a line from stdin.
 * 
 * @param buf   Buffer to store the line
 * @param size  Size of the buffer
 * @return      Number of bytes read, -1 on error/EOF
 */
ssize_t read_line(char *buf, size_t size);

/**
 * Read a line from a socket (handles \r\n).
 * 
 * @param fd    Socket file descriptor
 * @param buf   Buffer to store the line
 * @param size  Size of the buffer
 * @return      Number of bytes read, 0 on disconnect, -1 on error
 */
ssize_t read_line_socket(int fd, char *buf, size_t size);

/* ============================================================
 * SERVER CONNECTION
 * ============================================================ */

/**
 * Connect to the server.
 * 
 * @param host  Server hostname or IP
 * @param port  Server port
 * @return      Socket fd on success, -1 on failure
 */
int connect_to_server(const char *host, int port);

/* ============================================================
 * COMMAND HANDLING
 * ============================================================ */

/**
 * Send a command and receive the response.
 * 
 * @param sock_fd   Socket connected to server
 * @param cmd       The command string to send
 * @param is_write  Whether this is a WRITE command (needs content input)
 * @return          0 on success, -1 on error
 */
int send_command(int sock_fd, const char *cmd, int is_write);

/**
 * Run the interactive client loop.
 * 
 * @param sock_fd  Socket connected to server
 */
void run_client(int sock_fd);

/**
 * Print client help message.
 */
void print_client_help(void);

#endif /* CLIENT_FUNCS_H */
