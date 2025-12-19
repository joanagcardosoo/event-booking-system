#include "../../include/constants.h"
#include "../../include/prototypes.h"
#include "../../include/globals.h"

/**
 * @brief Establishes a TCP connection to a specific server.
 *
 * This function creates a socket (IPv4, Stream), parses the IP address,
 * and attempts to connect to the specified port.
 *
 * @param server_ip String containing the server's IPv4 address.
 * @param server_port The port number to connect to.
 * @param fd_out Pointer to an integer where the resulting socket descriptor will be stored.
 * @return 0 on success, or an error code (ERR_TCP_SOCKET_CREATION, ERR_TCP_INVALID_IP, etc.).
 */
int connect_to_server(const char *server_ip, int server_port, int *fd_out) {
    int fd;
    struct sockaddr_in server_addr;
    int convert_status;
    struct timeval timeout;

    // Create TCP socket
    // AF_INET: IPv4 address family
    // SOCK_STREAM: Stream socket type (TCP)
    fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0) return ERR_TCP_SOCKET_CREATION;

    // Configure server address structure
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(server_port); 
    
    // Convert IP string to binary representation
    convert_status = inet_pton(AF_INET, server_ip, &server_addr.sin_addr);
    if (convert_status == 0) {
        // Invalid IP string format
        close(fd);
        return ERR_TCP_INVALID_IP;
    } 
    else if (convert_status == -1) {
        // Other inet_pton error
        close(fd);
        return ERR_TCP_INET_PTON;
    }

    timeout.tv_sec = TV_SEC;
    timeout.tv_usec = TV_USEC;
    if (setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout)) < 0) {
        close(fd);
        return ERR_TCP_SOCKET_OPTIONS;
    }

    // TCP Handshake / Connection
    // Blocks until connection is established or fails
    if (connect(fd, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        close(fd);
        return ERR_TCP_CONNECTION;
    }

    *fd_out = fd;

    return 0; 
}

/**
 * @brief Sends a specific amount of data via a TCP socket.
 *
 * Loops until all bytes are written to ensure the entire buffer is sent,
 * handling partial writes that may occur in TCP.
 *
 * @param fd The socket file descriptor.
 * @param buffer Pointer to the data to be sent.
 * @param len Number of bytes to send.
 * @return 0 on success, or ERR_TCP_WRITE on failure.
 */
int send_tcp_bytes(int fd, const char *buffer, size_t len) {
    size_t total_written = 0;

    while (total_written < len) {
        ssize_t bytes_written = write(fd, buffer + total_written, len - total_written);
        
        if (bytes_written < 0) return ERR_TCP_WRITE;
        
        total_written += bytes_written;
    }
    return 0;
}

/**
 * @brief Reads from a socket byte-by-byte until a delimiter is found.
 *
 * This function skips initial leading delimiters (useful for cleaning up 
 * server protocol issues) and then reads until it encounters one of the 
 * specified delimiter characters or the buffer is full.
 *
 * @param fd The socket file descriptor.
 * @param buffer Buffer to store the read string.
 * @param size Maximum size of the buffer.
 * @param delimiters String containing the stop characters (e.g., "\n" or " \n").
 * @return 0 on success, or ERR_TCP_READ on failure/EOF.
 */
int read_until(int fd, char *buffer, size_t size, const char *delimiters) {
    size_t bytes_read = 0;
    memset(buffer, 0, size);
    char c;
    ssize_t res;

    // Skip leading delimiters (Handling potential extra spaces sent by server)
    while (TRUE) {
        res = read(fd, &c, 1);
        if (res <= 0) return ERR_TCP_READ; // Error or EOF immediately

        // If it is NOT a delimiter (found the first real character), start storing
        if (strchr(delimiters, c) == NULL) {
            buffer[bytes_read] = c; 
            bytes_read++;
            break; // Exit the "skip" loop
        }
        // If it is a delimiter, continue reading to skip it...
    }

    // Read the rest of the message until the next delimiter
    while (bytes_read < size - 1) {
        res = read(fd, &c, 1);

        if (res == 0) break; // EOF (Connection closed)
        if (res < 0) return ERR_TCP_READ;

        // Check if the read character is in the delimiters list
        if (strchr(delimiters, c) != NULL) break;

        buffer[bytes_read] = c;
        bytes_read++;
    }

    buffer[bytes_read] = '\0';
    return 0; 
}

/**
 * @brief Downloads a binary file from the socket and saves it to disk.
 *
 * Reads exactly 'fsize' bytes from the socket and writes them to the
 * specified filename. If the file already exists, it is overwritten.
 *
 * @param fd The socket file descriptor.
 * @param fname The name of the file to save locally.
 * @param fsize The total number of bytes to expect from the server.
 * @return 0 on success, or an error code (ERR_FILE_CREATE, ERR_TCP_READ, etc.).
 */
int download_file_from_socket(int fd, const char *fname, long fsize) {
    char unique_path[512];
    
    // Generate unique path inside "event_files/"
    get_unique_filepath(fname, unique_path, sizeof(unique_path));
    
    // Notify user where the file is actually being saved
    if (strcmp(fname, unique_path) != 0) {
        printf("\nSaving file as: %s\n", unique_path); 
    }

    // Open file in binary write mode (Overwrites existing files)
    FILE *file = fopen(unique_path, "wb"); 
    if (!file) return ERR_FILE_CREATE;

    char buffer[TCP_CHUNK_SIZE];
    long bytes_received = 0;
    ssize_t n_read;

    while (bytes_received < fsize) {
        // Calculate remaining bytes to avoid reading past the expected size
        long bytes_to_read = fsize - bytes_received;
        if (bytes_to_read > (long)sizeof(buffer))
            bytes_to_read = sizeof(buffer);

        // Read chunk from socket
        n_read = read(fd, buffer, bytes_to_read);
        
        if (n_read <= 0) {
            // Network error or premature EOF
            fclose(file);
            remove(unique_path); // Delete the incomplete/corrupted file
            return ERR_TCP_READ; 
        }

        // Write chunk to disk
        if (fwrite(buffer, 1, n_read, file) != (size_t)n_read) {
            fclose(file);
            remove(unique_path); 
            return ERR_FILE_WRITE; 
        }
        
        bytes_received += n_read;
    }
    
    fclose(file);
    return 0; 
}

/**
 * @brief Helper function to generate a unique file path in 'event_files' directory.
 *
 * Checks if the directory exists (creates it if not). Then checks if the file
 * already exists. If it does, appends (1), (2), etc. to the filename until
 * a unique name is found.
 *
 * @param fname The original filename received from server.
 * @param output_path Buffer to store the resulting full path.
 * @param max_len Size of the output buffer.
 */
void get_unique_filepath(const char *fname, char *output_path, size_t max_len) {
    const char *dir = "event_files";
    char base_name[256] = {0};
    char extension[64] = {0};
    int counter = 1;

    // Create directory if it doesn't exist
    struct stat st = {0};
    if (stat(dir, &st) == -1) {
        mkdir(dir, 0700); // Read/Write/Execute for owner
    }

    // Parse filename (separate name and extension)
    const char *dot = strrchr(fname, '.');
    if (dot) {
        size_t name_len = dot - fname;
        if (name_len > sizeof(base_name) - 1) name_len = sizeof(base_name) - 1;
        strncpy(base_name, fname, name_len);
        strncpy(extension, dot, sizeof(extension) - 1);
    } else {
        strncpy(base_name, fname, sizeof(base_name) - 1);
    }

    // Construct initial path: event_files/filename.ext
    snprintf(output_path, max_len, "%s/%s%s", dir, base_name, extension);

    // Check for collision and increment counter if necessary
    while (access(output_path, F_OK) == 0) {
        // File exists, try: event_files/filename(N).ext
        snprintf(output_path, max_len, "%s/%s(%d)%s", dir, base_name, counter, extension);
        counter++;
    }
}