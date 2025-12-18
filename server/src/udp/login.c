#include "../../include/constants.h"
#include "../../include/prototypes.h"
#include "../../include/globals.h"

// --- HANDLER LOGIN UDP ---
int handle_lin(int udp_fd, struct sockaddr_in *addr, socklen_t len, char *buffer) { // continua a achar que aqui fazia mais sentido estar a enviar TASKS INTEIRAS TODO
    char uid[UID_LENGTH + 1];
    char password[PASS_LENGTH + 1];

    if (parse_uid_pass(buffer, uid, password) != 0) {
        send_udp_response(udp_fd, addr, len, "RLI ERR\n"); // envio ERR quando a mensagem vem mal formatada do client
        return -1;
    }

    login(udp_fd, addr, len, uid, password);  
    return 0;
}
// TODO QUANDO O SERVER MORRE É SUPOSTO ELE DAR LOGOUT A TODA A GENTE ?
void login(int udp_fd, struct sockaddr_in *addr, socklen_t len, char *uid, char *password) {

    pthread_mutex_lock(&state_lock);

    User *user = db_find_user(uid);

    if (user == NULL) {
        user = db_create_user(uid, password); 
        user->logged_in = 1;
        pthread_mutex_unlock(&state_lock);
        send_udp_response(udp_fd, addr, len, "RLI REG\n");
        return;
    }

    else if (strcmp(user->password, password) == 0) {
        if ( user->logged_in ) {
            // n devia lidar c isto? TODO
        }
        user->logged_in = 1;
        pthread_mutex_unlock(&state_lock);
        send_udp_response(udp_fd, addr, len, "RLI OK\n");
        return;
    }

    else {
    pthread_mutex_unlock(&state_lock);
    send_udp_response(udp_fd, addr, len, "RLI NOK\n");
    return;
    }
}