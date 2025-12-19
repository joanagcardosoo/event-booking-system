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

    return myevents(udp_fd, addr, len, uid, password);
}

int myevents(int udp_fd, struct sockaddr_in *addr, socklen_t len, char *uid, char *password) {

    pthread_mutex_lock(&state_lock);

    User *user = db_find_user(uid);

    if (user == NULL) {
        pthread_mutex_unlock(&state_lock);
        send_udp_response(udp_fd, addr, len, "RME UNR\n");
        return -1; //return ERR_DB_USER_NOT_FOUND; TODO verificar com o branquinho se posso enviar cenas destas q n sao pedidas no enunciado. e caso positivo fazer isto para todas as outras funcoes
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

    char response[NET_BUFFER_SIZE]; // NAO SEI SE ISTO CHEGA DE BYTES, TODO VER
    memset(response, 0, NET_BUFFER_SIZE);
    strcpy(response, "RME OK");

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
    if (event_count == 0) {
        send_udp_response(udp_fd, addr, len, "RME NOK\n");
        return -1; // NOEVENTS n tem eventos 
    }

    strcat(response, "\n");
    send_udp_response(udp_fd, addr, len, response);
    return 0; // NO_ERR; ??
}

int compute_event_state(Event *event) {
    int dd, mm, yyyy, hh, min;
    sscanf(event->date, "%d-%d-%d", &dd, &mm, &yyyy);
    sscanf(event->time, "%d:%d", &hh, &min);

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