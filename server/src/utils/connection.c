#include "../../include/constants.h"
#include "../../include/prototypes.h"
#include "../../include/globals.h"

int setup_server(int port) {
    if (setup_tcp(port) < 0) {
        // TODO: lidar com erros 
        return -1;
    }

    if (setup_udp(port) < 0) {
        // TODO: lidar com erros 
        return -1;
    }
    return 0;
}

int setup_tcp(int port) {
    struct sockaddr_in server_addr;
    int opt = 1;

    tcp_master_socket_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (tcp_master_socket_fd < 0) {
        perror("socket");
        return -1;
    }

    // Reusar porta imediatamente
    if (setsockopt(tcp_master_socket_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0) {
        perror("setsockopt");
        close(tcp_master_socket_fd);
        return -1;
    }

    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = htonl(INADDR_ANY);
    server_addr.sin_port = htons(port);

    if (bind(tcp_master_socket_fd, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        perror("bind");
        close(tcp_master_socket_fd);
        return -1;
    }

    if (listen(tcp_master_socket_fd, 5) < 0) {
        perror("listen");
        close(tcp_master_socket_fd);
        return -1;
    }

    printf("TCP Master à escuta na porta %d… (fd=%d)\n", port, tcp_master_socket_fd);

    return 0;
}

int setup_udp(int port) {
    struct sockaddr_in server_addr;

    udp_socket_fd = socket(AF_INET, SOCK_DGRAM, 0);
    if (udp_socket_fd < 0) {
        perror("UDP socket");
        return -1;
    }

    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = htonl(INADDR_ANY);
    server_addr.sin_port = htons(port);

    if (bind(udp_socket_fd, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        perror("UDP bind");
        close(udp_socket_fd);
        return -1;
    }

    printf("UDP Server à escuta na porta %d… (fd=%d)\n", port, udp_socket_fd);

    return 0;
}
