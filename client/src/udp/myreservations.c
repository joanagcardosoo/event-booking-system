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
    // Strict keyword verification for command dispatching 
    if (strcmp(input, "myreservations") != 0 && strcmp(input, "myr") != 0) 
        return ERR_TOO_MANY_ARGS; 

    return myreservations();
}

/**
 * @brief Requests and displays all reservations made by the current user via UDP.
 *
 * This function implements the LMR protocol:
 * 1. Verifies local session status.
 * 2. Sends the "LMR UID password\n" request.
 * 3. Parses the UDP response header ("RMR status").
 * 4. Iteratively parses the list of reservations (EID, date, time, and seat count).
 * 5. Validates data integrity (seat ranges and datetime formats).
 * 6. Prints the formatted reservation list to the console.
 *
 * @return 0 on success, or an error code (ERR_NOT_LOGGED_IN, ERR_WRONG_PASSWORD, etc.).
 */
int myreservations() {
    char udp_message[UDP_MESSAGE_SIZE];
    char udp_response[NET_BUFFER_SIZE];
    int status = NO_ERR;
    char *token;
    char *eid;
    char *date;
    char *time;
    char *value;

    // Check if the user is logged in locally 
    if (!LOGGED_IN) return ERR_NOT_LOGGED_IN;

    // Format the UDP request 
    snprintf(udp_message, sizeof(udp_message), "LMR %s %s\n", UID, PASSWORD);

    // Communicate with the Event Server
    status = send_udp_message(ESIP, ESPORT, udp_message, udp_response, sizeof(udp_response));
    if (status) return status;

    // Token 1: Response Code validation ("RMR") 
    token = strtok(udp_response, " \n"); 
    if (token == NULL || strcmp(token, "RMR") != 0) {
        return ERR_UNKNOWN_SERVER_REPLY;
    }

    // Token 2: Status Code validation ("OK", "NOK", etc.) 
    token = strtok(NULL, " \n");
    if (token == NULL) return ERR_UNKNOWN_SERVER_REPLY;

    // Handle Protocol Status Codes 
    if (strcmp(token, "NOK") == 0) {
        printf("You have no reservations.\n");
        return 0;
    }
    else if (strcmp(token, "NLG") == 0) return ERR_NOT_LOGGED_IN;
    else if (strcmp(token, "WRP") == 0) return ERR_WRONG_PASSWORD;
    else if (strcmp(token, "OK") != 0) return ERR_UNKNOWN_SERVER_REPLY; 

    // If status is OK, parse the list: [ EID date time value ]* 
    eid = strtok(NULL, " \n");
    date = strtok(NULL, " \n");
    time = strtok(NULL, " \n");
    value = strtok(NULL, " \n");
    
    printf("Booked events:\n");
    // Iterate through the streamed reservation pairs
    while (eid != NULL && date != NULL && time != NULL && value != NULL) {
        // Seat count validation
        int seats = (strlen(value) <= 3 && strspn(value, NUMERIC) == strlen(value)) ? atoi(value) : 0;
        if (seats < 1 || seats > EVENT_MAX_ATTENDEES)
            printf("  [Warning] Invalid seat count received: %s\n", value);

        // Datetime format validation
        char hours_minutes[6] = {0};
        strncpy(hours_minutes, time, 5);

        if (strlen(time) != 8 || time[5] != ':' ||
            strspn(time + 6, NUMERIC) != 2 || atoi(time + 6) > 59 ||
            validate_datetime(date, hours_minutes, 0) != 0)
            printf("  [Warning] Invalid date/time format received: %s %s\n", date, time);

        // Format: - Event 001: Date 25-12-2025 20:00, 2 seat(s)
        printf("  - Event %s: Date %s %s, %s seat(s)\n", eid, date, time, value);
        
        // Fetch the next set of tokens
        eid = strtok(NULL, " \n");
        date = strtok(NULL, " \n");
        time = strtok(NULL, " \n");
        value = strtok(NULL, " \n");
    }
    return 0;
}
