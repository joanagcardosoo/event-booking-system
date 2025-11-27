#include "../../include/constants.h"
#include "../../include/prototypes.h"
#include "../../include/globals.h"

int connect_to_server(const char *server_ip, int server_port, int *fd_out) {
    int fd;
    struct sockaddr_in server_addr;
    int convert_status;

    // Criação do socket TCP
    //    AF_INET: Família de endereços (IPv4)
    //    SOCK_STREAM: Tipo de socket (Stream, para TCP)
    fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0) return ERR_TCP_SOCKET_CREATION;

    // TODO ver se queremos fzr  o timeout, NAO É NECESSARIO SEGUNDO O BRANQUINHO, É OK USAR MAS N E OBRIGATORIO E A CONECXAO DEVE SE FECHAR SE FOR PERDIDA
    /*    // Configuração do tempo de timeout para recepção
    timeout.tv_sec = TV_SEC;
    timeout.tv_usec = TV_USEC;
    if (setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout)) < 0) {
        close(fd);
        return ERR_TCP_SOCKET_OPTIONS;
    }*/
    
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

    *fd_out = fd;

    return 0; 
}

// TODO mudar o nome de message pra socket ????
int send_tcp_message(int fd, const char *message) {
    size_t total_written = 0;
    size_t message_length = strlen(message);

    while (total_written < message_length) {
        ssize_t bytes_written = write(fd, message + total_written, message_length - total_written);
        
        if (bytes_written < 0) return ERR_TCP_WRITE;
        
        total_written += bytes_written;
    }
    return 0;
}

// Esta função serve para TUDO (texto e binário) SERA QUE DEVIAMOS USAR SÓ ESTA? TODO
int send_tcp_bytes(int fd, const char *buffer, size_t len) {
    size_t total_written = 0;

    while (total_written < len) {
        ssize_t bytes_written = write(fd, buffer + total_written, len - total_written);
        
        if (bytes_written < 0) return ERR_TCP_WRITE;
        
        total_written += bytes_written;
    }
    return 0;
}

int read_tcp_socket(int fd, char *buffer, size_t size) {
    size_t bytes_read = 0;
    memset(buffer, 0, size);

    while (bytes_read < size - 1) {
        
        char c;
        ssize_t res = read(fd, &c, 1);

        if (res == 0) break; // EOF, nao leu o numero de bytes necessarios, quero fazer disto um erro  ? TODO

        if (res < 0) return ERR_TCP_READ;

        // Guarda o byte no buffer
        buffer[bytes_read] = c;
        bytes_read++;

        if (c == '\n') break;
    }

    buffer[bytes_read] = '\0';
    return 0;
}