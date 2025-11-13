#include "../../include/constants.h"
#include "../../include/prototypes.h"


int send_udp_message(const char *server_ip, int port, const char *message, char *response, int response_size) {
    int fd;
    struct sockaddr_in server_addr;
    socklen_t addr_len;
    int convert_status;
    ssize_t recv_len;
    struct timeval timeout;

    // Criação do socket UDP
    //    AF_INET: Família de endereços (IPv4)
    //    SOCK_DGRAM: Tipo de socket (Datagrama, para UDP)
    fd = socket(AF_INET, SOCK_DGRAM, 0);
    if (fd < 0) {
        perror("Error creating UDP socket");
        return -1;
    }

    // Configuração do tempo de timeout para recepção
    timeout.tv_sec = 5;
    timeout.tv_usec = 0;
    if (setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout)) < 0) {
        perror("Error setting socket timeout");
        close(fd);
        return -1;
    }

    // Configuração do endereço do servidor
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(port);
    convert_status = inet_pton(AF_INET, server_ip, &server_addr.sin_addr);
    if (convert_status == 0) {
        // Se a string não é um IP válido retorna 0
        fprintf(stderr, "Error: The address '%s' is not a valid IP.\n", server_ip);
        close(fd);
        return -1;
    } 
    else if (convert_status == -1) {
        // Em caso de outro erro do inet_pton
        perror("Error related to inet_pton conversion");
        close(fd);
        return -1;
    }
    addr_len = sizeof(server_addr);

    // Envio da mensagem para o servidor
    if (sendto(fd, message, strlen(message), 0, (const struct sockaddr *)&server_addr, addr_len) < 0) {
          perror("Error sending UDP message");
          close(fd);
          return -1;
    }

    // Recepção da resposta do servidor
    if (response != NULL && response_size > 0) { // Caso não apanhe este if, nao queremos resposta, nao sei se queremos manter TODO
        recv_len = recvfrom(fd, response, response_size - 1, 0, (struct sockaddr *)&server_addr, &addr_len);
        if (recv_len < 0) {
            if (errno == EAGAIN || errno == EWOULDBLOCK) {
                // Caso dê timeout
                fprintf(stderr, "Error: Timeout reached while receiving UDP response\n");
            } else {
                // Outro erro qualquer a receber resposta
                perror("Error receiving UDP response");
            }
            close(fd);
            return -1;
        }
        // Adiciona o terminador de string
        response[recv_len] = '\0';
    }

    close(fd);
    return 0;
}