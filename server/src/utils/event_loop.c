#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
#include <sys/select.h>
#include <unistd.h> 

#include "../../include/constants.h"
#include "../../include/prototypes.h"
#include "../../include/globals.h"

void run_server_loop() {
    // 1. Inicializar Sets (Só Master e UDP)
    FD_ZERO(&settings.read_fds);
    FD_SET(settings.udp_socket, &settings.read_fds);
    FD_SET(settings.tcp_socket, &settings.read_fds);

    // Max FD inicial
    settings.max_fd = (settings.udp_socket > settings.tcp_socket) ? settings.udp_socket : settings.tcp_socket;

    printf("[Loop] Server running in Transactional Mode (Accept -> Process -> Close).\n");

    while (1) {
        settings.temp_fds = settings.read_fds;

        // O Select bloqueia aqui.
        // Só acorda se houver DADOS UDP ou NOVA CONEXÃO TCP.
        int activity = select(settings.max_fd + 1, &settings.temp_fds, NULL, NULL, NULL);

        if (activity < 0 && errno != EINTR) {
            perror("select error");
            continue;
        }

        // --- CASO 1: MENSAGEM UDP ---
        if (FD_ISSET(settings.udp_socket, &settings.temp_fds)) {
            char buffer[MAX_UDP_BUFFER];
            struct sockaddr_in client_addr;
            socklen_t addr_len = sizeof(client_addr);

            ssize_t n = recvfrom(settings.udp_socket, buffer, sizeof(buffer)-1, 0, 
                                (struct sockaddr *)&client_addr, &addr_len);
            
            if (n > 0) {
                buffer[n] = '\0';
                push_task(JOB_UDP, -1, buffer, client_addr);
            }
        }

        // --- CASO 2: NOVA CONEXÃO TCP (Master) ---
        if (FD_ISSET(settings.tcp_socket, &settings.temp_fds)) {
            struct sockaddr_in client_addr;
            socklen_t addr_len = sizeof(client_addr);
            
            int new_fd = accept(settings.tcp_socket, (struct sockaddr *)&client_addr, &addr_len);
            
            if (new_fd >= 0) {
                if (settings.verbose_mode) printf("[Main] Accepted TCP Client: %d\n", new_fd);
                
                // Manda o socket DIRETAMENTE para a thread.
                // NÃO adicionamos ao FD_SET. A thread vai tratar e fechar.
                push_task(JOB_TCP, new_fd, NULL, (struct sockaddr_in){0});
                
            } else {
                perror("accept error");
            }
        }
    }
}