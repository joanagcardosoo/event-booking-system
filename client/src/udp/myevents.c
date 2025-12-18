#include "../../include/constants.h"
#include "../../include/prototypes.h"
#include "../../include/globals.h"

int handle_myevents(const char *input) {
    if (strcmp(input, "myevents") != 0 && strcmp(input, "mye") != 0) 
        return ERR_TOO_MANY_ARGS; 
    // TODO para todos verificar oq acontece se escrever um espaço por exemplo
    // "mye " deve dar erro de too many args???

    return myevents();
}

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

const char* state_to_string(const char *state_code) {
    if (strcmp(state_code, "0") == 0) return "EXPIRED (Date has passed)";
    if (strcmp(state_code, "1") == 0) return "OPEN (Accepting reservations)";
    if (strcmp(state_code, "2") == 0) return "SOLD OUT (Full capacity)";
    if (strcmp(state_code, "3") == 0) return "CLOSED (Manually closed by owner)";
    return "UNKNOWN STATUS";  // Meter estas strings todas num messages.c/h TODO
}