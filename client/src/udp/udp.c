#include "../../include/constants.h"
#include "../../include/prototypes.h"
#include "../../include/globals.h"

/**
 * @brief Generic function to send a UDP message and receive a response.
 *
 * Handles the creation of a temporary UDP socket, sets a reception timeout 
 * using setsockopt, and manages the transmission of data. If a response buffer 
 * is provided, it waits for the server's reply.
 *
 * @param server_ip Target server's IP address.
 * @param server_port Target server's port.
 * @param message The protocol message to be sent.
 * @param response Buffer to store the server's reply.
 * @param response_size Maximum capacity of the response buffer.
 * @return 0 on success, or a specific UDP error code (e.g., ERR_UDP_RESPONSE_TIMEOUT).
 */
int send_udp_message(const char *server_ip, int server_port, const char *message, char *response, int response_size) {
    int fd;
    struct sockaddr_in server_addr;
    socklen_t addr_len;
    int convert_status;
    ssize_t recv_len;
    struct timeval timeout;

    // UDP socket creation
    // AF_INET: IPv4 address family
    // SOCK_DGRAM: Datagram-based socket for UDP protocol
    fd = socket(AF_INET, SOCK_DGRAM, 0);
    if (fd < 0) return ERR_UDP_SOCKET_CREATION;

    // Configure reception timeout
    // Prevents the client from blocking indefinitely if the server is unreachable
    timeout.tv_sec = TV_SEC;
    timeout.tv_usec = TV_USEC;
    if (setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout)) < 0) {
        close(fd);
        return ERR_UDP_SOCKET_OPTIONS;
    }

    // Server address configuration
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(server_port);
    
    // Convert IP string to network byte order
    convert_status = inet_pton(AF_INET, server_ip, &server_addr.sin_addr);
    if (convert_status == 0) {
        // Provided string is not a valid IPv4 address
        close(fd);
        return ERR_UDP_INVALID_IP;
    } 
    else if (convert_status == -1) {
        // Generic error during IP conversion
        close(fd);
        return ERR_UDP_INET_PTON;
    }
    addr_len = sizeof(server_addr);

    // Send the message to the server
    if (sendto(fd, message, strlen(message), 0, (const struct sockaddr *)&server_addr, addr_len) < 0) {
          close(fd);
          return ERR_UDP_SENDTO;
    }

    // Wait for and receive the server's response
    if (response != NULL && response_size > 0) {
        recv_len = recvfrom(fd, response, response_size - 1, 0, (struct sockaddr *)&server_addr, &addr_len);
        if (recv_len < 0) {
            if (errno == EAGAIN || errno == EWOULDBLOCK) {
                // Reception timed out after the defined interval
                close(fd);
                return ERR_UDP_RESPONSE_TIMEOUT;
            } else {
                // Other generic error during data reception
                close(fd);
                return ERR_UDP_RECVFROM;
            }
        }
        // Ensure the received buffer is null-terminated
        response[recv_len] = '\0';
    }

    close(fd);
    return 0;
}