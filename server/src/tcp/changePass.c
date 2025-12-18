#include "../../include/constants.h"
#include "../../include/prototypes.h"
#include "../../include/globals.h"

// --- 2. PARSING E VALIDAÇÃO (TCP) ---
int read_validate_cps(int fd, ChangePassArgs *args) {
    // Ler UID (termina com espaço) // TODO USAR "STATUS"
    if (read_until(fd, args->uid, sizeof(args->uid), " ") <= 0) return ERR_SOCKET_READ;
    
    // Ler Old Password (termina com espaço)
    if (read_until(fd, args->old_pass, sizeof(args->old_pass), " ") <= 0) return ERR_SOCKET_READ;

    // Ler New Password (termina com \n ou espaço se houver lixo, mas assumimos \n limpo pelo read_until)
    // Nota: O protocolo diz que termina em \n [cite: 262]
    if (read_until(fd, args->new_pass, sizeof(args->new_pass), "\n") <= 0) return ERR_SOCKET_READ;

    // --- Validações de Formato ---

    // A. Validar UID
    if (strlen(args->uid) != UID_LENGTH || strspn(args->uid, NUMERIC) != UID_LENGTH) {
        if (settings.verbose_mode) printf("[CPS] Invalid UID format: %s\n", args->uid);
        return ERR_PROTO_FORMAT;
    }

    // B. Validar Old Pass (8 alfanuméricos)
    if (strlen(args->old_pass) != PASS_LENGTH ||
        strspn(args->old_pass, ALPHANUMERIC) != PASS_LENGTH) {
        return ERR_PROTO_FORMAT;
    }

    // C. Validar New Pass (8 alfanuméricos)
    if (strlen(args->new_pass) != PASS_LENGTH ||
        strspn(args->new_pass, ALPHANUMERIC) != PASS_LENGTH) {
        return ERR_PROTO_FORMAT;
    }

    return 0;
}

// --- 3. LÓGICA DE NEGÓCIO ---
int perform_cps_logic(int fd, ChangePassArgs *args) {
    char response[64];
    int status = NO_ERR;

    pthread_mutex_lock(&state_lock);

    User *u = db_find_user(args->uid);

    // CASO 1: User não existe -> NID [cite: 256]
    if (!u) {
        strcpy(response, "RCP NID\n");
        status = ERR_CHG_USER_NOT_FOUND;
    }
    // CASO 2: User não logado -> NLG [cite: 254]
    else if (!u->logged_in) {
        strcpy(response, "RCP NLG\n");
        status = ERR_CHG_NOT_LOGGED;
    }
    // CASO 3: Password errada -> NOK [cite: 255]
    else if (strcmp(u->password, args->old_pass) != 0) {
        strcpy(response, "RCP NOK\n");
        status = ERR_CHG_WRONG_PASS;
    }
    else {
        strcpy(u->password, args->new_pass);
        strcpy(response, "RCP OK\n");
        status = NO_ERR;
    }
    // DAR OS RETURNS E OS UNLOCK LOGO TODO
    pthread_mutex_unlock(&state_lock);

    if (settings.verbose_mode && status == NO_ERR)
        printf("[TCP] Password changed for user %s\n", args->uid);

    // Enviar resposta TCP
    send_tcp_response(fd, response);

    return status;
}

// --- 4. HANDLER PRINCIPAL (TCP) ---
int handle_cps(int fd) {
    ChangePassArgs args;
    int status;

    // FASE 1: Parsing
    status = read_validate_cps(fd, &args);
    if (status != NO_ERR) {
        // Se falhar formato em TCP, mandamos ERR
        send_tcp_response(fd, "ERR\n");
        return status;
    }

    // FASE 2: Lógica
    return perform_cps_logic(fd, &args);
}