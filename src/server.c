/**
 * server.c - File Server (fs_server)
 * 
 * Multi-threaded TCP file server that accepts multiple concurrent client
 * connections. Each client connection is handled in a separate thread.
 * Automatically daemonizes (runs in background) by default.
 * 
 * Usage: ./fs_server [--foreground]
 * Default port: 9090
 */

#include "server_funcs.h"
#include "file_ops.h"
#include "utils.h"

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>

/* ============================================================
 * MAIN ENTRY POINT
 * ============================================================ */

int main(int argc, char *argv[]) {
    int listen_fd;
    int foreground = 0;
    
    /* Handle --help */
    if (argc > 1 && (strcmp(argv[1], "--help") == 0 || strcmp(argv[1], "-h") == 0)) {
        print_err("Usage: ./fs_server [--foreground]\n");
        print_err("Starts the TCP file server (daemonizes by default).\n");
        print_err("  --foreground, -f  Run in foreground (don't daemonize)\n");
        print_err("Default port: 9090\n");
        print_err("Use fs_client to connect.\n");
        return EXIT_SUCCESS;
    }
    
    /* Handle --foreground */
    if (argc > 1 && (strcmp(argv[1], "--foreground") == 0 || strcmp(argv[1], "-f") == 0)) {
        foreground = 1;
    }
    
    /* Initialize storage directory */
    if (init_storage() == -1) {
        return EXIT_FAILURE;
    }
    
    /* Set up listening socket BEFORE daemonizing */
    listen_fd = setup_server_socket();
    if (listen_fd == -1) {
        return EXIT_FAILURE;
    }
    
    if (foreground) {
        /* Run in foreground - print message and continue */
        char msg[128];
        snprintf(msg, sizeof(msg), "File server listening on port %d...\n", SERVER_PORT);
        print_err(msg);
    } else {
        /* Daemonize - fork to background */
        if (daemonize() == -1) {
            close(listen_fd);
            return EXIT_FAILURE;
        }
    }
    
    /* Run the server (handles one client at a time) */
    run_server(listen_fd);
    
    /* Cleanup */
    close(listen_fd);
    
    return EXIT_SUCCESS;
}
