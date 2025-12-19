#include "../../include/constants.h"
#include "../../include/prototypes.h"
#include "../../include/globals.h"

/**
 * @brief Reads and validates the arguments of the Close Event (CLS) TCP command.
 *
 * This function is responsible for parsing the CLS request directly from
 * the TCP byte stream. The expected command format is:
 *
 *   CLS UID password EID\n
 *
 * The function performs strict protocol validation on each argument in
 * order to ensure that malformed requests are rejected as early as possible.
 *
 * Validation rules enforced:
 * - UID must contain exactly UID_LENGTH numeric characters.
 * - Password must contain exactly PASS_LENGTH alphanumeric characters.
 * - EID must be a numeric identifier with exactly EID_LENGTH digits.
 *
 * No business logic is performed at this stage.
 *
 * @param fd TCP socket file descriptor.
 * @param args Pointer to a CloseArgs structure to store parsed values.
 * @return NO_ERR on success, or an error code (ERR_SOCKET_READ, ERR_PROTO_FORMAT).
 */
// --- 2. PARSING E VALIDAÇÃO ---
int read_validate_cls(int fd, CloseArgs *args) {
    // Sequential parsing of the TCP stream according to the CLS protocol
    // Expected format: CLS UID password EID\n
    
    if (read_until(fd, args->uid, sizeof(args->uid), " ") <= 0) return ERR_SOCKET_READ;
    if (read_until(fd, args->pass, sizeof(args->pass), " ") <= 0) return ERR_SOCKET_READ;
    if (read_until(fd, args->eid, sizeof(args->eid), "\n") <= 0) return ERR_SOCKET_READ;

    // UID must be a numeric string with fixed length
    if (strlen(args->uid) != UID_LENGTH || strspn(args->uid, NUMERIC) != UID_LENGTH) {
        if (settings.verbose_mode)
            printf("[CLS] Invalid UID format: %s\n", args->uid);
        return ERR_PROTO_FORMAT;
    }

    // Password must be alphanumeric and have fixed length
    if (strlen(args->pass) != PASS_LENGTH) return ERR_PROTO_FORMAT;
    for (int i = 0; i < PASS_LENGTH; i++) {
        if (!isalnum(args->pass[i])) return ERR_PROTO_FORMAT;
    }

    // EID must be a numeric identifier with fixed length
    if (strlen(args->eid) != EID_LENGTH || strspn(args->eid, NUMERIC) != EID_LENGTH) {
        if (settings.verbose_mode)
            printf("[CLS] Invalid EID format: %s\n", args->eid);
        return ERR_PROTO_FORMAT;
    }

    return NO_ERR;
}

/**
 * @brief Executes the business logic associated with the Close Event (CLS) command.
 *
 * This function enforces all semantic and protocol constraints required
 * to close an event:
 *
 * 1. Validates user existence.
 * 2. Checks whether the user is logged in.
 * 3. Validates user password.
 * 4. Verifies that the event exists.
 * 5. Confirms event ownership by the requesting user.
 * 6. Ensures the event is not already closed.
 * 7. Validates that the event has not already occurred.
 * 8. Ensures the event is not sold out.
 *
 * If all checks succeed, the event is marked as closed and the state is
 * updated atomically under a mutex.
 *
 * A protocol-compliant response ("RCL ...") is always sent back to the client.
 *
 * @param fd TCP socket file descriptor.
 * @param args Pointer to a validated CloseArgs structure.
 * @return NO_ERR on success, or a specific close-event error code.
 */
// --- 3. LÓGICA DE NEGÓCIO ---
int perform_cls_logic(int fd, CloseArgs *args) {
    char response[64];
    int status = NO_ERR;

    // Protect shared server state (users and events lists)
    pthread_mutex_lock(&state_lock);

    User *u = db_find_user(args->uid);
    Event *ev = db_find_event(args->eid);

    // --- User and authentication validation ---
    if (!u) {
        strcpy(response, "RCL NOK\n");
        status = ERR_CLS_USER_ERR;
    }
    else if (!u->logged_in) {
        strcpy(response, "RCL NLG\n");
        status = ERR_CLS_NOT_LOGGED;
    }
    else if (strcmp(u->password, args->pass) != 0) {
        strcpy(response, "RCL NOK\n");
        status = ERR_CLS_USER_ERR;
    }

    // --- Event existence and ownership validation ---
    else if (!ev) {
        strcpy(response, "RCL NOE\n");
        status = ERR_CLS_EVENT_NOT_FOUND;
    }
    else if (strcmp(ev->owner_uid, args->uid) != 0) {
        strcpy(response, "RCL EOW\n");
        status = ERR_CLS_NOT_OWNER;
    }

    // --- Event state validation ---
    else if (ev->closed) {
        strcpy(response, "RCL CLO\n");
        status = ERR_CLS_ALREADY_CLOSED;
    }
    else {
        int dd, mm, yyyy, hh, min;
        sscanf(ev->date, "%d-%d-%d", &dd, &mm, &yyyy);
        sscanf(ev->time, "%d:%d", &hh, &min);

        // Check if the event date is already in the past
        if (check_date_is_future(dd, mm, yyyy, hh, min) == ERR_DATE_IN_PAST) {
            strcpy(response, "RCL PST\n");
            status = ERR_CLS_DATE_PAST;
        }
        // Check if the event is already sold out
        else if (ev->reserved_seats >= ev->max_seats) {
            strcpy(response, "RCL SLD\n");
            status = ERR_CLS_SOLD_OUT;
        }
        // All conditions satisfied: close the event
        else {
            ev->closed = 1;
            strcpy(response, "RCL OK\n");
            status = NO_ERR;
        }
    }

    pthread_mutex_unlock(&state_lock);

    if (settings.verbose_mode && status == NO_ERR)
        printf("[CLOSE] Event closed successfully: EID %s (User %s)\n",
               args->eid, args->uid);

    send_tcp_response(fd, response);

    return status;
}

/**
 * @brief Main handler for the Close Event (CLS) TCP command.
 *
 * This function coordinates the execution of the CLS command by:
 * 1. Parsing and validating all protocol arguments.
 * 2. Executing the corresponding business logic if parsing succeeds.
 *
 * If a protocol error is detected during parsing, a generic "ERR"
 * response is sent to the client, as required by the specification.
 *
 * @param fd TCP socket file descriptor.
 * @return NO_ERR on success, or an error code propagated from lower layers.
 */
// --- 4. HANDLER PRINCIPAL ---
int handle_cls(int fd) {
    CloseArgs args;
    int status;

    status = read_validate_cls(fd, &args);
    if (status != NO_ERR) {
        send_tcp_response(fd, "ERR\n");
        return status;
    }

    return perform_cls_logic(fd, &args);
}
