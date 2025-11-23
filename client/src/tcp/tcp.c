#include "../../include/constants.h"
#include "../../include/prototypes.h"
#include "../../include/globals.h"

int connect_to_server(const char *server_ip, int server_port) {
    int fd;
    struct sockaddr_in server_addr;
    int convert_status;

    // Criação do socket TCP
    //    AF_INET: Família de endereços (IPv4)
    //    SOCK_STREAM: Tipo de socket (Stream, para TCP)
    fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0)  return ERR_TCP_SOCKET_CREATION;


    // Configuração do endereço do servidor
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(server_port); 
    convert_status = inet_pton(AF_INET, server_ip, &server_addr.sin_addr);
    if (convert_status == 0) {
        // Se a string não é um IP válido retorna 0
        close(fd);
        return ERR_TCP_INVALID_IP;
    } 
    else if (convert_status == -1) {
        // Em caso de outro erro do inet_pton
        close(fd);
        return ERR_TCP_INET_PTON;
    }

    // HANDSHAKE TCP
    // Conexão ao servidor
    // // O programa vai PARAR aqui até o servidor responder ou dar timeout. (deviamos fazer handling de tempo como no udp? TODO)
    if (connect(fd, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        close(fd);
        return ERR_TCP_CONNECTION;
    }

    // JÁ ESTAMOS CONECTADOS AO SERVIDOR
    printf("Conectado ao servidor TCP %s:%d\n", server_ip, server_port);

    //int socket_fd = 0;
    // return socket_fd;
    return fd; 
}