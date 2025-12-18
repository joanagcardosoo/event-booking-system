#include "../../include/constants.h"
#include "../../include/prototypes.h"
#include "../../include/globals.h"

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>     // Necessário para sysconf
#include <string.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <getopt.h>

#include "../../include/constants.h"
#include "../../include/prototypes.h"
#include "../../include/globals.h"

// --- 1. LOAD ARGUMENTS ---
int load_arguments(int argc, char *argv[]) {
    int option;
    opterr = 0; // Desativa a mensagem de erro padrão do getopt
    
    // Defaults
    settings.ESport = DEFAULT_PORT;
    settings.verbose_mode = 0;

    while ((option = getopt(argc, argv, "p:v")) != -1) {
        switch (option) {
            case 'p':
                settings.ESport = atoi(optarg);
                if (settings.ESport <= 0 || settings.ESport > MAX_PORT)
                    return ERR_ARGS_INVALID_PORT;
                break;
            case 'v':
                settings.verbose_mode = 1;
                break;
            default:
                // Se o getopt encontrar uma flag desconhecida (retorna '?')
                return ERR_ARGS_USAGE;
        }
    }
    
    // Verificação de argumentos extra (lixo no fim do comando)
    if (optind < argc) return ERR_ARGS_UNEXPECTED;

    if (settings.verbose_mode) {
        printf("[Config] Server Port: %d\n", settings.ESport);
        printf("[Config] Verbose Mode: %s\n", settings.verbose_mode ? "ON" : "OFF");
    }

    return 0;
}

// --- 2. SETUP SERVER (Hardware Concurrency) ---
int setup_server(int port) {
    int status = NO_ERR;

    // A. Iniciar Rede TCP
    status = setup_tcp(port);
    if (status) return status;

    // B. Iniciar Rede UDP
    status = setup_udp(port);
    if (status) {
        close(settings.tcp_socket); // Fechar TCP se UDP falhar
        return status;
    }

    // C. Detetar Hardware
    long num_cores = sysconf(_SC_NPROCESSORS_ONLN);
    int num_threads;

    if (num_cores > 0) num_threads = num_cores * 2; // Otimização I/O
    else {
        close(settings.tcp_socket);
        close(settings.udp_socket);
        return ERR_THREAD_CREATE; 
    }

    // Logging informativo
    if (settings.verbose_mode)
        printf("[System] Detected %ld CPU cores.\n", num_cores);
        

    // D. Iniciar a Pool
    status = init_thread_pool(num_threads);
    if (status) {
        close(settings.tcp_socket);
        close(settings.udp_socket);
        return status;
    }


    if (settings.verbose_mode) 
        printf("[Setup] Server setup complete.\n");

    return 0;
}

// --- 3. SETUP TCP ---
int setup_tcp(int port) {
    struct sockaddr_in server_addr;
    int opt = 1;

    // 1. Criar Socket
    settings.tcp_socket = socket(AF_INET, SOCK_STREAM, 0);
    if (settings.tcp_socket < 0) {
        // Não fazemos perror aqui. O main vai receber o erro e tratar.
        return ERR_SOCKET_CREATE;
    }

    // 2. Opções do Socket (Reutilizar porta para reiniciar rápido)
    if (setsockopt(settings.tcp_socket, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0) {
        close(settings.tcp_socket); // Importante fechar antes de sair!
        return ERR_SOCKET_OPT;
    }

    // 3. Bind
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = htonl(INADDR_ANY);
    server_addr.sin_port = htons(port);

    if (bind(settings.tcp_socket, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        close(settings.tcp_socket);
        return ERR_SOCKET_BIND; // O erro "Permission denied" ou "In use" vem daqui
    }

    // 4. Listen
    if (listen(settings.tcp_socket, 20) < 0) { // TODO POSSO DEIXAR O 20 ? PERGUNTAR AO BRANQUINHO
        close(settings.tcp_socket);
        return ERR_SOCKET_LISTEN;
    }

    if (settings.verbose_mode) 
        printf("[TCP] Server listening on port %d (fd=%d)\n", port, settings.tcp_socket);
    
    return 0;
}

// --- 4. SETUP UDP --- TODO REVER COMMENTS TODOS DO PROJETO
int setup_udp(int port) {
    struct sockaddr_in server_addr;

    // 1. Criar Socket
    settings.udp_socket = socket(AF_INET, SOCK_DGRAM, 0);
    if (settings.udp_socket < 0) {
        return ERR_SOCKET_CREATE;
    }

    // 2. Bind
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = htonl(INADDR_ANY);
    server_addr.sin_port = htons(port);

    if (bind(settings.udp_socket, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        close(settings.udp_socket);
        return ERR_SOCKET_BIND;
    }

    if (settings.verbose_mode)
        printf("[UDP] Server listening on port %d (fd=%d)\n", port, settings.udp_socket);
    
    return 0;
}