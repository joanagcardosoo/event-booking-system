#include "../../include/constants.h"
#include "../../include/prototypes.h"
#include "../../include/globals.h"

/**
 * @brief Handles the parsing and execution of the 'reserve' command.
 *
 * This function parses the user input to extract the Event ID (EID) and
 * the number of seats to book. If the format is correct, it delegates the
 * network operation to the core reserve_event() logic function.
 *
 * @param input The full command string entered by the user.
 * @return 0 on success, or an error code (ERR_TOO_FEW_ARGS, ERR_INVALID_EID, etc.).
 */
int handle_reserve(const char *input) {
    char eid[EID_LENGTH + 1];
    int seats;
    int status = NO_ERR;

    status = parse_reserve(input, eid, &seats);
    if (status != 0) return status;

    return reserve_event(eid, seats);
}

/**
 * @brief Sends a seat reservation request to the server via TCP.
 *
 * This function performs the following steps:
 * 1. Checks if the user is locally logged in.
 * 2. Establishes a TCP connection with the Event Server.
 * 3. Sends the protocol message: "RID UID password EID seats".
 * 4. Reads the server response ("RRI status [available_seats]") into a buffer.
 * 5. Parses the status. If "ACC", reservation is confirmed. If "REJ",
 * prints the number of available seats returned by the server.
 *
 * @param eid The ID of the event to book.
 * @param seats The number of seats requested.
 * @return 0 on success (even if rejected), or a specific error code for protocol failures.
 */
int reserve_event(const char *eid, int seats) {
    int fd;
    int status = NO_ERR;
    char response[TCP_CHUNK_SIZE];
    char request[TCP_CHUNK_SIZE];
    char *token;
    
    if (!LOGGED_IN) return ERR_NOT_LOGGED_IN;

    status = connect_to_server(ESIP, ESPORT, &fd);
    if (status) return status;

    // Send Request: "RID UID pass EID seats\n"
    snprintf(request, sizeof(request), "RID %s %s %s %d\n", UID, PASSWORD, eid, seats);

    status = send_tcp_bytes(fd, request, strlen(request));
    if (status) {
        close(fd); 
        return status;
    }

    // Read Full Response Line
    status = read_until(fd, response, sizeof(response), "\n");
    close(fd); // Always close FD after reading response
    if (status) return status;

    // Parse Response

    // Token 1: Command Code ("RRI" or "ERR")
    token = strtok(response, " \n");
    if (token == NULL) return ERR_UNKNOWN_SERVER_REPLY;

    if (strcmp(token, "ERR") == 0) return ERR_PROTO_SERVER_REPLY;
    if (strcmp(token, "RRI") != 0) return ERR_UNKNOWN_SERVER_REPLY;

    // Token 2: Status Code ("ACC", "REJ", "NOK", etc.)
    token = strtok(NULL, " \n");
    if (token == NULL) return ERR_UNKNOWN_SERVER_REPLY;

    // Handle Status
    if (strcmp(token, "ACC") == 0) {
        printf("Reservation completed successfully.\n");
        return 0;
    }
    else if (strcmp(token, "REJ") == 0) {
        // Parse available seats token
        char *available_seats = strtok(NULL, " \n");
        if (available_seats != NULL) {
            printf("Reservation rejected. Only %s seats available.\n", available_seats);
            return 0;
        }
        else return ERR_UNKNOWN_SERVER_REPLY;
    }
    else if (strcmp(token, "NOK") == 0) return ERR_UNKNOWN_EVENT;
    else if (strcmp(token, "NLG") == 0) return ERR_NOT_LOGGED_IN;
    else if (strcmp(token, "WRP") == 0) return ERR_WRONG_PASSWORD;
    else if (strcmp(token, "CLS") == 0) return ERR_EVENT_ALREADY_CLOSED;
    else if (strcmp(token, "SLD") == 0) return ERR_SOLD_OUT;
    else if (strcmp(token, "PST") == 0) return ERR_PAST_EVENT;
    else if (strcmp(token, "ERR") == 0) return ERR_PROTO_SERVER_REPLY;
    else return ERR_UNKNOWN_SERVER_REPLY;
}