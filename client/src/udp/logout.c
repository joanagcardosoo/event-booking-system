#include "../../include/constants.h"
#include "../../include/prototypes.h"
#include "../../include/globals.h"

/**
 * @brief Handles the validation and execution of the 'logout' command.
 *
 * This function ensures the user input strictly matches the 'logout' command
 * before proceeding with the session termination.
 *
 * @param input The full command string entered by the user.
 * @return 0 on success, or ERR_TOO_MANY_ARGS if the input is malformed.
 */
int handle_logout(const char *input) {
    if (strcmp(input, "logout") != 0) 
        return ERR_TOO_MANY_ARGS;
    
    return logout();
}

/**
 * @brief Performs the logout operation by communicating with the server via UDP.
 *
 * This function performs the following steps:
 * 1. Verifies if there is an active local session.
 * 2. Sends the "LOU UID password\n" request to the Event Server.
 * 3. Processes the server response ("RLO status").
 * 4. On success (OK), clears local session data (UID, PASSWORD, LOGGED_IN).
 *
 * @return 0 on success, or an error code (ERR_NOT_LOGGED_IN, ERR_UNKNOWN_SERVER_REPLY, etc.).
 */
int logout() {
    char udp_message[21];
    char udp_response[NET_BUFFER_SIZE];
    int status;
    char resp[4];

    // Check if user is logged in before attempting logout
    if (!LOGGED_IN) return ERR_NOT_LOGGED_IN;

    // Prepare "LOU UID password" request
    snprintf(udp_message, sizeof(udp_message), "LOU %s %s\n", UID, PASSWORD);

    // Send UDP message to Event Server (ES)
    status = send_udp_message(ESIP, ESPORT, udp_message, udp_response, sizeof(udp_response));
    if (status) return status;

    // Parse server response header
    if (sscanf(udp_response, "RLO %3s", resp) != 1) 
        return ERR_UNKNOWN_SERVER_REPLY;

    // Handle response status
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