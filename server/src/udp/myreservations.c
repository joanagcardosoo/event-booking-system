#include "../../include/constants.h"
#include "../../include/prototypes.h"
#include "../../include/globals.h"

/**
 * @brief Handles the parsing and execution of the UDP "List My Reservations" command (LMR).
 *
 * This function parses the incoming UDP request to extract the user identifier (UID)
 * and password. If the request format is invalid, it immediately sends an error
 * response ("RMR ERR") to the client.
 *
 * When the parsing succeeds, the function delegates the request to the
 * myreservations() logic function, which performs authentication and reservation listing.
 *
 * @param udp_fd UDP socket file descriptor used to send the response.
 * @param addr Pointer to the client address structure.
 * @param len Length of the client address structure.
 * @param buffer Full UDP message received from the client.
 * @return 0 on success, or an error code if the protocol format is invalid.
 */
// TODO LIDAR COM OS ERROS DE TODAS AS FUNCS UDP
int handle_lmr(int udp_fd, struct sockaddr_in *addr, socklen_t len, char *buffer) { 
    char uid[UID_LENGTH + 1];
    char password[PASS_LENGTH + 1];

    // Parse and validate UID and password from request buffer
    if (parse_uid_pass(buffer, uid, password) != 0) {
        log_udp_request(addr, "LMR", NULL);
        send_udp_response(udp_fd, addr, len, "RMR ERR\n"); 
        return ERR_PROTO_FORMAT; //return ERR_PROTO_FORMAT; TODO
    }

    log_udp_request(addr, "LMR", uid);

    // Delegate core logic to myreservations()
    return myreservations(udp_fd, addr, len, uid, password);
}

/**
 * @brief Lists all reservations made by a specific user.
 *
 * This function implements the server-side logic for the LMR command.
 * It performs the following steps:
 *
 * 1. Locks the global server state to ensure thread-safe access.
 * 2. Validates user existence.
 * 3. Checks whether the user is logged in.
 * 4. Validates the provided password.
 * 5. Iterates through the user's reservation list.
 * 6. Builds and sends the protocol response with reservation details.
 *
 * Possible protocol responses:
 * - "RMR NLG" : User not registered or not logged in.
 * - "RMR WRP" : Wrong password.
 * - "RMR NOK" : User has not made any reservations.
 * - "RMR OK [EID date value]*" : List of reservations made by the user.
 *
 * Each reservation entry includes:
 * - EID       : Event identifier.
 * - date      : Timestamp of the reservation (dd-mm-yyyy hh:mm:ss).
 * - value     : Number of seats reserved.
 *
 * @param udp_fd UDP socket file descriptor used to send the response.
 * @param addr Pointer to the client address structure.
 * @param len Length of the client address structure.
 * @param uid User identifier.
 * @param password User password.
 * @return 0 on success, or -1 on error.
 */
int myreservations(int udp_fd, struct sockaddr_in *addr, socklen_t len, char *uid, char *password) {

    // Protect shared server state
    pthread_mutex_lock(&state_lock);

    User *user = db_find_user(uid);

    // Case 1: User not registered (treated as not logged in)
    if (user == NULL) {
        pthread_mutex_unlock(&state_lock);
        send_udp_response(udp_fd, addr, len, "RMR NLG\n"); // TODO SERÁ QUE QUERO METER "RMR UNR" NESTE CASO
        return -1; //return ERR_DB_USER_NOT_FOUND;
    } // TODO VER SE POSSO FZR ESTE ERRO ou se mando so o NLG, perguntar ao branquinho
    
    // Case 2: User not logged in
    if (!user->logged_in) {
        pthread_mutex_unlock(&state_lock);
        send_udp_response(udp_fd, addr, len, "RMR NLG\n");
        return -1; //return ERR_DB_NOT_LOGGED;
    }
    
    // Case 3: Wrong password
    if (strcmp(user->password, password) != 0) {
        pthread_mutex_unlock(&state_lock);
        send_udp_response(udp_fd, addr, len, "RMR WRP\n");
        return -1; //return ERR_DB_PASS_WRONG;
    }

    int reservation_count = 0;
    char response[NET_BUFFER_SIZE];
    memset(response, 0, NET_BUFFER_SIZE);
    strcpy(response, "RMR OK");

    // Iterate through user's reservation list
    Reservation *curr = user->reservations_head;

    while (curr != NULL && reservation_count < 50) {
        // Aumentei o tamanho do tmp. 
        // 1 espaço + 3 EID + 1 espaço + 19 Data + 1 espaço + 3 Seats + terminador = ~30 chars.
        char tmp[29]; 

        snprintf(tmp, sizeof(tmp),
                 " %s %s %d", 
                 curr->eid,         // EID da reserva
                 curr->timestamp,   // Data em que fez a reserva (dd-mm-yyyy hh:mm:ss)
                 curr->num_seats);  // Value (lugares)

        // Ensure buffer does not overflow
        if (strlen(response) + strlen(tmp) + 2 < NET_BUFFER_SIZE) {
            strcat(response, tmp);
            reservation_count++;
        } else {
            // Se o buffer encher, paramos de adicionar mas enviamos o que temos TODO VER SE É MESMO ISTO QUE QUERO
            break; 
        }

        curr = curr->next;
    }

    pthread_mutex_unlock(&state_lock);

    // Case 4: User has no reservations
    if (reservation_count == 0) {
        send_udp_response(udp_fd, addr, len, "RMR NOK\n");
        return -1; // TODO ERROR HANDLING
    }

    // Send final response
    strcat(response, "\n");
    send_udp_response(udp_fd, addr, len, response);
    return 0;
}
