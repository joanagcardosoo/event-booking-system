#include "../../include/constants.h"
#include "../../include/prototypes.h"
#include "../../include/globals.h"

/**
 * @brief Handles the parsing and execution of the 'create' command.
 *
 * This function parses the user input to extract the event name, filename,
 * date, and number of attendees. It validates the input format and logic.
 * If correct, it delegates the file reading and network operation to the
 * core create_event() logic function.
 *
 * @param input The full command string entered by the user.
 * @return 0 on success, or an error code (ERR_INVALID_DATE, ERR_FILE_OPEN, etc.).
 */
int handle_create(const char *input) {
    char name[EVENT_NAME_LENGTH + 1];
    char event_fname[EVENT_FNAME_LENGTH + 1];
    char event_date[EVENT_DATETIME_LENGTH + 1];
    int num_atendees;
    int status = NO_ERR;

    // Parse input to extract event details
    status = parse_create(input, name, event_fname, event_date, &num_atendees);
    if (status) return status;

    return create_event(name, event_fname, event_date, num_atendees);
}

/**
 * @brief Sends a request to create a new event to the server via TCP.
 *
 * This function performs the following steps:
 * 1. Checks if the user is locally logged in.
 * 2. Opens and reads the specified description file into memory.
 * 3. Establishes a TCP connection with the Event Server.
 * 4. Sends the protocol header: "CRE UID pass name date seats fname fsize ".
 * 5. Sends the file binary data followed by a newline.
 * 6. Reads the server response ("RCE status") into a buffer.
 * 7. Parses the status code and prints the new Event ID if successful.
 *
 * @note This function loads the entire file into memory (malloc). 
 * File size limit is set to 10MB.
 *
 * @param name The name/title of the event.
 * @param event_fname The filename of the description file (PDF/Text/Img).
 * @param event_date The date and time of the event (DD-MM-YYYY HH:MM).
 * @param num_atendees The maximum number of seats available.
 * @return 0 on success, or an error code (ERR_FILE_TOO_BIG, ERR_CREATE_FAILED, etc.).
 */
int create_event(const char *name, const char *event_fname, const char *event_date, int num_atendees) {
    int fd;
    char response[TCP_CHUNK_SIZE];
    char tcp_header[TCP_CHUNK_SIZE]; 
    long fsize;
    FILE *file;
    char *data_buffer;
    int status = NO_ERR;

    if (!LOGGED_IN) return ERR_NOT_LOGGED_IN;

    // Open file (Binary mode for images/PDFs)
    file = fopen(event_fname, "rb");
    if (!file) return ERR_FILE_OPEN;

    // Get file size
    fseek(file, 0, SEEK_END);
    fsize = ftell(file);
    fseek(file, 0, SEEK_SET);

    // Validate file size (Limit: 10MB)
    if (fsize > EVENT_FILE_MAX_SIZE) {
        fclose(file);
        return ERR_FILE_TOO_BIG; 
    }

    // Allocate memory buffer
    data_buffer = malloc(fsize);
    if (data_buffer == NULL) {
        fclose(file);
        return ERR_MEMORY_ALLOCATION;
    }

    // Read file into memory
    if (fread(data_buffer, 1, fsize, file) != (size_t)fsize) {
        free(data_buffer);
        fclose(file);
        return ERR_FILE_READ;
    }

    fclose(file); // File no longer needed

    // Connect to Server
    status = connect_to_server(ESIP, ESPORT, &fd);
    if (status) {
        free(data_buffer);
        return status;
    }

    // Prepare Header
    // Protocol: CRE UID pass name date attendees fname fsize
    snprintf(tcp_header, sizeof(tcp_header), "CRE %s %s %s %s %d %s %ld ", 
             UID, PASSWORD, name, event_date, num_atendees, event_fname, fsize);
    
    // Send Header
    status = send_tcp_bytes(fd, tcp_header, strlen(tcp_header));
    if (status) {
        free(data_buffer);
        close(fd);
        return status;
    }

    // Send File Data (Binary)
    status = send_tcp_bytes(fd, data_buffer, fsize);
    free(data_buffer); // Free memory immediately after sending
    if (status) {
        close(fd);
        return status;
    }

    // Send final newline (Protocol requirement)
    if (write(fd, "\n", 1) < 0) {
        close(fd);
        return ERR_TCP_WRITE;
    }

    // Read Full Response Line
    status = read_until(fd, response, sizeof(response), "\n");
    close(fd);
    if (status) return status;

    // Parse Response

    // First token: Command Code ("RCE" or potentially "ERR")
    char *token = strtok(response, " \n");
    if (token == NULL) return ERR_UNKNOWN_SERVER_REPLY;

    // Check for explicit Protocol Error first
    if (strcmp(token, "ERR") == 0) return ERR_PROTO_SERVER_REPLY;
    if (strcmp(token, "RCE") != 0) return ERR_UNKNOWN_SERVER_REPLY;

    // Second token: Status Code ("OK", "NOK", "NLG", "WRP")
    token = strtok(NULL, " \n");
    if (token == NULL) return ERR_UNKNOWN_SERVER_REPLY;

    // Handle Status
    if (strcmp(token, "OK") == 0) {
        char *eid = strtok(NULL, " \n");
        if (eid != NULL) 
            printf("Event created successfully. EID: %s\n", eid);
        else 
            printf("Event created, but server did not send EID.\n");
        return 0;
    } 
    else if (strcmp(token, "NOK") == 0) return ERR_CREATE_FAILED;
    else if (strcmp(token, "NLG") == 0) return ERR_NOT_LOGGED_IN;
    else if (strcmp(token, "WRP") == 0) return ERR_WRONG_PASSWORD;
    else if (strcmp(token, "ERR") == 0) return ERR_PROTO_SERVER_REPLY; // Explicit check inside status position too
    else return ERR_UNKNOWN_SERVER_REPLY;
}