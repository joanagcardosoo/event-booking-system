#include "../../include/constants.h"
#include "../../include/prototypes.h"
#include "../../include/globals.h"

/**
 * @brief Handles the parsing and execution of the UDP "Unregister" command (UNR).
 *
 * This function parses the incoming UDP request to extract the user identifier (UID)
 * and password. If the request format is invalid, it immediately sends an error
 * response ("RUR ERR") to the client.
 *
 * When parsing succeeds, the function delegates the request to the unregister()
 * logic function, which performs authentication and account removal.
 *
 * @param udp_fd UDP socket file descriptor used to send the response.
 * @param addr Pointer to the client address structure.
 * @param len Length of the client address structure.
 * @param buffer Full UDP message received from the client.
 * @return 0 on success, or -1 if the protocol format is invalid.
 */
int handle_unr(int udp_fd, struct sockaddr_in *addr, socklen_t len, char *buffer) {
    char uid[UID_LENGTH + 1];
    char password[PASS_LENGTH + 1];

    if (parse_uid_pass(buffer, uid, password) != 0) {
        log_udp_request(addr, "UNR", NULL);
        send_udp_response(udp_fd, addr, len, "RUR ERR\n"); 
        return -1;
    }

    log_udp_request(addr, "UNR", uid);

    unregister(udp_fd, addr, len, uid, password);  
    return 0;
}

/**
 * @brief Unregisters a user from the server.
 *
 * This function implements the server-side logic for the UNR command.
 * It performs the following steps:
 *
 * 1. Locks the global server state to ensure thread-safe access.
 * 2. Verifies if the user exists.
 * 3. Validates the provided password.
 * 4. Checks whether the user is currently logged in.
 * 5. Removes the user from the database if all conditions are met.
 *
 * Possible protocol responses:
 * - "RUR UNR" : User is not registered.
 * - "RUR WRP" : Wrong password.
 * - "RUR NOK" : User is not logged in.
 * - "RUR OK"  : User successfully unregistered.
 *
 * @note When unregistering, the user is first logged out and then removed
 *       from the database. The behavior regarding ownership of reservations
 *       is still an open design decision.
 *
 * @param udp_fd UDP socket file descriptor used to send the response.
 * @param addr Pointer to the client address structure.
 * @param len Length of the client address structure.
 * @param uid User identifier.
 * @param password User password.
 */
void unregister(int udp_fd, struct sockaddr_in *addr, socklen_t len, char *uid, char *password) {

    pthread_mutex_lock(&state_lock);

    User *user = db_find_user(uid);
    
    // User not registered
    if (user == NULL) {
        pthread_mutex_unlock(&state_lock);
        send_udp_response(udp_fd, addr, len, "RUR UNR\n");
        return;
    }
    // Correct password
    else if (strcmp(user->password, password) == 0) {
        if ( user->logged_in ) {
            user->logged_in = 0;

            db_delete_user(uid);

            pthread_mutex_unlock(&state_lock);
            save_state();
            send_udp_response(udp_fd, addr, len, "RUR OK\n");
            return;
        } else { // User not logged in
            pthread_mutex_unlock(&state_lock);
            send_udp_response(udp_fd, addr, len, "RUR NOK\n");
            return;
        }
    }
    // Wrong password
    else {
        pthread_mutex_unlock(&state_lock);
        send_udp_response(udp_fd, addr, len, "RUR WRP\n");
        return;          
    }
}
