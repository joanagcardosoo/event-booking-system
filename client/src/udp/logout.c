#include "../../include/constants.h"
#include "../../include/prototypes.h"
#include "../../include/globals.h"

int handle_logout(const char *input) {
    if (strcmp(input, "logout") != 0) 
        return ERR_TOO_MANY_ARGS;
    
    return logout();
}

int logout() {
    char udp_message[21];
    char udp_response[MAX_UDP_RESPONSE_SIZE];
    int status;
    char resp[4];

    if (!LOGGED_IN) return ERR_NOT_LOGGED_IN;

    snprintf(udp_message, sizeof(udp_message), "LOU %s %s\n", UID, PASSWORD);

    status = send_udp_message(ESIP, ESPORT, udp_message, udp_response, sizeof(udp_response));
    if (status) return status;

    if (sscanf(udp_response, "RLO %3s", resp) != 1) 
        return ERR_UNKNOWN_SERVER_REPLY;

    if (strcmp(resp, "OK") == 0) {
        printf("Logged out successfully.\n");
        LOGGED_IN = FALSE;
        memset(UID, 0, sizeof(UID));
        memset(PASSWORD, 0, sizeof(PASSWORD));
    } 
    else if (strcmp(resp, "NOK") == 0)
        printf("Incorrect logout attempt.\n");
    else 
        return ERR_UNKNOWN_SERVER_REPLY;
    // TODO VERIFICAR OS PRINTS ESPERADOS NO ENUNCIADO E METER-LOS, POR EXEMPLO
    // The result of the request should be displayed: successful logout, unknown user,
    // or user not logged in. 

    return 0; // TODO a funcao nao deve retornar 0 se for um incorrect logout attempt, mudar isto, meter esse erro a dar prints no errors.c
}