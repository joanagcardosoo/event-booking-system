#include "../../include/constants.h"
#include "../../include/prototypes.h"
#include "../../include/globals.h"

// --- HANDLER LIST MYRESERVATIONS UDP ---
int handle_lmr(int udp_fd, struct sockaddr_in *addr, socklen_t len, char *buffer) { // continua a achar que aqui fazia mais sentido estar a enviar TASKS INTEIRAS TODO
    char uid[UID_LENGTH + 1];
    char password[PASS_LENGTH + 1];

    if (parse_uid_pass(buffer, uid, password) != 0) {
        send_udp_response(udp_fd, addr, len, "RMR ERR\n"); // envio ERR quando a mensagem vem mal formatada do client
        return -1; //return ERR_PROTO_FORMAT; TODO
    }

    return myreservations(udp_fd, addr, len, uid, password);
}

int myreservations(int udp_fd, struct sockaddr_in *addr, socklen_t len, char *uid, char *password) {

    pthread_mutex_lock(&state_lock);

    User *user = db_find_user(uid);

    if (user == NULL) {
        pthread_mutex_unlock(&state_lock);
        send_udp_response(udp_fd, addr, len, "RMR UNR\n");
        return -1; //return ERR_DB_USER_NOT_FOUND;
    }

    if (strcmp(user->password, password) != 0) {
        pthread_mutex_unlock(&state_lock);
        send_udp_response(udp_fd, addr, len, "RMR WRP\n");
        return -1; //return ERR_DB_PASS_WRONG;
    }

    if (!user->logged_in) {
        pthread_mutex_unlock(&state_lock);
        send_udp_response(udp_fd, addr, len, "RMR NLG\n");
        return -1; //return ERR_DB_NOT_LOGGED;
    }

    int reservation_count = 0;
    char response[NET_BUFFER_SIZE];
    strcpy(response, "RMR OK");

    Event *curr = server_state.events_head;
    while (curr != NULL) {
        int value = db_count_user_reservations(curr, uid);

        if (value > 0) {
            reservation_count++;

            char tmp[26];
            snprintf(tmp, sizeof(tmp),
                     " %s %s %s %d", // 4 + 1
                     curr->eid, // 3
                     curr->date, // 10
                     curr->time, // 5
                     value);// 3

            strcat(response, tmp);
        }
        curr = curr->next;
    }

    pthread_mutex_unlock(&state_lock);

    if (reservation_count == 0) {
        send_udp_response(udp_fd, addr, len, "RMR NOK\n");
        return -1; // NO RESERVATIONS
    }
    if (reservation_count > 0 || reservation_count < 999) {
        // SUPOSTAMENTE DÁ ERRO MAS ELES N DAO NOME AO ERRO
    }

    strcat(response, "\n");
    send_udp_response(udp_fd, addr, len, response);
    return 0;
}
