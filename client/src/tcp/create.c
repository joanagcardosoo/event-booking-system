#include "../../include/constants.h"
#include "../../include/prototypes.h"
#include "../../include/globals.h"

// A VERIFICAR:
// SE O USER TA LOGGED IN
// SE OS ARGS DO INPUT ESTAO CERTOS/ VÁLIDOS
// -> EVENT_NAME - SINGLE WORD, <= EVENT_NAME_LENGTH
// -> EVENT_FNAME - FICHEIRO EXISTE, <= EVENT_FILE_SIZE
// -> EVENT_DATE - FORMATO "DD-MM-YYYY HH:MM", DATA VÁLIDA
// -> NUM_ATENDEES - INTEGER, ENTRE EVENT_MIN_ATTENDEES E EVENT_MAX_ATTENDEES

// FORMATO INPUT: 
// -> CREATE event_name event_fname event_date num_atendees

int handle_create(const char *input) {
    char name[EVENT_NAME_LENGTH + 1]; // nao pode ter espaços (single word)
    char event_fname[EVENT_FNAME_LENGTH + 1];
    char event_date[EVENT_DATE_LENGTH + 1];
    int num_atendees;
    int status;

    // Parse input to extract event details
    status = parse_create(input, name, event_fname, event_date, &num_atendees);
    if (status) return status;

    return create_event(name, event_fname, event_date, num_atendees);
}

int create_event(const char *name, const char *event_fname, const char *event_date, int num_atendees) {
    int fd;
    char response[MAX_TCP_RESPONSE_SIZE];
    char data_buffer[EVENT_FILE_MAX_SIZE]; // devia ser mem dinamica? malloc? 
    int status;
    
    //if (!LOGGED_IN) return ERR_NOT_LOGGED_IN; // descomentar depois de testar e pôr o erro no errors.c

    status = connect_to_server(ESIP, ESPORT, &fd);
    if (status != 0) return status;

    FILE *file = fopen(event_fname, "rb");
    if (!file) {
        close(fd);
        return ERR_FILE_OPEN;
    }

    fseek(file, 0, SEEK_END);
    long fsize = ftell(file);
    fseek(file, 0, SEEK_SET);

    if (fsize <= 0 || fsize > EVENT_FILE_MAX_SIZE) { 
        fclose(file);
        close(fd);
        return (fsize <= 0) ? ERR_FILE_EMPTY : ERR_FILE_TOO_BIG; 
    }

    size_t bytes_read = fread(data_buffer, 1, fsize, file);

    fclose(file);

    if (bytes_read != fsize) {
        close(fd);
        return ERR_READING_FILE;
    }

    // Formato:
    // CRE UID PASS name date attendees fname fsize Fdata
    char tcp_message[MAX_TCP_MESSAGE_SIZE]; // TODO ns se este size esta bem, inventei
    snprintf(tcp_message, sizeof(tcp_message),
            "CRE %s %s %s %s %d %s %ld ",
            UID,
            PASSWORD,
            name,
            event_date,
            num_atendees,
            event_fname,
            fsize);

    // Enviar message (sem Fdata ainda)
    status = send_tcp_message(fd, tcp_message);
    if (status != 0) {
        close(fd);
        return status;
    }

    status = send_tcp_bytes(fd, data_buffer, fsize);
    if (status != 0) {
        close(fd);
        return status;
    }

    status = read_tcp_socket(fd, response, sizeof(response));
    if (status != 0) {
        close(fd);
        return status;
    }
    close(fd);
    /*
    LIDAR COM A RESPOSTA DO SERVIDOR AQUI
    */

    return 0;
}