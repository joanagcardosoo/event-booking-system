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
/*
int create_event(const char *name, const char *event_fname, const char *event_date, int num_atendees) {
    int fd;
    char response[MAX_TCP_RESPONSE_SIZE];
    FILE *file;
    long fsize;
    size_t bytes_read;
    int status;
    char *data_buffer = malloc(EVENT_FILE_MAX_SIZE); // TODO ISTO NAO É SÓ METER 10MB TINHA UM POREM QLQ
    if (data_buffer == NULL) return ERR_MEMORY_ALLOCATION;

    if (!LOGGED_IN) return ERR_NOT_LOGGED_IN;
    // TODO METER ESTE FILE NOUTRA PASTA E NAO NO SRC
    file = fopen(event_fname, "rb"); // TODO este file se calhar devia estar na pasta tcp mas para isso temos de por o path: /tcp/filename
    if (!file) {
        printf("Failed to open file: %s\n", event_fname); // TODO remover depois de testar
        free(data_buffer);
        return ERR_FILE_OPEN;
    }

    fseek(file, 0, SEEK_END);
    fsize = ftell(file); // get file size
    fseek(file, 0, SEEK_SET);

    if (fsize <= 0 || fsize > EVENT_FILE_MAX_SIZE) {  // TODO 10MB É IGUAL A 10 MiB?
        fclose(file);
        free(data_buffer);
        return (fsize <= 0) ? ERR_FILE_EMPTY : ERR_FILE_TOO_BIG; 
    } // TODO posso fazer uma coisa deste genero para o TOOmany args e TOOfew args nos parsers, ou meter aqui como estar no parser,ver oq gosto mais

    bytes_read = fread(data_buffer, 1, fsize, file);

    fclose(file);

    if (bytes_read != fsize) {
        free(data_buffer);
        return ERR_READING_FILE;
    }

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
    status = send_tcp_bytes(fd, tcp_message, strlen(tcp_message));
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
    /
    LIDAR COM A RESPOSTA DO SERVIDOR AQUI
    /

    // O GEMINI DEIXOU ME VARIAS CENAS PRA MELHORAR,
    // AGR TOU A BEBER , QD TIVER MENOS ALCOOLIZADO VEJO
    // MAS EM GERAL YA TA FIXE, E AMNH POSSO FAZERR A PARTE DE
    //LIDAR COM A RESPOSTA DO SERVER SE TIVER TEMPO
    return 0;
}*/

int create_event(const char *name, const char *event_fname, const char *event_date, int num_atendees) {
    int fd;
    char response[MAX_TCP_RESPONSE_SIZE];
    long fsize;
    FILE *file;
    int status;

        // isto vem do parser: TODO devia verificar se o ficheiro fname existe aqui? e já agora se tem as dimensoes certas?
    // ou posso deixar para a create_event? já que lá ja vou ter de abrir o ficheiro de qualquer maneira
    // SOLUCAO DO CHAT: DEIXAR PRO CREATE EVENTS : TODO

    // 1. Verificar Login (Descomenta quando tiveres o erro definido)
    if (!LOGGED_IN) return ERR_NOT_LOGGED_IN;

    // 2. Abrir Ficheiro e Medir Tamanho
    file = fopen(event_fname, "rb"); // rb é CRUCIAL para imagens/pdf
    if (!file) {
        printf("Error: File not found '%s'\n", event_fname);
        return -5; // Usa um código apropriado
    }

    fseek(file, 0, SEEK_END);
    fsize = ftell(file);
    fseek(file, 0, SEEK_SET);

    // Validações de tamanho (PDF limite: 10MB) TODO
    if (fsize > 10 * 1024 * 1024) { 
        fclose(file);
        return -5; 
    }

    // 3. Alocar buffer do tamanho EXATO do ficheiro (Otimização)
    char *data_buffer = malloc(fsize);
    if (data_buffer == NULL) {
        fclose(file);
        return ERR_MEMORY_ALLOCATION;
    }

    // 4. Ler o ficheiro para a memória
    if (fread(data_buffer, 1, fsize, file) != fsize) {
        free(data_buffer);
        fclose(file);
        return ERR_READING_FILE;
    }
    fclose(file); // Já não precisamos do ficheiro aberto

    // 5. Conectar ao Servidor
    status = connect_to_server(ESIP, ESPORT, &fd);
    if (status != 0) {
        free(data_buffer);
        return status;
    }

    // 6. Preparar Header
    // Protocolo: CRE UID pass name date attendees fname fsize Fdata
    char tcp_header[MAX_TCP_MESSAGE_SIZE]; 
    
    // Nota: O espaço no final da string é importante para separar do ficheiro
    snprintf(tcp_header, sizeof(tcp_header),
            "CRE %s %s %s %s %d %s %ld ",
            UID, PASSWORD, name, event_date, num_atendees, event_fname, fsize);

    // 7. Enviar Header
    if (send_tcp_bytes(fd, tcp_header, strlen(tcp_header)) != 0) {
        free(data_buffer); close(fd); return ERR_TCP_WRITE;
    }

    // 8. Enviar Dados do Ficheiro (Binário)
    if (send_tcp_bytes(fd, data_buffer, fsize) != 0) {
        free(data_buffer); close(fd); return ERR_TCP_WRITE;
    }
    free(data_buffer); // Liberta a memória assim que enviares

    // 9. CORREÇÃO CRÍTICA: Enviar o \n final
    // O protocolo exige que a mensagem termine com \n 
    if (write(fd, "\n", 1) < 0) {
        close(fd); return ERR_TCP_WRITE;
    }

    // 10. Ler Resposta
    status = read_tcp_socket(fd, response, sizeof(response));
    close(fd); // Fecha logo a conexão [cite: 505]

    if (status != 0) return status; // Se read_tcp retornar erro

    // --- 11. PARSE DA RESPOSTA (O que pediste) ---
    // Protocolo: RCE status [EID] [cite: 498]

    char *token = strtok(response, " \n");
    if (token == NULL || strcmp(token, "RCE") != 0) {
        return ERR_UNKNOWN_SERVER_REPLY;
    }

    token = strtok(NULL, " \n"); // Status (OK, NOK, etc.)
    if (token == NULL) return ERR_UNKNOWN_SERVER_REPLY;

    if (strcmp(token, "OK") == 0) {
        char *eid = strtok(NULL, " \n");
        if (eid != NULL) {
            printf("Event created successfully. EID: %s\n", eid);
        } else {
            printf("Event created, but server did not send EID.\n");
        }
        return 0; // Sucesso
    } 
    else if (strcmp(token, "NOK") == 0) {
        printf("Create failed (Server returned NOK).\n");
        return 0; // Erro lógico do servidor, não do cliente
    }
    else if (strcmp(token, "NLG") == 0) return ERR_NOT_LOGGED_IN; // [cite: 500]
    else if (strcmp(token, "WRP") == 0) return ERR_WRONG_PASSWORD; // [cite: 501]
    else {
        printf("Create failed: Unknown status '%s'\n", token);
        return ERR_UNKNOWN_SERVER_REPLY;
    }
}