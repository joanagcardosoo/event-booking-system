#include "../../include/constants.h"
#include "../../include/prototypes.h"
#include "../../include/globals.h"

// TODO talvez mudar nome da func para send_udp_sck

/**
 * @brief Generic function to send a UDP message and receive a response.
 *
 * This function creates a UDP socket, sets a reception timeout, and handles
 * the transmission of a message to a specific server. It waits for a response
 * unless the response buffer is NULL.
 *
 * @param server_ip The target server's IP address string.
 * @param server_port The target server's port number.
 * @param message The null-terminated string to be sent.
 * @param response Pointer to the buffer where the server's reply will be stored.
 * @param response_size The maximum size of the response buffer.
 * @return 0 on success, or a specific UDP error code (timeout, socket creation, etc.).
 */
int send_udp_message(const char *server_ip, int server_port, const char *message, char *response, int response_size) {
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
    if (fd < 0) return ERR_UDP_SOCKET_CREATION;

    // Configuração do tempo de timeout para recepção
    timeout.tv_sec = TV_SEC;
    timeout.tv_usec = TV_USEC;
    if (setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout)) < 0) {
        close(fd);
        return ERR_UDP_SOCKET_OPTIONS;
    }

    // Configuração do endereço do servidor
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(server_port);
    convert_status = inet_pton(AF_INET, server_ip, &server_addr.sin_addr);
    if (convert_status == 0) {
        // Se a string não é um IP válido retorna 0
        close(fd);
        return ERR_UDP_INVALID_IP;
    } 
    else if (convert_status == -1) {
        // Em caso de outro erro do inet_pton
        close(fd);
        return ERR_UDP_INET_PTON;
    }
    addr_len = sizeof(server_addr);

    // Envio da mensagem para o servidor
    if (sendto(fd, message, strlen(message), 0, (const struct sockaddr *)&server_addr, addr_len) < 0) {
          close(fd);
          return ERR_UDP_SENDTO;
    }

    // Recepção da resposta do servidor
    if (response != NULL && response_size > 0) { // Caso não apanhe este if, nao queremos resposta, nao sei se queremos manter TODO
        recv_len = recvfrom(fd, response, response_size - 1, 0, (struct sockaddr *)&server_addr, &addr_len);
        if (recv_len < 0) {
            if (errno == EAGAIN || errno == EWOULDBLOCK) {
                // Caso dê timeout
                close(fd);
                return ERR_UDP_RESPONSE_TIMEOUT;
            } else {
                // Outro erro qualquer a receber resposta
                close(fd);
                return ERR_UDP_RECVFROM;
            }
        }
        // Adiciona o terminador de string
        response[recv_len] = '\0';
    }

    close(fd);
    return 0;
}