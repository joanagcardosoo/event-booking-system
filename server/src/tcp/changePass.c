#include "../../include/constants.h"
#include "../../include/prototypes.h"
#include "../../include/globals.h"

/**
 * @brief Reads and validates the arguments of the Change Password (CPS) TCP command.
 *
 * This function sequentially reads the UID, old password, and new password
 * from the TCP socket according to the CPS protocol specification.
 *
 * After reading, it validates:
 * - UID length and numeric format.
 * - Old password length and alphanumeric format.
 * - New password length and alphanumeric format.
 *
 * @param fd TCP socket file descriptor.
 * @param args Pointer to a ChangePassArgs structure to store parsed values.
 * @return 0 on success, or an error code (ERR_SOCKET_READ, ERR_PROTO_FORMAT).
 */
int read_validate_cps(int fd, ChangePassArgs *args) {
    // Ler UID (termina com espaço) // TODO USAR "STATUS"
    if (read_until(fd, args->uid, sizeof(args->uid), " ") <= 0) return ERR_SOCKET_READ;
    
    // Ler Old Password (termina com espaço)
    if (read_until(fd, args->old_pass, sizeof(args->old_pass), " ") <= 0) return ERR_SOCKET_READ;

    // Ler New Password (termina com \n ou espaço se houver lixo, mas assumimos \n limpo pelo read_until)
    // Nota: O protocolo diz que termina em \n 
    if (read_until(fd, args->new_pass, sizeof(args->new_pass), "\n") <= 0) return ERR_SOCKET_READ;

    if (strlen(args->uid) != UID_LENGTH || strspn(args->uid, NUMERIC) != UID_LENGTH) {
        if (settings.verbose_mode) printf("[CPS] Invalid UID format: %s\n", args->uid);
        return ERR_PROTO_FORMAT;
    }

    if (strlen(args->old_pass) != PASS_LENGTH ||
        strspn(args->old_pass, ALPHANUMERIC) != PASS_LENGTH) {
        return ERR_PROTO_FORMAT;
    }

    if (strlen(args->new_pass) != PASS_LENGTH ||
        strspn(args->new_pass, ALPHANUMERIC) != PASS_LENGTH) {
        return ERR_PROTO_FORMAT;
    }

    return 0;
}

/**
 * @brief Executes the Change Password business logic.
 *
 * This function checks the existence and login state of the user,
 * validates the old password, and updates it to the new password
 * if all protocol conditions are met.
 *
 * A protocol-compliant response ("RCP ...") is sent back to the client.
 *
 * @param fd TCP socket file descriptor.
 * @param args Pointer to a validated ChangePassArgs structure.
 * @return 0 on success, or a specific change-password error code.
 */
// --- 3. LÓGICA DE NEGÓCIO ---
int perform_cps_logic(int fd, ChangePassArgs *args) {
    char response[64];
    int status = NO_ERR;

    pthread_mutex_lock(&state_lock);

    User *u = db_find_user(args->uid);

    // CASO 1: User não existe 
    if (!u) {
        strcpy(response, "RCP NID\n");
        status = ERR_CHG_USER_NOT_FOUND;
    }
    // CASO 2: User não logado 
    else if (!u->logged_in) {
        strcpy(response, "RCP NLG\n");
        status = ERR_CHG_NOT_LOGGED;
    }
    // CASO 3: Password errada 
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

    send_tcp_response(fd, response);

    return status;
}

/**
 * @brief Main handler for the Change Password (CPS) TCP command.
 *
 * This function coordinates the CPS operation in two phases:
 * 1. Parsing and validation of protocol arguments.
 * 2. Execution of the change-password business logic.
 *
 * If parsing fails, a generic protocol error ("ERR") is sent.
 *
 * @param fd TCP socket file descriptor.
 * @return 0 on success, or an error code propagated from lower layers.
 */

int handle_cps(int fd) {
    ChangePassArgs args;
    int status;

    status = read_validate_cps(fd, &args);
    if (status != NO_ERR) {
        send_tcp_response(fd, "ERR\n");
        return status;
    }

    return perform_cps_logic(fd, &args);
}
