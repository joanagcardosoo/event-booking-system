#include "../../include/constants.h"
#include "../../include/prototypes.h"
#include "../../include/globals.h"


int handle_close(const char *input) {
    char eid[EID_LENGTH + 1];
    int status;

    // Parse input to extract EID
    status = parse_close(input, eid);
    if (status) return status;

    return close_event(eid);
}


int close_event(const char* eid) {
    int fd;
    char response[MAX_TCP_RESPONSE_SIZE];
    char tcp_header[MAX_TCP_MESSAGE_SIZE];   
    int status;

    if (!LOGGED_IN) return ERR_NOT_LOGGED_IN;

    status = connect_to_server(ESIP, ESPORT, &fd);
    if (status) return status;

    // Preparar Header
    // Protocolo: CLS UID pass EID
    snprintf(tcp_header, sizeof(tcp_header), "CLS %s %s %s\n", UID, PASSWORD, eid);

    // Enviar Header
    status = send_tcp_bytes(fd, tcp_header, strlen(tcp_header));
    if (status != 0) {
        close(fd); 
        return status;
    }

    // Ler Resposta
    status = read_tcp_socket(fd, response, sizeof(response));
    close(fd);
    if (status) return status;

    // Processar Resposta do Servidor
    char *token = strtok(response, " \n");
    if (token == NULL || strcmp(token, "RCL") != 0)
        return ERR_UNKNOWN_SERVER_REPLY;

    token = strtok(NULL, " \n"); // Status (OK, NOK, etc.)
    if (token == NULL) return ERR_UNKNOWN_SERVER_REPLY;

    if (strcmp(token, "OK") == 0) {
        printf("Event closed successfully.\n");
        return 0; 
    } 
    else if (strcmp(token, "NOK") == 0) return ERR_CLOSE_FAILED;
    else if (strcmp(token, "NLG") == 0) return ERR_NOT_LOGGED_IN;
    else if (strcmp(token, "NOE") == 0) return ERR_UNKNOWN_EVENT;
    else if (strcmp(token, "EOW") == 0) return ERR_EVENT_NOT_OWNER;
    else if (strcmp(token, "SLD") == 0) return ERR_SOLD_OUT;
    else if (strcmp(token, "PST") == 0) return ERR_PAST_EVENT;
    else if (strcmp(token, "CLO") == 0) return ERR_EVENT_ALREADY_CLOSED;
    else return ERR_UNKNOWN_SERVER_REPLY;
}