#include "../../include/constants.h"
#include "../../include/prototypes.h"
#include "../../include/globals.h"

/**
 * @brief Static mutex to protect concurrent UDP writes.
 *
 * This mutex is file-scoped (static) and is used to ensure that
 * multiple threads do not attempt to write simultaneously to the
 * shared UDP socket, preventing interleaved or corrupted messages.
 */
static pthread_mutex_t udp_write_mutex = PTHREAD_MUTEX_INITIALIZER;

/**
 * @brief Sends a UDP response to a client in a thread-safe manner.
 *
 * This function serializes access to the shared UDP socket using a mutex,
 * ensuring that only one thread writes at a time.
 *
 * It sends the provided message to the given client address using sendto().
 * When verbose mode is enabled, the sent message is also printed to stdout.
 *
 * @param udp_socket UDP socket file descriptor.
 * @param client_addr Pointer to the client address structure.
 * @param addr_len Length of the client address structure.
 * @param message Null-terminated string containing the response to send.
 */
void send_udp_response(int udp_socket, struct sockaddr_in *client_addr, socklen_t addr_len, const char *message) {
    pthread_mutex_lock(&udp_write_mutex);
    
    if (sendto(udp_socket, message, strlen(message), 0, (struct sockaddr *)client_addr, addr_len) < 0)
        perror("[UDP] Failed to send response");
    else if (settings.verbose_mode) 
        printf("[UDP Sent] %s\n", message);
    
    pthread_mutex_unlock(&udp_write_mutex);
}

/**
 * @brief Processes an incoming UDP request and dispatches it to the correct handler.
 *
 * This function receives a full UDP message (e.g., "LIN 123456 pass"),
 * extracts the 3-letter command code, validates its format, and routes
 * the request to the corresponding handler function.
 *
 * Parsing rules:
 * - The message must contain at least 3 characters.
 * - The command code must be exactly 3 characters long.
 * - The 4th character must be a valid separator (space, newline, or string end).
 *
 * If the command is invalid or unknown, an "ERR" response is sent to the client.
 *
 * @param udp_fd UDP socket file descriptor.
 * @param client_addr Pointer to the client address structure.
 * @param addr_len Length of the client address structure.
 * @param buffer Null-terminated string containing the received UDP message.
 * @return 0 on success, or -1 on parsing or command errors.
 */
// --- DISPATCHER UDP ---
// Recebe a mensagem completa (ex: "LIN 123456 pass")
int process_udp_request(int udp_fd, struct sockaddr_in *client_addr, socklen_t addr_len, char *buffer) {
    char code[4];

    if (strlen(buffer) < 3) {
        log_udp_request(client_addr, buffer, NULL);
        send_udp_response(udp_fd, client_addr, addr_len, "ERR\n");
        return -1;
    }

    strncpy(code, buffer, 3);
    code[3] = '\0';

    // Verify that the 4th character is a valid separator
    char fourth = buffer[3];
    if (fourth != ' ' && fourth != '\0' && fourth != '\n' && fourth != '\r') {
        log_udp_request(client_addr, buffer, NULL);
        send_udp_response(udp_fd, client_addr, addr_len, "ERR\n");
        return -1;
    }

    CommandCode cmd = get_udp_command(code);

    switch (cmd) {
        case CMD_LIN: return(handle_lin(udp_fd, client_addr, addr_len, buffer)); 
        case CMD_LOU: return(handle_lou(udp_fd, client_addr, addr_len, buffer)); 
        case CMD_UNR: return(handle_unr(udp_fd, client_addr, addr_len, buffer)); 
        case CMD_LME: return(handle_lme(udp_fd, client_addr, addr_len, buffer)); 
        case CMD_LMR: return(handle_lmr(udp_fd, client_addr, addr_len, buffer)); 
        default:
            log_udp_request(client_addr, code, NULL);
            send_udp_response(udp_fd, client_addr, addr_len, "ERR\n");
            return -1;
    }
}

/**
 * @brief Logs details of an incoming UDP request to standard output.
 *
 * This helper function is used when the server is running in verbose mode.
 * It extracts the client's IP address and port from the socket structure
 * and prints a formatted log message containing the command type and UID.
 *
 * If verbose mode is disabled, the function returns immediately.
 *
 * @param addr Pointer to the client's socket address structure.
 * @param command The command string received (e.g., "LIN", "LOU").
 * @param uid The User ID associated with the request (or NULL if not applicable).
 */
void log_udp_request(struct sockaddr_in *addr, const char *command, const char *uid) {
    if (!settings.verbose_mode) return;

    char ip_str[INET_ADDRSTRLEN];
    inet_ntop(AF_INET, &(addr->sin_addr), ip_str, INET_ADDRSTRLEN);

    printf("[REQUEST UDP] %s from %s:%d | UID: %s\n", command, ip_str, ntohs(addr->sin_port), uid ? uid : "N/A");
}

/**
 * @brief Converts a 3-letter UDP command string into an internal CommandCode.
 *
 * This function maps protocol-level command identifiers (e.g., "LIN", "LOU")
 * to their corresponding enum values used internally by the server.
 *
 * If the command string does not match any known command, CMD_UNKNOWN is returned.
 *
 * @param code_str Null-terminated string containing the 3-letter command code.
 * @return Corresponding CommandCode enum value.
 */
CommandCode get_udp_command(const char *code_str) {
    if (strcmp(code_str, "LIN") == 0) return CMD_LIN;
    if (strcmp(code_str, "LOU") == 0) return CMD_LOU;
    if (strcmp(code_str, "UNR") == 0) return CMD_UNR;
    if (strcmp(code_str, "LME") == 0) return CMD_LME;
    if (strcmp(code_str, "LMR") == 0) return CMD_LMR;
    return CMD_UNKNOWN;
}
