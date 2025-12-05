/**
 * command.c - Command parsing implementation for local file server
 * 
 * Handles reading and parsing user commands from stdin.
 * Uses read() system call for all input operations.
 * Uses write() system call for all output operations.
 */

#include "command.h"
#include "utils.h"
#include <string.h>
#include <ctype.h>
#include <unistd.h>
#include <errno.h>

/* ============================================================
 * STRING HELPER FUNCTIONS
 * ============================================================ */

/**
 * Trim leading whitespace from a string (returns pointer into original string).
 */
static const char *skip_whitespace(const char *str) {
    while (*str && isspace((unsigned char)*str)) {
        str++;
    }
    return str;
}

/**
 * Remove trailing whitespace/newlines from a string (modifies in place).
 */
static void trim_trailing(char *str) {
    size_t len = strlen(str);
    while (len > 0 && isspace((unsigned char)str[len - 1])) {
        str[--len] = '\0';
    }
}

/**
 * Set command type and copy argument if required.
 * 
 * @param out           Command structure to fill
 * @param type          Command type to set
 * @param arg           Argument string (can be empty)
 * @param arg_required  Whether an argument is required
 * @return              0 on success, -1 if required argument missing
 */
static int set_command(Command *out, CommandType type, const char *arg, int arg_required) {
    out->type = type;
    
    if (arg_required && *arg == '\0') {
        out->type = CMD_INVALID;
        return -1;
    }
    
    if (*arg != '\0') {
        strncpy(out->arg, arg, MAX_ARG_LEN - 1);
        out->arg[MAX_ARG_LEN - 1] = '\0';
    }
    
    return 0;
}

/* ============================================================
 * PUBLIC FUNCTIONS
 * ============================================================ */

/**
 * Read a line from stdin using read() system call.
 * Reads character by character until newline or EOF.
 * Strips the trailing newline from the result.
 * 
 * @param buffer  Buffer to store the line
 * @param size    Size of the buffer
 * @return        Pointer to buffer on success, NULL on EOF or error
 */
char *read_line(char *buffer, size_t size) {
    size_t pos = 0;
    char c;
    ssize_t n;
    
    if (size == 0) {
        return NULL;
    }
    
    /* Read character by character using read() system call */
    while (pos < size - 1) {
        n = read(STDIN_FILENO, &c, 1);
        
        if (n == -1) {
            /* Read error */
            if (errno == EINTR) {
                continue;  /* Interrupted, try again */
            }
            return NULL;
        }
        
        if (n == 0) {
            /* EOF reached */
            if (pos == 0) {
                return NULL;  /* No data read, return NULL */
            }
            break;  /* Return what we have */
        }
        
        /* Stop at newline (don't include it in buffer) */
        if (c == '\n') {
            break;
        }
        
        buffer[pos++] = c;
    }
    
    buffer[pos] = '\0';
    
    /* Remove any trailing carriage return (for Windows-style line endings) */
    trim_trailing(buffer);
    
    return buffer;
}

/**
 * Parse a command line into a Command structure.
 * 
 * Supported commands:
 *   LIST                - List files
 *   READ <filename>     - Read file
 *   WRITE <filename>    - Write file
 *   DELETE <filename>   - Delete file
 *   INFO <filename>     - Show file info
 *   HELP                - Show help
 *   QUIT                - Exit program
 */
int parse_command(const char *line, Command *out) {
    if (line == NULL || out == NULL) {
        return -1;
    }
    
    /* Initialize output structure */
    out->type = CMD_INVALID;
    out->arg[0] = '\0';
    
    /* Skip leading whitespace */
    const char *ptr = skip_whitespace(line);
    
    /* Empty line - treat as invalid but not an error */
    if (*ptr == '\0') {
        return 0;
    }
    
    /* Extract the command keyword and convert to uppercase */
    char keyword[32];
    int keyword_len = 0;
    
    while (*ptr && !isspace((unsigned char)*ptr) && keyword_len < 31) {
        /* Convert to uppercase for case-insensitive matching */
        char c = *ptr++;
        if (c >= 'a' && c <= 'z') {
            c = c - 'a' + 'A';
        }
        keyword[keyword_len++] = c;
    }
    keyword[keyword_len] = '\0';
    
    /* Skip whitespace after keyword */
    ptr = skip_whitespace(ptr);
    
    /* Match command keyword and extract argument if needed */
    if (strcmp(keyword, "LIST") == 0) {
        return set_command(out, CMD_LIST, ptr, 0);
    }
    else if (strcmp(keyword, "READ") == 0) {
        return set_command(out, CMD_READ, ptr, 1);
    }
    else if (strcmp(keyword, "WRITE") == 0) {
        return set_command(out, CMD_WRITE, ptr, 1);
    }
    else if (strcmp(keyword, "DELETE") == 0) {
        return set_command(out, CMD_DELETE, ptr, 1);
    }
    else if (strcmp(keyword, "INFO") == 0) {
        return set_command(out, CMD_INFO, ptr, 1);
    }
    else if (strcmp(keyword, "HELP") == 0) {
        return set_command(out, CMD_HELP, ptr, 0);
    }
    else if (strcmp(keyword, "QUIT") == 0) {
        return set_command(out, CMD_QUIT, ptr, 0);
    }
    else if (strcmp(keyword, "SHUTDOWN") == 0) {
        return set_command(out, CMD_SHUTDOWN, ptr, 0);
    }
    
    /* Unknown command */
    out->type = CMD_INVALID;
    return 0;
}

/**
 * Print the help message showing all available commands.
 * Uses write() system call instead of printf().
 */
void print_help(void) {
    print_str("Available commands:\n");
    print_str("  LIST              - List all files in storage\n");
    print_str("  READ <filename>   - Display contents of a file\n");
    print_str("  WRITE <filename>  - Write to a file (end input with EOF on its own line)\n");
    print_str("  DELETE <filename> - Delete a file\n");
    print_str("  INFO <filename>   - Show file size and modification time\n");
    print_str("  HELP              - Show this help message\n");
    print_str("  QUIT              - Disconnect from server\n");
    print_str("  SHUTDOWN          - Shutdown the server (admin)\n");
}
