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

    if (ESIP != NULL || strcmp(ESIP, DEFAULT_IP) != 0) {
        free(ESIP);
        ESIP = NULL;
    }
    
    if (res != NULL) {
        freeaddrinfo(res);
        res = NULL;
    }
    
    return CMD_EXIT;
}

