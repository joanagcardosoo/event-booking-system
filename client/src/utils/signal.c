#include "../include/constants.h"
#include "../include/prototypes.h"
#include "../include/globals.h"


//TODO
void handle_sigint(int sig) {
    printf("\nCaught signal %d (SIGINT). Exiting gracefully...\n", sig);
    // Perform any necessary cleanup here

    exit(0);
}