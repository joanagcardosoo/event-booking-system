#include "../../include/constants.h"
#include "../../include/prototypes.h"
#include "../../include/globals.h"

/**
 * @brief Handles the parsing and validation of the 'whoami' command.
 *
 * Checks if the user input contains extra arguments. If the format is correct,
 * it delegates execution to the core whoami() logic.
 *
 * @param input The full command string entered by the user.
 * @return 0 on success, or an error code (ERR_TOO_MANY_ARGS, ERR_NOT_LOGGED_IN).
 */
int handle_whoami(const char *input) {
    if (strcmp(input,"whoami") != 0)
        return ERR_TOO_MANY_ARGS;

    return whoami();
}

/**
 * @brief Displays the UID of the currently logged-in user.
 *
 * This function checks the local 'LOGGED_IN' global flag. If the user
 * is authenticated, it prints the stored UID to standard output.
 * This is a local utility function and does not require server communication.
 *
 * @return 0 on success, or ERR_NOT_LOGGED_IN if the user is not authenticated.
 */
int whoami() {
    if (!LOGGED_IN)
        return ERR_NOT_LOGGED_IN;

    printf("Logged in as UID: %s\n", UID);

    return 0;
}
