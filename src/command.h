/**
 * command.h - Command parsing declarations for local file server
 * 
 * Defines command types and structures for parsing user input.
 */

#ifndef COMMAND_H
#define COMMAND_H

#include <stddef.h>

/* Maximum length for filename arguments */
#define MAX_ARG_LEN 256

/* Maximum length for input lines */
#define MAX_LINE_LEN 512

/**
 * Enumeration of supported command types.
 */
typedef enum {
    CMD_LIST,       /* List files in storage directory */
    CMD_READ,       /* Read and display file contents */
    CMD_WRITE,      /* Write content to a file */
    CMD_DELETE,     /* Delete a file */
    CMD_INFO,       /* Display file information */
    CMD_HELP,       /* Show help message */
    CMD_QUIT,       /* Disconnect client */
    CMD_SHUTDOWN,   /* Shutdown server (admin) */
    CMD_INVALID     /* Unknown or malformed command */
} CommandType;

/**
 * Structure representing a parsed command.
 */
typedef struct {
    CommandType type;       /* The type of command */
    char arg[MAX_ARG_LEN];  /* Filename argument (when applicable) */
} Command;

/**
 * Parse a command line into a Command structure.
 * 
 * @param line  The raw input line (may include newline)
 * @param out   Pointer to Command structure to fill
 * @return      0 on success, -1 on error
 */
int parse_command(const char *line, Command *out);

/**
 * Read a line from stdin, stripping the trailing newline.
 * 
 * @param buffer    Buffer to store the line
 * @param size      Size of the buffer
 * @return          Pointer to buffer on success, NULL on EOF or error
 */
char *read_line(char *buffer, size_t size);

/**
 * Print the help message showing all available commands.
 */
void print_help(void);

#endif /* COMMAND_H */

