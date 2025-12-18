#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h> //TODO METER NO CONSTANTS TUDO
#include <signal.h>

#include "../../include/constants.h"
#include "../../include/prototypes.h"
#include "../../include/globals.h"

// --- SIGNAL HANDLER ---
void handle_sig(int sig) {
    (void)sig;
    stop_server = 1;
}