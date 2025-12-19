#include "../../include/constants.h"
#include "../../include/prototypes.h"
#include "../../include/globals.h"

/**
 * @brief Handles the parsing and execution of the 'login' command.
 *
 * This function extracts the User ID (UID) and password from the input string.
 * If the format is valid, it proceeds to the core login logic.
 *
 * @param input The full command string entered by the user.
 * @return 0 on success, or an error code from the parser.
 */
int handle_login(const char *input) {
    char uid[UID_LENGTH + 1];
    char password[PASS_LENGTH + 1];
    int status;

    if (LOGGED_IN) return ERR_ALREADY_LOGGED_IN;

    // Parse input to extract UID and password
    status = parse_login(input, uid, password); // TODO VERIFICAR SE ELE  N ESTÁ JA LOGGED IN
    if (status) return status;

    return login(uid, password);
}

/**
 * @brief Performs the login operation by communicating with the server via UDP.
 *
 * This function formats the login request, sends it to the Event Server, 
 * and processes the response. If successful (OK or REG), it updates the 
 * global session variables (UID, PASSWORD, LOGGED_IN).
 *
 * @param uid The user identifier.
 * @param password The user password.
 * @return 0 on success, or an error code (ERR_UNKNOWN_SERVER_REPLY, etc.).
 */
int login(const char *uid, const char *password) {
    char udp_message[21]; // 21 = "LIN " + UID + " " + password + "\n" + "\0" // TODO METER ESTAS COISAS COMO CONSTANTES
    char udp_response[NET_BUFFER_SIZE]; // TODOS METER TAMANHO DA RESPOSTA DO SERVER
    int status;
    char resp[4]; // Para "OK", "REG", "NOK"

    // Prepare "LIN UID password" request
    snprintf(udp_message, sizeof(udp_message), "LIN %s %s\n", uid, password);

    // Send UDP message to Event Server (ES)
    status = send_udp_message(ESIP, ESPORT, udp_message, udp_response, sizeof(udp_response));
    if (status) return status;

    // Parse server response header
    if (sscanf(udp_response, "RLI %3s", resp) != 1) 
        return ERR_UNKNOWN_SERVER_REPLY;

    // Handle response status
    if (strcmp(resp, "OK") == 0) {
        printf("Successful login.\n"); // TODO criar um messages.c e meter todas as mensagens lá,
        // ou mesmo um messages.h com defines de strings
        strcpy(UID, uid);
        strcpy(PASSWORD, password);
        LOGGED_IN = TRUE;
    } 
    else if (strcmp(resp, "REG") == 0) {
        printf("New user registered and logged in.\n");
        strcpy(UID, uid);
        strcpy(PASSWORD, password);
        LOGGED_IN = TRUE;
    } 
    else if (strcmp(resp, "NOK") == 0)
        printf("Incorrect password.\n");
        // isto é WRONG PASSWORD TODO, meter no errors. ATÉ POSSO VERIFICAR ESTE ERRO NO MEU PROPRIO CLIENT GUARDANDO AS CREDENCIAIS EM QUE ESTOU LOGADO TODO
    else 
        return ERR_UNKNOWN_SERVER_REPLY;

    return 0;
}