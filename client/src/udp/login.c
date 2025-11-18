#include "../../include/constants.h"
#include "../../include/prototypes.h"
#include "../../include/globals.h"

int handle_login(const char *input) {
    char uid[UID_LENGTH + 1];
    char password[PASS_LENGTH + 1];
    int status;

    // Parse input to extract UID and password
    status = parse_login(input, uid, password);
    if (status) return status;

    return login(uid, password);
}

int login(const char *uid, const char *password) {
    char udp_message[21]; // 21 = "LIN " + UID + " " + password + "\n" + "\0" // TODO METER ESTAS COISAS COMO CONSTANTES
    char udp_response[128]; // TODOS METER TAMANHO DA RESPOSTA DO SERVER
    int status;
    char resp[4];

    // Formata a mensagem "LIN UID password" 
    snprintf(udp_message, sizeof(udp_message), "LIN %s %s\n", uid, password);

    // Envia a mensagem para o ES
    status = send_udp_message(ESIP, ESPORT, udp_message, udp_response, sizeof(udp_response));
    if (status) return status;

    // Processa a resposta do servidor
    if (sscanf(udp_response, "RLI %3s", resp) != 1) 
        return ERR_UNKNOWN_SERVER_REPLY;

    // Reage à resposta do servidor
    login_response(resp, uid, password);

    return 0;
}

// TODO posso só apagar esta funcao e meter o conteudo dela na funcao login?
// tenho é q ser consistente entre os vários ficheiros
void login_response(const char *resp, const char *uid, const char *password) {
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
        printf("Incorrect login attempt.\n");
}