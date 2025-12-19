#include "../../include/constants.h"
#include "../../include/prototypes.h"
#include "../../include/globals.h"

/**
 * @brief Writes a complete message to the TCP socket, ensuring all bytes are sent.
 *
 * This function handles partial writes and EINTR interruptions by looping until
 * the entire message has been written to the socket. Each worker thread has
 * exclusive access to its client socket, so no mutex is required.
 *
 * @param client_fd TCP socket file descriptor.
 * @param message Null-terminated string to send.
 * @return 0 on success, -1 on socket error.
 */
int send_tcp_response(int client_fd, const char *message) {
    size_t len = strlen(message);
    size_t total_written = 0;
    const char *ptr = message;

    while (total_written < len) {
        ssize_t bytes_written = write(client_fd, ptr, len - total_written);
        
        if (bytes_written < 0) {
            if (errno == EINTR) continue; // Signal interrupted
            perror("[TCP] Error writing to socket");
            return -1;
        }
        
        total_written += bytes_written;
        ptr += bytes_written;
    }
    
    if (settings.verbose_mode) printf("[TCP Sent] %s\n", message);
    
    return 0;
}

/**
 * @brief Reads from socket byte-by-byte until a delimiter is encountered.
 *
 * This function is essential for protocol parsing: it reads the next token
 * (e.g., "CRE", "123456") by stopping at the first occurrence of a delimiter
 * character (e.g., space, newline).
 *
 * Behavior on buffer full:
 * - If the buffer is filled before a delimiter is found, the next byte is read
 *   and checked. If it is a delimiter, success is returned (token fit exactly).
 *   If not, overflow is detected and -1 is returned.
 *
 * Handles EINTR (signal interruptions) gracefully by retrying.
 *
 * @param fd Socket file descriptor to read from.
 * @param buffer Buffer to store the token (without the delimiter).
 * @param size Size of the buffer (must include space for null terminator).
 * @param delimiters String containing delimiter characters (e.g., " \n\r").
 * @return Number of bytes read (0-based token length) on success,
 *         0 on EOF, -1 on error or buffer overflow.
 */
int read_until(int fd, char *buffer, int size, char *delimiters) {
    int i = 0;
    char c;
    int n;

    while (i < size - 1) { 
        n = read(fd, &c, 1);

        if (n == 1) {
            // If we found a delimiter, end the token
            if (strchr(delimiters, c) != NULL) {
                buffer[i] = '\0';
                return i; 
            }
            // If not, store the character
            buffer[i++] = c;
        } 
        else if (n == 0) return 0; // EOF (closed socket)
        else {
            if (errno == EINTR) continue; // Signal interrupted
            return -1;
        }
    }

    // The buffer is full, read one more character
    // If it's a delimiter, return success

    n = read(fd, &c, 1);

    if (n == 1) {
        if (strchr(delimiters, c) != NULL) {
            buffer[i] = '\0';
            return i;
        } else return -1; // If we got here it means the token is too large for the buffer
    } else return (n == 0) ? 0 : -1;
}

/**
 * @brief Receives a file from the TCP socket and saves it to disk.
 *
 * This function reads exactly 'file_size' bytes from the socket and writes them
 * to the specified file path in binary mode. Data is transferred in chunks
 * (TCP_CHUNK_SIZE) to avoid excessive memory usage during large transfers.
 *
 * Security: The function validates that the file size does not exceed
 * EVENT_FILE_MAX_SIZE (10 MB). If the transfer fails at any point,
 * the incomplete file is deleted (unlink).
 *
 * @param socket_fd Socket file descriptor to read from.
 * @param filename Path to the target file on disk.
 * @param file_size Expected number of bytes to read and write.
 * @return 0 on success, -1 on error (file too large, open failure, I/O error).
 */
int receive_and_save_file(int socket_fd, char *filename, int file_size) {
    
    if (file_size > EVENT_FILE_MAX_SIZE) { // 10MB
        printf("[Security] File too big: %d bytes\n", file_size);
        return -1;
    }

    FILE *fp = fopen(filename, "wb");
    if (!fp) {
        perror("[File] Cannot open file to save upload");
        return -1;
    }

    char buffer[TCP_CHUNK_SIZE];
    int remaining = file_size;
    
    while (remaining > 0) {
        // Read at most the buffer size or what remains
        int to_read = (remaining < (int)sizeof(buffer)) ? remaining : (int)sizeof(buffer);
        
        ssize_t n = read(socket_fd, buffer, to_read);
        if (n <= 0) {
            if (n < 0 && errno == EINTR) continue;
            fclose(fp);
            unlink(filename);
            return -1;
        }

        if (fwrite(buffer, 1, n, fp) != (size_t)n) {
            perror("[File] Write error");
            fclose(fp);
            unlink(filename);
            return -1;
        }
        
        remaining -= n;
    }

    fclose(fp);
    return 0;
}

/**
 * @brief Dispatches incoming TCP requests to the appropriate command handler.
 *
 * This function reads the command code (e.g., "CRE", "CLS") from the TCP stream,
 * decodes it, and routes the request to the corresponding handler function
 * (handle_cre, handle_cls, etc.). If the command is invalid, an "ERR" response
 * is sent and -1 is returned.
 *
 * Each handler is responsible for parsing remaining protocol arguments,
 * validating data, executing business logic, and sending protocol responses.
 *
 * @param client_fd TCP socket file descriptor.
 * @return 0 on success, -1 on parsing error or unknown command.
 */
int process_tcp_request(int client_fd) {
    // Secure buffer to read command
    char command_buf[10];
    int status = NO_ERR;

    // Reads the first token until space or newline
    // " \n\r" grants compatibility with windows and linux clients
    status = read_until(client_fd, command_buf, sizeof(command_buf), " \n\r");
    if (status <= 0) return -1; 

    CommandCode cmd = get_tcp_command(command_buf);

    switch (cmd) {
        case CMD_CRE: return handle_cre(client_fd); 
        case CMD_CLS: return handle_cls(client_fd);
        case CMD_LST: return handle_lst(client_fd);
        case CMD_SED: return handle_sed(client_fd);
        case CMD_RID: return handle_rid(client_fd);
        case CMD_CPS: return handle_cps(client_fd);
        case CMD_UNKNOWN:
        default:
            log_tcp_request(client_fd, command_buf, NULL);
            send_tcp_response(client_fd, "ERR\n");
            return -1;
    }
}

/**
 * @brief Logs incoming TCP requests with command, peer IP, port, and optional UID.
 *
 * This function is called at the beginning of request processing to provide
 * debugging and monitoring information. It extracts the peer's IP address and port
 * using getpeername() and prints them along with the command code and UID.
 *
 * Logging only occurs if verbose_mode is enabled in settings.
 *
 * @param fd TCP socket file descriptor.
 * @param command Null-terminated command code string (e.g., "CRE", "LST").
 * @param uid Optional UID associated with the request, or NULL if not applicable.
 */
void log_tcp_request(int fd, const char *command, const char *uid) {
    if (!settings.verbose_mode) return;

    struct sockaddr_in addr;
    socklen_t len = sizeof(addr);
    
    // Obtain peer IP and port
    if (getpeername(fd, (struct sockaddr *)&addr, &len) == -1) {
        printf("[REQUEST TCP] %s | UID: %s | (Unknown Peer)\n", command, uid ? uid : "N/A");
        return;
    }

    char ip_str[INET_ADDRSTRLEN];
    inet_ntop(AF_INET, &addr.sin_addr, ip_str, sizeof(ip_str));

    printf("[REQUEST TCP] %s from %s:%d | UID: %s\n", command, ip_str, ntohs(addr.sin_port), uid ? uid : "N/A");
}

/**
 * @brief Maps a command code string to its corresponding CommandCode enum value.
 *
 * This function performs a simple string-to-enum mapping for all valid TCP commands
 * (CRE, CLS, LST, SED, RID, CPS). Unknown command codes return CMD_UNKNOWN.
 *
 * @param code_str Null-terminated command code string (e.g., "CRE").
 * @return CommandCode enum value corresponding to the string, or CMD_UNKNOWN.
 */
CommandCode get_tcp_command(const char *code_str) {
    if (strcmp(code_str, "CRE") == 0) return CMD_CRE;
    if (strcmp(code_str, "CLS") == 0) return CMD_CLS;
    if (strcmp(code_str, "LST") == 0) return CMD_LST;
    if (strcmp(code_str, "SED") == 0) return CMD_SED;
    if (strcmp(code_str, "RID") == 0) return CMD_RID;
    if (strcmp(code_str, "CPS") == 0) return CMD_CPS;
    return CMD_UNKNOWN;
}