#include "../../include/constants.h"
#include "../../include/prototypes.h"
#include "../../include/globals.h"

/**
 * @brief Handles the parsing and execution of the 'list' command.
 *
 * Checks if the user input contains extra arguments. The 'list' command
 * should be entered exactly as is, without parameters.
 * If the format is correct, it delegates the network operation to the core
 * list_events() logic function.
 *
 * @param input The full command string entered by the user.
 * @return 0 on success, or ERR_TOO_MANY_ARGS if arguments are provided.
 */
int handle_list(const char *input) {
    // Strict check: "list" must be exact. 
    // If you want to allow "list ", you would need to trim the input first.
    if (strcmp(input, "list") != 0) 
        return ERR_TOO_MANY_ARGS;

    return list_events();
}

/**
 * @brief Requests the list of all available events from the server via TCP.
 *
 * This function performs the following steps:
 * 1. Establishes a TCP connection with the Event Server.
 * 2. Sends the protocol command: "LST".
 * 3. Reads the server response ("RLS status ...") into a buffer.
 * 4. Parses the response. If status is OK, iterates through the tokens
 * to print details (EID, Name, State, Date) for every available event.
 *
 * @return 0 on success, or an error code (ERR_TCP_CONNECTION, ERR_UNKNOWN_SERVER_REPLY, etc.).
 */
int list_events() {
    int fd;
    char response[TCP_CHUNK_SIZE];
    int status = NO_ERR;
    const char *tcp_request = "LST\n";
    
    // Variables for parsing loop
    char *token;
    char *eid, *name, *state, *date, *time;

    status = connect_to_server(ESIP, ESPORT, &fd);
    if (status) return status;
    
    status = send_tcp_bytes(fd, tcp_request, strlen(tcp_request));
    if (status) {
        close(fd);
        return status;
    }

    // Read Full Response Line
    status = read_until(fd, response, sizeof(response), "\n");
    close(fd);
    if (status) return status;

    // Parse Response

    // Token 1: Command Code ("RLS" or "ERR")
    token = strtok(response, " \n");
    if (token == NULL) return ERR_UNKNOWN_SERVER_REPLY;

    if (strcmp(token, "ERR") == 0) return ERR_PROTO_SERVER_REPLY;
    if (strcmp(token, "RLS") != 0) return ERR_UNKNOWN_SERVER_REPLY;

    // Token 2: Status ("OK", "NOK", "ERR")
    token = strtok(NULL, " \n");
    if (token == NULL) return ERR_UNKNOWN_SERVER_REPLY;

    if (strcmp(token, "NOK") == 0) return ERR_NO_EVENTS;

    else if (strcmp(token, "ERR") == 0) return ERR_PROTO_SERVER_REPLY;
    else if (strcmp(token, "OK") != 0) return ERR_UNKNOWN_SERVER_REPLY;

    // Token 3...N: Event List
    // Format per event: [ EID name state date time ]
    
    printf("Available Events:\n");

    // Prime the loop with the first EID
    eid = strtok(NULL, " \n");

    while (eid != NULL) {
        name = strtok(NULL, " \n");
        state = strtok(NULL, " \n");
        date = strtok(NULL, " \n");
        time = strtok(NULL, " \n");

        // Ensure all fields for this event exist
        if (name == NULL || state == NULL || date == NULL || time == NULL) break;

        printf("  - Event %s: %s (Date: %s %s, Status: %s)\n", eid, name, date, time, state_to_string(state));

        // Read next EID for the next iteration
        eid = strtok(NULL, " \n");
    }

    return 0;
}