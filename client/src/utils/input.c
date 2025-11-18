#include "../../include/constants.h"
#include "../../include/prototypes.h"
#include "../../include/globals.h"

int process_input(char *input) {

    size_t len;

    printf("Enter command: ");
    if (fgets(input, MAX_COMMAND_SIZE, stdin) == NULL) {
        fprintf(stderr, "Error reading input.\n"); // TODO METER ISTO NO ERRORS.C
        return ERR_INPUT;
    }
    
    len = strlen(input);

    // Remove \n at the end if present
    if (len > 0 && input[len - 1] == '\n') {
        input[len - 1] = '\0';
    }

    return 0;
}