#include "../../include/constants.h"
#include "../../include/prototypes.h"
#include "../../include/globals.h"

int handle_myreservations(const char *input) {
    // Verificação estrita como pediste (sem o parser genérico por enquanto)
    if (strcmp(input, "myreservations") != 0 && strcmp(input, "myr") != 0) 
        return ERR_TOO_MANY_ARGS; 

    return myreservations();
}

int myreservations() {
    char udp_message[21];
    char udp_response[NET_BUFFER_SIZE];
    int status;
    char *token;
    char *eid;
    char *date;
    char *time;
    char *value;

    if (!LOGGED_IN) return ERR_NOT_LOGGED_IN;
    // TODO VERIFICAR TB OS OUTROS ERROS QUE O SERVER PODE RETORNAR, ANTES DE MANDAR PRO SERVER PRA GARANTIR CONSISTENCIA EM AMBOS OS LADOS, a pass word n é necessário verificar

    snprintf(udp_message, sizeof(udp_message), "LMR %s %s\n", UID, PASSWORD);

    status = send_udp_message(ESIP, ESPORT, udp_message, udp_response, sizeof(udp_response));
    if (status) return status;

    // Parse da resposta do servidor TODO meter no parser.c????

    // Token 1: Código de resposta ("RMR") 
    token = strtok(udp_response, " \n"); 
    if (token == NULL || strcmp(token, "RMR") != 0) {
        return ERR_UNKNOWN_SERVER_REPLY;
    }

    // Token 2: Status ("OK", "NOK", etc.) 
    token = strtok(NULL, " \n");
    if (token == NULL) return ERR_UNKNOWN_SERVER_REPLY;

    // Tratar do status
    if (strcmp(token, "NOK") == 0) {
        printf("You have no reservations.\n");
        return 0;
    } // Meter aqui uma message no return TODO 
    else if (strcmp(token, "NLG") == 0) return ERR_NOT_LOGGED_IN;
    else if (strcmp(token, "WRP") == 0) return ERR_WRONG_PASSWORD;
    else if (strcmp(token, "OK") != 0) return ERR_UNKNOWN_SERVER_REPLY; 

    // Se chegámos aqui, o status é "OK". Vamos fazer o parse da lista.
    // Formato da lista: [ EID date value ]* 
    
    eid = strtok(NULL, " \n");
    date = strtok(NULL, " \n");
    time = strtok(NULL, " \n");
    value = strtok(NULL, " \n");
    // TODO verificar que o numero está entre 1 e 999, o braqnuinho disse pra verificar
    printf("Booked events:\n");
    while (eid != NULL && date != NULL && time != NULL && value != NULL) {
        /*
        // (O teu TODO): Verificar se value está entre 1 e 999
        // Nota: value é string, usamos atoi para validar logicamente
        int seats = atoi(value);
        if (seats < 1 || seats > 999) {
            // Se o servidor mandar algo inválido, podemos avisar mas mostramos na mesma
            printf("  (Warning: Invalid seat count received from server)\n");
        }
        */

        // TODO VERIFICAR TAMBEM SE A DATA E HORA SAO VALIDAS, USAR A CONSTANTE RESERVATION_DATETIME_LENGTH
        
        printf("  - Event %s: Date %s %s, %s seat(s)\n", eid, date, time, value);
        
        eid = strtok(NULL, " \n");
        date = strtok(NULL, " \n");
        time = strtok(NULL, " \n");
        value = strtok(NULL, " \n");
    }
    return 0;
}