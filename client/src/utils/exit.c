#include "../../include/constants.h"
#include "../../include/prototypes.h"
#include "../../include/globals.h"

int handle_exit(const char *input) {
    if (strcmp(input,"exit") != 0)
        return ERR_TOO_MANY_ARGS;

    return exit_application();
}

int exit_application() {
    if (LOGGED_IN)
        return ERR_LOGGED_IN;
    
    return CMD_EXIT;
}

