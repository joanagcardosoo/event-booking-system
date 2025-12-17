#include "../../include/constants.h"
#include "../../include/globals.h"
#include "../../include/prototypes.h"

void handle_load_arguments_error(ErrorCode code) { // TODO ESCREVER ALGO ENTRE [] PARA ESTES ERROS TAMBEM PARA CONSISTENCIA
    switch (code) {
        case ERR_ARGS_USAGE:
            fprintf(stderr, "Error: Invalid usage. Correct usage: ./ES [-p ESport] [-v]\n");
            break;            
        case ERR_ARGS_INVALID_PORT:
            fprintf(stderr, "Error: Invalid port number. Port must be a positive integer between 1 and 65535.\n");
            break;
        case ERR_ARGS_UNEXPECTED:
            fprintf(stderr, "Error: Unexpected arguments found.\n");
            break;
        default:
            fprintf(stderr, "Error: Unknown argument error (%d).\n", code);
    }
}

void handle_load_state_error(ErrorCode code) {
    switch (code) {
        case ERR_FILE_OPEN:
            fprintf(stderr, "[Storage] Cannot open file for reading. Starting with empty state.\n");
            break;
        case ERR_FILE_READ:
            fprintf(stderr, "[Storage] Error reading state file. Data may be corrupted. Starting with empty state.\n");
            break;
        case ERR_MALLOC_FAIL:
            fprintf(stderr, "[Storage] Memory allocation failed while loading state. Starting with empty state.\n");
            break;
        default:
            fprintf(stderr, "[Storage] Unknown error occurred while loading state (%d).\n", code);
    }
}

void handle_setup_server_error(ErrorCode code) {
    switch (code) {
        case ERR_SOCKET_CREATE:
            perror("[Fatal] Setup: Failed to create socket");
            break;
        case ERR_SOCKET_OPT:
            perror("[Fatal] Setup: Failed to set socket options (SO_REUSEADDR)");
            break;
        case ERR_SOCKET_BIND:
            fprintf(stderr, "[Fatal] Setup: Bind failed. The port is likely in use or requires root privileges (ports < 1024).\n");
            break;
        case ERR_SOCKET_LISTEN:
            perror("[Fatal] Setup: Failed to listen on TCP socket");
            break;
        case ERR_THREAD_CREATE:
            perror("[Fatal] Setup: Failed to initialize thread pool");
            break;
        case ERR_MALLOC_FAIL:
            fprintf(stderr, "[Fatal] Setup: Memory allocation failed during server setup\n");
            break;
        default:
            fprintf(stderr, "[Fatal] Setup: Unknown error occurred during startup (%d).\n", code);
    }
}

// Função genérica para imprimir erros do sistema (com perror)
void log_sys_error(ErrorCode code) {
    switch (code) {
        case ERR_SOCKET_CREATE:
            perror("[System] Error creating socket");
            break;
        case ERR_SOCKET_BIND:
            fprintf(stderr, "[System] Error binding to port (Is it already in use?)\n");
            perror("Bind error");
            break;
        case ERR_SOCKET_LISTEN:
            perror("[System] Error listening on socket");
            break;
        case ERR_SOCKET_OPT:
            perror("[System] Error setting socket options");
            break;
        case ERR_SELECT_FAIL:
            perror("[System] Select failed");
            break;
        case ERR_ACCEPT_FAIL:
            perror("[System] Accept failed");
            break;
        case ERR_RECV_FAIL:
            perror("[Network] Error receiving data");
            break;
        case ERR_SEND_FAIL:
            perror("[Network] Error sending data");
            break;
        case ERR_THREAD_CREATE:
            perror("[System] Failed to create thread");
            break;
        case ERR_MALLOC_FAIL:
            fprintf(stderr, "[Critical] Memory allocation failed\n");
            break;
        case ERR_FILE_OPEN:
            fprintf(stderr, "[File] Failed to open file\n");
            break;
        default:
            fprintf(stderr, "[System] Unknown System Error (%d)\n", code);
    }
}

// Função para erros de protocolo/negócio (apenas logs informativos, não crasham o server)
void log_proto_error(ErrorCode code) {
    if (!settings.verbose_mode) return; // Só mostra estes erros se estiver em modo Verbose

    switch (code) {
        case ERR_PROTO_FORMAT:
            printf("[Proto] Invalid message format\n");
            break;
        case ERR_PROTO_CMD:
            printf("[Proto] Unknown command received\n");
            break;
        case ERR_DB_USER_NOT_FOUND:
            printf("[Auth] User not found\n");
            break;
        case ERR_DB_PASS_WRONG:
            printf("[Auth] Wrong password attempt\n");
            break;
        case ERR_DB_EVENT_NOT_FOUND:
            printf("[Event] Event not found\n");
            break;
        case ERR_DB_EVENT_FULL:
            printf("[Event] Reservation rejected (Sold Out)\n");
            break;
        default:
            printf("[Logic] Business logic error (%d)\n", code);
    }
}