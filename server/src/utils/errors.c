#include <stdio.h>
#include <stdlib.h>
#include <errno.h>

#include "../../include/constants.h"
#include "../../include/globals.h"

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