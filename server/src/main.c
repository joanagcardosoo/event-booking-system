#include "../include/constants.h"
#include "../include/prototypes.h"
#include "../include/globals.h"
#include "../include/state.h"

int tcp_clients[MAX_CLIENTS]; // TODO IDK SE QUERO ISTO AQUI ISTO E SO UM PLACEHOLDER
int tcp_master_socket_fd = -1;
int udp_socket_fd = -1;


ServerState server_state; // A nossa "BD" // TODO NAO SEI SE QUERO AQUI TALVEZ VAR GLOBAL

int main(int argc, char *argv[]) {
    int opt;

    // 1. Inicializar Sinais e Estado 
    signal(SIGINT, handle_sig);
    signal(SIGPIPE, SIG_IGN); // IMPORTANTE: Ignorar SIGPIPE para não crashar se um cliente cair
    
    memset(&server_state, 0, sizeof(ServerState));

    load_state(); // QUERO METER O MEMSET E AS DUAS LINAHS ABAIXO AQUI DENTRO TODO. E PERGUNTAR AO BRANQUINHO SE QUERO QUE O PORT TB SEJA GUARDADO OU SO USAR O DEFAULT PORT
    // actually, pq q o server quer sequer guardar o port? n faz sentido TODO
    server_state.port = DEFAULT_PORT;
    server_state.verbose_mode = 0;

    // 2. Parse Argumentos: ./ES [-p ESport] [-v] //TODO METER ISTO NUMA FUNC A PARTE
    while ((opt = getopt(argc, argv, "p:v")) != -1) {
        switch (opt) {
            case 'p':
                server_state.port = atoi(optarg);
                break;
            case 'v':
                server_state.verbose_mode = 1;
                printf("Verbose mode ON.\n");
                break;
            default:
                fprintf(stderr, "Usage: %s [-p port] [-v]\n", argv[0]);
                exit(EXIT_FAILURE);
        }
    }

    // 3. Setup Rede
    if (setup_server(server_state.port) < 0) {
        exit(EXIT_FAILURE);
    }   

    run_server_loop();
    // os closes estao no handle_sig. deviam estar em mais algum sitio?
    return 0;
}
