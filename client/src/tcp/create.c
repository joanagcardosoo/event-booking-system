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
    int num_atendees; // entre 10 e 999 TODO ver se verificamos isto
    int status;

    // Parse input to extract event details
    status = parse_create(input, name, event_fname, event_date, &num_atendees);
    if (status) return status;

    printf("Creating event: %s, %s, %s, %d\n", name, event_fname, event_date, num_atendees); // TODO remover depois de testar, debug print

    return create_event(name, event_fname, event_date, num_atendees);
}

int create_event(const char *name, const char *event_fname, const char *event_date, int num_atendees) {
    int fd;
    char response[MAX_TCP_RESPONSE_SIZE];
    char *data_buffer = malloc(EVENT_FILE_MAX_SIZE);
    if (data_buffer == NULL) return ERR_MEMORY_ALLOCATION;

    if (!LOGGED_IN) return ERR_NOT_LOGGED_IN; // descomentar depois de testar e pôr o erro no errors.c

    FILE *file = fopen(event_fname, "rb"); // TODO este file se calhar devia estar na pasta tcp mas para isso temos de por o path: /tcp/filename
    if (!file) {
        printf("Failed to open file: %s\n", event_fname); // TODO remover depois de testar
        free(data_buffer);
        return ERR_FILE_OPEN;
    }

    fseek(file, 0, SEEK_END);
    long fsize = ftell(file);
    fseek(file, 0, SEEK_SET);

    if (fsize <= 0 || fsize > EVENT_FILE_MAX_SIZE) { 
        fclose(file);
        free(data_buffer);
        return (fsize <= 0) ? ERR_FILE_EMPTY : ERR_FILE_TOO_BIG; 
    }

    size_t bytes_read = fread(data_buffer, 1, fsize, file);

    printf("\n--- DEBUG START: Conteúdo do Buffer (%ld bytes) ---\n", fsize);
    
    // Escreve o buffer diretamente no output do terminal
    fwrite(data_buffer, 1, fsize, stdout); 
    
    printf("\n--- DEBUG END ---\n");

    fclose(file);

    if (bytes_read != fsize) {
        free(data_buffer);
        return ERR_READING_FILE;
    }

    int status;

    status = connect_to_server(ESIP, ESPORT, &fd);

    if (status != 0) {
        free(data_buffer);
        return status;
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
        free(data_buffer);
        close(fd);
        return status;
    }

    // Enviar Fdata
    status = send_tcp_bytes(fd, data_buffer, fsize);
    if (status != 0) {
        free(data_buffer);
        close(fd);
        return status;
    }

    free(data_buffer);

    status = read_tcp_socket(fd, response, sizeof(response));
    if (status != 0) {
        close(fd);
        return status;
    }

    close(fd);
    /*
    LIDAR COM A RESPOSTA DO SERVIDOR AQUI
    */

    // O GEMINI DEIXOU ME VARIAS CENAS PRA MELHORAR,
    // AGR TOU A BEBER , QD TIVER MENOS ALCOOLIZADO VEJO
    // MAS EM GERAL YA TA FIXE, E AMNH POSSO FAZERR A PARTE DE
    //LIDAR COM A RESPOSTA DO SERVER SE TIVER TEMPO
    return 0;
}