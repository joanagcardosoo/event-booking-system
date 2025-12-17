#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <sys/socket.h> //TODO TIRAR ISTO DAQUI
#include <netinet/in.h>
#include <pthread.h>

#include "../../include/constants.h"
#include "../../include/prototypes.h"
#include "../../include/globals.h"

// Mutex ESTÁTICO (só visível neste ficheiro) para proteger a escrita UDP
static pthread_mutex_t udp_write_mutex = PTHREAD_MUTEX_INITIALIZER;


void send_udp_response(int udp_socket, struct sockaddr_in *client_addr, socklen_t addr_len, const char *message) {
    // AQUI SIM, precisamos de mutex porque o udp_socket é PARTILHADO
    pthread_mutex_lock(&udp_write_mutex);
    
    if (sendto(udp_socket, message, strlen(message), 0, (struct sockaddr *)client_addr, addr_len) < 0)
        perror("[UDP] Failed to send response");
    else if (settings.verbose_mode) 
        printf("[UDP Sent] %s", message);
    
    pthread_mutex_unlock(&udp_write_mutex);
}

// --- DISPATCHER UDP ---
// Recebe a mensagem completa (ex: "LIN 123456 pass")
void process_udp_request(int udp_fd, struct sockaddr_in *client_addr, socklen_t addr_len, char *buffer) {
    char code[4];
    
    // Lê apenas as primeiras 3 letras para saber o comando
    //if (sscanf(buffer, "%3s", code) != 1) return; // TODO VERIFICAR SE ELE LÊ BEM AS COISAS
    // todo mudei pra isto, foi o chat, TODO VER SE ESTA BEM

    // 1. Parsing mais robusto que o sscanf
    // Queremos ler 3 chars e garantir que são seguidos de espaço ou \0 ou \n
    if (strlen(buffer) < 3) {
        send_udp_response(udp_fd, client_addr, addr_len, "ERR\n");
        return;
    }

    // Copiar os 3 primeiros
    strncpy(code, buffer, 3);
    code[3] = '\0';

    // Verificar se o 4º caracter é separador (evita confundir LINUX com LIN)
    char fourth = buffer[3];
    if (fourth != ' ' && fourth != '\0' && fourth != '\n' && fourth != '\r') {
        printf("[UDP] Comando inválido recebido: %s\n", code);
        send_udp_response(udp_fd, client_addr, addr_len, "ERR\n");
        return;
    }





    CommandCode cmd = get_udp_command(code);

    switch (cmd) {
        case CMD_LIN: handle_lin(udp_fd, client_addr, addr_len, buffer); break;
        case CMD_LOU: handle_lou(udp_fd, client_addr, addr_len, buffer); break;
        case CMD_UNR: handle_unr(udp_fd, client_addr, addr_len, buffer); break;
        case CMD_LME: handle_lme(udp_fd, client_addr, addr_len, buffer); break;
        case CMD_LMR: handle_lmr(udp_fd, client_addr, addr_len, buffer); break;
        default:
            if (settings.verbose_mode)
                printf("[UDP] Comando desconhecido: %s\n", code);
            
            // Resposta obrigatória para o cliente não ficar pendurado
            send_udp_response(udp_fd, client_addr, addr_len, "ERR\n");
    }
}

CommandCode get_udp_command(const char *code_str) {
    if (strcmp(code_str, "LIN") == 0) return CMD_LIN;
    if (strcmp(code_str, "LOU") == 0) return CMD_LOU;
    if (strcmp(code_str, "UNR") == 0) return CMD_UNR;
    if (strcmp(code_str, "LME") == 0) return CMD_LME;
    if (strcmp(code_str, "LMR") == 0) return CMD_LMR;
    return CMD_UNKNOWN;
}


// --- STUBS (Funções vazias para compilar) --- //TODO TIRAR DAQUI
// Quando implementares a lógica real, apagas isto daqui e escreves a sério.

void handle_lin(int udp_fd, struct sockaddr_in *addr, socklen_t len, char *buffer){
    (void)buffer;

    printf("Sending RLI OK to client\n");

    send_udp_response(
        udp_fd,
        addr,
        len,
        "RLI OK\n"
    );
}

void handle_lou(int fd, struct sockaddr_in *addr, socklen_t len, char *buffer) {
    (void)fd; (void)addr; (void)len; (void)buffer;
    printf("TODO: Implementar Logout\n");
}
void handle_unr(int fd, struct sockaddr_in *addr, socklen_t len, char *buffer) {
    (void)fd; (void)addr; (void)len; (void)buffer;
    printf("TODO: Implementar Unregister\n");
}
void handle_lme(int fd, struct sockaddr_in *addr, socklen_t len, char *buffer) {
    (void)fd; (void)addr; (void)len; (void)buffer;
    printf("TODO: Implementar List My Events\n");
}
void handle_lmr(int fd, struct sockaddr_in *addr, socklen_t len, char *buffer) {
    (void)fd; (void)addr; (void)len; (void)buffer;
    printf("TODO: Implementar List My Reservations\n");
}