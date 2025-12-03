#include "../include/constants.h"
#include "../include/prototypes.h"


int init_tcp_master(int port) {
    int server_fd, client_fd;
    struct sockaddr_in server_addr, client_addr;
    socklen_t client_len = sizeof(client_addr);
    int opt = 1;

    server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd < 0) return -1; // error por lidar TODO

    // PERMITE reusar a porta imediatamente
    if (setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0) {
        close(server_fd);
        // error por lidar TODO
        return -1;
    }

    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(port);

    if (bind(server_fd, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        // error por lidar TODO
        close(server_fd);
        return -1;
    }

    if (listen(server_fd, 5) < 0) {
        close(server_fd);
        return -1;
    }

    printf("TCP Master à escuta na porta %d...\n", port);//ate aqui ja esta no connection.c, ainda n pus a parte do accept

    client_fd = accept(server_fd, (struct sockaddr *)&client_addr, &client_len);
    if (client_fd < 0) {
        close(server_fd);
        // error por lidar TODO
        return -1;
    }

    printf("Cliente TCP conectado!\n");

    close(server_fd);

    return client_fd;
}
