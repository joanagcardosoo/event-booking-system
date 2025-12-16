#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <signal.h>

#include "../../include/constants.h"
#include "../../include/prototypes.h"
#include "../../include/globals.h"

void handle_sig(int sig) { // TODO REVER ESTA FUNCAO COMO UM TODO
    // strsignal pode não estar disponível em todos os sistemas estritamente ANSI, 
    // mas em Linux funciona. Se der erro, usa apenas o número.
    printf("\n[Signal] Signal %d received. Saving state and exiting...\n", sig);
    
    // 1. Guardar a Base de Dados (Listas Ligadas)
    save_state(); 
    
    // 2. Fechar Sockets Principais
    // Não precisamos de fechar os clientes individuais manualmente, 
    // o SO faz isso no exit().
    
    if (settings.tcp_socket != -1) {
        printf("[Signal] Closing TCP Master Socket...\n");
        close(settings.tcp_socket);
        settings.tcp_socket = -1;
    }

    if (settings.udp_socket != -1) {
        printf("[Signal] Closing UDP Socket...\n");
        close(settings.udp_socket);
        settings.udp_socket = -1;
    }

    // 3. Limpar Thread Pool (Opcional, mas boa prática)
    // Num projeto escolar, o exit limpa a memória, mas aqui fica a nota
    // que poderíamos fazer free(thread_pool) se quiséssemos ser perfecionistas.

    printf("[Signal] Server shutdown complete.\n");
    exit(0);
}