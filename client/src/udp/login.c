#include "../../include/constants.h"
#include "../../include/prototypes.h"
#include "../../include/globals.h"

int login(const char *input) {
    char uid[UID_LENGTH + 1];
    char password[PASS_LENGTH + 1];
    char udp_message[21]; // 21 = "LIN " + UID + " " + password + "\n" + "\0" // TODO METER ESTAS COISAS COMO CONSTANTES
    char udp_response[128]; // TODOS METER TAMANHO DA RESPOSTA DO SERVER
    int status;
    char resp[4];

    // Parse input to extract UID and password
    status = parse_login(input, uid, password);
    if (status) return status;
    
    // Formata a mensagem "LIN UID password" 
    snprintf(udp_message, sizeof(udp_message), "LIN %s %s\n", uid, password);

    // Envia a mensagem para o ES
    status = send_udp_message(ESIP, ESPORT, udp_message, udp_response, sizeof(udp_response));
    if (status) return status;

    // Processa a resposta do servidor
    sscanf(udp_response, "RLI %3s", resp);

    // Reage à resposta do servidor
    login_response(resp, uid, password);

    return 0;
}

void login_response(const char *resp, const char *uid, const char *password) {
    if (strcmp(resp, "OK") == 0) {
        printf("Successful login.\n");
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
    else if (strcmp(resp, "NOK") == 0) {
        printf("Incorrect login attempt.\n");
    }
}