# Makefile for File Server
#
# Multi-threaded TCP file server with concurrent client support
#
# Builds:
#   fs_server - TCP file server (multi-threaded)
#   fs_client - TCP client
#
# Usage:
#   make           - Build both
#   make clean     - Remove build artifacts
#   make test      - Run tests

CC = gcc
CFLAGS = -Wall -Wextra -std=c11 -g -pedantic -pthread
LDFLAGS = -pthread

SRC_DIR = src

# Server
SERVER_SRC = $(SRC_DIR)/server.c $(SRC_DIR)/server_funcs.c $(SRC_DIR)/command.c $(SRC_DIR)/file_ops.c $(SRC_DIR)/utils.c
SERVER_OBJ = $(SERVER_SRC:.c=.o)
SERVER = fs_server

# Client
CLIENT_SRC = $(SRC_DIR)/client.c $(SRC_DIR)/client_funcs.c
CLIENT_OBJ = $(CLIENT_SRC:.c=.o)
CLIENT = fs_client

# Build both
all: $(SERVER) $(CLIENT)

$(SERVER): $(SERVER_OBJ)
	$(CC) $(LDFLAGS) -o $(SERVER) $(SERVER_OBJ)

$(CLIENT): $(CLIENT_OBJ)
	$(CC) $(CFLAGS) -o $(CLIENT) $(CLIENT_OBJ)

$(SRC_DIR)/%.o: $(SRC_DIR)/%.c
	$(CC) $(CFLAGS) -c $< -o $@

# Dependencies
$(SRC_DIR)/server.o: $(SRC_DIR)/server.c $(SRC_DIR)/server_funcs.h $(SRC_DIR)/file_ops.h $(SRC_DIR)/utils.h
$(SRC_DIR)/server_funcs.o: $(SRC_DIR)/server_funcs.c $(SRC_DIR)/server_funcs.h $(SRC_DIR)/command.h $(SRC_DIR)/file_ops.h $(SRC_DIR)/utils.h
$(SRC_DIR)/command.o: $(SRC_DIR)/command.c $(SRC_DIR)/command.h $(SRC_DIR)/utils.h
$(SRC_DIR)/file_ops.o: $(SRC_DIR)/file_ops.c $(SRC_DIR)/file_ops.h $(SRC_DIR)/command.h $(SRC_DIR)/utils.h
$(SRC_DIR)/utils.o: $(SRC_DIR)/utils.c $(SRC_DIR)/utils.h
$(SRC_DIR)/client.o: $(SRC_DIR)/client.c $(SRC_DIR)/client_funcs.h
$(SRC_DIR)/client_funcs.o: $(SRC_DIR)/client_funcs.c $(SRC_DIR)/client_funcs.h

clean:
	rm -f $(SERVER_OBJ) $(CLIENT_OBJ) $(SERVER) $(CLIENT)

test: $(SERVER) $(CLIENT)
	@./tests/run_tests.sh

.PHONY: all clean test
