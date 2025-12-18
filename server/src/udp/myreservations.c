#include "../../include/constants.h"
#include "../../include/prototypes.h"
#include "../../include/globals.h"

//NAO TA FEITO

// --- HANDLER MYRESERVATIONS UDP ---
int handle_lmr(int udp_fd, struct sockaddr_in *addr, socklen_t len, char *buffer) { // continua a achar que aqui fazia mais sentido estar a enviar TASKS INTEIRAS TODO
    char uid[UID_LENGTH + 1];
    char password[PASS_LENGTH + 1];

    if (parse_uid_pass(buffer, uid, password) != 0) {
        send_udp_response(udp_fd, addr, len, "RLO ERR\n"); // envio ERR quando a mensagem vem mal formatada do client
        return -1;
    }

    myreservations(udp_fd, addr, len, uid, password);  
    return 0;
}

void myreservations(int udp_fd, struct sockaddr_in *addr, socklen_t len, char *uid, char *password) {

    pthread_mutex_lock(&state_lock);
    User *user = db_find_user(uid);

    if (user == NULL) {
        pthread_mutex_unlock(&state_lock);
        send_udp_response(udp_fd, addr, len, "RLO UNR\n"); // n ta registered
        return;
    }
    else if (strcmp(user->password, password) == 0) {
        if ( user->logged_in ) {
            user->logged_in = 0;
            pthread_mutex_unlock(&state_lock);
            send_udp_response(udp_fd, addr, len, "RLO OK\n"); // tudo bem
            return;
        } else {
            pthread_mutex_unlock(&state_lock);
            send_udp_response(udp_fd, addr, len, "RLO NOK\n"); // n tava logged in
            return;
        }
    }
    else {
    pthread_mutex_unlock(&state_lock);
    send_udp_response(udp_fd, addr, len, "RLO WRP\n");
    return;          
    }
}