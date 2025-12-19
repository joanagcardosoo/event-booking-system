#include "../../include/constants.h"
#include "../../include/prototypes.h"
#include "../../include/globals.h"

/**
 * @brief Signal handler for graceful server shutdown.
 *
 * Sets the global stop_server flag to 1 when a termination signal (SIGINT, SIGTERM)
 * is received, allowing the server to perform cleanup before exiting.
 *
 * @param sig The signal number (unused; cast to void to suppress warnings).
 */
void handle_sig(int sig) {
    (void)sig;
    stop_server = 1;
}