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
// --- HANDLER LIST MYEVENTS UDP ---
int handle_lme(int udp_fd, struct sockaddr_in *addr, socklen_t len, char *buffer) { // continua a achar que aqui fazia mais sentido estar a enviar TASKS INTEIRAS TODO
    char uid[UID_LENGTH + 1];
    char password[PASS_LENGTH + 1];
    
    // Parse and validate UID and password from request buffer
    if (parse_uid_pass(buffer, uid, password) != 0) {
        log_udp_request(addr, "LME", NULL);
        send_udp_response(udp_fd, addr, len, "RME ERR\n"); // envio ERR quando a mensagem vem mal formatada do client
        return -1; //return ERR_PROTO_FORMAT; TODO
    }

    log_udp_request(addr, "LME", uid);

    // Delegate core logic to myevents()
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

    // Protect shared server state
    pthread_mutex_lock(&state_lock);

    User *user = db_find_user(uid);

    // Case 1: User not registered
    if (user == NULL) {
        pthread_mutex_unlock(&state_lock);
        send_udp_response(udp_fd, addr, len, "RME UNR\n");
        return -1; //return ERR_DB_USER_NOT_FOUND; TODO verificar com o branquinho se posso enviar cenas destas q n sao pedidas no enunciado. e caso positivo fazer isto para todas as outras funcoes
    }

    // Case 2: Wrong password
    if (strcmp(user->password, password) != 0) {
        pthread_mutex_unlock(&state_lock);
        send_udp_response(udp_fd, addr, len, "RME WRP\n");
        return -1; //return ERR_DB_PASS_WRONG; TODO
    }

    // Case 3: User not logged in
    if (!user->logged_in) {
        pthread_mutex_unlock(&state_lock);
        send_udp_response(udp_fd, addr, len, "RME NLG\n");
        return -1; //return ERR_DB_NOT_LOGGED; TODO
    }

    int event_count = 0;

    char response[NET_BUFFER_SIZE]; // NAO SEI SE ISTO CHEGA DE BYTES, TODO VER
    memset(response, 0, NET_BUFFER_SIZE);
    strcpy(response, "RME OK");

    // Traverse all events and select those owned by the user
    Event *curr = server_state.events_head;
    while (curr != NULL) {
        if (strcmp(curr->owner_uid, uid) == 0) {
            event_count++;
            int state = compute_event_state(curr);

            char tmp[7]; // " EID STATE", ex: " 001 2" TODO VER SE TENHO A CERTEZA Q 7 CHEGA
            snprintf(tmp, sizeof(tmp), " %s %d", curr->eid, state);
            strcat(response, tmp); // aqui n tenho controlo de tamnho, mas espero que n haja overflow TODO
        }
        curr = curr->next;
    }

    pthread_mutex_unlock(&state_lock);

    // Case 4: User has no events
    if (event_count == 0) {
        send_udp_response(udp_fd, addr, len, "RME NOK\n");
        return -1; // NOEVENTS n tem eventos 
    }

    // Send final response
    strcat(response, "\n");
    send_udp_response(udp_fd, addr, len, response);
    return 0; // NO_ERR; ??
}

/**
 * @brief Computes the current state of an event.
 *
 * This function determines the event state based on:
 * - The event date and time.
 * - Whether the event is closed by the owner.
 * - The number of reserved seats.
 *
 * Possible states:
 * - EVENT_STATE_PAST     : Event date already passed.
 * - EVENT_STATE_FULL     : Event in the future but fully booked.
 * - EVENT_STATE_CLOSED   : Event closed by its owner.
 * - EVENT_STATE_UPCOMING : Event in the future and accepting reservations.
 *
 * @param event Pointer to the event structure.
 * @return Integer representing the event state.
 */
int compute_event_state(Event *event) {
    int dd, mm, yyyy, hh, min;
    sscanf(event->date, "%d-%d-%d", &dd, &mm, &yyyy);
    sscanf(event->time, "%d:%d", &hh, &min);

    // Event already in the past
    if (check_date_is_future(dd, mm, yyyy, hh, min) == ERR_DATE_IN_PAST)
        return EVENT_STATE_PAST;

    // Evento no futuro
    if (event->reserved_seats >= event->max_seats)
        return EVENT_STATE_FULL; // FUTURO MAS LOTADO

    // closed pelo owner
    if (event->closed)
        return EVENT_STATE_CLOSED; // TODO VER SE E ESTA A ORDEM QUE EU QUERO RETORNAR DOS RETURNS

    return EVENT_STATE_UPCOMING; // FUTURO E A ACEITAR RESERVAS
}
