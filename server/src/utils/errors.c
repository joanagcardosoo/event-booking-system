#include "../../include/constants.h"
#include "../../include/globals.h"
#include "../../include/prototypes.h"

/**
 * @brief Handles command-line argument parsing errors.
 *
 * Logs appropriate error messages for different argument validation failures,
 * including usage errors, invalid port ranges, and unexpected arguments.
 *
 * @param code The error code indicating the type of argument error.
 */
void handle_load_arguments_error(ErrorCode code) {
    switch (code) {
        case ERR_ARGS_USAGE:
            fprintf(stderr, "Error: Invalid usage. Correct usage: ./ES [-p ESport] [-v]\n");
            break;            
        case ERR_ARGS_INVALID_PORT:
            fprintf(stderr, "Error: Invalid port number. Must be 1-65535.\n");
            break;
        case ERR_ARGS_UNEXPECTED:
            fprintf(stderr, "Error: Unexpected arguments found.\n");
            break;
        default:
            fprintf(stderr, "Error: Unknown argument error (%d).\n", code);
    }
}

/**
 * @brief Handles server setup and initialization errors.
 *
 * Logs detailed error messages for failures during socket creation, binding,
 * listen setup, thread pool initialization, and memory allocation.
 *
 * @param code The error code indicating the specific setup failure.
 */
void handle_setup_server_error(ErrorCode code) {
    switch (code) {
        case ERR_SOCKET_CREATE: 
            perror("[Fatal] Setup: Failed to create socket"); 
            break;
        case ERR_SOCKET_BIND:
            perror("[Fatal] Setup: Bind failed (Port in use?)"); 
            break;
        case ERR_SOCKET_LISTEN:
            perror("[Fatal] Setup: Listen failed"); 
            break;
        case ERR_THREAD_CREATE:
            perror("[Fatal] Setup: Thread pool failed"); 
            break;
        case ERR_MALLOC_FAIL:
            fprintf(stderr, "[Fatal] Setup: Memory allocation failed\n"); 
            break;
        default: 
            fprintf(stderr, "[Fatal] Setup: Unknown error (%d)\n", code);
    }
}

/**
 * @brief Handles TCP socket communication errors.
 *
 * Logs appropriate error messages for read/write failures, memory allocation errors,
 * file operation errors, and other TCP-related issues. May suppress output for expected
 * client disconnections in non-verbose mode.
 *
 * @param error_code The error code indicating the TCP error type.
 */
void handle_tcp_error(ErrorCode error_code) {
    switch (error_code) {
        case ERR_SOCKET_READ:
            if (settings.verbose_mode) printf("[TCP] Client closed connection or read error.\n");
            break;
        case ERR_SOCKET_WRITE:
            perror("[TCP] Error writing to socket");
            break;
        case ERR_MALLOC_FAIL:
            fprintf(stderr, "[System] Critical: Memory allocation failed during request.\n");
            break;
        case ERR_FILE_OPEN:
            perror("[File] Failed to open file (internal error)");
            break;
        default:
            break; 
    }
}

/**
 * @brief Handles UDP socket communication errors.
 *
 * Logs error messages for UDP-specific failures, primarily write operations.
 *
 * @param error_code The error code indicating the UDP error type.
 */
void handle_udp_error(ErrorCode error_code) {
    switch (error_code) {
        case ERR_SOCKET_WRITE:
            perror("[UDP] Error writing to socket");
            break;
        default:
            break; 
    }
}

/**
 * @brief Handles errors that occur during server state loading.
 *
 * Logs messages for file access errors (missing or unreadable state file),
 * file read errors, memory allocation failures, and other state loading issues.
 * Missing state files are treated as normal (starting fresh).
 *
 * @param code The error code indicating the state loading failure.
 */
void handle_load_state_error(ErrorCode code) {
    switch (code) {
        case ERR_FILE_OPEN:
            fprintf(stderr, "[State] Load State: No existing state file found. Starting fresh.\n");
            break;
        case ERR_FILE_READ:
            fprintf(stderr, "[Fatal] Load State: Error reading state file.\n");
            break;
        case ERR_MALLOC_FAIL:
            fprintf(stderr, "[Fatal] Load State: Memory allocation failed.\n");
            break;
        default:
            fprintf(stderr, "[Fatal] Load State: Unknown error (%d).\n", code);
            break;
    }
}