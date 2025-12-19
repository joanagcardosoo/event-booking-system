#include "../../include/constants.h"
#include "../../include/prototypes.h"
#include "../../include/globals.h"


int handle_show(const char *input) {
    char eid[EID_LENGTH + 1];
    int status;

    // Parse input to extract EID
    status = parse_show(input, eid);
    if (status) return status;

    return show_event(eid);
}

int show_event(const char *eid) {
    int fd;
    int status;
    char tcp_header[TCP_CHUNK_SIZE];
    char token[128]; // TODO MUDAR ESTE 128 PARA UMA CONSTANTE, OU VER SE QUERO ISTO OU SE PD SER MAIS PEQUENO
    const char *delimiters;

    // Conectar ao Servidor
    status = connect_to_server(ESIP, ESPORT, &fd);
    if (status != 0) return status;

    // Enviar Pedido: "SED EID\n"
    snprintf(tcp_header, sizeof(tcp_header), "SED %s\n", eid);

    status = send_tcp_bytes(fd, tcp_header, strlen(tcp_header));
    if (status) {
        close(fd); 
        return status;
    }

    // Ler Cabeçalho (Protocolo: RSE status ...)

    // A. Ler código "RSE"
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

    // B. Ler Status
    status = read_until(fd, token, sizeof(token), delimiters);
    if (status) {
        close(fd); 
        return status;
    }
    // TODO PRA TODAS AS VEZES Q FACO ISTO NO PROJETO POSSO SO METER TUDO NUMA LINHA
    // TIPO IF (STATUS) {CLOSE(FD); RETURN STATUS;} 

    // C. Verificar Status
    if (strcmp(token, "NOK") == 0) {
        printf("Event not found (or error).\n"); // TODO MUDAR ISTO para errors.c
        close(fd);
        return 0; // Sucesso (resposta válida do servidor)
    }
    if (strcmp(token, "OK") != 0) {
        close(fd);
        return ERR_UNKNOWN_SERVER_REPLY;
    }

    // Ler Metadados do Evento (Se OK)
    // Ordem: UID name date time total reserved fname fsize
    
    char uid[7], name[11], date[11], time[6], fname[25];
    int total, reserved;
    long fsize;

    // Leitura sequencial usando read_until TODO ISTO ESTÁ BUE FEIO VER SE CONSIGO FAZER MAIS BONITO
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

    printf("Downloading file '%s' (%ld bytes)...\n", fname, fsize); // TODO TIRAR, ISTO É SO PRA DEBUG

    status = download_file_from_socket(fd, fname, fsize); // TODO QUERO QUE O FILE SEJA DOWNLOADED PRA MESMA PASTA ONDE O CLIENTE ESTÁ A CORRER OU CRIAR UMA NOVA PASTA PRA METER OS FICHEIROS DO SHOW PERGUNTAR AO BRANQUINHO
    close(fd);
    if (status != 0) return status;

    // Mostrar Detalhes Finais
    printf("\n--- Event Details ---\n");
    printf("EID:        %s\n", eid);
    printf("Title:      %s\n", name);
    printf("Organizer:  %s\n", uid);
    printf("Date:       %s %s\n", date, time);
    printf("Attendance: %d / %d\n", reserved, total);
    printf("File:       %s (%ld bytes)\n", fname, fsize);
    
    return 0;
}