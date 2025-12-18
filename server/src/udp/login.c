#include "../../include/constants.h"
#include "../../include/prototypes.h"
#include "../../include/globals.h"
/*
// --- HANDLER LOGIN UDP ---
void handle_lin(int udp_fd, struct sockaddr_in *addr, socklen_t len, char *buffer) { // continua a achar que aqui fazia mais sentido estar a enviar TASKS INTEIRAS TODO
    char uid[UID_LENGTH + 1];
    char password[PASS_LENGTH + 1];

    if (parse_lin(buffer, uid, password) != 0) {
        send_udp_response(udp_fd, addr, len, "RLI ERR\n"); // envio ERR quando a mensagem vem mal formatada do client
        return;
    }

    login(udp_fd, addr, len, uid, password);  
    return;
}

void login(int udp_fd, struct sockaddr_in *addr, socklen_t len, char *uid, char *password) {
    // DAR MUTEX
    // pthread_mutex_lock(&state_lock); perceber isto
    User *user = db_find_user(uid);
    if (user == NULL) {
        user = db_create_user(uid, password); 
        user->logged_in = 1;
        if (settings.verbose_mode) {
            printf("New user %s registered and logged in successfully.\n", uid);
        }
        // pthread_mutex_unlock(&state_lock); perceber isto
        send_udp_response(udp_fd, addr, len, "RLI REG\n");
        return;
    }
    else {
        if (strcmp(user->password, password) == 0) {
            // pthread_mutex_lock(&state_lock); perceber isto
            if (user->logged_in) {
                // pthread_mutex_unlock(&state_lock); perceber isto
                if (settings.verbose_mode) {
                    printf("User %s already logged in.\n", uid);
                } // TODO aqui estou a assumir que quando o user ja esta logged in manda status = ok na mesma
            }
            else {
                user->logged_in = 1;
                // pthread_mutex_unlock(&state_lock); perceber isto
                if (settings.verbose_mode) {
                    printf("User %s logged in successfully.\n", uid);
                }
            }
            send_udp_response(udp_fd, addr, len, "RLI OK\n");
            return;
        }
        else {
            if (settings.verbose_mode) {
                printf("User %s provided wrong password.\n", uid);
            }
            send_udp_response(udp_fd, addr, len, "RLI NOK\n");
            return;
        }
    }
    return;
}

// por isto para um parses.c? ou globals.h?
// ESTA FUNCAO É EXATAMENTE A USADA NO CLIENT, GUARDA-LA NO GLOBALS? TODO
int parse_lin(const char *input, char *uid_out, char *pass_out) {

    char temp_uid[MAX_INPUT_SSCANF];
    char temp_pass[MAX_INPUT_SSCANF]; // 255 é NUMERO HIPOTETICO SUFICIENTE
    char dummy[2]; // Para apanhar lixo extra

    int items_parsed = sscanf(input, "%*s %255s %255s %1s", temp_uid, temp_pass, dummy);

    if (items_parsed < 2) return -1; // return ERR_TOO_FEW_ARGS; TODO
    if (items_parsed > 2) return -1; // return ERR_TOO_MANY_ARGS; TODO


    // Validação UID: Tem de ter tamanho 6 e ser numérico

    if (strlen(temp_uid) != UID_LENGTH || strspn(temp_uid, NUMERIC) != UID_LENGTH)
        return -1; // return ERR_INVALID_UID; TODO

    // Validação Password: Tem de ter tamanho 8 e ser alfanumérica
    if (strlen(temp_pass) != PASS_LENGTH || strspn(temp_pass, ALPHANUMERIC) != PASS_LENGTH)
        return -1; // return ERR_INVALID_PASS; TODO

    strcpy(uid_out, temp_uid);
    strcpy(pass_out, temp_pass);

    return 0;
}*/