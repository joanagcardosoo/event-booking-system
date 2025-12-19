#include "../../include/constants.h"
#include "../../include/prototypes.h"
#include "../../include/globals.h"

/**
 * @brief Handles the parsing and execution of the UDP "List My Events" command (LME).
 *
 * This function parses the incoming UDP request to extract the user identifier (UID)
 * and password. If the request format is invalid, it immediately sends an error
 * response ("RME ERR") to the client.
 *
 * When the parsing succeeds, the function delegates the request to the myevents()
 * logic function, which performs authentication, authorization, and event listing.
 *
 * @param udp_fd UDP socket file descriptor used to send the response.
 * @param addr Pointer to the client address structure.
 * @param len Length of the client address structure.
 * @param buffer Full UDP message received from the client.
 * @return 0 on success, or -1 if the message format is invalid.
 */
int handle_lme(int udp_fd, struct sockaddr_in *addr, socklen_t len, char *buffer) {
    char uid[UID_LENGTH + 1];
    char password[PASS_LENGTH + 1];
    
    if (parse_uid_pass(buffer, uid, password) != 0) {
        log_udp_request(addr, "LME", NULL);
        send_udp_response(udp_fd, addr, len, "RME ERR\n");
        return -1;
    }

    log_udp_request(addr, "LME", uid);

    return myevents(udp_fd, addr, len, uid, password);
}

/**
 * @brief Lists the events created by a specific user.
 *
 * This function implements the server-side logic for the LME command.
 * It performs the following steps:
 *
 * 1. Locks the global server state to ensure thread-safe access.
 * 2. Validates user existence.
 * 3. Validates password correctness.
 * 4. Checks whether the user is logged in.
 * 5. Iterates over the global events list and selects the events owned by the user.
 * 6. Computes the state of each event and builds the protocol response.
 *
 * Possible protocol responses:
 * - "RME UNR" : User not registered.
 * - "RME WRP" : Wrong password.
 * - "RME NLG" : User not logged in.
 * - "RME NOK" : User has not created any events.
 * - "RME OK [EID state]*" : List of events created by the user.
 *
 * @param udp_fd UDP socket file descriptor used to send the response.
 * @param addr Pointer to the client address structure.
 * @param len Length of the client address structure.
 * @param uid User identifier.
 * @param password User password.
 * @return 0 on success, or -1 on error.
 */
int myevents(int udp_fd, struct sockaddr_in *addr, socklen_t len, char *uid, char *password) {

    pthread_mutex_lock(&state_lock);

    User *user = db_find_user(uid);

    // User not registered
    if (user == NULL) {
        pthread_mutex_unlock(&state_lock);
        send_udp_response(udp_fd, addr, len, "RME NLG\n");
        return -1; // Treated as not logged in
    }

    // Wrong password
    if (strcmp(user->password, password) != 0) {
        pthread_mutex_unlock(&state_lock);
        send_udp_response(udp_fd, addr, len, "RME WRP\n");
        return -1;
    }

    // User not logged in
    if (!user->logged_in) {
        pthread_mutex_unlock(&state_lock);
        send_udp_response(udp_fd, addr, len, "RME NLG\n");
        return -1;
    }

    int event_count = 0;

    char response[NET_BUFFER_SIZE];
    memset(response, 0, NET_BUFFER_SIZE);
    strcpy(response, "RME OK");

    // Traverse all events and select those owned by the user
    Event *curr = server_state.events_head;
    while (curr != NULL) {
        if (strcmp(curr->owner_uid, uid) == 0) {
            event_count++;
            int state = compute_event_state(curr);

            char tmp[7]; // " EID STATE", ex: " 001 2"
            snprintf(tmp, sizeof(tmp), " %s %d", curr->eid, state);
            strcat(response, tmp);
        }
        curr = curr->next;
    }

    pthread_mutex_unlock(&state_lock);

    // User has no events
    if (event_count == 0) {
        send_udp_response(udp_fd, addr, len, "RME NOK\n");
        return -1;
    }

    strcat(response, "\n");
    send_udp_response(udp_fd, addr, len, response);
    return 0;
}