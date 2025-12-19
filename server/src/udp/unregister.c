#include "../../include/constants.h"
#include "../../include/prototypes.h"
#include "../../include/globals.h"

// --- HANDLER UNREGISTER UDP ---
int handle_unr(int udp_fd, struct sockaddr_in *addr, socklen_t len, char *buffer) { // continua a achar que aqui fazia mais sentido estar a enviar TASKS INTEIRAS TODO
    char uid[UID_LENGTH + 1];
    char password[PASS_LENGTH + 1];

    if (parse_uid_pass(buffer, uid, password) != 0) {
        send_udp_response(udp_fd, addr, len, "RUR ERR\n"); // envio ERR quando a mensagem vem mal formatada do client
        return -1;
    }

    unregister(udp_fd, addr, len, uid, password);  
    return 0;
}
// TODO SE EU DER UNREGISTER DEVO CONTINUAR COMO OWNER DOS MEUS EVENTOS???
void unregister(int udp_fd, struct sockaddr_in *addr, socklen_t len, char *uid, char *password) {

    pthread_mutex_lock(&state_lock);
    User *user = db_find_user(uid);
    

    if (user == NULL) {
        pthread_mutex_unlock(&state_lock);
        send_udp_response(udp_fd, addr, len, "RUR UNR\n"); // user not registered
        return;
    }
    else if (strcmp(user->password, password) == 0) {
        if ( user->logged_in ) {
            user->logged_in = 0;
            db_delete_user(uid); // ou ent o delete user podia só receber um USER e assim n tinha de fazer o loop de novo ithink TODO
            pthread_mutex_unlock(&state_lock);
            send_udp_response(udp_fd, addr, len, "RUR OK\n"); // tudo bem
            return;
        } else {
            pthread_mutex_unlock(&state_lock);
            send_udp_response(udp_fd, addr, len, "RUR NOK\n"); // n tava logged in
            return;
        }
    }
    else {
        pthread_mutex_unlock(&state_lock);
        send_udp_response(udp_fd, addr, len, "RUR WRP\n");
        return;          
    }
}