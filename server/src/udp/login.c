#include "../../include/constants.h"
#include "../../include/prototypes.h"
#include "../../include/globals.h"

/**
 * @brief Handles the parsing and execution of the UDP login command (LIN).
 *
 * This function is responsible for processing a login request received via UDP.
 * It parses the incoming message buffer to extract the user identifier (UID)
 * and password, validates their format, and then delegates the authentication
 * logic to the login() function.
 *
 * If the input message is malformed, an error response ("RLI ERR") is sent
 * immediately to the client.
 *
 * @param udp_fd UDP socket file descriptor used to send the response.
 * @param addr Pointer to the client address structure.
 * @param len Length of the client address structure.
 * @param buffer Full UDP message received from the client.
 * @return 0 on successful dispatch, or -1 if the message format is invalid.
 */
// --- HANDLER LOGIN UDP ---
int handle_lin(int udp_fd, struct sockaddr_in *addr, socklen_t len, char *buffer) { 
    char uid[UID_LENGTH + 1];
    char password[PASS_LENGTH + 1];

    // Parse and validate UID and password from the received buffer
    if (parse_uid_pass(buffer, uid, password) != 0) {
        log_udp_request(addr, "LIN", NULL);
        send_udp_response(udp_fd, addr, len, "RLI ERR\n"); 
        return -1; // TODO definir erros
    }

    log_udp_request(addr, "LIN", uid);

    // Delegate authentication and registration logic
    login(udp_fd, addr, len, uid, password);  
    return 0;
}

/**
 * @brief Authenticates a user or registers a new one.
 *
 * This function implements the server-side logic for the login operation.
 * It performs the following steps:
 *
 * 1. Locks the global server state to ensure thread-safe access.
 * 2. Searches for the user in the database.
 * 3. If the user does not exist, creates a new user and logs them in.
 * 4. If the user exists and the password matches, logs the user in.
 * 5. If the password does not match, sends an authentication failure response.
 *
 * The function always sends a UDP response to the client according to the
 * protocol:
 * - "RLI REG" for new user registration
 * - "RLI OK" for successful login
 * - "RLI NOK" for incorrect password
 *
 * @param udp_fd UDP socket file descriptor used to send the response.
 * @param addr Pointer to the client address structure.
 * @param len Length of the client address structure.
 * @param uid User identifier extracted from the request.
 * @param password Password extracted from the request.
 */
// TODO QUANDO O SERVER MORRE É SUPOSTO ELE DAR LOGOUT A TODA A GENTE ?
void login(int udp_fd, struct sockaddr_in *addr, socklen_t len, char *uid, char *password) {

    // Protect shared server state (users list)
    pthread_mutex_lock(&state_lock);

    User *user = db_find_user(uid);

    // Case 1: User does not exist → register and log in
    if (user == NULL) {
        user = db_create_user(uid, password); 
        user->logged_in = 1;
        pthread_mutex_unlock(&state_lock);
        send_udp_response(udp_fd, addr, len, "RLI REG\n");
        return;
    }

    // Case 2: User exists and password is correct
    else if (strcmp(user->password, password) == 0) {
        if ( user->logged_in ) {
            // n devia lidar c isto? TODO
        }
        user->logged_in = 1;
        pthread_mutex_unlock(&state_lock);
        send_udp_response(udp_fd, addr, len, "RLI OK\n");
        return;
    }

    // Case 3: User exists but password is incorrect
    else {
        pthread_mutex_unlock(&state_lock);
        send_udp_response(udp_fd, addr, len, "RLI NOK\n");
        return;
    }
}
