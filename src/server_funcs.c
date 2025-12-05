/**
 * server_funcs.c - Server function implementations
 * 
 * Implements core server functionality including TCP socket management,
 * multi-threaded client handling, command processing, and server lifecycle
 * management. Provides thread-safe file operations through mutex synchronization.
 */

#include "server_funcs.h"
#include "command.h"
#include "file_ops.h"
#include "utils.h"

#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <stdint.h>
#include <pthread.h>

/* Network headers */
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>

/* ============================================================
 * THREAD SYNCHRONIZATION
 * ============================================================ */

/* Global mutex for file system operations */
static pthread_mutex_t fs_mutex = PTHREAD_MUTEX_INITIALIZER;

/* Flag to signal server shutdown */
static volatile int server_running = 1;

/* Global listening socket (for shutdown) */
static int g_listen_fd = -1;

void init_fs_lock(void) {
    pthread_mutex_init(&fs_mutex, NULL);
}

void destroy_fs_lock(void) {
    pthread_mutex_destroy(&fs_mutex);
}

void fs_lock(void) {
    pthread_mutex_lock(&fs_mutex);
}

void fs_unlock(void) {
    pthread_mutex_unlock(&fs_mutex);
}

/* ============================================================
 * DAEMONIZATION (using system calls only)
 * ============================================================ */

int daemonize(void) {
    pid_t pid;
    char num_buf[21];  /* Buffer for number conversion */
    
    /* fork() - create child process */
    pid = fork();
    
    if (pid < 0) {
        /* Fork failed */
        write_str(STDERR_FILENO, "ERROR: fork() failed\n");
        return -1;
    }
    
    if (pid > 0) {
        /* Parent process - print message using write() syscalls and exit */
        write_str(STDERR_FILENO, "File server started (PID: ");
        write_str(STDERR_FILENO, long_to_str((long)pid, num_buf));
        write_str(STDERR_FILENO, ") on port ");
        write_str(STDERR_FILENO, long_to_str((long)SERVER_PORT, num_buf));
        write_str(STDERR_FILENO, " [multi-threaded]\n");
        
        /* _exit() - terminate without flushing stdio buffers */
        _exit(0);
    }
    
    /* Child process continues as daemon */
    
    /* setsid() - create new session, detach from terminal */
    if (setsid() < 0) {
        return -1;
    }
    
    /* close() - close standard file descriptors */
    close(STDIN_FILENO);
    close(STDOUT_FILENO);
    close(STDERR_FILENO);
    
    /* open() - redirect stdin/stdout/stderr to /dev/null */
    open("/dev/null", O_RDONLY);  /* stdin  = fd 0 */
    open("/dev/null", O_WRONLY);  /* stdout = fd 1 */
    open("/dev/null", O_WRONLY);  /* stderr = fd 2 */
    
    return 0;
}

/* ============================================================
 * SOCKET MANAGEMENT
 * ============================================================ */

int setup_server_socket(void) {
    int listen_fd;
    int opt = 1;
    struct sockaddr_in server_addr;
    
    /* Create TCP socket */
    listen_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (listen_fd == -1) {
        print_err("ERROR: socket() failed\n");
        return -1;
    }
    
    /* Set SO_REUSEADDR to allow quick restart */
    if (setsockopt(listen_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) == -1) {
        print_err("ERROR: setsockopt() failed\n");
        close(listen_fd);
        return -1;
    }
    
    /* Set up server address */
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(SERVER_PORT);
    
    /* Bind to port */
    if (bind(listen_fd, (struct sockaddr *)&server_addr, sizeof(server_addr)) == -1) {
        print_err("ERROR: bind() failed\n");
        close(listen_fd);
        return -1;
    }
    
    /* Start listening */
    if (listen(listen_fd, BACKLOG) == -1) {
        print_err("ERROR: listen() failed\n");
        close(listen_fd);
        return -1;
    }
    
    return listen_fd;
}

int accept_client(int listen_fd) {
    struct sockaddr_in client_addr;
    socklen_t client_len = sizeof(client_addr);
    
    int client_fd = accept(listen_fd, (struct sockaddr *)&client_addr, &client_len);
    if (client_fd == -1) {
        if (errno != EINTR) {
            /* Don't print error if server is shutting down */
            if (server_running) {
                print_err("ERROR: accept() failed\n");
            }
        }
        return -1;
    }
    
    return client_fd;
}

/* ============================================================
 * COMMAND HANDLING
 * ============================================================ */

int handle_command(Command *cmd, int client_fd) {
    switch (cmd->type) {
        case CMD_LIST:
            fs_lock();
            list_files();
            fs_unlock();
            break;
            
        case CMD_READ:
            fs_lock();
            read_file(cmd->arg);
            fs_unlock();
            break;
            
        case CMD_WRITE:
            fs_lock();
            write_file_from_fd(cmd->arg, client_fd);
            fs_unlock();
            break;
            
        case CMD_DELETE:
            fs_lock();
            delete_file(cmd->arg);
            fs_unlock();
            break;
            
        case CMD_INFO:
            fs_lock();
            info_file(cmd->arg);
            fs_unlock();
            break;
            
        case CMD_HELP:
            print_help();
            break;
            
        case CMD_QUIT:
            print_str("Goodbye.\n");
            /* Send end-of-response marker */
            print_str("\n");
            /* Just disconnect this client, don't shut down server */
            return 0;
            
        case CMD_SHUTDOWN:
            print_str("Server shutting down. Bye.\n");
            /* Send end-of-response marker */
            print_str("\n");
            /* Signal server to stop */
            server_running = 0;
            /* Shutdown and close listen socket to break accept() */
            if (g_listen_fd >= 0) {
                shutdown(g_listen_fd, SHUT_RDWR);
                close(g_listen_fd);
                g_listen_fd = -1;
            }
            return 0;
            
        case CMD_INVALID:
            print_str("ERROR: invalid command\n");
            break;
            
        default:
            print_str("ERROR: unhandled command type\n");
            break;
    }
    
    /* Send end-of-response marker (empty line) */
    print_str("\n");
    
    return 1;
}

/* ============================================================
 * LINE READING FROM SOCKET
 * ============================================================ */

ssize_t read_line_fd(int fd, char *line, size_t max_len) {
    size_t pos = 0;
    char c;
    ssize_t n;
    
    while (pos < max_len - 1) {
        n = read(fd, &c, 1);
        
        if (n == -1) {
            if (errno == EINTR) continue;
            return -1;
        }
        
        if (n == 0) {
            /* Client disconnected */
            if (pos == 0) return 0;
            break;
        }
        
        if (c == '\n') {
            break;
        }
        
        /* Handle carriage return (for telnet clients) */
        if (c == '\r') {
            continue;
        }
        
        line[pos++] = c;
    }
    
    line[pos] = '\0';
    return (ssize_t)pos;
}

/* ============================================================
 * CLIENT SESSION HANDLING
 * ============================================================ */

int handle_client_session(int client_fd) {
    char line[MAX_LINE_LEN];
    Command cmd;
    int should_quit = 0;
    
    /* Set response fd so print_str outputs to this client */
    set_response_fd(client_fd);
    
    /* Read and process commands */
    while (!should_quit && server_running) {
        ssize_t len = read_line_fd(client_fd, line, sizeof(line));
        
        if (len == -1) {
            /* Error reading */
            break;
        }
        
        if (len == 0) {
            /* Client disconnected */
            break;
        }
        
        /* Skip empty lines */
        if (line[0] == '\0') {
            continue;
        }
        
        /* Parse the command */
        if (parse_command(line, &cmd) == -1) {
            print_str("ERROR: invalid command syntax\n");
            print_str("\n");  /* End-of-response marker */
            continue;
        }
        
        /* Handle the command */
        if (!handle_command(&cmd, client_fd)) {
            should_quit = 1;
        }
    }
    
    /* Reset response fd */
    set_response_fd(-1);
    
    return should_quit;
}

/* ============================================================
 * THREAD ENTRY POINT
 * ============================================================ */

void *client_thread_main(void *arg) {
    int client_fd = (int)(intptr_t)arg;
    
    /* Handle this client's session */
    handle_client_session(client_fd);
    
    /* Close client connection */
    close(client_fd);
    
    return NULL;
}

/* ============================================================
 * MAIN SERVER LOOP (Multi-threaded)
 * ============================================================ */

void run_server(int listen_fd) {
    pthread_t tid;
    
    /* Store listen_fd globally for shutdown */
    g_listen_fd = listen_fd;
    
    /* Initialize mutex */
    init_fs_lock();
    
    while (server_running) {
        /* Accept a client connection */
        int client_fd = accept_client(listen_fd);
        if (client_fd == -1) {
            continue;
        }
        
        /* Create a new thread to handle this client */
        if (pthread_create(&tid, NULL, client_thread_main, (void *)(intptr_t)client_fd) != 0) {
            /* Failed to create thread - handle in main thread */
            close(client_fd);
            continue;
        }
        
        /* Detach thread so it cleans up automatically */
        pthread_detach(tid);
    }
    
    /* Cleanup */
    destroy_fs_lock();
}
