#include "../include/constants.h"
#include "../include/prototypes.h"
#include "../include/globals.h"

ServerSettings settings = {0};      // Configurações + Sockets
ServerState server_state = {0};     // Base de Dados (Listas)
pthread_mutex_t state_lock = PTHREAD_MUTEX_INITIALIZER; // Trinco da BD

int main(int argc, char *argv[]) {

    int status;

    // Inicializar Sinais e Estado  // TODO NS SE QUERO METER SIGNALS DPS DO LOAD ARGUMENTS
    signal(SIGINT, handle_sig);
    signal(SIGPIPE, SIG_IGN); // IMPORTANTE: Ignorar SIGPIPE para não crashar se um cliente cair

    status = load_arguments(argc, argv); // TODO DEVO METER UM VERBOSE VERIFICATIONS PRA LIDAR COM OS ERROS ?
    if (status) {
        handle_load_arguments_error(status);
        exit(EXIT_FAILURE);
    }

    status = load_state(); 
    if (status) handle_load_state_error(status);

    // Setup Rede
    status = setup_server(settings.ESport);
    if (status) {
        handle_setup_server_error(status);
        exit(EXIT_FAILURE);
    }

    run_server_loop();
    // os closes estao no handle_sig. deviam estar em mais algum sitio?
    return 0;
}
