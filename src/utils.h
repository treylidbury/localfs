/**
 * utils.h - Utility functions for local file server
 * 
 * Provides common I/O and string helper functions using system calls.
 */

#ifndef UTILS_H
#define UTILS_H

#include <sys/types.h>

/**
 * Set the response file descriptor for server output.
 * When set (>= 0), print_str and print_long will write to this fd.
 * When -1, output goes to stdout.
 * 
 * @param fd  File descriptor for response output, or -1 for stdout
 */
void set_response_fd(int fd);

/**
 * Get the current response file descriptor.
 * 
 * @return  The response fd, or -1 if using stdout
 */
int get_response_fd(void);

/**
 * Write a string to a file descriptor using write() system call.
 * 
 * @param fd   File descriptor to write to
 * @param str  Null-terminated string to write
 * @return     Number of bytes written, or -1 on error
 */
ssize_t write_str(int fd, const char *str);

/**
 * Write a string to the response output (response FIFO or stdout).
 * 
 * @param str  Null-terminated string to write
 */
void print_str(const char *str);

/**
 * Write a string to stderr using write() system call.
 * 
 * @param str  Null-terminated string to write
 */
void print_err(const char *str);

/**
 * Convert a long integer to string.
 * 
 * @param value  The number to convert
 * @param buf    Buffer to store result (must be at least 21 bytes)
 * @return       Pointer to the start of the number in buf
 */
char *long_to_str(long value, char *buf);

/**
 * Print a long integer to the response output.
 * 
 * @param value  The number to print
 */
void print_long(long value);

#endif /* UTILS_H */
