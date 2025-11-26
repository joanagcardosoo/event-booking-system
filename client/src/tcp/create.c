#include "../../include/constants.h"
#include "../../include/prototypes.h"
#include "../../include/globals.h"

int handle_create(const char *input) {
    char event_name[EVENT_NAME_LENGTH + 1]; // nao pode ter espaços (single word)
    char event_fname[EVENT_FILE_SIZE + 1];
    char event_date[EVENT_DATE_LENGTH + 1];
    int num_atendees;
    int status;

    // Parse input to extract event details
    status = parse_create(input, event_name, event_fname, event_date, &num_atendees);
    if (status) return status;

    return create_event(event_name, event_fname, event_date, num_atendees);
}

int create_event(const char *event_name, const char *event_fname, const char *event_date, int num_atendees) {
    int fd;
    char response[MAX_TCP_RESPONSE_SIZE];
    int status;

    status = connect_to_server(ESIP, ESPORT, &fd);
    if (status != 0) return status;

    FILE *file = fopen(event_fname, "rb");
    if (!file) {
        close(fd);
        return ERR_FILE_OPEN; // TODO, ACTUALLY DEFINE THIS ERROR
    }

    fseek(file, 0, SEEK_END);
    long fsize = ftell(file);
    fseek(file, 0, SEEK_SET);

    if (fsize < 0 || fsize > EVENT_FILE_SIZE) {
        fclose(file);
        close(fd);
        return ERR_FILE_TOO_BIG; // TODO, ACTUALLY DEFINE THIS ERROR
    }

    // 4) Construir o header da mensagem
    // Formato:
    // CRE UID PASS name date attendees fname fsize <seguido de Fdata>
    char header[200]; // TODO, CONTAR BEM O TAMANHO
    int len = snprintf(header, sizeof(header),
                       "CRE %s %s %s %s %d %s %ld ",
                       UID,
                       PASSWORD,
                       event_name,
                       event_date,
                       num_atendees,
                       event_fname,
                       fsize);

    if (len <= 0 || len >= (int)sizeof(header)) {
        fclose(file);
        close(fd);
        return 0; // TODO DEFINE ERROR
    }

    // 5) Enviar header (sem Fdata ainda)
    status = send_tcp_message(fd, header);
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
    // TODO meter isto no parser.c????
    
    // Token 1: Código ("RLS")
    char *token = strtok(response, " \n");
    if (token == NULL || strcmp(token, "RLS") != 0) {
        return ERR_UNKNOWN_SERVER_REPLY;
    }

    // Token 2: Status ("OK" ou "NOK")
    token = strtok(NULL, " \n");
    if (token == NULL) return ERR_UNKNOWN_SERVER_REPLY;

    if (strcmp(token, "NOK") == 0) {
        printf("No events available.\n");
        return 0;
    } // Meter aqui uma message no return TODO 
    else if (strcmp(token, "OK") != 0) return ERR_UNKNOWN_SERVER_REPLY;

    // Token 3...N: Lista de Eventos
    // Formato: [ EID name state date ] (4 itens por evento)
    
    printf("Available Events:\n");

    char *eid = strtok(NULL, " \n");
    char *name = strtok(NULL, " \n");
    char *state = strtok(NULL, " \n");
    char *date = strtok(NULL, " \n");

    while (eid != NULL && name != NULL && state != NULL && date != NULL) {
        // state_to_string é a função que já fizeste para o myevents
        printf("  - Event %s: %s (Date: %s, Status: %s)\n", 
               eid, name, date, state_to_string(state));
        // TODO meter esta funcao state_to_string num utils.c
        // Ler o próximo grupo de 4
        eid = strtok(NULL, " \n");
        name = strtok(NULL, " \n");
        state = strtok(NULL, " \n");
        date = strtok(NULL, " \n");
    }
    */

    return 0;
}