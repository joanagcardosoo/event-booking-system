#include "../include/constants.h"
#include "../include/prototypes.h"
#include "../include/globals.h"

/* ---------- GLOBAL STATE INITIALIZATION ---------- */

ServerSettings settings = {0};      // Server configuration and socket descriptors
ServerState server_state = {0};     // Global database state (Linked Lists)
pthread_mutex_t state_lock = PTHREAD_MUTEX_INITIALIZER; // Mutex for database thread-safety
volatile sig_atomic_t stop_server = 0; // Flag for graceful shutdown

/**
 * @brief Entry point of the Event Booking Server (ES).
 *
 * Coordinates the server startup, execution, and teardown phases:
 * 1. Sets up signal handlers (SIGINT for shutdown, SIGPIPE to ignore broken pipes).
 * 2. Loads command-line arguments and existing database state from disk.
 * 3. Initializes UDP and TCP network sockets.
 * 4. Ensures the storage directory for event files exists.
 * 5. Enters the main event loop.
 * 6. Performs cleanup (saving state and freeing memory) upon termination.
 *
 * @param argc Argument count.
 * @param argv Argument vector.
 * @return 0 on successful execution.
 */
int main(int argc, char *argv[]) {

    int status = NO_ERR;

    // Register signal handlers
    signal(SIGINT, handle_sig);  // Handle Ctrl+C
    signal(SIGPIPE, SIG_IGN);   // Ignore broken pipe errors during TCP streaming

    // 1. Parsing Command Line Arguments
    status = load_arguments(argc, argv);
    if (status) {
        handle_load_arguments_error(status);
        exit(EXIT_FAILURE);
    }

    // 2. Loading Database State from disk
    status = load_state();
    if (status) {
        handle_load_state_error(status);
    }

    // 3. Network Setup
    status = setup_server(settings.ESport);
    if (status) {
        handle_setup_server_error(status);
        exit(EXIT_FAILURE);
    }

    // 4. Filesystem Preparation
    // Create directory for event description files with owner-only permissions (0700)
    if (mkdir("event_files", 0700) < 0 && errno != EEXIST) {
        perror("[Setup] Error creating event_files directory");
        exit(EXIT_FAILURE);
    }

    // 5. Execution: Main Event Loop
    run_server_loop();

    /* ---------- TEARDOWN AND CLEANUP ---------- */

    // Executed when stop_server is set to 1 by SIGINT
    printf("\n[Main] Stopping server...\n");
    
    // Persist current state to binary file
    save_state();

    // Release network resources
    if (settings.tcp_socket != -1) close(settings.tcp_socket);
    if (settings.udp_socket != -1) close(settings.udp_socket);

    // Free all heap-allocated memory (Linked Lists)
    clean_server_state();

    return 0;
}