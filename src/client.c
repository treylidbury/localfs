/**
 * client.c - File Server Client (fs_client)
 * 
 * TCP-based client application that connects to the file server over a network
 * connection. Provides an interactive command-line interface for performing
 * file operations on the remote server.
 * 
 * Usage: ./fs_client [host] [port]
 * Default: 127.0.0.1:9090
 */

#include "client_funcs.h"

#include <string.h>
#include <stdlib.h>
#include <unistd.h>

/* ============================================================
 * MAIN ENTRY POINT
 * ============================================================ */

int main(int argc, char *argv[]) {
    const char *host = SERVER_HOST;
    int port = SERVER_PORT;
    int sock_fd;
    
    /* Handle --help */
    if (argc > 1 && (strcmp(argv[1], "--help") == 0 || strcmp(argv[1], "-h") == 0)) {
        print_client_help();
        return EXIT_SUCCESS;
    }
    
    /* Parse optional host argument */
    if (argc > 1) {
        host = argv[1];
    }
    
    /* Parse optional port argument */
    if (argc > 2) {
        port = atoi(argv[2]);
        if (port <= 0 || port > 65535) {
            print_err("ERROR: Invalid port number\n");
            return EXIT_FAILURE;
        }
    }
    
    /* Connect to server */
    sock_fd = connect_to_server(host, port);
    if (sock_fd == -1) {
        return EXIT_FAILURE;
    }
    
    /* Run the interactive client */
    run_client(sock_fd);
    
    /* Cleanup */
    close(sock_fd);
    
    return EXIT_SUCCESS;
}
