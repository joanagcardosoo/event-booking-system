#include "../../include/constants.h"
#include "../../include/prototypes.h"
#include "../../include/globals.h"
/*
void handle_sig(int sig) {
    printf("\nSignal %d (%s) received. Exiting...\n", sig, strsignal(sig));
    exit(0);
    // TODO limpar as coisas todas antes de sair
}*/

void handle_sig(int sig) {
    char msg[64];
    snprintf(msg, sizeof(msg), "\nSignal %d (%s) received. Exiting Client\n", sig, strsignal(sig));
    write(STDOUT_FILENO, msg, strlen(msg));

    if (ESIP != NULL || strcmp(ESIP, DEFAULT_IP) != 0) {
        free(ESIP);
        ESIP = NULL;
    }

    if (res != NULL) {
        freeaddrinfo(res);
        res = NULL;
    }

    exit(0);
}