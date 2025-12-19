#include "../../include/constants.h"
#include "../../include/prototypes.h"
#include "../../include/globals.h"

/**
 * @brief Parses command-line arguments to load the server's IP and port.
 *
 * This function uses getopt to handle the -n (hostname) and -p (port) flags.
 * It manages memory for the global ESIP and ensures default values are 
 * applied if optional arguments are missing.
 *
 * @param argc Number of command-line arguments.
 * @param argv Array of command-line argument strings.
 * @return 0 on success.
 */
int load_address(int argc, char *argv[]) {
    int option;

    // Free previous ESIP and addrinfo results if they were already set
    if (ESIP != NULL) { 
        free(ESIP); 
        ESIP = NULL; 
    }

    if (res != NULL) { 
        freeaddrinfo(res); 
        res = NULL; 
    }

    // Parse command line options: -n for hostname, -p for port
    while ((option = getopt(argc, argv, "n:p:")) != -1) {
        switch (option) {
            case 'n':
                resolve_hostname(optarg);
                break;
            case 'p':
                get_port(optarg);
                break;
            case '?':
            default:
                fprintf(stderr, "Usage: %s [-n server_address] [-p server_port]\n", argv[0]);
                exit(EXIT_FAILURE);
        }
    }

    // If no hostname was provided, fallback to default IP defined in constants
    if (ESIP == NULL) {
        ESIP = strdup(DEFAULT_IP);
        if (ESIP == NULL) {
            perror("Failed to allocate default IP");
            exit(EXIT_FAILURE);
        }
    }

    // Ensure no unexpected stray arguments were provided
    if (optind < argc) {
        fprintf(stderr, "Error: Unexpected argument '%s'\n", argv[optind]);
        fprintf(stderr, "Usage: %s [-n server_address] [-p server_port]\n", argv[0]);
        exit(EXIT_FAILURE);
    }
    return 0;
}

/**
 * @brief Resolves a hostname string into an IPv4 address.
 *
 * Uses getaddrinfo to resolve DNS names or IP strings, then converts 
 * it to a standard dotted-decimal format (inet_ntop) and stores it 
 * in the global ESIP pointer.
 *
 * @param hostname The string containing the server address or hostname.
 */
void resolve_hostname(const char *hostname) {
    // Data structure containing network address information
    struct addrinfo hints; 
    char ip_buffer[INET_ADDRSTRLEN];
    int status = NO_ERR;

    memset(&hints, 0, sizeof(hints)); // Zero the structure
    hints.ai_family = AF_INET;       // Request IPv4
    hints.ai_socktype = SOCK_STREAM; // TCP (used to hint resolution type)

    // Resolve hostname/IP string
    status = getaddrinfo(hostname, NULL, &hints, &res);

    if (status) {
        fprintf(stderr, "Error: Unable to resolve hostname %s\n", hostname);
        exit(EXIT_FAILURE);
    }

    // Cast the generic address to an IPv4-specific structure
    struct sockaddr_in *ipv4 = (struct sockaddr_in *)res->ai_addr;

    // Convert the binary IP address to a human-readable string buffer
    inet_ntop(AF_INET, &(ipv4->sin_addr), ip_buffer, sizeof(ip_buffer));

    // Allocate heap memory for the global ESIP and copy the string
    ESIP = strdup(ip_buffer);

    // Verify memory allocation success
    if (ESIP == NULL) {
        perror("Error: Failed to allocate memory for IP");
        exit(EXIT_FAILURE);
    }

    // Free the linked list allocated by getaddrinfo
    freeaddrinfo(res);
    res = NULL;
}

/**
 * @brief Converts a port string to an integer and validates its range.
 *
 * Uses strtol for robust conversion, checking for non-numeric characters 
 * and ensuring the port falls within the valid range (1-65535).
 *
 * @param port_string The string containing the port number.
 */
void get_port(const char *port_string) {
    char *endptr;
    long port_val;

    errno = NO_ERR; 
    
    // Robust string-to-long conversion
    port_val = strtol(port_string, &endptr, 10);

    // Validate conversion:
    // 1. Check for overflow/underflow (errno)
    // 2. Check for non-numeric trailing characters (*endptr)
    // 3. Check if any conversion took place (endptr == port_string)
    if (errno != 0 || *endptr != '\0' || endptr == port_string) {
        fprintf(stderr, "Error: Invalid port number: %s\n", port_string);
        exit(EXIT_FAILURE);
    }

    // Verify the port is within the legal 16-bit range
    if (port_val <= 0 || port_val > MAX_PORT) {
        fprintf(stderr, "Error: Port number out of range (1-%d): %ld\n", MAX_PORT, port_val);
        exit(EXIT_FAILURE);                    
    }

    ESPORT = (int)port_val;
}