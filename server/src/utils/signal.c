#include "../../include/constants.h"
#include "../../include/prototypes.h"
#include "../../include/globals.h"

#include "../../include/state.h"

void handle_sig(int sig) {
    printf("\nSignal %d (%s) received. Exiting...\n", sig, strsignal(sig));
    
    save_state(); // TODO METER COMMENT
    
    // Fechar sockets de clientes TCP
    for (int i = 0; i < MAX_CLIENTS; i++) {
        if (tcp_clients[i] != -1) {
            close(tcp_clients[i]);
            tcp_clients[i] = -1;
        }
    }

    // Fechar master TCP
    if (tcp_master_socket_fd != -1) {
        close(tcp_master_socket_fd);
        tcp_master_socket_fd = -1;
    }

    // Fechar UDP
    if (udp_socket_fd != -1) {
        close(udp_socket_fd);
        udp_socket_fd = -1;
    }

    exit(0);
}