#include <string.h>
#include <stdio.h>
#include "../../include/constants.h"
#include "../../include/prototypes.h" // Onde estão os teus handlers (handle_lin, handle_cre...)

// Transforma string "LIN" em enum CMD_LIN
CommandCode get_server_command(const char *code_str) {
    if (strncmp(code_str, "LIN", 3) == 0) return CMD_LIN;
    if (strncmp(code_str, "LOU", 3) == 0) return CMD_LOU;
    if (strncmp(code_str, "UNR", 3) == 0) return CMD_UNR;
    if (strncmp(code_str, "LME", 3) == 0) return CMD_LME;
    if (strncmp(code_str, "LMR", 3) == 0) return CMD_LMR;
    
    if (strncmp(code_str, "CRE", 3) == 0) return CMD_CRE;
    if (strncmp(code_str, "CLS", 3) == 0) return CMD_CLS;
    if (strncmp(code_str, "LST", 3) == 0) return CMD_LST;
    if (strncmp(code_str, "SED", 3) == 0) return CMD_SED;
    if (strncmp(code_str, "RID", 3) == 0) return CMD_RID;
    if (strncmp(code_str, "CPS", 3) == 0) return CMD_CPS;

    return CMD_UNKNOWN;
}

// --- DISPATCHER UDP ---
// Recebe a mensagem completa (ex: "LIN 123456 pass")
void process_udp_request(int udp_fd, struct sockaddr_in *client_addr, socklen_t addr_len, char *buffer) {
    char code[4];
    
    // Lê apenas as primeiras 3 letras para saber o comando
    if (sscanf(buffer, "%3s", code) != 1) return;

    CommandCode cmd = get_server_command(code);

    switch (cmd) {
        case CMD_LIN: handle_lin(udp_fd, client_addr, addr_len, buffer); break;
        case CMD_LOU: handle_lou(udp_fd, client_addr, addr_len, buffer); break;
        case CMD_UNR: handle_unr(udp_fd, client_addr, addr_len, buffer); break;
        case CMD_LME: handle_lme(udp_fd, client_addr, addr_len, buffer); break;
        case CMD_LMR: handle_lmr(udp_fd, client_addr, addr_len, buffer); break;
        default:
            printf("Comando UDP desconhecido ou inválido: %s\n", code);
            // Enviar "ERR" se quiseres ser rigoroso
    }
}

// --- DISPATCHER TCP ---
// No TCP, lemos primeiro o comando (3 letras) e depois passamos o controlo
// para a função específica ler o resto do socket.
int process_tcp_request(int client_fd) {
    char code[4];
    // Lê as 3 primeiras letras + espaço (peek ou read normal)
    // O ideal aqui é ler o comando. O teu `read_until` é útil aqui!
    
    // Vamos supor que lês o token inicial:
    // ele aqui só lê os 3 primeiros caracteres do socket, nao esta a verificar se n veio um CREAA em vez de CRE, ns se é para verificar isto idk TODO
    if (read_until(client_fd, code, sizeof(code), " \n") == 0) return -1;


    CommandCode cmd = get_server_command(code);

    switch (cmd) {
        case CMD_CRE: return handle_cre(client_fd); 
        case CMD_CLS: return handle_cls(client_fd);
        case CMD_LST: return handle_lst(client_fd);
        case CMD_SED: return handle_sed(client_fd);
        case CMD_RID: return handle_rid(client_fd);
        case CMD_CPS: return handle_cps(client_fd);
        default:
            printf("Comando TCP desconhecido: %s\n", code);
            return -1; // Fecha a conexão
    }
}


// --- STUBS (Funções vazias para compilar) ---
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


/*
void handle_lin(int fd, struct sockaddr_in *addr, socklen_t len, char *buffer) {
    (void)fd; (void)addr; (void)len; (void)buffer;
    printf("TODO: Implementar Login\n");
    // only send to client the message "OK" for testing
    printf("Sending OK response to client: fd %d\n", fd);
    send(fd, "OK", 2, 0);

}*/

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

int handle_cre(int fd) {

    printf("[TCP] CREATE recebido\n");

    // resposta mínima só para testar
    send_tcp_response(fd, "RCR OK\n");

    return 0;
}

int handle_cls(int fd) { (void)fd; printf("TODO: Close\n"); return 0; }
int handle_lst(int fd) { (void)fd; printf("TODO: List\n"); return 0; }
int handle_sed(int fd) { (void)fd; printf("TODO: Show Data\n"); return 0; }
int handle_rid(int fd) { (void)fd; printf("TODO: Reserve\n"); return 0; }
int handle_cps(int fd) { (void)fd; printf("TODO: Change Pass\n"); return 0; }