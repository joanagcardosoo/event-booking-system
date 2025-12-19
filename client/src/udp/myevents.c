#include "../../include/constants.h"
#include "../../include/prototypes.h"
#include "../../include/globals.h"

/**
 * @brief Handles the validation and execution of the 'myevents' (or 'mye') command.
 *
 * This function ensures the command input matches the accepted keywords and
 * then delegates the listing logic to the core myevents() function.
 *
 * @param input The full command string entered by the user.
 * @return 0 on success, or ERR_TOO_MANY_ARGS if the input is malformed.
 */
int handle_myevents(const char *input) {
    if (strcmp(input, "myevents") != 0 && strcmp(input, "mye") != 0) 
        return ERR_TOO_MANY_ARGS; 
    // TODO para todos verificar oq acontece se escrever um espaço por exemplo
    // "mye " deve dar erro de too many args???

    return myevents();
}

/**
 * @brief Retrieves and lists all events created by the logged-in user via UDP.
 *
 * This function performs the following steps:
 * 1. Checks local login status.
 * 2. Sends the "LME UID password\n" request to the Event Server.
 * 3. Parses the UDP response header ("RME status").
 * 4. Iterates through the returned list of events (EIDs and states).
 * 5. Displays each event and its current status to the user.
 *
 * @return 0 on success, or a specific error code (ERR_NOT_LOGGED_IN, ERR_WRONG_PASSWORD, etc.).
 */
int myevents() {
    char udp_message[21];
    char udp_response[NET_BUFFER_SIZE]; //todo mudar tamanho, tem que ser algo grande e meter no constants.h
    int status; //TODO meter = NO_ERR; EM TODOS
    char *token;
    char *eid;
    char *state;

    if (!LOGGED_IN) return ERR_NOT_LOGGED_IN;
    // este not logged in nao é necessario pq o server ja trata disso
    // mas quero perguntar ao branquinho se mais vale ter isto aqui para
    // evitar mandar mensagens desnecessarias ao server ou se basta ter no server
    // , isto para todos os comandos em que faço verificacoes antes de enviar pro server
    // se for pra verificar aqui ver tb se a password e o uid estao correctos TODO
    // O BRAQNUINHO DISSE QUE PODIA SER FEITO NOS DOIS LADOS,  NAO HA RAZAO PRA NAO VERIFICAR
    snprintf(udp_message, sizeof(udp_message), "LME %s %s\n", UID, PASSWORD);

    status = send_udp_message(ESIP, ESPORT, udp_message, udp_response, sizeof(udp_response));
    if (status) return status;

    // Parse da resposta do servidor TODO meter no parser.c????
    // O primeiro token é o código de resposta ("RME")
    token = strtok(udp_response, " \n"); 
    if (token == NULL || strcmp(token, "RME") != 0) {
        return ERR_UNKNOWN_SERVER_REPLY;
    }

    // O segundo token é o status (ex: "OK", "NOK")
    token = strtok(NULL, " \n");
    if (token == NULL) return ERR_UNKNOWN_SERVER_REPLY;

    // Tratar do status
    if (strcmp(token, "NOK") == 0) {
        printf("You have not created any events.\n");
        return 0;
    } // Meter aqui uma message no return TODO 
    else if (strcmp(token, "NLG") == 0) return ERR_NOT_LOGGED_IN;
    else if (strcmp(token, "WRP") == 0) return ERR_WRONG_PASSWORD;
    else if (strcmp(token, "OK") != 0) return ERR_UNKNOWN_SERVER_REPLY; 

    // Se chegámos aqui, o status é "OK". Vamos fazer o parse da lista.
    
    // O próximo token é o EID do primeiro evento (ou NULL se a lista estiver vazia)
    eid = strtok(NULL, " \n");
    state = strtok(NULL, " \n");

    printf("Events created by you:\n");
    
    // Loop continua enquanto conseguirmos ler um par (EID e state)
    while (eid != NULL && state != NULL) {
        printf("  - Event %s: %s\n", eid, state_to_string(state));
        
        // Pede os próximos dois tokens
        eid = strtok(NULL, " \n");
        state = strtok(NULL, " \n");
    }

    return 0;
}