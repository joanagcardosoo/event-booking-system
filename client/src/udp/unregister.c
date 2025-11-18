#include "../../include/constants.h"
#include "../../include/prototypes.h"
#include "../../include/globals.h"

int handle_unregister(const char *input) {
    if (strcmp(input, "unregister") != 0) 
        return ERR_TOO_MANY_ARGS;

    return unregister();
}

int unregister() {
    char udp_message[21];
    char udp_response[MAX_UDP_RESPONSE_SIZE];
    int status;
    char resp[4];

    if (!LOGGED_IN) return ERR_NOT_LOGGED_IN;

    snprintf(udp_message, sizeof(udp_message), "UNR %s %s\n", UID, PASSWORD);

    status = send_udp_message(ESIP, ESPORT, udp_message, udp_response, sizeof(udp_response));
    if (status) return status;

    if (sscanf(udp_response, "RUR %3s", resp) != 1) 
        return ERR_UNKNOWN_SERVER_REPLY;

    if (strcmp(resp, "OK") == 0) {
        printf("Unregistered successfully.\n");
        LOGGED_IN = FALSE;
        memset(UID, 0, sizeof(UID));
        memset(PASSWORD, 0, sizeof(PASSWORD));
        // TODO perguntar ao branquinho: Será que quero chamar o logout antes de dar unregister, ou só fazer aqui isto internamente?
    } 
    else if (strcmp(resp, "NOK") == 0) 
        printf("User was not logged in.\n");
    else if (strcmp(resp, "UNR") == 0)
        printf("User does not exist.\n");
    else if (strcmp(resp, "WRP") == 0)
        printf("Wrong password.\n");
    else 
        return ERR_UNKNOWN_SERVER_REPLY;
        
    return 0; // TODO a funcao nao deve retornar 0 se for um incorrect unregister attempt, mudar isto em todos os files
}