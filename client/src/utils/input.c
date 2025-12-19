#include "../../include/constants.h"
#include "../../include/prototypes.h"
#include "../../include/globals.h"

/**
 * @brief Captures and cleans user input from the standard input.
 *
 * This function displays a prompt, reads a line of text from stdin up to 
 * MAX_COMMAND_SIZE, and removes the trailing newline character to 
 * facilitate command parsing.
 *
 * @param input Pointer to the buffer where the user command will be stored.
 * @return 0 on success, or ERR_INPUT if reading from stdin fails.
 */
int process_input(char *input) {

    size_t len;

    printf("Enter command: ");
    if (fgets(input, MAX_COMMAND_SIZE, stdin) == NULL) {
        fprintf(stderr, "Error reading input.\n"); // TODO METER ISTO NO ERRORS.C
        return ERR_INPUT;
    }
    
    len = strlen(input);

    // Remove \n at the end if present
    if (len > 0 && input[len - 1] == '\n') input[len - 1] = '\0';

    return 0;
}