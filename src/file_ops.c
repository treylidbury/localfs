/**
 * file_ops.c - File operations implementation for local file server
 * 
 * Implements file operations using POSIX system calls.
 * All I/O uses write() system call instead of printf().
 */

#include "file_ops.h"
#include "command.h"
#include "utils.h"

#include <string.h>
#include <errno.h>

/* POSIX headers */
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <dirent.h>
#include <time.h>

/* Buffer size for file I/O */
#define IO_BUFFER_SIZE 4096

/* ============================================================
 * PATH AND VALIDATION HELPERS
 * ============================================================ */

/**
 * Build a full path to a file in the storage directory.
 * Uses manual string concatenation instead of snprintf.
 * 
 * @param filename  The filename
 * @param path      Buffer to store the full path
 * @param path_size Size of the path buffer
 * @return          0 on success, -1 if path would be too long
 */
static int build_path(const char *filename, char *path, size_t path_size) {
    size_t dir_len = strlen(STORAGE_DIR);
    size_t name_len = strlen(filename);
    
    /* Check for path length overflow (+1 for '/' and +1 for null terminator) */
    if (dir_len + 1 + name_len + 1 > path_size) {
        return -1;
    }
    
    /* Copy directory */
    memcpy(path, STORAGE_DIR, dir_len);
    /* Add separator */
    path[dir_len] = '/';
    /* Copy filename */
    memcpy(path + dir_len + 1, filename, name_len);
    /* Null terminate */
    path[dir_len + 1 + name_len] = '\0';
    
    return 0;
}

/**
 * Validate a filename to prevent directory traversal attacks.
 * 
 * @param filename  The filename to validate
 * @return          0 if valid, -1 if invalid
 */
static int validate_filename(const char *filename) {
    if (filename == NULL || filename[0] == '\0') {
        return -1;
    }
    
    /* Reject filenames starting with a dot (hidden files) or containing .. */
    if (filename[0] == '.') {
        return -1;
    }
    
    /* Reject filenames containing path separators */
    if (strchr(filename, '/') != NULL || strchr(filename, '\\') != NULL) {
        return -1;
    }
    
    /* Reject filenames containing ".." */
    if (strstr(filename, "..") != NULL) {
        return -1;
    }
    
    return 0;
}

/* ============================================================
 * PUBLIC FILE OPERATION FUNCTIONS
 * ============================================================ */

/**
 * Initialize the storage directory.
 */
int init_storage(void) {
    struct stat st;
    
    /* Check if storage directory exists */
    if (stat(STORAGE_DIR, &st) == 0) {
        /* Path exists - verify it's a directory */
        if (S_ISDIR(st.st_mode)) {
            return 0;  /* Directory exists, we're good */
        } else {
            print_err("ERROR: ");
            print_err(STORAGE_DIR);
            print_err(" exists but is not a directory\n");
            return -1;
        }
    }
    
    /* Directory doesn't exist - try to create it */
    if (mkdir(STORAGE_DIR, 0755) == -1) {
        print_err("ERROR: cannot create storage directory\n");
        return -1;
    }
    
    print_str("Created storage directory: ");
    print_str(STORAGE_DIR);
    print_str("\n");
    return 0;
}

/**
 * List all regular files in the storage directory.
 */
int list_files(void) {
    DIR *dir;
    struct dirent *entry;
    struct stat st;
    char path[MAX_PATH_LEN];
    int file_count = 0;
    
    /* Open the storage directory */
    dir = opendir(STORAGE_DIR);
    if (dir == NULL) {
        print_str("ERROR: cannot open storage directory\n");
        return -1;
    }
    
    print_str("OK\n");
    
    /* Read directory entries */
    while ((entry = readdir(dir)) != NULL) {
        /* Skip . and .. */
        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) {
            continue;
        }
        
        /* Build full path to check if it's a regular file */
        if (build_path(entry->d_name, path, sizeof(path)) == -1) {
            continue;  /* Path too long, skip */
        }
        
        /* Check if it's a regular file */
        if (stat(path, &st) == 0 && S_ISREG(st.st_mode)) {
            print_str(entry->d_name);
            print_str("\n");
            file_count++;
        }
    }
    
    /* If no files found, indicate that */
    if (file_count == 0) {
        print_str("(no files)\n");
    }
    
    closedir(dir);
    return 0;
}

/**
 * Read and display the contents of a file.
 */
int read_file(const char *filename) {
    char path[MAX_PATH_LEN];
    char buffer[IO_BUFFER_SIZE];
    int fd;
    int output_fd;
    ssize_t bytes_read;
    
    /* Validate filename */
    if (validate_filename(filename) == -1) {
        print_str("ERROR: invalid filename\n");
        return -1;
    }
    
    /* Build full path */
    if (build_path(filename, path, sizeof(path)) == -1) {
        print_str("ERROR: filename too long\n");
        return -1;
    }
    
    /* Open the file for reading */
    fd = open(path, O_RDONLY);
    if (fd == -1) {
        print_str("ERROR: cannot open file\n");
        return -1;
    }
    
    print_str("OK\n");
    
    /* Get output fd (response FIFO or stdout) */
    output_fd = get_response_fd();
    if (output_fd < 0) {
        output_fd = STDOUT_FILENO;
    }
    
    /* Read and print file contents to output */
    while ((bytes_read = read(fd, buffer, sizeof(buffer))) > 0) {
        ssize_t bytes_written = 0;
        while (bytes_written < bytes_read) {
            ssize_t result = write(output_fd, buffer + bytes_written, 
                                   bytes_read - bytes_written);
            if (result == -1) {
                close(fd);
                return -1;
            }
            bytes_written += result;
        }
    }
    
    /* Check for read error */
    if (bytes_read == -1) {
        print_str("\nERROR: error reading file\n");
        close(fd);
        return -1;
    }
    
    close(fd);
    return 0;
}

/**
 * Write content to a file from a specific file descriptor.
 * Reads from input_fd until "EOF" line is encountered.
 * Uses read() system call.
 */
/**
 * Consume content from input until EOF marker.
 * Used when we need to discard content (e.g., after validation failure).
 */
static void consume_content_until_eof(int input_fd) {
    char line_buffer[MAX_LINE_LEN];
    size_t line_pos = 0;
    char read_buf[1];
    ssize_t n;
    
    while ((n = read(input_fd, read_buf, 1)) > 0) {
        char c = read_buf[0];
        if (c == '\n') {
            line_buffer[line_pos] = '\0';
            if (strcmp(line_buffer, "EOF") == 0) {
                break;
            }
            line_pos = 0;
        } else if (c != '\r' && line_pos < MAX_LINE_LEN - 1) {
            line_buffer[line_pos++] = c;
        }
    }
}

int write_file_from_fd(const char *filename, int input_fd) {
    char path[MAX_PATH_LEN];
    char line_buffer[MAX_LINE_LEN];
    size_t line_pos = 0;
    char read_buf[1];
    int fd;
    ssize_t n;
    
    /* Validate filename */
    if (validate_filename(filename) == -1) {
        print_str("ERROR: invalid filename\n");
        /* Must consume content until EOF marker */
        consume_content_until_eof(input_fd);
        return -1;
    }
    
    /* Build full path */
    if (build_path(filename, path, sizeof(path)) == -1) {
        print_str("ERROR: filename too long\n");
        /* Must consume content until EOF marker */
        consume_content_until_eof(input_fd);
        return -1;
    }
    
    /* Create or truncate the file */
    fd = open(path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (fd == -1) {
        print_str("ERROR: cannot create file\n");
        return -1;
    }
    
    /* 
     * Read from input_fd character by character using read() system call.
     * Build lines and check for EOF terminator.
     */
    while ((n = read(input_fd, read_buf, 1)) > 0) {
        char c = read_buf[0];
        
        /* Check for newline - end of current line */
        if (c == '\n') {
            line_buffer[line_pos] = '\0';
            
            /* Check if this line is the EOF marker */
            if (strcmp(line_buffer, "EOF") == 0) {
                break;
            }
            
            /* Write the line content to the file */
            if (line_pos > 0) {
                ssize_t bytes_written = 0;
                while ((size_t)bytes_written < line_pos) {
                    ssize_t result = write(fd, line_buffer + bytes_written, 
                                           line_pos - bytes_written);
                    if (result == -1) {
                        print_str("ERROR: cannot write to file\n");
                        close(fd);
                        return -1;
                    }
                    bytes_written += result;
                }
            }
            
            /* Write the newline character */
            if (write(fd, "\n", 1) == -1) {
                print_str("ERROR: cannot write to file\n");
                close(fd);
                return -1;
            }
            
            /* Reset line buffer for next line */
            line_pos = 0;
        } else {
            /* Add character to line buffer (with overflow protection) */
            if (line_pos < sizeof(line_buffer) - 1) {
                line_buffer[line_pos++] = c;
            }
            /* If line is too long, we silently truncate (could also error out) */
        }
    }
    
    /* Handle read error */
    if (n == -1) {
        print_str("ERROR: cannot read input\n");
        close(fd);
        return -1;
    }
    
    /* If there's remaining content in buffer (no final newline), write it */
    if (line_pos > 0) {
        line_buffer[line_pos] = '\0';
        /* Only write if it's not the EOF marker */
        if (strcmp(line_buffer, "EOF") != 0) {
            ssize_t bytes_written = 0;
            while ((size_t)bytes_written < line_pos) {
                ssize_t result = write(fd, line_buffer + bytes_written, 
                                       line_pos - bytes_written);
                if (result == -1) {
                    print_str("ERROR: cannot write to file\n");
                    close(fd);
                    return -1;
                }
                bytes_written += result;
            }
        }
    }
    
    close(fd);
    print_str("OK: wrote file\n");
    return 0;
}

/**
 * Write content to a file (reads from stdin until "EOF" line).
 * Wrapper around write_file_from_fd using STDIN_FILENO.
 */
int write_file(const char *filename) {
    return write_file_from_fd(filename, STDIN_FILENO);
}

/**
 * Delete a file from the storage directory.
 */
int delete_file(const char *filename) {
    char path[MAX_PATH_LEN];
    
    /* Validate filename */
    if (validate_filename(filename) == -1) {
        print_str("ERROR: invalid filename\n");
        return -1;
    }
    
    /* Build full path */
    if (build_path(filename, path, sizeof(path)) == -1) {
        print_str("ERROR: filename too long\n");
        return -1;
    }
    
    /* Delete the file */
    if (unlink(path) == -1) {
        print_str("ERROR: cannot delete file\n");
        return -1;
    }
    
    print_str("OK: deleted\n");
    return 0;
}

/**
 * Display information about a file (size and modification time).
 */
int info_file(const char *filename) {
    char path[MAX_PATH_LEN];
    struct stat st;
    
    /* Validate filename */
    if (validate_filename(filename) == -1) {
        print_str("ERROR: invalid filename\n");
        return -1;
    }
    
    /* Build full path */
    if (build_path(filename, path, sizeof(path)) == -1) {
        print_str("ERROR: filename too long\n");
        return -1;
    }
    
    /* Get file information */
    if (stat(path, &st) == -1) {
        print_str("ERROR: cannot get file info\n");
        return -1;
    }
    
    /* Check if it's a regular file */
    if (!S_ISREG(st.st_mode)) {
        print_str("ERROR: not a regular file\n");
        return -1;
    }
    
    print_str("OK\n");
    print_str("size: ");
    print_long((long)st.st_size);
    print_str(" bytes\n");
    
    /* Print modification time in readable format */
    print_str("mtime: ");
    struct tm *tm_info = localtime(&st.st_mtime);
    if (tm_info != NULL) {
        char time_buf[64];
        strftime(time_buf, sizeof(time_buf), "%Y-%m-%d %H:%M:%S", tm_info);
        print_str(time_buf);
    } else {
        print_long((long)st.st_mtime);
    }
    print_str("\n");
    
    return 0;
}
