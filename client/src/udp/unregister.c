#include "../../include/constants.h"
#include "../../include/prototypes.h"
#include "../../include/globals.h"

/**
 * @brief Handles the validation and execution of the 'unregister' command.
 *
 * This function checks if the user input strictly matches the 'unregister' 
 * keyword before proceeding with the account removal request.
 *
 * @param input The full command string entered by the user.
 * @return 0 on success, or ERR_TOO_MANY_ARGS if the input is malformed.
 */
int handle_unregister(const char *input) {
    if (strcmp(input, "unregister") != 0) 
        return ERR_TOO_MANY_ARGS;

    return unregister();
}

/**
 * @brief Communicates with the server via UDP to remove the user's account.
 *
 * This function performs the following steps:
 * 1. Checks if the user is currently logged in locally.
 * 2. Sends the "UNR UID password\n" request to the Event Server.
 * 3. Parses the server response ("RUR status").
 * 4. On success (OK), clears local session data and notifies the user.
 * 5. Handles various failure cases (NOK, UNR, WRP) with appropriate messages.
 *
 * @return 0 on success (or business logic response), or an error code 
 * (ERR_NOT_LOGGED_IN, ERR_UNKNOWN_SERVER_REPLY, etc.).
 */
int unregister() {
    char udp_message[21];
    char udp_response[NET_BUFFER_SIZE];
    int status;
    char resp[4];

    // Verify local login state
    if (!LOGGED_IN) return ERR_NOT_LOGGED_IN;

    // Prepare "UNR UID password" request
    snprintf(udp_message, sizeof(udp_message), "UNR %s %s\n", UID, PASSWORD);

    // Send UDP message to Event Server
    status = send_udp_message(ESIP, ESPORT, udp_message, udp_response, sizeof(udp_response));
    if (status) return status;

    // Parse server response header
    if (sscanf(udp_response, "RUR %3s", resp) != 1) 
        return ERR_UNKNOWN_SERVER_REPLY;

    // Handle Server Response Status
    if (strcmp(resp, "OK") == 0) {
        printf("Unregistered successfully.\n");
        LOGGED_IN = FALSE;
        memset(UID, 0, sizeof(UID));
        memset(PASSWORD, 0, sizeof(PASSWORD));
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