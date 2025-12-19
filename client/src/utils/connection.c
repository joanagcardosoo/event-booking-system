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

    // Free previous ESIP and res if they were set
    if (ESIP != NULL) { 
        free(ESIP); 
        ESIP = NULL; 
    }

    if (res != NULL) { 
        freeaddrinfo(res); 
        res = NULL; 
    }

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
                exit(EXIT_FAILURE); // TODO DAR AQUI SO RETURN COM O ERRO
        }
    } // TODO ISTO PERMITE RODAR ./USER -- E NAO DEVERIA

    // If no hostname was provided, allocate default IP to allow proper signal handling
    if (ESIP == NULL) {
        ESIP = strdup(DEFAULT_IP);
        if (ESIP == NULL) {
            perror("Failed to allocate default IP");
            exit(EXIT_FAILURE);
        }
    }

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
 * This function uses getaddrinfo to resolve a DNS name or IP string, 
 * then converts it to a standard dotted-decimal format and stores it 
 * in the global ESIP.
 *
 * @param hostname The string containing the server address or hostname.
 */
void resolve_hostname(const char *hostname) {
    // Estrutura de dados que contém toda a informacao sobre um endereco de rede
    struct addrinfo hints; 
    char ip_buffer[INET_ADDRSTRLEN];
    int status;

    memset(&hints, 0, sizeof(hints)); // Zera a estrutura de dados
    hints.ai_family = AF_INET;       // IPv4
    hints.ai_socktype = SOCK_STREAM; // TCP

    status = getaddrinfo(hostname, NULL, &hints, &res);

    if (status) {
        fprintf(stderr, "Error: Unable to resolve hostname %s\n", hostname);
        exit(EXIT_FAILURE);
    } // TODO METER PRINTS DE ERRO NO ERRORS.C, isto pro projeto inteiro

    struct sockaddr_in *ipv4 = (struct sockaddr_in *)res->ai_addr;

    // Converte o IP para o buffer local
    inet_ntop(AF_INET, &(ipv4->sin_addr), ip_buffer, sizeof(ip_buffer));

    // Aloca nova memória no heap e copia o IP lá para dentro
    ESIP = strdup(ip_buffer);

    // Verifica se a alocação de memória falhou
    if (ESIP == NULL) {
        perror("Error: Failed to allocate memory for IP");
        exit(EXIT_FAILURE);
    }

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
    
    port_val = strtol(port_string, &endptr, 10);

    // Check for conversion errors
    // - errno != 0: An error occurred 
    // - *endptr != '\0': Found non-numeric characters
    // - endptr == port_string: No characters were converted
    if (errno != 0 || *endptr != '\0' || endptr == port_string) {
        fprintf(stderr, "Error: Invalid port number: %s\n", port_string);
        exit(EXIT_FAILURE);
    }

    if (port_val <= 0 || port_val > MAX_PORT) {
        fprintf(stderr, "Error: Port number out of range (1-%d): %ld\n", MAX_PORT, port_val);
        exit(EXIT_FAILURE);                    
    }

    ESPORT = (int)port_val;
}