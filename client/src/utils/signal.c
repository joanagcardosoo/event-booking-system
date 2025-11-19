#include "../include/constants.h"
#include "../include/prototypes.h"
#include "../include/globals.h"

void handle_sig(int sig) {
    if (LOGGED_IN) { //TODO ver se queremos isto
        printf("\nTo exit, please logout first.\n> ");
        fflush(stdout);
    } else {
        printf("\nSignal %d (%s) received. Exiting...\n", sig, strsignal(sig));
        exit(0);
    }
}