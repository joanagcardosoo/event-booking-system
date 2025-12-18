#include "../../include/constants.h"
#include "../../include/prototypes.h"
#include "../../include/globals.h"

int handle_create(const char *input) {
    char name[EVENT_NAME_LENGTH + 1];
    char event_fname[EVENT_FNAME_LENGTH + 1];
    char event_date[EVENT_DATETIME_LENGTH + 1];
    int num_atendees;
    int status;

    // Parse input to extract event details
    status = parse_create(input, name, event_fname, event_date, &num_atendees);
    if (status) return status;

    return create_event(name, event_fname, event_date, num_atendees);
}

int create_event(const char *name, const char *event_fname, const char *event_date, int num_atendees) {
    int fd;
    char response[TCP_CHUNK_SIZE];
    char tcp_header[TCP_CHUNK_SIZE]; 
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
    if (fsize > 10 * 1024 * 1024) { // METER CONSTANTE DE 10 MB TODO E VER SE É 10MB OU 10 MiB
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
        return ERR_FILE_READ;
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

    // TODO TALVEZ MUDAR ESTE BLOCO ACIMA PARA ISTO:
    /*
    // 4. ENVIAR FICHEIRO POR CHUNKS (Sem malloc!)
    // Lê 8192 bytes, Envia 8192 bytes, Repete.
    while ((n_read = fread(file_buffer, 1, sizeof(file_buffer), file)) > 0) {
        status = send_tcp_bytes(fd, file_buffer, n_read);
        if (status) {
            fclose(file);
            close(fd);
            return status;
        }
    }
    
    // Verificar se houve erro de leitura no disco
    if (ferror(file)) {
        fclose(file);
        close(fd);
        return ERR_FILE_READ;
    }

    fclose(file);
    */

    // End TCP Message with \n
    if (write(fd, "\n", 1) < 0) {
        close(fd);
        return ERR_TCP_WRITE;
    }

    // Read TCP Response
    status = read_until(fd, response, sizeof(response), "\n"); // TODO POSO MUDAR AS LOGICAS DOS TOKENS TODOS ABAIXOS PARA FAZER COMO NO SHOW E ELE LER UM DE CADA VEZ COM ESTE COMANDO, VER ISTO PRO CODIGO TODO, SIMPLESMENTE SER CONSISTENTE NO METODO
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