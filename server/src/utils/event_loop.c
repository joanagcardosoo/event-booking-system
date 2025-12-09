#include "../../include/constants.h"
#include "../../include/prototypes.h"
#include "../../include/globals.h"

/* Inicializa a lista de clientes */
static void init_client_list() {
    for (int i = 0; i < MAX_CLIENTS; i++) tcp_clients[i] = -1;
}

/* Adiciona um novo cliente TCP */
static void add_tcp_client(int fd) {
    for (int i = 0; i < MAX_CLIENTS; i++) {
        if (tcp_clients[i] == -1) {
            tcp_clients[i] = fd;
            return;
        }
    }
    perror("Máximo de clientes TCP atingido.\n"); //TODO
    close(fd);
}

/* Remove cliente */
static void remove_tcp_client(int fd) {
    for (int i = 0; i < MAX_CLIENTS; i++) {
        if (tcp_clients[i] == fd) {
            tcp_clients[i] = -1;
            close(fd);
            return;
        }
    }
}

void handle_udp_message() { // prototipo temporario
    return;
}
int handle_tcp_message(int fd) { // prototipo temporario
    return fd;
}

/* Loop principal */
void run_server_loop() {
    fd_set read_fds;
    int max_fd;

    init_client_list();

    while (1) {
        FD_ZERO(&read_fds);

        // adicionar TCP master
        FD_SET(tcp_master_socket_fd, &read_fds);
        max_fd = tcp_master_socket_fd;

        // adicionar UDP
        FD_SET(udp_socket_fd, &read_fds);
        if (udp_socket_fd > max_fd) max_fd = udp_socket_fd;

        // adicionar clientes TCP activos
        for (int i = 0; i < MAX_CLIENTS; i++) {
            int fd = tcp_clients[i];
            if (fd != -1) {
                FD_SET(fd, &read_fds);
                if (fd > max_fd) max_fd = fd;
            }
        }

        int activity = select(max_fd + 1, &read_fds, NULL, NULL, NULL);

        if (activity < 0 && errno != EINTR) {
            printf("Erro no select\n");
            perror("select");
            continue;
        }

        // ⚡ UDP mensagem recebida
        if (FD_ISSET(udp_socket_fd, &read_fds)) {
            printf("Mensagem UDP recebida\n");
            handle_udp_message();
        }

        // ⚡ Nova conexão TCP
        if (FD_ISSET(tcp_master_socket_fd, &read_fds)) {
            int new_fd = accept(tcp_master_socket_fd, NULL, NULL);
            printf("nova ligação TCP…\n");
            if (new_fd < 0) {
                perror("accept");
            } else {
                printf("Novo cliente TCP: fd=%d\n", new_fd);
                add_tcp_client(new_fd);
            }
        }

        // ⚡ Dados de clientes TCP activos
        for (int i = 0; i < MAX_CLIENTS; i++) {
            int fd = tcp_clients[i];
            printf("Checking TCP client fd=%d\n", fd);
            if (fd != -1 && FD_ISSET(fd, &read_fds)) {
                printf("Dados recebidos do cliente TCP: fd=%d\n", fd);
                if (handle_tcp_message(fd) < 0) {
                    printf("Cliente TCP desconectou-se: fd=%d\n", fd);
                    remove_tcp_client(fd);
                }
            }
        }
    }
}
/*
1. prepara lista de sockets
2. chama select()
3. select espera
4. acontece alguma coisa:
   - UDP recebeu mensagem
   - nova ligação TCP
   - dados de um cliente TCP
   - cliente TCP fechou ligação
5. trata do acontecimento
6. volta ao início
*/
