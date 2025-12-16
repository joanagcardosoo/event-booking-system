#include "../include/constants.h"
#include "../include/prototypes.h"
#include "../include/globals.h"

ServerSettings settings = {0};      // Configurações + Sockets
ServerState server_state = {0};     // Base de Dados (Listas)
pthread_mutex_t state_lock = PTHREAD_MUTEX_INITIALIZER; // Trinco da BD

int main(int argc, char *argv[]) {

    // Inicializar Sinais e Estado 
    signal(SIGINT, handle_sig);
    signal(SIGPIPE, SIG_IGN); // IMPORTANTE: Ignorar SIGPIPE para não crashar se um cliente cair

    load_state(); 

    load_arguments(argc, argv);

    // Setup Rede
    if (setup_server(settings.ESport) < 0) // TODO LIDAR COM ERROS
        exit(EXIT_FAILURE);

    run_server_loop();
    // os closes estao no handle_sig. deviam estar em mais algum sitio?
    return 0;
}
