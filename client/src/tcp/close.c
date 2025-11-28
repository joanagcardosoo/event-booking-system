#include "../../include/constants.h"
#include "../../include/prototypes.h"
#include "../../include/globals.h"


int handle_close(const char *input) {
    char eid[EID_LENGTH + 1];
    int status;
    printf("Handling close command with input: %s\n", input); // TODO remover depois de testar
    // Parse input to extract event details
    status = parse_close(input, eid);
    if (status) return status;

    printf("Closing event with EID: %s\n", eid); // TODO remover depois de testar

    return close_event(eid);
}


int close_event(const char* eid) {
    int fd;
    char response[MAX_TCP_RESPONSE_SIZE];
    int status;

    // Verificar Login (Descomenta quando tiveres o erro definido)
    if (!LOGGED_IN) return ERR_NOT_LOGGED_IN;

    // Conectar ao Servidor
    status = connect_to_server(ESIP, ESPORT, &fd);
    if (status != 0) {
        return status;
    }

    // Preparar Header
    // Protocolo: CRE UID pass name date attendees fname fsize Fdata
    char tcp_header[MAX_TCP_MESSAGE_SIZE]; 
    

    snprintf(tcp_header, sizeof(tcp_header),
            "CLS %s %s %s\n",
            UID, PASSWORD, eid);

    // Enviar Header
    if (send_tcp_bytes(fd, tcp_header, strlen(tcp_header)) != 0) {
        close(fd); return ERR_TCP_WRITE;
    }

    // Ler Resposta
    status = read_tcp_socket(fd, response, sizeof(response));
    close(fd); // Fecha logo a conexão [cite: 505]

    if (status != 0) return status; // Se read_tcp retornar erro

    // --- PARSE DA RESPOSTA  ---
    // Protocolo: RCL Status

    char *token = strtok(response, " \n");
    if (token == NULL || strcmp(token, "RCL") != 0) {
        return ERR_UNKNOWN_SERVER_REPLY;
    }

    token = strtok(NULL, " \n"); // Status (OK, NOK, etc.)
    if (token == NULL) return ERR_UNKNOWN_SERVER_REPLY;

    if (strcmp(token, "OK") == 0) {
        printf("Event closed successfully.\n");
        return 0; 
    } 
    // ESTES ERROS ESTÃO TODOS POR DEFINIR COMO DEVE SER TODO
    else if (strcmp(token, "NOK") == 0) return ERR_UNKNOWN_UID_OR_WRONG_PASS;  //por criar
    else if (strcmp(token, "NLG") == 0) return ERR_NOT_LOGGED_IN; 
    else if (strcmp(token, "NOE") == 0) return ERR_UNKNOWN_EVENT; //por criar
    else if (strcmp(token, "EOW") == 0) return ERR_EVENT_NOT_BY_UID; //por criar
    else if (strcmp(token, "SLD") == 0) return ERR_SOLD_OUT; //por criar
    else if (strcmp(token, "PST") == 0) return ERR_PAST_EVENT; //por criar
    else if (strcmp(token, "CLO") == 0) return ERR_EVENT_ALREADY_CLOSED; //por criar
    else {
        printf("Close failed: Unknown status '%s'\n", token);
        return ERR_UNKNOWN_SERVER_REPLY;
    }
}