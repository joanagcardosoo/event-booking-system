#include "../../include/constants.h"
#include "../../include/prototypes.h"
#include "../../include/globals.h"

/**
 * @brief Handles the parsing and execution of the 'changePass' command.
 *
 * This function parses the user input to extract the old and new passwords.
 * If the format is correct, it delegates the network operation to the core
 * changePass() logic function.
 *
 * @param input The full command string entered by the user.
 * @return 0 on success, or an error code (ERR_TOO_FEW_ARGS, ERR_INVALID_PASS, etc.).
 */
int handle_changePass(const char *input) {
    char old_pass[PASS_LENGTH + 1];
    char new_pass[PASS_LENGTH + 1];
    int status = NO_ERR;

    status = parse_changePass(input, old_pass, new_pass);
    if (status) return status;

    return changePass(old_pass, new_pass);
}

/**
 * @brief Sends a password change request to the server via TCP.
 *
 * This function performs the following steps:
 * 1. Validates local login state and old password.
 * 2. Establishes a TCP connection with the Event Server.
 * 3. Sends the protocol message: "CPS UID old_pass new_pass".
 * 4. Reads the server response ("RCP status") into a buffer.
 * 5. Parses the status code using strtok.
 * 6. If successful (RCP OK), updates the global 'PASSWORD' variable.
 *
 * @param old_pass The current password provided by the user.
 * @param new_pass The desired new password.
 * @return 0 on success, or an error code (ERR_WRONG_PASSWORD, ERR_TCP_CONNECTION, etc.).
 */
int changePass(const char *old_pass, const char *new_pass) {
    int fd;
    int status = NO_ERR;
    char response[TCP_CHUNK_SIZE];
    char request[TCP_CHUNK_SIZE];
    const char *delimiters = " \n";

    if (!LOGGED_IN) return ERR_NOT_LOGGED_IN;

    if (strcmp(old_pass, PASSWORD)) return ERR_WRONG_PASSWORD;
    
    status = connect_to_server(ESIP, ESPORT, &fd);
    if (status) return status;

    // Send Request: "CPS UID old_pass new_pass\n"
    snprintf(request, sizeof(request), "CPS %s %s %s\n", UID, old_pass, new_pass);

    status = send_tcp_bytes(fd, request, strlen(request));
    if (status) {
        close(fd); 
        return status;
    }

    // Read Full Response Line
    status = read_until(fd, response, sizeof(response), "\n");
    close(fd);
    if (status) return status;

    // Parse Response 

    // First token: Command Code ("RCP" or "ERR")
    char *token = strtok(response, delimiters);
    if (token == NULL) return ERR_UNKNOWN_SERVER_REPLY;

    if (strcmp(token, "ERR") == 0) return ERR_PROTO_SERVER_REPLY;
    if (strcmp(token, "RCP") != 0) return ERR_UNKNOWN_SERVER_REPLY;

    // Second token: Status Code ("OK", "NOK", "NLG", "NID")
    token = strtok(NULL, delimiters);
    if (token == NULL) return ERR_UNKNOWN_SERVER_REPLY;

    // Handle Status
    if (strcmp(token, "OK") == 0) {
        strcpy(PASSWORD, new_pass);
        printf("Password changed successfully.\n"); 
        return 0;
    }
    else if (strcmp(token, "NOK") == 0) return ERR_WRONG_PASSWORD;
    else if (strcmp(token, "NLG") == 0) return ERR_NOT_LOGGED_IN;
    else if (strcmp(token, "NID") == 0) return ERR_UNKNOWN_UID; 
    else if (strcmp(token, "ERR") == 0) return ERR_PROTO_SERVER_REPLY;
    else return ERR_UNKNOWN_SERVER_REPLY;
}