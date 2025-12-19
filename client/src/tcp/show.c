#include "../../include/constants.h"
#include "../../include/prototypes.h"
#include "../../include/globals.h"

/**
 * @brief Handles the parsing and execution of the 'show' command.
 *
 * This function parses the user input to extract the Event ID (EID).
 * If the format is correct, it delegates the network operation to the core
 * show_event() logic function.
 *
 * @param input The full command string entered by the user.
 * @return 0 on success, or an error code (ERR_TOO_FEW_ARGS, ERR_INVALID_EID, etc.).
 */
int handle_show(const char *input) {
    char eid[EID_LENGTH + 1];
    int status;

    // Parse input to extract EID
    status = parse_show(input, eid);
    if (status) return status;

    return show_event(eid);
}

/**
 * @brief Requests the details and file of a specific event from the server.
 *
 * This function performs the following steps:
 * 1. Establishes a TCP connection with the Event Server.
 * 2. Sends the protocol command: "SED EID".
 * 3. Reads the server response token by token (RSE status ...).
 * 4. If status is OK, sequentially reads the metadata (UID, Name, Date, etc.).
 * 5. calls download_file_from_socket() to save the event file locally.
 * 6. Prints the formatted event details to standard output.
 *
 * @param eid The ID of the event to show.
 * @return 0 on success, or an error code (ERR_UNKNOWN_EVENT, ERR_TCP_READ, etc.).
 */
int show_event(const char *eid) {
    int fd;
    int status;
    char tcp_header[TCP_CHUNK_SIZE];
    char token[128]; // TODO MUDAR ESTE 128 PARA UMA CONSTANTE, OU VER SE QUERO ISTO OU SE PD SER MAIS PEQUENO
    const char *delimiters;

    // Connect to Server
    status = connect_to_server(ESIP, ESPORT, &fd);
    if (status != 0) return status;

    // Send Request: "SED EID\n"
    snprintf(tcp_header, sizeof(tcp_header), "SED %s\n", eid);

    status = send_tcp_bytes(fd, tcp_header, strlen(tcp_header));
    if (status) {
        close(fd); 
        return status;
    }

    // Read Header (Protocol: RSE status ...)

    // A. Read code "RSE"
    delimiters = " \n";

    status = read_until(fd, token, sizeof(token), delimiters);
    if (status) {
        close(fd); 
        return status;
    }

    if (strcmp(token, "RSE") != 0) {
        close(fd);
        return ERR_UNKNOWN_SERVER_REPLY;
    }

    // B. Read Status
    status = read_until(fd, token, sizeof(token), delimiters);
    if (status) {
        close(fd); 
        return status;
    }

    // C. Verify Status
    if (strcmp(token, "NOK") == 0) {
        close(fd);
        return ERR_UNKNOWN_EVENT;
    }
    if (strcmp(token, "OK") != 0) {
        close(fd);
        return ERR_UNKNOWN_SERVER_REPLY;
    }

    // Read Event Metadata (If OK)
    // Order: UID name date time total reserved fname fsize
    
    char uid[UID_LENGTH + 1], name[EVENT_NAME_LENGTH + 1], date[DATE_LENGTH + 1], time[TIME_LENGTH + 1], fname[EVENT_FNAME_LENGTH + 1];
    int total, reserved;
    long fsize;

    // Sequential reading using read_until TODO THIS IS VERY UGLY SEE IF I CAN MAKE IT PRETTIER
    if ((status = read_until(fd, uid, sizeof(uid), delimiters))) {close(fd); return status;}
    if ((status = read_until(fd, name, sizeof(name), delimiters))) {close(fd); return status;}
    if ((status = read_until(fd, date, sizeof(date), delimiters))) {close(fd); return status;}
    if ((status = read_until(fd, time, sizeof(time), delimiters))) {close(fd); return status;}
    if ((status = read_until(fd, token, sizeof(token), delimiters))) {close(fd); return status;}
    total = atoi(token);
    if ((status = read_until(fd, token, sizeof(token), delimiters))) {close(fd); return status;}
    reserved = atoi(token);
    if ((status = read_until(fd, fname, sizeof(fname), delimiters))) {close(fd); return status;}
    if ((status = read_until(fd, token, sizeof(token), delimiters))) {close(fd); return status;}
    fsize = atol(token);

    // Download Event File
    status = download_file_from_socket(fd, fname, fsize); // TODO QUERO QUE O FILE SEJA DOWNLOADED PRA MESMA PASTA ONDE O CLIENTE ESTÁ A CORRER OU CRIAR UMA NOVA PASTA PRA METER OS FICHEIROS DO SHOW PERGUNTAR AO BRANQUINHO
    close(fd);
    if (status != 0) return status;

    // Show Final Details
    printf("\n--- Event Details ---\n");
    printf("EID:        %s\n", eid);
    printf("Title:      %s\n", name);
    printf("Organizer:  %s\n", uid);
    printf("Date:       %s %s\n", date, time);
    printf("Attendance: %d / %d\n", reserved, total);
    printf("File:       %s (%ld bytes)\n", fname, fsize);
    
    return 0;
}