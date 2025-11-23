#include "../include/constants.h"
#include "../include/prototypes.h"
#include "../include/globals.h"

char* ESIP = DEFAULT_IP;
int ESPORT = DEFAULT_PORT;
char UID[UID_LENGTH + 1] = "";
char PASSWORD[PASS_LENGTH + 1] = "";
int LOGGED_IN = FALSE;
struct addrinfo *res;

// TODO fazer docstrings de tudo
int main(int argc, char *argv[]) {

    char input[MAX_COMMAND_SIZE];
    CommandCode command;
    int tcp_socket_fd;

    signal(SIGINT, handle_sig);
    signal(SIGPIPE, SIG_IGN); // NAO SEI SE QUERO ISTO NO CLIENT DUVIDO TODO
    //signal(SIGTSTP, handle_sig); devemos dar handle do controlz ??? TODO

    load_address(argc, argv);

    tcp_socket_fd = connect_to_server(ESIP, ESPORT); // o que vai ser usado para enviar comandos TCP
    if (tcp_socket_fd < 0) {
        fprintf(stderr, "Error: Unable to connect to server at %s:%d\n", ESIP, ESPORT);
        exit(EXIT_FAILURE);
    } //TODO é assim que se lida com este erro? é suposto lidar aqui?
    
    while (TRUE) {
        // Get user input
        if (process_input(input) == ERR_INPUT) continue;
        
        // Process the command
        command = get_command_code(input);
        if (process_command(command, input) == CMD_EXIT) break;
    }

    return 0;
}