#include "../../include/constants.h"
#include "../../include/prototypes.h"
#include "../../include/globals.h"

// --- HANDLER LIST MYRESERVATIONS UDP --- TODO LIDAR COM OS ERROS DE TODAS AS FUNCS UDP
int handle_lmr(int udp_fd, struct sockaddr_in *addr, socklen_t len, char *buffer) { // continua a achar que aqui fazia mais sentido estar a enviar TASKS INTEIRAS TODO
    char uid[UID_LENGTH + 1];
    char password[PASS_LENGTH + 1];

    if (parse_uid_pass(buffer, uid, password) != 0) {
        send_udp_response(udp_fd, addr, len, "RMR ERR\n"); // envio ERR quando a mensagem vem mal formatada do client
        return ERR_PROTO_FORMAT; //return ERR_PROTO_FORMAT; TODO
    }

    return myreservations(udp_fd, addr, len, uid, password);
}

int myreservations(int udp_fd, struct sockaddr_in *addr, socklen_t len, char *uid, char *password) {

    pthread_mutex_lock(&state_lock);

    User *user = db_find_user(uid);

    if (user == NULL) {
        pthread_mutex_unlock(&state_lock);
        send_udp_response(udp_fd, addr, len, "RMR NLG\n"); // TODO SERÁ QUE QUERO METER "RMR UNR" NESTE CASO
        return -1; //return ERR_DB_USER_NOT_FOUND;
    } // TODO VER SE POSSO FZR ESTE ERRO ou se mando so o NLG, perguntar ao branquinho
    
    if (!user->logged_in) {
        pthread_mutex_unlock(&state_lock);
        send_udp_response(udp_fd, addr, len, "RMR NLG\n");
        return -1; //return ERR_DB_NOT_LOGGED;
    }
    
    if (strcmp(user->password, password) != 0) {
        pthread_mutex_unlock(&state_lock);
        send_udp_response(udp_fd, addr, len, "RMR WRP\n");
        return -1; //return ERR_DB_PASS_WRONG;
    }

    int reservation_count = 0;
    char response[NET_BUFFER_SIZE];
    memset(response, 0, NET_BUFFER_SIZE);
    strcpy(response, "RMR OK");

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

    if (reservation_count == 0) {
        send_udp_response(udp_fd, addr, len, "RMR NOK\n");
        return -1; // NO RESERVATIONS
    }

    strcat(response, "\n");
    send_udp_response(udp_fd, addr, len, response);
    return 0;
}