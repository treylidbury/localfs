/**
 * file_ops.h - File operations declarations for local file server
 * 
 * Provides functions for file operations on the storage directory.
 */

#ifndef FILE_OPS_H
#define FILE_OPS_H

/* Storage directory path (relative to executable location) */
#define STORAGE_DIR "./storage"

/* Maximum path length */
#define MAX_PATH_LEN 512

/**
 * Initialize the storage directory.
 * Creates the directory if it doesn't exist.
 * 
 * @return  0 on success, -1 on failure
 */
int init_storage(void);

/**
 * List all regular files in the storage directory.
 * Prints "OK" followed by file names, or "(no files)" if empty.
 * 
 * @return  0 on success, -1 on failure
 */
int list_files(void);

/**
 * Read and display the contents of a file.
 * Prints "OK" followed by file contents on success.
 * 
 * @param filename  Name of the file to read (within storage directory)
 * @return          0 on success, -1 on failure
 */
int read_file(const char *filename);

/**
 * Write content to a file (reads from stdin until "EOF" line).
 * Creates the file if it doesn't exist, truncates if it does.
 * 
 * @param filename  Name of the file to write (within storage directory)
 * @return          0 on success, -1 on failure
 */
int write_file(const char *filename);

/**
 * Write content to a file from a specific file descriptor.
 * Reads from input_fd until "EOF" line is encountered.
 * Creates the file if it doesn't exist, truncates if it does.
 * 
 * @param filename  Name of the file to write (within storage directory)
 * @param input_fd  File descriptor to read content from
 * @return          0 on success, -1 on failure
 */
int write_file_from_fd(const char *filename, int input_fd);

/**
 * Delete a file from the storage directory.
 * 
 * @param filename  Name of the file to delete
 * @return          0 on success, -1 on failure
 */
int delete_file(const char *filename);

/**
 * Display information about a file (size and modification time).
 * 
 * @param filename  Name of the file to query
 * @return          0 on success, -1 on failure
 */
int info_file(const char *filename);

#endif /* FILE_OPS_H */

