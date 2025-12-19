#include "../include/constants.h"
#include "../include/prototypes.h"
#include "../include/globals.h"

/** * @brief IP address of the Event Server (dynamically allocated).
 * Initialized to NULL and set via command line args or default.
 */
char* ESIP = NULL;

/** @brief Port number of the Event Server. Defaults to DEFAULT_PORT (58061). */
int ESPORT = DEFAULT_PORT;

/** @brief Buffer to store the currently logged-in User ID. */
char UID[UID_LENGTH + 1] = "";

/** @brief Buffer to store the password of the currently logged-in user. */
char PASSWORD[PASS_LENGTH + 1] = "";

/** @brief Flag indicating if a user is currently logged in (1) or not (0). */
int LOGGED_IN = FALSE;

/** @brief Pointer to the linked list of resolved server address information. */
struct addrinfo *res = NULL;

/**
 * @brief Main entry point of the User (Client) application.
 *
 * This function initializes the application by:
 * 1. Setting up the signal handler for SIGINT (Ctrl+C).
 * 2. Parsing command-line arguments to determine the Target Server IP and Port.
 * 3. Entering the main loop (REPL) to process user input commands until the
 * 'exit' command is issued.
 *
 * @param argc Argument count.
 * @param argv Argument vector (supports flags -n <IP> and -p <PORT>).
 * @return Returns 0 upon successful termination.
 */
int main(int argc, char *argv[]) {

    char input[MAX_COMMAND_SIZE];
    CommandCode command;

    signal(SIGINT, handle_sig);
    
    load_address(argc, argv);

    while (TRUE) {
        if (process_input(input) == ERR_INPUT) continue;
        
        command = get_command_code(input);
        if (process_command(command, input) == CMD_EXIT) break;
    }

    return 0;
}
