#include "../../include/constants.h"
#include "../../include/prototypes.h"
#include "../../include/globals.h"

// --- HANDLER LIST MYEVENTS UDP ---
int handle_lme(int udp_fd, struct sockaddr_in *addr, socklen_t len, char *buffer) { // continua a achar que aqui fazia mais sentido estar a enviar TASKS INTEIRAS TODO
    char uid[UID_LENGTH + 1];
    char password[PASS_LENGTH + 1];

    if (parse_uid_pass(buffer, uid, password) != 0) {
        send_udp_response(udp_fd, addr, len, "RME ERR\n"); // envio ERR quando a mensagem vem mal formatada do client
        return -1; //return ERR_PROTO_FORMAT; TODO
    }

    myevents(udp_fd, addr, len, uid, password);  
    return myevents(udp_fd, addr, len, uid, password);;
}

int myevents(int udp_fd, struct sockaddr_in *addr, socklen_t len, char *uid, char *password) {

    pthread_mutex_lock(&state_lock);

    User *user = db_find_user(uid);

    if (user == NULL) {
        pthread_mutex_unlock(&state_lock);
        send_udp_response(udp_fd, addr, len, "RME UNR\n");
        return -1; //return ERR_DB_USER_NOT_FOUND; TODO
    }

    if (strcmp(user->password, password) != 0) {
        pthread_mutex_unlock(&state_lock);
        send_udp_response(udp_fd, addr, len, "RME WRP\n");
        return -1; //return ERR_DB_PASS_WRONG; TODO
    }

    if (!user->logged_in) {
        pthread_mutex_unlock(&state_lock);
        send_udp_response(udp_fd, addr, len, "RME NLG\n");
        return -1; //return ERR_DB_NOT_LOGGED; TODO
    }

    int event_count = 0;

    char response[NET_BUFFER_SIZE];
    strcpy(response, "RME OK");

    Event *curr = server_state.events_head;
    while (curr != NULL) {
        if (strcmp(curr->owner_uid, uid) == 0) {
            event_count++;
            int state = compute_event_state(curr);

            char tmp[32];
            snprintf(tmp, sizeof(tmp), " %s %d", curr->eid, state);
            strcat(response, tmp); // aqui n tenho controlo de tamnho, mas espero que n haja overflow
        }
        curr = curr->next;
    }

    pthread_mutex_unlock(&state_lock);
    if (event_count == 0) {
        send_udp_response(udp_fd, addr, len, "RME NOK\n");
        return -1; // NOEVENTS n tem eventos 
    }

    strcat(response, "\n");
    send_udp_response(udp_fd, addr, len, response);
    return 0; // NO_ERR; ??
}

int compute_event_state(Event *event) {

    // 3 - CLOSED pelo owner
    if (event->closed)
        return 3;

    // Obter data atual (sem horas)
    time_t now = time(NULL);
    struct tm tm_now = *localtime(&now);
    tm_now.tm_hour = 0;
    tm_now.tm_min = 0;
    tm_now.tm_sec = 0;
    time_t today = mktime(&tm_now);

    // Converter data do evento
    struct tm tm_event = {0};
    strptime(event->date, "%d-%m-%Y", &tm_event);
    time_t event_day = mktime(&tm_event);

    // 0 - PASSADO
    if (difftime(event_day, today) < 0)
        return 0;

    // Evento no futuro
    if (event->reserved_seats >= event->max_seats)
        return 2; // FUTURO MAS LOTADO

    return 1; // FUTURO E A ACEITAR RESERVAS
}
