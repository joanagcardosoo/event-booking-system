#include "../../include/constants.h"
#include "../../include/prototypes.h"
#include "../../include/globals.h"

int handle_reserve(const char *input) {
    char eid[EID_LENGTH + 1];
    int seats;
    int status;

    status = parse_reserve(input, eid, &seats);
    if (status != 0) return status;

    return reserve_event(eid, seats);
}

int reserve_event(const char *eid, int seats) {
    int fd;
    int status;
    // char response[MAX_TCP_RESPONSE_SIZE]; TODO VER SE QUERO USAR ESTE METODO OU O DO TOKEN MAS SER CONSISTENTE
    char request[MAX_TCP_MESSAGE_SIZE];
    const char *delimiters = " \n";
    char token[128];

    // Verificar Login
    if (!LOGGED_IN) return ERR_NOT_LOGGED_IN;

    // Conectar
    status = connect_to_server(ESIP, ESPORT, &fd);
    if (status) return status;

    // Enviar Pedido: "RID UID pass EID seats\n"
    snprintf(request, sizeof(request), "RID %s %s %s %d\n", UID, PASSWORD, eid, seats);

    status = send_tcp_bytes(fd, request, strlen(request));
    if (status) {
        close(fd); 
        return status;
    }

    // 4. Ler Cabeçalho: "RRI status" TODO VER SE QUERO LER A RESPOSTA TODA OU SO O CABEÇALHO, SER CONSISTENTE COM O CREATE E O SHOW
    if ((status = read_until(fd, token, sizeof(token), delimiters))) {close(fd); return status;}
    if (strcmp(token, "RRI") != 0) {close(fd); return ERR_UNKNOWN_SERVER_REPLY;}

    if ((status = read_until(fd, token, sizeof(token), delimiters))) {close(fd); return status;}

    // Tratamento de Status 
    if (strcmp(token, "ACC") == 0) {
        printf("Reservation completed successfully.\n");
        close(fd);
        return 0; // TODO METER ISTO NO ELSE LA DE BAIXO
    }
    else if (strcmp(token, "REJ") == 0) {
        // Se for REJ, temos de ler o número de lugares disponíveis
        char available[10]; // TODO aqui eu n vou querer 10 chars ,ver qt quero, acho que é 4 mas hei de ter uma constante para isso
        if (read_until(fd, available, sizeof(available), delimiters) == 0) {
            printf("Reservation rejected. Only %s seats available.\n", available);
        } else {
            printf("Reservation rejected (Server didn't say how many seats left).\n");
        }
        close(fd);
        return 0; // Não é erro de sistema, é lógica de negócio
    }
    else { // TODO ESTE TODO ABAIXO N DÁ PQ SO AQUI É Q ELE USA 1 ARG A MAIS E N NOS OUTROS FILES
        close(fd); // TODO ISTO E UMA BOA MANEIRA DE FZR PRA N TER Q TAR SEMPRE A DAR CLOSE FD, FZR ISTO NOS OUTROS FILES
        // Mapear restantes erros
        if (strcmp(token, "NOK") == 0) return ERR_UNKNOWN_EVENT; // EID não existe/inativo TODO VERIFICAR OQ SIGNIFICA INATIVO E ESCREVER O ERRO CONSOANTE ISSO
        if (strcmp(token, "NLG") == 0) return ERR_NOT_LOGGED_IN;
        if (strcmp(token, "WRP") == 0) return ERR_WRONG_PASSWORD;
        if (strcmp(token, "CLS") == 0) return ERR_EVENT_ALREADY_CLOSED;
        if (strcmp(token, "SLD") == 0) return ERR_SOLD_OUT;
        if (strcmp(token, "PST") == 0) return ERR_PAST_EVENT;
        
        return ERR_UNKNOWN_SERVER_REPLY;
    }
}