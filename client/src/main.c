#include "../include/constants.h"
#include "../include/prototypes.h"

int main(int argc, char *argv[]) {

    char input[MAX_COMMAND_SIZE];
    CommandCode command;

    while (1) {
        // Get user input
        if (process_input(input) == ERR_INPUT) continue;

        // Process the command
        command = get_command_code(input);
        if (process_command(command, input) == CMD_EXIT) break;
    }

    return 0;
}