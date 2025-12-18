#include "../include/constants.h"
#include "../include/prototypes.h"
#include "../include/globals.h"

ServerSettings settings = {0};      // Configurações + Sockets
ServerState server_state = {0};     // Base de Dados (Listas)
pthread_mutex_t state_lock = PTHREAD_MUTEX_INITIALIZER; // Trinco da BD
volatile sig_atomic_t stop_server = 0;

int main(int argc, char *argv[]) { // TODO FAZER COM Q ELE DEVOLVA ERR SE A REQUEST FOR ERRADA

    int status = NO_ERR;

    // TODO  DAR HANDLE AO VERBOSE INTEIRO If the –v option is set when invoking the program, it operates in verbose mode, meaning
    //that the ES outputs to the screen a short description of the received requests (UID, type
    //of request) and the IP and port originating those requests.

    // Inicializar Sinais e Estado  // TODO NS SE QUERO METER SIGNALS DPS DO LOAD ARGUMENTS
    signal(SIGINT, handle_sig);
    signal(SIGPIPE, SIG_IGN); // IMPORTANTE: Ignorar SIGPIPE para não crashar se um cliente cair

    status = load_arguments(argc, argv); // TODO DEVO METER UM VERBOSE VERIFICATIONS PRA LIDAR COM OS ERROS ?
    if (status) {
        handle_load_arguments_error(status);
        exit(EXIT_FAILURE);
    }

    status = load_state(); //TODO TENHO QUE FAZER UM IF NOT STATE EXIST ENTAO APAGA TUDO O QUE ESTÁ NO EVENT FILES
    if (status) handle_load_state_error(status);

    // Setup Rede
    status = setup_server(settings.ESport);
    if (status) {
        handle_setup_server_error(status);
        exit(EXIT_FAILURE);
    }

    // No main.c, antes de run_server_loop()
    // 0700 significa: só o dono pode ler/escrever (segurança)
    if (mkdir("event_files", 0700) < 0 && errno != EEXIST) {
        perror("[Setup] Error creating event_files directory");
        exit(EXIT_FAILURE); // TODO TRATAR ESTE ERRO
    }

    run_server_loop(); // TRATAR DE ERROS TODO

    //print the whole users list TODO TIRAR ISTO É UM TESTE
    for (User *curr = server_state.users_head; curr != NULL; curr = curr->next) {
        printf("User: %s, Password: %s, Logged In: %d\n", curr->uid, curr->password, curr->logged_in);
    }

    //PRINT THE WHOLE EVENTS LIST TODO TIRAR ISTO É UM TESTE
    for (Event *curr = server_state.events_head; curr != NULL; curr = curr->next) {
        printf("Event ID: %s, Name: %s, Date: %s, Time: %s, Owner: %s, Max Seats: %d, Descrption filename %s, reserved seats %d\n", curr->eid, curr->title, curr->date, curr->time, curr->owner_uid, curr->max_seats, curr->description_filename, curr->reserved_seats);
    }
    // TODO QUANDO O SERVER MORRE MATAR TODOS OS SEUS UTILIZADORES (LOGOUT TODOS) perguntar ao branquinho
    // Quando o loop acaba (stop_server == 1), limpamos tudo aqui, EM SEGURANÇA.
    printf("\n[Main] Stopping server...\n");
    save_state();
    if (settings.tcp_socket != -1) close(settings.tcp_socket);
    if (settings.udp_socket != -1) close(settings.udp_socket);
    clean_server_state();
    return 0;
}
