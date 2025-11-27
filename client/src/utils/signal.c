#include "../include/constants.h"
#include "../include/prototypes.h"
#include "../include/globals.h"

void handle_sig(int sig) {
    if (LOGGED_IN) { //TODO ver se queremos isto, TIRAR ISTO, O CONTROL C MATA O PROGRAMA, NAO ME OBRIGA A FAZER LOGOUT PRIMEIRO
        printf("\nTo exit, please logout first.\n> ");
        fflush(stdout);
    } else {
        printf("\nSignal %d (%s) received. Exiting...\n", sig, strsignal(sig));
        exit(0);
    } // TODO limpar as coisas todas antes de sair
}