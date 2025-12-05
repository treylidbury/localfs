/**
 * utils.c - Utility functions for local file server
 * 
 * Provides common I/O and string helper functions using POSIX system calls.
 * All output uses write() system call instead of printf() for consistency
 * and control. Includes thread-local storage for response file descriptors
 * to support multi-threaded server operations.
 */

#include "utils.h"
#include <string.h>
#include <unistd.h>

/* Thread-local response file descriptor (-1 means use stdout)
 * Each thread has its own copy so concurrent clients don't interfere */
static __thread int g_response_fd = -1;

/**
 * Set the response file descriptor for server output.
 */
void set_response_fd(int fd) {
    g_response_fd = fd;
}

/**
 * Get the current response file descriptor.
 */
int get_response_fd(void) {
    return g_response_fd;
}

/**
 * Write a string to a file descriptor using write() system call.
 */
ssize_t write_str(int fd, const char *str) {
    size_t len = strlen(str);
    size_t total_written = 0;
    
    while (total_written < len) {
        ssize_t n = write(fd, str + total_written, len - total_written);
        if (n == -1) {
            return -1;
        }
        total_written += n;
    }
    
    return (ssize_t)total_written;
}

/**
 * Write a string to the response output.
 * Uses response FIFO if set, otherwise stdout.
 */
void print_str(const char *str) {
    int fd = (g_response_fd >= 0) ? g_response_fd : STDOUT_FILENO;
    write_str(fd, str);
}

/**
 * Write a string to stderr using write() system call.
 */
void print_err(const char *str) {
    write_str(STDERR_FILENO, str);
}

/**
 * Convert a long integer to string.
 */
char *long_to_str(long value, char *buf) {
    char *ptr = buf + 20;  /* Start at end of buffer */
    int negative = 0;
    
    *ptr = '\0';
    
    if (value < 0) {
        negative = 1;
        value = -value;
    }
    
    if (value == 0) {
        *--ptr = '0';
    } else {
        while (value > 0) {
            *--ptr = '0' + (value % 10);
            value /= 10;
        }
    }
    
    if (negative) {
        *--ptr = '-';
    }
    
    return ptr;
}

/**
 * Print a long integer to the response output.
 */
void print_long(long value) {
    char buf[21];
    print_str(long_to_str(value, buf));
}
