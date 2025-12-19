#include "../../include/constants.h"
#include "../../include/prototypes.h"
#include "../../include/globals.h"

/**
 * @brief Handles the parsing and execution of the 'close' command.
 *
 * This function parses the user input to extract the Event ID (EID).
 * If the format is correct, it delegates the network operation to the core
 * close_event() logic function.
 *
 * @param input The full command string entered by the user.
 * @return 0 on success, or an error code (ERR_TOO_FEW_ARGS, ERR_INVALID_EID, etc.).
 */
int handle_close(const char *input) {
    char eid[EID_LENGTH + 1];
    int status = NO_ERR;

    status = parse_close(input, eid);
    if (status) return status;

    return close_event(eid);
}

/**
 * @brief Sends a request to close an event to the server via TCP.
 *
 * This function performs the following steps:
 * 1. Checks if the user is locally logged in.
 * 2. Establishes a TCP connection with the Event Server.
 * 3. Sends the protocol message: "CLS UID password EID".
 * 4. Reads the server response ("RCL status") into a buffer.
 * 5. Parses the status code and maps server errors (NOE, EOW, etc.)
 * to internal client error codes.
 *
 * @param eid The ID of the event to be closed (string format).
 * @return 0 on success, or a specific error code mapping the server's response
 * (e.g., ERR_EVENT_NOT_OWNER, ERR_SOLD_OUT, ERR_PAST_EVENT).
 */
int close_event(const char* eid) {
    int fd;
    char response[TCP_CHUNK_SIZE];
    char tcp_header[TCP_CHUNK_SIZE];   
    int status = NO_ERR;

    if (!LOGGED_IN) return ERR_NOT_LOGGED_IN;

    status = connect_to_server(ESIP, ESPORT, &fd);
    if (status) return status;

    // Send Request: "CLS UID password EID"
    snprintf(tcp_header, sizeof(tcp_header), "CLS %s %s %s\n", UID, PASSWORD, eid);

    status = send_tcp_bytes(fd, tcp_header, strlen(tcp_header));
    if (status != 0) {
        close(fd); 
        return status;
    }

    // Read Full Response Line
    status = read_until(fd, response, sizeof(response), "\n");
    close(fd);
    if (status) return status;

    // Parse Response 

    // First token: Command Code ("RCL" or "ERR")
    char *token = strtok(response, " \n");
    if (token == NULL) return ERR_UNKNOWN_SERVER_REPLY;

    if (strcmp(token, "ERR") == 0) return ERR_PROTO_SERVER_REPLY;
    if (strcmp(token, "RCL") != 0) return ERR_UNKNOWN_SERVER_REPLY;

    // Second token: Status Code ("OK", "NOK", "NLG", "NOE", "EOW", "SLD", "PST", "CLO")
    token = strtok(NULL, " \n");
    if (token == NULL) return ERR_UNKNOWN_SERVER_REPLY;

    // Handle Status
    if (strcmp(token, "OK") == 0) {
        printf("Event closed successfully.\n");
        return 0; 
    } 
    else if (strcmp(token, "NOK") == 0) return ERR_CLOSE_FAILED;
    else if (strcmp(token, "NLG") == 0) return ERR_NOT_LOGGED_IN;
    else if (strcmp(token, "NOE") == 0) return ERR_UNKNOWN_EVENT;
    else if (strcmp(token, "EOW") == 0) return ERR_EVENT_NOT_OWNER;
    else if (strcmp(token, "SLD") == 0) return ERR_SOLD_OUT;
    else if (strcmp(token, "PST") == 0) return ERR_PAST_EVENT;
    else if (strcmp(token, "CLO") == 0) return ERR_EVENT_ALREADY_CLOSED;
    else if (strcmp(token, "ERR") == 0) return ERR_PROTO_SERVER_REPLY;
    else return ERR_UNKNOWN_SERVER_REPLY;
}