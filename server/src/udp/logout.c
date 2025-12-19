#include "../../include/constants.h"
#include "../../include/prototypes.h"
#include "../../include/globals.h"

/**
 * @brief Handles the parsing and execution of the UDP logout command (LOU).
 *
 * This function processes a logout request received via UDP.
 * It parses the incoming message buffer to extract the user identifier (UID)
 * and password, validates their format, and delegates the logout logic
 * to the logout() function.
 *
 * If the message format is invalid, an error response ("RLO ERR") is sent
 * immediately to the client.
 *
 * @param udp_fd UDP socket file descriptor used to send the response.
 * @param addr Pointer to the client address structure.
 * @param len Length of the client address structure.
 * @param buffer Full UDP message received from the client.
 * @return 0 on successful dispatch, or -1 if the message format is invalid.
 */
// --- HANDLER LOGOUT UDP ---
int handle_lou(int udp_fd, struct sockaddr_in *addr, socklen_t len, char *buffer) { 
    char uid[UID_LENGTH + 1];
    char password[PASS_LENGTH + 1];

    // Parse and validate UID and password from the received buffer
    if (parse_uid_pass(buffer, uid, password) != 0) {
        log_udp_request(addr, "LOU", NULL);
        send_udp_response(udp_fd, addr, len, "RLO ERR\n"); // envio ERR quando a mensagem vem mal formatada do client
        return -1; // TODO definir erros
    }

    log_udp_request(addr, "LOU", uid);

    // Delegate logout logic
    logout(udp_fd, addr, len, uid, password);  
    return 0;
}

/**
 * @brief Logs out a user from the server.
 *
 * This function implements the server-side logic for the logout operation.
 * It performs the following steps:
 *
 * 1. Locks the global server state to ensure thread-safe access.
 * 2. Searches for the user in the database.
 * 3. If the user does not exist, replies with "RLO UNR".
 * 4. If the password is correct and the user is logged in, logs the user out.
 * 5. If the user is not logged in, replies with "RLO NOK".
 * 6. If the password is incorrect, replies with "RLO WRP".
 *
 * All protocol-compliant responses are sent via UDP according to the project
 * specification.
 *
 * @param udp_fd UDP socket file descriptor used to send the response.
 * @param addr Pointer to the client address structure.
 * @param len Length of the client address structure.
 * @param uid User identifier extracted from the request.
 * @param password Password extracted from the request.
 */
void logout(int udp_fd, struct sockaddr_in *addr, socklen_t len, char *uid, char *password) {

    // Protect shared server state (users list)
    pthread_mutex_lock(&state_lock);
    User *user = db_find_user(uid);

    // Case 1: User not registered
    if (user == NULL) {
        pthread_mutex_unlock(&state_lock);
        send_udp_response(udp_fd, addr, len, "RLO UNR\n"); // n ta registered
        return;
    }

    // Case 2: Password correct
    else if (strcmp(user->password, password) == 0) {
        if ( user->logged_in ) {
            user->logged_in = 0;
            pthread_mutex_unlock(&state_lock);
            save_state();
            send_udp_response(udp_fd, addr, len, "RLO OK\n"); // tudo bem
            return;
        } else {
            pthread_mutex_unlock(&state_lock);
            send_udp_response(udp_fd, addr, len, "RLO NOK\n"); // n tava logged in
            return;
        }
    }

    // Case 3: Password incorrect
    else {
        pthread_mutex_unlock(&state_lock);
        send_udp_response(udp_fd, addr, len, "RLO WRP\n");
        return;          
    }
}
