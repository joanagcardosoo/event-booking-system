#include "../../include/constants.h"
#include "../../include/prototypes.h"
#include "../../include/globals.h"

int connect_to_server(const char *server_ip, int server_port, int *fd_out) {
    int fd;
    struct sockaddr_in server_addr;
    int convert_status;

    // Criação do socket TCP
    //    AF_INET: Família de endereços (IPv4)
    //    SOCK_STREAM: Tipo de socket (Stream, para TCP)
    fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0) return ERR_TCP_SOCKET_CREATION;

    // TODO ver se queremos fzr  o timeout, NAO É NECESSARIO SEGUNDO O BRANQUINHO, É OK USAR MAS N E OBRIGATORIO E A CONECXAO DEVE SE FECHAR SE FOR PERDIDA
    /*    // Configuração do tempo de timeout para recepção
    timeout.tv_sec = TV_SEC;
    timeout.tv_usec = TV_USEC;
    if (setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout)) < 0) {
        close(fd);
        return ERR_TCP_SOCKET_OPTIONS;
    }*/
    
    // Configuração do endereço do servidor
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(server_port); 
    convert_status = inet_pton(AF_INET, server_ip, &server_addr.sin_addr);
    if (convert_status == 0) {
        // Se a string não é um IP válido retorna 0
        close(fd);
        return ERR_TCP_INVALID_IP;
    } 
    else if (convert_status == -1) {
        // Em caso de outro erro do inet_pton
        close(fd);
        return ERR_TCP_INET_PTON;
    }

    // HANDSHAKE TCP
    // Conexão ao servidor
    // // O programa vai PARAR aqui até o servidor responder ou dar timeout. (deviamos fazer handling de tempo como no udp? TODO)
    if (connect(fd, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        close(fd);
        return ERR_TCP_CONNECTION;
    }

    *fd_out = fd;

    return 0; 
}

int send_tcp_bytes(int fd, const char *buffer, size_t len) {
    size_t total_written = 0;

    while (total_written < len) {
        ssize_t bytes_written = write(fd, buffer + total_written, len - total_written);
        
        if (bytes_written < 0) return ERR_TCP_WRITE;
        
        total_written += bytes_written;
    }
    return 0;
}
/* DEIXAR AQUI SO ENQT N CONSIGO TESTAR O SHOW PQ O SERVER ESTÁ EM BAIXO, DPS DE TESTAR POSSO TIRAR ESTE LIXO DAQUI TODO TIRAR
int read_tcp_socket(int fd, char *buffer, size_t size) {
    size_t bytes_read = 0;
    memset(buffer, 0, size);

    while (bytes_read < size - 1) {
        
        char c;
        ssize_t res = read(fd, &c, 1);

        if (res == 0) break; // EOF, nao leu o numero de bytes necessarios, quero fazer disto um erro  ? TODO

        if (res < 0) return ERR_TCP_READ;

        // Guarda o byte no buffer
        buffer[bytes_read] = c;
        bytes_read++;

        if (c == '\n') break;
    }

    buffer[bytes_read] = '\0';
    return 0;
}
}*/ // AQUI EU PRIMEIRO ESCREVIA E DPS DAVA BREAK SE HOUVESSE \N OU SEJA ESCREVIA O \N, NA NOVA JA N ESCREVO O \N, MAS ACHO QUE VAI DAR AO MSM

/**
 * Lê do socket byte-a-byte até encontrar um dos delimitadores.
 * @param delimiters: String com os caracteres de paragem (ex: "\n" ou " \n")
 * @return 0 em sucesso, ou um código de erro.
 */
int read_until(int fd, char *buffer, size_t size, const char *delimiters) {
    size_t bytes_read = 0;
    memset(buffer, 0, size);
    char c;
    ssize_t res;

    // IGNORAR ESPAÇOS INICIAIS (Skip leading delimiters) // TODO VERIFICAR ISTO, SE ESTA BEM, SE QUERO MESMO FZR ASSIM OU SE HA OUTRA MANEIRA. Mas sque é msm erro do server do prof de mandar estes espaços a mais qd n devia
    while (TRUE) {
        res = read(fd, &c, 1);
        if (res <= 0) return ERR_TCP_READ; // Erro ou EOF logo no início

        // Se NÃO for um delimitador (ex: encontrou a primeira letra), começamos!
        if (strchr(delimiters, c) == NULL) {
            buffer[bytes_read] = c; // Guarda a primeira letra
            bytes_read++;
            break; // Sai do loop de "saltar espaços"
        }
        // Se for um delimitador (espaço extra), continua a ler o próximo byte...
    }

    while (bytes_read < size - 1) {
        res = read(fd, &c, 1);

        if (res == 0) break; // EOF (Ligação fechada)
        if (res < 0) return ERR_TCP_READ;

        // Verifica se o caracter lido 'c' está na lista de 'delimiters'
        if (strchr(delimiters, c) != NULL) break;

        buffer[bytes_read] = c;
        bytes_read++;
    }

    buffer[bytes_read] = '\0';
    return 0; // Sucesso
}

/**
 * Lê 'fsize' bytes do socket 'fd' e guarda-os no ficheiro 'fname'.
 * Retorna 0 em sucesso, ou um código de erro.
 */
int download_file_from_socket(int fd, const char *fname, long fsize) {
    // TODO QUERO SO DEIXAR SOBREESCREVER FICHEIROS JA EXISTENTES? PERGUNTAR AO BRANQUINHO
    FILE *file = fopen(fname, "wb"); // wb = Overwrite/Create
    if (!file) return ERR_FILE_CREATE;
    // TODO VER SE POSSO DAR DONWLOAD PRA UMA PASTA ESPECIFICA NO MEU PROJETO para n ter lixo na pasta do projeto
    char buffer[4096]; // TODO meter em constante e ver o tamanho que quero
    long bytes_received = 0;
    ssize_t n_read;

    while (bytes_received < fsize) {
        // Calcula quanto falta ler para não ler a mais do que o ficheiro
        long bytes_to_read = fsize - bytes_received;
        if (bytes_to_read > (long)sizeof(buffer))
            bytes_to_read = sizeof(buffer);

        // Lê do socket
        n_read = read(fd, buffer, bytes_to_read);
        
        if (n_read <= 0) {
            // Erro de rede ou servidor fechou prematuramente
            fclose(file);
            remove(fname); // Apaga o ficheiro corrompido/incompleto
            return ERR_TCP_READ; 
        }

        // Escreve no disco
        if (fwrite(buffer, 1, n_read, file) != (size_t)n_read) {
            fclose(file);
            remove(fname); // Apaga o ficheiro incompleto
            return ERR_FILE_WRITE; // Se o disco estiver cheio, por exemplo
        }
        
        bytes_received += n_read;
    }
    
    fclose(file);
    return 0; // Sucesso
}