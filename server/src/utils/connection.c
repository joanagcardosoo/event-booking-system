#include "../../include/constants.h"
#include "../../include/prototypes.h"
#include "../../include/globals.h"

/**
 * @brief Parses and validates command-line arguments.
 *
 * Supports the following options:
 * - `-p <port>`: Set the server port (default: DEFAULT_PORT).
 * - `-v`: Enable verbose logging mode.
 *
 * If any option is invalid or unexpected arguments are present,
 * an error code is returned.
 *
 * @param argc Argument count.
 * @param argv Argument vector.
 * @return 0 on success, or an error code (ERR_ARGS_INVALID_PORT, ERR_ARGS_USAGE, ERR_ARGS_UNEXPECTED).
 */
int load_arguments(int argc, char *argv[]) {
    int option;
    opterr = 0; // Desactivate automatic error messages from getopt
    
    settings.ESport = DEFAULT_PORT;
    settings.verbose_mode = 0;

    while ((option = getopt(argc, argv, "p:v")) != -1) {
        switch (option) {
            case 'p':
                settings.ESport = atoi(optarg);
                if (settings.ESport <= 0 || settings.ESport > MAX_PORT)
                    return ERR_ARGS_INVALID_PORT;
                break;
            case 'v':
                settings.verbose_mode = 1;
                break;
            default:
                // If getopt encounters an unknown option it returns '?'
                return ERR_ARGS_USAGE;
        }
    }
    
    if (optind < argc) return ERR_ARGS_UNEXPECTED;

    return 0;
}

/**
 * @brief Initializes the server infrastructure: TCP socket, UDP socket, and thread pool.
 *
 * This function orchestrates the complete server setup in the following order:
 * 1. Creates and binds the TCP socket (for connection-oriented commands).
 * 2. Creates and binds the UDP socket (for connectionless requests).
 * 3. Detects the number of CPU cores and configures thread pool size (2x cores).
 * 4. Initializes the thread pool for handling concurrent client requests.
 *
 * If any step fails, the function ensures cleanup of previously allocated resources
 * before returning an error code.
 *
 * @param port Port number to bind both TCP and UDP sockets.
 * @return 0 on success, or an error code if any component fails.
 */
int setup_server(int port) {
    int status = NO_ERR;

    // Start TCP Network
    status = setup_tcp(port);
    if (status) return status;

    // Start UDP Network
    status = setup_udp(port);
    if (status) {
        close(settings.tcp_socket); // Close TCP if UDP fails
        return status;
    }

    // Detect Hardware
    long num_cores = sysconf(_SC_NPROCESSORS_ONLN);
    int num_threads;

    if (num_cores > 0) num_threads = num_cores * 2; // I/O Optimization, creates double threads than cores
    else {
        close(settings.tcp_socket);
        close(settings.udp_socket);
        return ERR_THREAD_CREATE; 
    }

    // Setup Thread Pool
    status = init_thread_pool(num_threads);
    if (status) {
        close(settings.tcp_socket);
        close(settings.udp_socket);
        return status;
    }

    return 0;
}

/**
 * @brief Creates and configures a TCP listening socket.
 *
 * This function creates a TCP (SOCK_STREAM) socket and binds it to the specified port.
 * It also sets SO_REUSEADDR to allow quick restart without TIME_WAIT delays.
 * The socket is placed in listen mode with a backlog of 20 pending connections.
 *
 * On failure at any step, the socket is closed and an appropriate error code is returned.
 *
 * @param port Port number to bind the socket to.
 * @return 0 on success, or an error code (ERR_SOCKET_CREATE, ERR_SOCKET_OPT, ERR_SOCKET_BIND, ERR_SOCKET_LISTEN).
 */
int setup_tcp(int port) {
    struct sockaddr_in server_addr;
    int opt = 1;

    settings.tcp_socket = socket(AF_INET, SOCK_STREAM, 0);
    if (settings.tcp_socket < 0) {
        return ERR_SOCKET_CREATE;
    }

    if (setsockopt(settings.tcp_socket, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0) {
        close(settings.tcp_socket);
        return ERR_SOCKET_OPT;
    }

    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = htonl(INADDR_ANY);
    server_addr.sin_port = htons(port);

    if (bind(settings.tcp_socket, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        close(settings.tcp_socket);
        return ERR_SOCKET_BIND;
    }
    
    if (listen(settings.tcp_socket, 20) < 0) {
        close(settings.tcp_socket);
        return ERR_SOCKET_LISTEN;
    }

    return 0;
}

/**
 * @brief Creates and configures a UDP datagram socket.
 *
 * This function creates a UDP (SOCK_DGRAM) socket and binds it to the specified port.
 * Unlike TCP, no listen operation is performed as UDP is connectionless.
 *
 * On failure at any step, the socket is closed and an appropriate error code is returned.
 *
 * @param port Port number to bind the socket to.
 * @return 0 on success, or an error code (ERR_SOCKET_CREATE, ERR_SOCKET_BIND).
 */
int setup_udp(int port) {
    struct sockaddr_in server_addr;

    settings.udp_socket = socket(AF_INET, SOCK_DGRAM, 0);
    if (settings.udp_socket < 0) {
        return ERR_SOCKET_CREATE;
    }

    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = htonl(INADDR_ANY);
    server_addr.sin_port = htons(port);

    if (bind(settings.udp_socket, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        close(settings.udp_socket);
        return ERR_SOCKET_BIND;
    }

    return 0;
}