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
    
    // Defaults
    settings.ESport = DEFAULT_PORT;
    settings.verbose_mode = 0;

    while ((option = getopt(argc, argv, "p:v")) != -1) {
        switch (option) {
            case 'p':
                settings.ESport = atoi(optarg);
                if (settings.ESport <= 0 || settings.ESport > MAX_PORT) {
                    fprintf(stderr, "Error: Invalid port number %d\n", settings.ESport);
                    exit(EXIT_FAILURE); // TODO LIDAR COM ERROS
                }
                break;
            case 'v':
                settings.verbose_mode = 1;
                printf("[Settings] Verbose mode ON.\n");
                break;
            default:
                fprintf(stderr, "Usage: %s [-p port] [-v]\n", argv[0]);
                exit(EXIT_FAILURE);
        }
    }
    
    // Verificação extra se houve argumentos "soltos" não parseados
    if (optind < argc) { // TODO VER SE QUERO MANTER ISTO AQUI
        fprintf(stderr, "Error: Unexpected argument '%s'\n", argv[optind]);
        fprintf(stderr, "Usage: %s [-p port] [-v]\n", argv[0]);
        exit(EXIT_FAILURE);
    }

    return 0;
}

// --- 2. SETUP SERVER (Hardware Concurrency) ---
int setup_server(int port) {
    
    // A. Iniciar Rede
    if (setup_tcp(port) < 0) return -1;
    if (setup_udp(port) < 0) return -1;

    // B. Detetar Hardware (Lógica Profissional)
    // sysconf(_SC_NPROCESSORS_ONLN) devolve o número de cores ativos
    long num_cores = sysconf(_SC_NPROCESSORS_ONLN);
    int num_threads;

    if (num_cores > 0) {
        // Multiplicamos por 2 para otimizar operações de I/O (Input/Output)
        num_threads = num_cores * 2;
    } else { // caso o sysconf dê -1
        // Fallback: Se não conseguirmos detetar (retornar -1), usamos 5 por segurança
        num_threads = 5; // TODO MUDAR ISTO EU N QUERO QUE DÊ 5, TALVEZ ATE QUEIRA QUE DÊ ERROR
    }

    // Logging informativo // TODO METER VERBOSE EM TUDO O QUE ACONTECE NO CODIGO TODO
    if (settings.verbose_mode) {
        printf("[System] Detected %ld CPU cores.\n", num_cores);
        printf("[System] Initializing Thread Pool with %d threads.\n", num_threads);
    } else {
        printf("[System] Server running with %d worker threads.\n", num_threads);
    }

    // C. Iniciar a Pool (Apenas UMA vez, sem o bug do teu amigo)
    init_thread_pool(num_threads);

    return 0;
}

// --- 3. SETUP TCP ---
int setup_tcp(int port) {
    struct sockaddr_in server_addr;
    int opt = 1;

    settings.tcp_socket = socket(AF_INET, SOCK_STREAM, 0);
    if (settings.tcp_socket < 0) {
        perror("[TCP] Socket creation failed");
        return -1;
    }

    // SO_REUSEADDR permite reiniciar o servidor rapidamente sem esperar pelo timeout do TCP
    if (setsockopt(settings.tcp_socket, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0) {
        perror("[TCP] Setsockopt failed");
        close(settings.tcp_socket);
        return -1;
    }

    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = htonl(INADDR_ANY);
    server_addr.sin_port = htons(port);

    if (bind(settings.tcp_socket, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        perror("[TCP] Bind failed");
        close(settings.tcp_socket);
        return -1;
    }

    if (listen(settings.tcp_socket, 5) < 0) {
        perror("[TCP] Listen failed");
        close(settings.tcp_socket);
        return -1;
    }

    if (settings.verbose_mode) 
        printf("[TCP] Server listening on port %d (fd=%d)\n", port, settings.tcp_socket);
    
    return 0;
}

// --- 4. SETUP UDP ---
int setup_udp(int port) {
    struct sockaddr_in server_addr;

    settings.udp_socket = socket(AF_INET, SOCK_DGRAM, 0);
    if (settings.udp_socket < 0) {
        perror("[UDP] Socket creation failed");
        return -1;
    }

    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = htonl(INADDR_ANY);
    server_addr.sin_port = htons(port);

    if (bind(settings.udp_socket, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        perror("[UDP] Bind failed");
        close(settings.udp_socket);
        return -1;
    }

    if (settings.verbose_mode)
        printf("[UDP] Server listening on port %d (fd=%d)\n", port, settings.udp_socket);
    
    return 0;
}