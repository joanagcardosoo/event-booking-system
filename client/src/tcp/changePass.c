#include "../../include/constants.h"
#include "../../include/prototypes.h"
#include "../../include/globals.h"

int handle_changePass(const char *input) {
    char old_pass[PASS_LENGTH + 1];
    char new_pass[PASS_LENGTH + 1];
    int status;

    status = parse_changePass(input, old_pass, new_pass);
    if (status != 0) return status;

    return changePass(old_pass, new_pass);
}

int changePass(const char *old_pass, const char *new_pass) {
    int fd;
    int status;
    // char response[TCP_CHUNK_SIZE]; TODO VER SE QUERO USAR ESTE METODO OU O DO TOKEN MAS SER CONSISTENTE, usei este em todo o outro lado
    char request[TCP_CHUNK_SIZE];
    const char *delimiters = " \n";
    char token[128];

    if (!LOGGED_IN) return ERR_NOT_LOGGED_IN;

    if (strcmp(old_pass, PASSWORD)) return ERR_WRONG_PASSWORD;
    
    status = connect_to_server(ESIP, ESPORT, &fd);
    if (status) return status;

    // Enviar Pedido: "CPS UID old_pass new_pass\n"
    snprintf(request, sizeof(request), "CPS %s %s %s\n", UID, old_pass, new_pass);

    status = send_tcp_bytes(fd, request, strlen(request));
    if (status) {
        close(fd); 
        return status;
    }

    // Ler Cabeçalho: "RCP status" // TODO VER SE QUERO LER A RESPOSTA TODA OU SO O CABEÇALHO, SER CONSISTENTE COM O CREATE E O SHOW
    if ((status = read_until(fd, token, sizeof(token), delimiters))) {close(fd); return status;}
    if (strcmp(token, "RCP") != 0) {close(fd); return ERR_UNKNOWN_SERVER_REPLY;}

    if ((status = read_until(fd, token, sizeof(token), delimiters))) {close(fd); return status;}
    
    close(fd);

    // Tratamento de Status
    if (strcmp(token, "OK") == 0) {
        printf("Password changed successfully.\n");
        strcpy(PASSWORD, new_pass); 
        return 0;
    }
    else if (strcmp(token, "NOK") == 0) return ERR_WRONG_PASSWORD; // Senha antiga errada
    else if (strcmp(token, "NLG") == 0) return ERR_NOT_LOGGED_IN;
    else if (strcmp(token, "NID") == 0) return ERR_UNKNOWN_UID; 
    else return ERR_UNKNOWN_SERVER_REPLY;
}