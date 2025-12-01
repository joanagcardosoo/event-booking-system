#include "../../include/constants.h"
#include "../../include/prototypes.h"
#include "../../include/globals.h"

int handle_list(const char *input) {
    if (strcmp(input, "list") != 0) 
        return ERR_TOO_MANY_ARGS;
    // DEVO REVER ESTA LOGICA PQ ELE NAO ACEITA ESPACOS APOS O COMANDO POR EXEMPLO "LIST " DIZ TOO MANY ARGUMENTS TODO
    // TODO pode aceitar espacos a mais ou nao aceitar, e como quisermos, mas o tejo é capaz de ser rigido com isto
    return list_events();
}

int list_events() {
    int fd;
    char response[MAX_TCP_RESPONSE_SIZE];
    int status;
    const char *message; // TODO MUDAR O NOME DISTO PRA TCP_HEADER

    status = connect_to_server(ESIP, ESPORT, &fd);
    if (status) return status;
    
    message = "LST\n";
    status = send_tcp_bytes(fd, message, strlen(message));
    if (status) {
        close(fd);
        return status;
    }

    // Read TCP Response
    status = read_until(fd, response, sizeof(response), "\n");
    close(fd);
    if (status) return status;

    // TODO meter isto no parser.c????
    
    // Token 1: Código ("RLS")
    char *token = strtok(response, " \n");
    if (token == NULL || strcmp(token, "RLS") != 0)
        return ERR_UNKNOWN_SERVER_REPLY;

    // Token 2: Status ("OK" ou "NOK")
    token = strtok(NULL, " \n");
    if (token == NULL) return ERR_UNKNOWN_SERVER_REPLY;

    if (strcmp(token, "NOK") == 0) {
        printf("No events available.\n");
        return 0;
    } // Meter aqui uma message no return TODO 
    else if (strcmp(token, "OK") != 0) return ERR_UNKNOWN_SERVER_REPLY;

    // Token 3...N: Lista de Eventos
    // Formato: [ EID name state date ] (4 itens por evento)
    
    printf("Available Events:\n");

    char *eid = strtok(NULL, " \n"); // TODO QUERO DECLARAR ISTO AQUI OU EM  CIMA, FAZER O MESMO QUE NO MYR E NO MYE
    char *name = strtok(NULL, " \n");
    char *state = strtok(NULL, " \n");
    char *date = strtok(NULL, " \n");
    char *time = strtok(NULL, " \n");

    while (eid != NULL && name != NULL && state != NULL && date != NULL && time != NULL) {
        // state_to_string é a função que já fizeste para o myevents
        printf("  - Event %s: %s (Date: %s %s, Status: %s)\n", 
               eid, name, date, time, state_to_string(state));
        // TODO meter esta funcao state_to_string num utils.c
        // Ler o próximo grupo de 5
        eid = strtok(NULL, " \n");
        name = strtok(NULL, " \n");
        state = strtok(NULL, " \n");
        date = strtok(NULL, " \n");
        time = strtok(NULL, " \n");
    }

    return 0;
}