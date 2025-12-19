#include "../../include/constants.h"
#include "../../include/prototypes.h"
#include "../../include/globals.h"

/**
 * @brief Handles the validation for the 'exit' command.
 *
 * Checks if the input is exactly 'exit' before attempting to terminate
 * the application session.
 *
 * @param input The raw user input string.
 * @return CMD_EXIT on success, or ERR_TOO_MANY_ARGS if the command is malformed.
 */
int handle_exit(const char *input) {
    if (strcmp(input,"exit") != 0)
        return ERR_TOO_MANY_ARGS;

    return exit_application();
}

/**
 * @brief Performs cleanup operations and prepares the program to terminate.
 *
 * This function ensures that:
 * 1. The user is not logged in (must logout before exiting).
 * 2. Dynamically allocated memory for the Server IP (ESIP) is freed.
 * 3. Network address structures (res) are properly cleared.
 *
 * @return CMD_EXIT if cleanup is successful, or ERR_LOGGED_IN if the user is still active.
 */
int exit_application() {
    if (LOGGED_IN)
        return ERR_LOGGED_IN;

    // Free dynamically allocated ESIP if it's not pointing to the default string literal
    if (ESIP != NULL) {
        free(ESIP);
        ESIP = NULL;
    }
    
    // Clean up address info structure used during DNS resolution
    if (res != NULL) {
        freeaddrinfo(res);
        res = NULL;
    }
    
    return CMD_EXIT;
}