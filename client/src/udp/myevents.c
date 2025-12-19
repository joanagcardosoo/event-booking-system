#include "../../include/constants.h"
#include "../../include/prototypes.h"
#include "../../include/globals.h"

/**
 * @brief Validates and executes the 'myevents' (or 'mye') command.
 *
 * Verifies if the command keyword is valid before delegating the listing 
 * logic to the core myevents() function.
 *
 * @param input The command string entered by the user.
 * @return 0 on success, or ERR_TOO_MANY_ARGS if the keyword is unknown.
 */
int handle_myevents(const char *input) {
    // Check for both full and short command versions
    if (strcmp(input, "myevents") != 0 && strcmp(input, "mye") != 0) 
        return ERR_TOO_MANY_ARGS;

    return myevents();
}

/**
 * @brief Retrieves and lists all events created by the logged-in user via UDP.
 *
 * Communicates with the Event Server to fetch ownership data.
 * The process includes:
 * 1. Checking local session status.
 * 2. Sending the "LME UID password\n" request.
 * 3. Parsing the server status (OK, NOK, NLG, WRP).
 * 4. Iterating through the event list and displaying states.
 *
 * @return 0 on success, or a specific error code for network or protocol failures.
 */
int myevents() {
    char udp_message[UDP_MESSAGE_SIZE];
    char udp_response[NET_BUFFER_SIZE];
    int status = NO_ERR;
    char *token;
    char *eid;
    char *state;

    // Ensure the user is logged in locally before sending request
    if (!LOGGED_IN) return ERR_NOT_LOGGED_IN;
    
    // Format LME request according to protocol
    snprintf(udp_message, sizeof(udp_message), "LME %s %s\n", UID, PASSWORD);

    // Send UDP request and wait for response
    status = send_udp_message(ESIP, ESPORT, udp_message, udp_response, sizeof(udp_response));
    if (status) return status;

    // Parse the server response header
    // The first token must be the reply code "RME"
    token = strtok(udp_response, " \n"); 
    if (token == NULL || strcmp(token, "RME") != 0) {
        return ERR_UNKNOWN_SERVER_REPLY;
    }

    // The second token is the operation status code
    token = strtok(NULL, " \n");
    if (token == NULL) return ERR_UNKNOWN_SERVER_REPLY;

    // Handle protocol-specific status replies
    if (strcmp(token, "NOK") == 0) {
        printf("You have not created any events.\n");
        return 0;
    }
    else if (strcmp(token, "NLG") == 0) return ERR_NOT_LOGGED_IN;
    else if (strcmp(token, "WRP") == 0) return ERR_WRONG_PASSWORD;
    else if (strcmp(token, "OK") != 0) return ERR_UNKNOWN_SERVER_REPLY; 

    // If status is "OK", proceed to parse the event list
    
    // Attempt to read the first pair (EID and state)
    eid = strtok(NULL, " \n");
    state = strtok(NULL, " \n");

    printf("Events created by you:\n");
    
    // Loop through all received pairs in the streaming response
    while (eid != NULL && state != NULL) {
        // Display event ID and translate the numeric state to a string
        printf("  - Event %s: %s\n", eid, state_to_string(state));
        
        // Read the next pair
        eid = strtok(NULL, " \n");
        state = strtok(NULL, " \n");
    }

    return 0;
}