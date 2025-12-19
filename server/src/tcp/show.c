#include "../../include/constants.h"
#include "../../include/prototypes.h"
#include "../../include/globals.h"

// --- PARSING ---
int read_validate_sed(int fd, ShowArgs *args) {
    if (read_until(fd, args->eid, sizeof(args->eid), " \n") <= 0) return ERR_SOCKET_READ;

    if (strlen(args->eid) != EID_LENGTH || strspn(args->eid, NUMERIC) != EID_LENGTH) return ERR_PROTO_FORMAT;

    return 0;
}

int perform_sed_logic(int fd, ShowArgs *args) {
    char header[512];
    char filepath[256];
    struct stat st;
    int file_fd = -1;
    
    char uid[UID_LENGTH + 1];
    char title[EVENT_NAME_LENGTH + 1];
    char date[DATE_LENGTH + 1];
    char time[TIME_LENGTH + 1];
    char fname[EVENT_FNAME_LENGTH + 1];
    char original_fname[EVENT_FNAME_LENGTH + 1];
    int max_seats;
    int reserved;

    pthread_mutex_lock(&state_lock);
    Event *ev = db_find_event(args->eid);

    if (!ev) {
        pthread_mutex_unlock(&state_lock);
        send_tcp_response(fd, "RSE NOK\n");
        return ERR_DB_EVENT_NOT_FOUND;
    }

    strcpy(uid, ev->owner_uid);
    strcpy(title, ev->title);
    strcpy(date, ev->date);
    strcpy(time, ev->time);
    strcpy(fname, ev->description_filename);
    strcpy(original_fname, ev->original_filename);
    max_seats = ev->max_seats;
    reserved = ev->reserved_seats;

    sprintf(filepath, "event_files/%s", fname);
    
    file_fd = open(filepath, O_RDONLY);
    if (file_fd < 0) {
        pthread_mutex_unlock(&state_lock);
        perror("[SED] File missing on disk");
        send_tcp_response(fd, "RSE NOK\n");
        return ERR_FILE_OPEN;
    }

    if (fstat(file_fd, &st) < 0) {
        close(file_fd);
        pthread_mutex_unlock(&state_lock);
        send_tcp_response(fd, "RSE NOK\n");
        return ERR_FILE_READ;
    }

    pthread_mutex_unlock(&state_lock); 
    
    snprintf(header, sizeof(header), "RSE OK %s %s %s %s %d %d %s %ld ", 
             uid, title, date, time, max_seats, reserved, original_fname, st.st_size);

    if (send_tcp_response(fd, header) < 0) {
        close(file_fd);
        return ERR_SOCKET_WRITE;
    }

    off_t offset = 0;           // Where to start reading from
    size_t remain = st.st_size; // How many bytes remain to send

    while (remain > 0) {
        ssize_t sent = sendfile(fd, file_fd, &offset, remain);

        if (sent <= 0) {
            if (sent < 0) perror("[SED] Sendfile error");
            break; 
        }

        remain -= sent;
    }

    if (remain > 0) printf("[SED] Error: Incomplete transfer. Remaining: %ld bytes\n", remain);
    else send_tcp_response(fd, "\n");

    close(file_fd);
    return 0;
}

int handle_sed(int fd) {
    ShowArgs args;
    int status = read_validate_sed(fd, &args);
    if (status != NO_ERR) {
        send_tcp_response(fd, "ERR\n");
        return status;
    }

    log_tcp_request(fd, "SED", NULL);

    return perform_sed_logic(fd, &args);
}