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
int main(int argc, char *argv[]) { // TODO Why not fazer um comando extra que mostra a user_info tipo o meu login e o meu password tipo um "whoami" ?

    char input[MAX_COMMAND_SIZE];
    CommandCode command;

    signal(SIGINT, handle_sig); // TODO o  client tem q morrer qd o server morrer?
    signal(SIGPIPE, SIG_IGN); // NAO SEI SE QUERO ISTO NO CLIENT DUVIDO TODO, o braqnuinho disse que se o servidor fechar entao tenho que fazer um handle sig para caso o servidor fechar entao o client tambem se limpa todo e fecha-se tambem

    load_address(argc, argv);

    while (TRUE) {
        // Get user input
        if (process_input(input) == ERR_INPUT) continue;
        
        // Process the command
        command = get_command_code(input);
        if (process_command(command, input) == CMD_EXIT) break;
    }

    return 0;
}
