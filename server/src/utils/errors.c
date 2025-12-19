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



// 2. Trata erros específicos da Lógica do Create (DB, Auth, Files)
void handle_create_error(ErrorCode error_code) {
    // Estes são erros de lógica, usamos printf para logar no servidor
    if (!settings.verbose_mode) return; 

    switch (error_code) {
        // --- Erros de Protocolo/Formato ---
        case ERR_PROTO_FORMAT:
            printf("[Create] Error: Invalid command format (UID, Pass or Values).\n");
            break;
        
        // --- Erros de Base de Dados / Autenticação ---
        case ERR_DB_USER_NOT_FOUND:
            printf("[Create] Failed: User not found (sent NLG).\n");
            break;
        case ERR_DB_PASS_WRONG:
            printf("[Create] Failed: Wrong password (sent WRP).\n");
            break;
        case ERR_DB_EVENT_LIMIT:
            printf("[Create] Failed: Max events limit (999) reached.\n");
            break;

        // --- Erros Específicos de Ficheiros no Create ---
        case ERR_FILE_RENAME:
             // Este é semi-crítico, mas como o evento foi criado, tratamos aqui
             printf("[Create] Warning: Event created but failed to rename file.\n");
             break;
        case ERR_FILE_WRITE:
             printf("[Create] Error: Failed to save uploaded file to temp.\n");
             break;
             
        default:
            printf("[Create] Unknown logic error (%d).\n", error_code);
    }
}

// 3. Dispatcher Principal de Erros TCP
void handle_tcp_error(ErrorCode error_code) {
    // A. Verificar se é erro de Datas (Range 30-36)
    if (error_code >= ERR_INVALID_DATE_FORMAT && error_code <= ERR_DATE_IN_PAST) {
        handle_time_error(error_code);
    }
    else if (error_code == ERR_CHG_USER_NOT_FOUND ||
             error_code == ERR_CHG_NOT_LOGGED ||
             error_code == ERR_CHG_WRONG_PASS) {

        handle_cps_error(error_code);
    }
    // B. Verificar se são erros de Lógica/DB (Range 10-29 + Erros de ficheiro não fatais)
    // Aqui agrupamos os erros que o handle_create_error sabe tratar
    else if (error_code == ERR_PROTO_FORMAT || 
             error_code == ERR_DB_USER_NOT_FOUND || 
             error_code == ERR_DB_PASS_WRONG || 
             error_code == ERR_DB_EVENT_LIMIT ||
             error_code == ERR_FILE_RENAME ||
             error_code == ERR_FILE_WRITE) {
        
        handle_create_error(error_code); // MUDAR NOME PRA SIGLA DO CREATE TODO
    }

    else if (error_code == ERR_CLS_EVENT_NOT_FOUND ||
             error_code == ERR_CLS_NOT_OWNER ||
             error_code == ERR_CLS_SOLD_OUT ||
             error_code == ERR_CLS_ALREADY_CLOSED ||
             error_code == ERR_CLS_DATE_PAST ||
             error_code == ERR_CLS_USER_ERR ||
             error_code == ERR_CLS_NOT_LOGGED) {

        handle_close_error(error_code);
    }

    else if (error_code == ERR_RID_NLG ||
             error_code == ERR_RID_WRP ||
             error_code == ERR_RID_NOK ||
             error_code == ERR_RID_CLS ||
             error_code == ERR_RID_SLD ||
             error_code == ERR_RID_PST ||
             error_code == ERR_RID_REJ) {

        handle_reserve_error(error_code);
    }

    // C. Erros de Sistema Críticos (Geralmente negativos ou Socket/Malloc)
    else {
        switch (error_code) {
            case ERR_SOCKET_READ:
                if (errno != 0) perror("[TCP] Error reading from socket");
                else if (settings.verbose_mode) printf("[TCP] Client closed connection (EOF).\n");
                break;
            case ERR_SOCKET_WRITE:
                perror("[TCP] Error writing to socket");
                break;
            case ERR_MALLOC_FAIL:
                fprintf(stderr, "[System] Critical: Memory allocation failed.\n");
                break;
            case ERR_FILE_OPEN:
                perror("[File] Failed to open file");
                break;
            default:
                // Se chegou aqui, é um código que não mapeámos explicitamente
                printf("[TCP] Unhandled error code: %d\n", error_code);
                break;
        }
    }
}

void handle_udp_error(ErrorCode error_code) {
    printf("UDP Error occurred: %d\n", error_code);
}

void handle_time_error(ErrorCode error_code) {
    switch (error_code) {
        case ERR_INVALID_DATE_FORMAT:
            printf("Error: Invalid date format. Please use: dd-mm-yyyy hh:mm\n");
            break;
        case ERR_INVALID_DAY:
            printf("Error: Invalid day. Must be between 1 and the maximum days for the given month.\n");
            break;
        case ERR_INVALID_MONTH:
            printf("Error: Invalid month. Must be between 01 and 12.\n");
            break;
        case ERR_INVALID_YEAR: // TODO PERGUNTAR SE O MEU LIMITE É OOK E SE É OK TER ISTO NO ERROR
            printf("Error: Invalid year. Must be between 1900 and 3000.\n");
            break;
        case ERR_INVALID_HOUR:
            printf("Error: Invalid hour. Must be between 00 and 23.\n");
            break;
        case ERR_INVALID_MINUTE:
            printf("Error: Invalid minute. Must be between 00 and 59.\n");
            break;
        case ERR_DATE_IN_PAST:
            printf("Error: You cannot schedule an event in the past.\n");
            break;
        default:
            printf("Error: Unknown time validation error occurred (%d).\n", error_code);
            break;
    }
}

void handle_cps_error(ErrorCode error_code) {
    switch (error_code) {
        case ERR_CHG_USER_NOT_FOUND:
            printf("[ChangePass] Failed: User not found (sent NID).\n");
            break;
        case ERR_CHG_NOT_LOGGED:
            printf("[ChangePass] Failed: User not logged in (sent NLG).\n");
            break;
        case ERR_CHG_WRONG_PASS:
            printf("[ChangePass] Failed: Wrong password (sent NOK).\n");
            break;
        default:
            printf("[ChangePass] Unknown error occurred (%d).\n", error_code);
            break;
    }
}

void handle_close_error(ErrorCode error_code) {
    switch (error_code) {
        case ERR_CLS_EVENT_NOT_FOUND:
            printf("[Close] Failed: Event not found (sent NOE).\n");
            break;
        case ERR_CLS_NOT_OWNER:
            printf("[Close] Failed: User is not the event owner (sent EOW).\n");
            break;
        case ERR_CLS_SOLD_OUT:
            printf("[Close] Failed: Event is already sold out (sent SLD).\n");
            break;
        case ERR_CLS_ALREADY_CLOSED:
            printf("[Close] Failed: Event is already closed (sent CLO).\n");
            break;
        case ERR_CLS_DATE_PAST:
            printf("[Close] Failed: Event date is in the past (sent PST).\n");
            break;
        case ERR_CLS_USER_ERR:
            printf("[Close] Failed: User error (sent NOK).\n");
            break;
        case ERR_CLS_NOT_LOGGED:
            printf("[Close] Failed: User not logged in (sent NLG).\n");
            break;
        default:
            printf("[Close] Unknown error occurred (%d).\n", error_code);
            break;
    }
}

void handle_reserve_error(ErrorCode error_code) {
    switch (error_code) {
        case ERR_RID_NLG:
            printf("[Reserve] Failed: User not logged in (sent NLG).\n");
            break;
        case ERR_RID_WRP:
            printf("[Reserve] Failed: Wrong password (sent WRP).\n");
            break;
        case ERR_RID_NOK:
            printf("[Reserve] Failed: Event not active or does not exist (sent NOK).\n");
            break;
        case ERR_RID_CLS:
            printf("[Reserve] Failed: Event is closed (sent CLS).\n");
            break;
        case ERR_RID_SLD:
            printf("[Reserve] Failed: Event is sold out (sent SLD).\n");
            break;
        case ERR_RID_PST:
            printf("[Reserve] Failed: Event date has passed (sent PST).\n");
            break;
        case ERR_RID_REJ:
            printf("[Reserve] Failed: Not enough seats available (sent REJ).\n");
            break;
        default:
            printf("[Reserve] Unknown error occurred (%d).\n", error_code);
            break;
    }
}