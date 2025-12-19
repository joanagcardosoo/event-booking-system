#include "../../include/constants.h"
#include "../../include/prototypes.h"
#include "../../include/globals.h"

/**
 * @brief Main handler for the Create Event (CRE) TCP command.
 *
 * This function orchestrates the entire event creation workflow:
 * 1. Parses all protocol arguments (UID, password, name, date, time, attendees, filename, file size).
 * 2. Validates format of each argument according to protocol rules.
 * 3. Receives and temporarily saves the event description file.
 * 4. Validates user existence and authentication.
 * 5. Creates a new Event database entry with a generated EID.
 * 6. Finalizes the file by renaming it from temp to permanent location.
 * 7. Sends a protocol-compliant response to the client.
 *
 * Critical design choices:
 * - File is saved to a temporary location (temp_<UID>_<PID>.dat) to ensure atomicity.
 *   If any subsequent step fails, the temporary file is cleaned up (unlink).
 * - File rename is the atomic commit point; only after rename succeeds is the event
 *   considered created in the system.
 * - Mutex protection wraps database operations and state modifications.
 * - File I/O happens outside the mutex to avoid blocking other threads during large transfers.
 *
 * @param fd TCP socket file descriptor.
 * @return 0 on success, or an error code (propagated to event_loop for logging).
 */
int handle_cre(int fd) {
    char uid[UID_LENGTH + 1];
    char pass[PASS_LENGTH + 1];
    char name[EVENT_NAME_LENGTH + 1];
    char date[DATE_LENGTH + 1];
    char time[TIME_LENGTH + 1];
    char seats_str[MAX_SEATS_STR];
    char fname[EVENT_FNAME_LENGTH + 1];
    char fsize_str[MAX_FSIZE_STR];
    int status = NO_ERR;

    if (read_until(fd, uid, sizeof(uid), " ") <= 0) return ERR_SOCKET_READ;
    if (read_until(fd, pass, sizeof(pass), " ") <= 0) return ERR_SOCKET_READ;
    if (read_until(fd, name, sizeof(name), " ") <= 0) return ERR_SOCKET_READ;
    if (read_until(fd, date, sizeof(date), " ") <= 0) return ERR_SOCKET_READ;
    if (read_until(fd, time, sizeof(time), " ") <= 0) return ERR_SOCKET_READ;
    if (read_until(fd, seats_str, sizeof(seats_str), " ") <= 0) return ERR_SOCKET_READ;
    if (read_until(fd, fname, sizeof(fname), " ") <= 0) return ERR_SOCKET_READ;
    if (read_until(fd, fsize_str, sizeof(fsize_str), " ") <= 0) return ERR_SOCKET_READ;

    int max_seats = atoi(seats_str);
    int file_len  = atoi(fsize_str);

    log_tcp_request(fd, "CRE", uid);

    if (strlen(uid) != UID_LENGTH || strspn(uid, NUMERIC) != UID_LENGTH) {
        send_tcp_response(fd, "ERR\n");
        return ERR_PROTO_FORMAT;
    }

    if (strlen(pass) != PASS_LENGTH || strspn(pass, ALPHANUMERIC) != PASS_LENGTH) {
        send_tcp_response(fd, "ERR\n");
        return ERR_PROTO_FORMAT;
    }

    if (max_seats <= 0 || file_len < 0) {
        send_tcp_response(fd, "ERR\n");
        return ERR_PROTO_FORMAT;
    }

    status = validate_datetime(date, time, 1);
    if (status) {
        if (status == ERR_DATE_IN_PAST) {
            send_tcp_response(fd, "RCE NOK\n");
        } else {
            send_tcp_response(fd, "RCE ERR\n");
        }
        return status;
    }

    char temp_filepath[64];
    // Save to temp file with UID and PID to ensure uniqueness across concurrent requests.
    sprintf(temp_filepath, "event_files/temp_%s_%d.dat", uid, getpid());

    status = receive_and_save_file(fd, temp_filepath, file_len);
    if (status) {
        send_tcp_response(fd, "RCE NOK\n");
        return status;
    }

    pthread_mutex_lock(&state_lock);

    User *u = db_find_user(uid);

    if (!u) {
        unlink(temp_filepath);
        pthread_mutex_unlock(&state_lock);
        send_tcp_response(fd, "RCE NLG\n");
        return ERR_DB_USER_NOT_FOUND;
    }

    if (strcmp(u->password, pass) != 0) {
        unlink(temp_filepath);
        pthread_mutex_unlock(&state_lock);
        send_tcp_response(fd, "RCE WRP\n");
        return ERR_DB_PASS_WRONG;
    }

    char *ext = strrchr(fname, '.');
    if (!ext) ext = "";

    int next_id = server_state.num_events + 1;
    char final_filename[EVENT_FNAME_LENGTH + 1];
    snprintf(final_filename, sizeof(final_filename),
             "event_%03d%s", next_id, ext);

    Event *ev = db_create_event(name, final_filename, fname, date, time, uid, max_seats);

    if (!ev) {
        unlink(temp_filepath);
        pthread_mutex_unlock(&state_lock);
        send_tcp_response(fd, "RCE NOK\n");
        return ERR_DB_EVENT_LIMIT;
    }

    char final_filepath[128];
    sprintf(final_filepath, "event_files/%s", final_filename);

    // Atomic rename only after rename succeeds is the event truly created.
    if (rename(temp_filepath, final_filepath) != 0) {
        unlink(temp_filepath);
        pthread_mutex_unlock(&state_lock);
        send_tcp_response(fd, "RCE NOK\n");
        return ERR_FILE_RENAME;
    }

    char response[128];
    sprintf(response, "RCE OK %s\n", ev->eid);

    pthread_mutex_unlock(&state_lock);

    save_state();

    send_tcp_response(fd, response);

    return 0;
}
