#include "../include/constants.h"
#include "../include/prototypes.h"
#include "../include/globals.h"

void handle_sig(int sig) {
    printf("\nSignal %d (%s) received. Exiting...\n", sig, strsignal(sig));
    exit(0);
    // TODO limpar as coisas todas antes de sair
}