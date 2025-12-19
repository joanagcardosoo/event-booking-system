#include "../../include/constants.h"
#include "../../include/prototypes.h"
#include "../../include/globals.h"

/*
void handle_sig(int sig) {
    printf("\nSignal %d (%s) received. Exiting...\n", sig, strsignal(sig));
    exit(0);
    // TODO limpar as coisas todas antes de sair
}*/

/**
 * @brief Signal handler to ensure graceful shutdown of the client.
 * * This function intercepts system signals (like SIGINT), cleans up 
 * dynamically allocated memory for server addresses, and releases 
 * address info structures before terminating the process. 
 * It uses write() for async-signal-safe messaging.
 *
 * @param sig The signal number received from the system.
 */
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