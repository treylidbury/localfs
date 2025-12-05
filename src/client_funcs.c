/**
 * client_funcs.c - Client function implementations
 * 
 * Implements client-side functionality including TCP socket connection management,
 * server communication protocols, interactive command handling, and I/O utilities
 * for reading and writing data over the network connection.
 */

#define _POSIX_C_SOURCE 200809L
#include "client_funcs.h"

#include <string.h>
#include <strings.h>
#include <unistd.h>
#include <errno.h>

/* Network headers */
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>

/* ============================================================
 * OUTPUT HELPERS
 * ============================================================ */

ssize_t write_all(int fd, const char *buf, size_t len) {
    size_t total = 0;
    while (total < len) {
        ssize_t n = write(fd, buf + total, len - total);
        if (n == -1) {
            if (errno == EINTR) continue;
            return -1;
        }
        total += n;
    }
    return (ssize_t)total;
}

void print_str(const char *str) {
    write_all(STDOUT_FILENO, str, strlen(str));
}

void print_err(const char *str) {
    write_all(STDERR_FILENO, str, strlen(str));
}

/* ============================================================
 * LINE READING
 * ============================================================ */

ssize_t read_line(char *buf, size_t size) {
    size_t pos = 0;
    char c;
    
    while (pos < size - 1) {
        ssize_t n = read(STDIN_FILENO, &c, 1);
        if (n == -1) {
            if (errno == EINTR) continue;
            return -1;
        }
        if (n == 0) {
            if (pos == 0) return -1;
            break;
        }
        if (c == '\n') break;
        buf[pos++] = c;
    }
    
    buf[pos] = '\0';
    return (ssize_t)pos;
}

ssize_t read_line_socket(int fd, char *buf, size_t size) {
    size_t pos = 0;
    char c;
    int got_data = 0;  /* Track if we received any bytes */
    
    while (pos < size - 1) {
        ssize_t n = read(fd, &c, 1);
        if (n == -1) {
            if (errno == EINTR) continue;
            return -1;
        }
        if (n == 0) {
            /* Server disconnected */
            if (!got_data) return -2;  /* -2 = disconnected */
            break;
        }
        got_data = 1;
        if (c == '\n') break;
        if (c == '\r') continue;  /* Handle telnet-style line endings */
        buf[pos++] = c;
    }
    
    buf[pos] = '\0';
    return (ssize_t)pos;  /* Returns 0 for empty line, which is valid */
}

/* ============================================================
 * SERVER CONNECTION
 * ============================================================ */

int connect_to_server(const char *host, int port) {
    int sock_fd;
    struct sockaddr_in server_addr;
    
    /* Create TCP socket */
    sock_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (sock_fd == -1) {
        print_err("ERROR: socket() failed\n");
        return -1;
    }
    
    /* Set up server address */
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(port);
    
    if (inet_pton(AF_INET, host, &server_addr.sin_addr) <= 0) {
        print_err("ERROR: Invalid server address\n");
        close(sock_fd);
        return -1;
    }
    
    /* Connect to server */
    if (connect(sock_fd, (struct sockaddr *)&server_addr, sizeof(server_addr)) == -1) {
        print_err("ERROR: Cannot connect to server. Is it running?\n");
        close(sock_fd);
        return -1;
    }
    
    return sock_fd;
}

/* ============================================================
 * COMMAND HANDLING
 * ============================================================ */

int send_command(int sock_fd, const char *cmd, int is_write) {
    /* Send the command */
    write_all(sock_fd, cmd, strlen(cmd));
    write_all(sock_fd, "\n", 1);
    
    /* For WRITE command, read content from stdin and send it */
    if (is_write) {
        print_str("Enter content (end with EOF on its own line):\n");
        char line[LINE_SIZE];
        
        while (1) {
            ssize_t len = read_line(line, sizeof(line));
            if (len < 0) break;
            
            if (strcmp(line, "EOF") == 0) {
                write_all(sock_fd, "EOF\n", 4);
                break;
            }
            
            write_all(sock_fd, line, strlen(line));
            write_all(sock_fd, "\n", 1);
        }
    }
    
    /* Read and display response */
    char buf[BUF_SIZE];
    ssize_t n;
    
    /* Read response - for simplicity, read until we get a complete response
     * We'll read line by line and detect end of response */
    while ((n = read_line_socket(sock_fd, buf, sizeof(buf))) > 0) {
        print_str(buf);
        print_str("\n");
        
        /* For most commands, response ends after status line(s)
         * We break after getting a response. For multi-line responses
         * like LIST or READ, we continue until we see a blank or the pattern ends */
        
        /* Check if this looks like end of response */
        if (strncmp(buf, "OK", 2) == 0 || 
            strncmp(buf, "ERROR", 5) == 0 ||
            strncmp(buf, "Server shutting", 15) == 0) {
            /* Could be end, but might have more data for LIST/READ */
            /* For simple implementation, continue reading until timeout or pattern */
        }
    }
    
    return 0;
}

/* ============================================================
 * CLIENT HELP
 * ============================================================ */

void print_client_help(void) {
    print_str("Usage: ./fs_client [host] [port]\n\n");
    print_str("Connects to the file server. Default: 127.0.0.1:9090\n\n");
    print_str("Commands:\n");
    print_str("  list              - List files\n");
    print_str("  read <file>       - Display file contents\n");
    print_str("  write <file>      - Write to file\n");
    print_str("  delete <file>     - Delete a file\n");
    print_str("  info <file>       - Show file info\n");
    print_str("  help              - Show help\n");
    print_str("  quit              - Disconnect from server\n");
    print_str("  exit              - Exit client (same as quit)\n");
    print_str("  shutdown          - Shutdown the server (admin)\n");
}

/* ============================================================
 * INTERACTIVE LOOP
 * ============================================================ */

void run_client(int sock_fd) {
    char line[LINE_SIZE];
    char response[BUF_SIZE];
    
    while (1) {
        print_str("> ");
        
        ssize_t len = read_line(line, sizeof(line));
        if (len < 0) {
            print_str("\n");
            break;
        }
        
        /* Skip empty lines */
        if (len == 0 || line[0] == '\0') {
            continue;
        }
        
        /* Local exit command - disconnect without stopping server */
        if (strcasecmp(line, "exit") == 0) {
            break;
        }
        
        /* Check if WRITE command */
        int is_write = (strncasecmp(line, "WRITE ", 6) == 0);
        
        /* Send command */
        write_all(sock_fd, line, strlen(line));
        write_all(sock_fd, "\n", 1);
        
        /* For WRITE command, send content */
        if (is_write) {
            print_str("Enter content (end with EOF on its own line):\n");
            char content_line[LINE_SIZE];
            
            while (1) {
                ssize_t clen = read_line(content_line, sizeof(content_line));
                if (clen < 0) break;
                
                write_all(sock_fd, content_line, strlen(content_line));
                write_all(sock_fd, "\n", 1);
                
                if (strcmp(content_line, "EOF") == 0) {
                    break;
                }
            }
        }
        
        /* Read response lines until empty line (end-of-response marker) */
        while (1) {
            ssize_t rlen = read_line_socket(sock_fd, response, sizeof(response));
            if (rlen == -2) {
                /* Server disconnected */
                print_str("Connection closed by server.\n");
                return;
            }
            if (rlen == -1) {
                /* Error reading */
                print_str("Connection error.\n");
                return;
            }
            
            /* Empty line (rlen == 0) marks end of response */
            if (rlen == 0) {
                break;
            }
            
            print_str(response);
            print_str("\n");
        }
        
        /* Exit after QUIT or SHUTDOWN */
        if (strcasecmp(line, "QUIT") == 0 || strcasecmp(line, "SHUTDOWN") == 0) {
            break;
        }
        
        print_str("\n");
    }
}
