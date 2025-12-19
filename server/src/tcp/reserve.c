#include "../../include/constants.h"
#include "../../include/prototypes.h"
#include "../../include/globals.h"

/**
 * @brief Reads and validates the arguments of the Reserve (RID) TCP command.
 *
 * This function parses the RID request from the TCP stream and enforces
 * strict protocol-level validation on all arguments:
 * - UID must be exactly UID_LENGTH numeric characters.
 * - Password must be exactly PASS_LENGTH alphanumeric characters.
 * - EID must be exactly EID_LENGTH numeric characters.
 * - Seats must be a numeric value in the range [1, 999].
 *
 * @param fd TCP socket file descriptor.
 * @param args Pointer to a ReserveArgs structure to store parsed values.
 * @return NO_ERR on success, or ERR_SOCKET_READ / ERR_PROTO_FORMAT on failure.
 */
int read_validate_rid(int fd, ReserveArgs *args) {
    char seats_str[MAX_SEATS_STR];

    if (read_until(fd, args->uid, sizeof(args->uid), " ") <= 0) return ERR_SOCKET_READ;
    if (read_until(fd, args->pass, sizeof(args->pass), " ") <= 0) return ERR_SOCKET_READ;
    if (read_until(fd, args->eid, sizeof(args->eid), " ") <= 0) return ERR_SOCKET_READ;
    if (read_until(fd, seats_str, sizeof(seats_str), "\n") <= 0) return ERR_SOCKET_READ;

    // UID (6 digits)
    if (strlen(args->uid) != UID_LENGTH || strspn(args->uid, NUMERIC) != UID_LENGTH) {
        return ERR_PROTO_FORMAT;
    }

    // Password (8 alphanumeric)
    if (strlen(args->pass) != PASS_LENGTH) return ERR_PROTO_FORMAT;
    for (int i=0; i<PASS_LENGTH; i++) {
        if (!isalnum(args->pass[i])) return ERR_PROTO_FORMAT;
    }

    // EID (3 digits)
    if (strlen(args->eid) != EID_LENGTH || strspn(args->eid, NUMERIC) != EID_LENGTH) {
        return ERR_PROTO_FORMAT;
    }

    // Seats (1-999)
    if (strspn(seats_str, NUMERIC) != strlen(seats_str)) return ERR_PROTO_FORMAT;
    args->seats = atoi(seats_str);
    if (args->seats < 1 || args->seats > 999) return ERR_PROTO_FORMAT;

    return NO_ERR;
}

/**
 * @brief Executes the business logic for the Reserve (RID) command.
 *
 * This function validates the user, event, and availability state before
 * attempting to create a reservation. Validation steps (in order):
 * 1. User must exist and be logged in.
 * 2. User password must match.
 * 3. Event must exist.
 * 4. Event must not be closed.
 * 5. Event must not have occurred in the past.
 * 6. Event must not be completely sold out.
 * 7. Requested seats must not exceed available capacity.
 *
 * If all checks pass, a reservation is added to both the event and the user's
 * reservation history. The response includes the number of available seats
 * if the request is rejected due to insufficient availability.
 *
 * @param fd TCP socket file descriptor.
 * @param args Pointer to a validated ReserveArgs structure.
 * @return NO_ERR on success, or a specific reserve-related error code.
 */
int perform_rid_logic(int fd, ReserveArgs *args) {
    char response[64];
    int status = NO_ERR;

    pthread_mutex_lock(&state_lock);

    User *u = db_find_user(args->uid);
    Event *ev = db_find_event(args->eid);

    if (!u) {
        strcpy(response, "RRI NLG\n");
        status = ERR_RID_NLG;
    }
    else if (!u->logged_in) {
        strcpy(response, "RRI NLG\n");
        status = ERR_RID_NLG;
    }
    else if (strcmp(u->password, args->pass) != 0) {
        strcpy(response, "RRI WRP\n");
        status = ERR_RID_WRP;
    }

    else if (!ev) {
        strcpy(response, "RRI NOK\n");
        status = ERR_RID_NOK;
    }
    else if (ev->closed) {
        strcpy(response, "RRI CLS\n");
        status = ERR_RID_CLS;
    }
    else {
        int dd, mm, yyyy, hh, min;
        sscanf(ev->date, "%d-%d-%d", &dd, &mm, &yyyy);
        sscanf(ev->time, "%d:%d", &hh, &min);

        if (check_date_is_future(dd, mm, yyyy, hh, min) == ERR_DATE_IN_PAST) {
            strcpy(response, "RRI PST\n");
            status = ERR_RID_PST;
        }
        else if (ev->reserved_seats >= ev->max_seats) {
            strcpy(response, "RRI SLD\n");
            status = ERR_RID_SLD;
        }
        else {
            int available = ev->max_seats - ev->reserved_seats;
            
            if (args->seats > available) {
                snprintf(response, sizeof(response), "RRI REJ %d\n", available);
                status = ERR_RID_REJ;
            }
            else {
                if (db_add_reservation(ev, u, args->seats) == 0) {
                    strcpy(response, "RRI ACC\n");
                    status = NO_ERR;
                } else {
                    // Rare malloc failure case
                    strcpy(response, "ERR\n");
                    status = ERR_MALLOC_FAIL;
                }
            }
        }
    }

    pthread_mutex_unlock(&state_lock);

    save_state();

    send_tcp_response(fd, response);

    return status;
}

/**
 * @brief Main handler for the Reserve (RID) TCP command.
 *
 * This function orchestrates the reservation workflow:
 * 1. Parses and validates protocol arguments.
 * 2. Executes the business logic if parsing succeeds.
 *
 * On protocol errors, a generic "ERR" is sent before returning.
 *
 * @param fd TCP socket file descriptor.
 * @return NO_ERR on success, or an error code propagated from lower layers.
 */
int handle_rid(int fd) {
    ReserveArgs args;
    int status = NO_ERR;

    status = read_validate_rid(fd, &args);
    if (status != NO_ERR) {
        send_tcp_response(fd, "ERR\n");
        return status;
    }

    log_tcp_request(fd, "RID", args.uid);

    return perform_rid_logic(fd, &args);
}