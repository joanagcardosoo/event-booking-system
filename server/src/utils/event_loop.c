#include "../../include/constants.h"
#include "../../include/prototypes.h"
#include "../../include/globals.h"

void run_server_loop() { // TODO NAO SEI SE VALE A PENA TER ISTO NUM FICHEIRO SEPARADO POSSO SO METER NO MAIN
    // 1. Inicializar Sets (Só Master e UDP)
    FD_ZERO(&settings.read_fds);
    FD_SET(settings.udp_socket, &settings.read_fds);
    FD_SET(settings.tcp_socket, &settings.read_fds);

    // Max FD inicial
    settings.max_fd = (settings.udp_socket > settings.tcp_socket) ? settings.udp_socket : settings.tcp_socket;

    // Mensagem de arranque (Só verbose, ou sempre? O enunciado diz que server deve imprimir msg a dizer que está pronto?)
    // Se não diz, manter no verbose é seguro. TODO
    if (settings.verbose_mode)
        printf("[Main] Server ready and waiting for connections...\n");

    while (!stop_server) {
        settings.temp_fds = settings.read_fds;

        // O Select bloqueia aqui.
        // Só acorda se houver DADOS UDP ou NOVA CONEXÃO TCP.
        int activity = select(settings.max_fd + 1, &settings.temp_fds, NULL, NULL, NULL);

        if (activity < 0) {
            // Caso A: Foi uma interrupção de sinal (CTRL+C)?
            if (errno == EINTR) {
                // Se a flag foi ativada pelo handler, saímos do loop agora.
                if (stop_server) break;
                continue; // Se foi um sinal irrelevante, tentamos o select outra vez
            }
            // Caso B: Foi um erro grave (EBADF, EINVAL, ENOMEM)?
            perror("[Fatal] Select error"); // TODO: errors.c
            break;
        }

        // --- CASO 1: MENSAGEM UDP ---
        if (FD_ISSET(settings.udp_socket, &settings.temp_fds)) {
            char buffer[NET_BUFFER_SIZE];
            struct sockaddr_in client_addr;
            socklen_t addr_len = sizeof(client_addr);

            ssize_t n = recvfrom(settings.udp_socket, buffer, sizeof(buffer)-1, 0, (struct sockaddr *)&client_addr, &addr_len);
            
            if (n > 0) {
                buffer[n] = '\0';

                // CORREÇÃO: Enviamos o socket UDP explicitamente em vez de -1.
                // Assim a thread não precisa de ler globais.
                // O retorno -1 aqui não é crítico (perde-se um pacote UDP, acontece),
                // mas não precisamos de fechar socket nenhum. TODO REVER ISTO E FZR ERROR HANDLING
                push_task(JOB_UDP, settings.udp_socket, buffer, client_addr);
            }
            else if (n < 0) {
                // Erro na leitura
                // Ignoramos EINTR (interrupção de sinal) e EAGAIN (tenta de novo)
                if (errno != EINTR && errno != EAGAIN && errno != EWOULDBLOCK) {
                    perror("[UDP] Recvfrom error"); // TODO ERRORS.C
                }
            }
        }

        // --- CASO 2: NOVA CONEXÃO TCP (Master) ---
        if (FD_ISSET(settings.tcp_socket, &settings.temp_fds)) {
            struct sockaddr_in client_addr;
            socklen_t addr_len = sizeof(client_addr);
            
            int new_fd = accept(settings.tcp_socket, (struct sockaddr *)&client_addr, &addr_len);
            
            if (new_fd >= 0) {
                if (settings.verbose_mode) printf("[Main] Accepted TCP Client: %d\n", new_fd);
                printf("[Main] Accepted TCP Client: %d\n", new_fd);
                
                if (push_task(JOB_TCP, new_fd, NULL, (struct sockaddr_in){0}) < 0) {
                    close(new_fd); 
                    if (settings.verbose_mode) 
                        printf("[Main] Dropped TCP Client %d (Queue Full)\n", new_fd);
                }
            } else {
                perror("[Main] Accept error"); // TODO METER ISTO NO ERRORS.C
            }
        }
    }
}   