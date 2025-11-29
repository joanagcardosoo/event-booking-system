#include "../../include/constants.h"
#include "../../include/prototypes.h"
#include "../../include/globals.h"

int handle_create(const char *input) {
    char name[EVENT_NAME_LENGTH + 1];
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
    char tcp_header[MAX_TCP_MESSAGE_SIZE]; 
    long fsize;
    FILE *file;
    int status; // TODO PASSAR A DECLARAR TODAS AS VARIAVEIS SO QUANDO ELAS SAO USADAS PELA PRIMEIRA VEZ. PERGUNTAR OQ BRANQUINHO PREFERE

    if (!LOGGED_IN) return ERR_NOT_LOGGED_IN;

    file = fopen(event_fname, "rb"); // rb é necessário para imagens/pdf
    if (!file) return ERR_FILE_OPEN;

    // Get file size
    fseek(file, 0, SEEK_END);
    fsize = ftell(file);
    fseek(file, 0, SEEK_SET);

    // Validações de tamanho (PDF limite: 10MB) TODO verificar se quero mb ou mib
    if (fsize > 10 * 1024 * 1024) { 
        fclose(file);
        return ERR_FILE_TOO_BIG; 
    }

    // Allocate the buffer with exact file size
    char *data_buffer = malloc(fsize);
    if (data_buffer == NULL) {
        fclose(file);
        return ERR_MEMORY_ALLOCATION;
    }

    // Read the file into memory
    if (fread(data_buffer, 1, fsize, file) != fsize) {
        free(data_buffer);
        fclose(file);
        return ERR_READING_FILE;
    }

    fclose(file); // Já não precisamos do ficheiro aberto

    // Connect to Server
    status = connect_to_server(ESIP, ESPORT, &fd);
    if (status) {
        free(data_buffer);
        return status;
    }

    // Prepare TCP Header
    // Protocol: CRE UID pass name date attendees fname fsize Fdata
    // TODO VERIFICAR ESTA NOTA ABAIXO
    // Nota: O espaço no final da string é importante para separar do ficheiro
    snprintf(tcp_header, sizeof(tcp_header), "CRE %s %s %s %s %d %s %ld ", UID, PASSWORD, name, event_date, num_atendees, event_fname, fsize);

    // Send TCP Header
    status = send_tcp_bytes(fd, tcp_header, strlen(tcp_header));
    if (status) {
        free(data_buffer);
        close(fd);
        return status;
    }

    // Send File Data (Binary)
    status = send_tcp_bytes(fd, data_buffer, fsize);
    free(data_buffer);
    if (status) {
        close(fd);
        return status;
    }

    // End TCP Message with \n
    if (write(fd, "\n", 1) < 0) {
        close(fd);
        return ERR_TCP_WRITE;
    }

    // Read TCP Response
    status = read_tcp_socket(fd, response, sizeof(response));
    close(fd);
    if (status) return status;

    // Process Server Response

    // Response Code: RCE
    char *token = strtok(response, " \n");
    if (token == NULL || strcmp(token, "RCE") != 0)
        return ERR_UNKNOWN_SERVER_REPLY;

    // Status: OK, NOK, NLG, WRP
    token = strtok(NULL, " \n");
    if (token == NULL) return ERR_UNKNOWN_SERVER_REPLY;

    printf("Debug: Create event server response token: %s\n", token); // TODO REMOVER ISTO DEPOIS DE TESTAR

    if (strcmp(token, "OK") == 0) {
        char *eid = strtok(NULL, " \n");
        if (eid != NULL) 
            printf("Event created successfully. EID: %s\n", eid);
        else 
            printf("Event created, but server did not send EID.\n");
    } 
    else if (strcmp(token, "NOK") == 0) return ERR_CREATE_FAILED;
    else if (strcmp(token, "NLG") == 0) return ERR_NOT_LOGGED_IN;
    else if (strcmp(token, "WRP") == 0) return ERR_WRONG_PASSWORD;
    else return ERR_UNKNOWN_SERVER_REPLY; // TODO PARA TODOS OS COMANDOS O SERVER TB PODE MANDAR "ERR" DAR HANDLE A ISSO

    /*Each request or reply message ends with the character “\n”.
For replies including the status field it takes the value ERR when the syntax of the
request message was incorrect or when the parameter values take invalid values.
If an unexpected protocol message is received, the reply is ERR*/

    return 0;
}