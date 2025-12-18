#include "../include/constants.h"
#include "../include/prototypes.h"
#include "../include/globals.h"

ServerSettings settings = {0};      // Configurações + Sockets
ServerState server_state = {0};     // Base de Dados (Listas)
pthread_mutex_t state_lock = PTHREAD_MUTEX_INITIALIZER; // Trinco da BD
volatile sig_atomic_t stop_server = 0;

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

    // Quando o loop acaba (stop_server == 1), limpamos tudo aqui, EM SEGURANÇA.
    printf("\n[Main] Stopping server...\n");
    save_state();
    if (settings.tcp_socket != -1) close(settings.tcp_socket);
    if (settings.udp_socket != -1) close(settings.udp_socket);
    clean_server_state();
    return 0;
}
