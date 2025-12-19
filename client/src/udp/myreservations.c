#include "../../include/constants.h"
#include "../../include/prototypes.h"
#include "../../include/globals.h"

/**
 * @brief Handles the validation and execution of the 'myreservations' (or 'myr') command.
 *
 * This function performs a strict check of the user input string to ensure
 * it matches the allowed command keywords before calling the core listing logic.
 *
 * @param input The full command string entered by the user.
 * @return 0 on success, or ERR_TOO_MANY_ARGS if the command is unrecognized.
 */
int handle_myreservations(const char *input) {
    // Verificação estrita como pediste (sem o parser genérico por enquanto)
    if (strcmp(input, "myreservations") != 0 && strcmp(input, "myr") != 0) 
        return ERR_TOO_MANY_ARGS; 

    return myreservations();
}

/**
 * @brief Requests and displays all reservations made by the current user via UDP.
 *
 * This function performs the following steps:
 * 1. Checks local login status.
 * 2. Sends the "LMR UID password\n" request to the Event Server.
 * 3. Parses the UDP response header ("RMR status").
 * 4. Iteratively parses the list of reservations (EID, date, time, and number of seats).
 * 5. Prints the formatted reservation list to the console.
 *
 * @return 0 on success, or an error code (ERR_NOT_LOGGED_IN, ERR_WRONG_PASSWORD, etc.).
 */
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

    // Token 1: Response Code ("RMR") 
    token = strtok(udp_response, " \n"); 
    if (token == NULL || strcmp(token, "RMR") != 0) {
        return ERR_UNKNOWN_SERVER_REPLY;
    }

    // Token 2: Status Code ("OK", "NOK", etc.) 
    token = strtok(NULL, " \n");
    if (token == NULL) return ERR_UNKNOWN_SERVER_REPLY;

    // Handle Status
    if (strcmp(token, "NOK") == 0) {
        printf("You have no reservations.\n");
        return 0;
    } // Meter aqui uma message no return TODO 
    else if (strcmp(token, "NLG") == 0) return ERR_NOT_LOGGED_IN;
    else if (strcmp(token, "WRP") == 0) return ERR_WRONG_PASSWORD;
    else if (strcmp(token, "OK") != 0) return ERR_UNKNOWN_SERVER_REPLY; 

    // If status is OK, parse the reservation list
    // Format: [ EID date time value ]* eid = strtok(NULL, " \n");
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