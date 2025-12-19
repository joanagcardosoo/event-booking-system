#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <errno.h>
#include <sys/socket.h>

#include "../../include/constants.h"
#include "../../include/prototypes.h"
#include "../../include/globals.h"

// --- ENVIAR RESPOSTA TCP ---
// Garante que envia a mensagem toda (loop de escrita)
// NÃO USA MUTEX (Cada thread tem o seu socket exclusivo)
int send_tcp_response(int client_fd, const char *message) {
    size_t len = strlen(message);
    size_t total_written = 0;
    const char *ptr = message;

    while (total_written < len) {
        ssize_t bytes_written = write(client_fd, ptr, len - total_written);
        
        if (bytes_written < 0) {
            if (errno == EINTR) continue; // Interrompido por sinal, tentar de novo
            perror("[TCP] Error writing to socket");
            return -1;
        }
        
        total_written += bytes_written;
        ptr += bytes_written;
    }
    
    if (settings.verbose_mode) printf("[TCP Sent] %s\n", message);
    
    return 0;
}

// --- LER DO SOCKET ATÉ DELIMITADOR ---
// Lê byte a byte até encontrar um delimitador (ex: ' ' ou '\n')
// Essencial para separar "CRE" de "TopGun"
int read_until(int fd, char *buffer, int size, char *delimiters) {
    int i = 0;
    char c;
    int n;

    // 1. Ler até encher o buffer ou encontrar delimitador
    while (i < size - 1) { 
        n = read(fd, &c, 1);

        if (n == 1) {
            // Se encontrarmos o delimitador, terminamos com sucesso
            if (strchr(delimiters, c) != NULL) {
                buffer[i] = '\0';
                return i; 
            }
            // Se não, guardamos o caracter
            buffer[i++] = c;
        } 
        else if (n == 0) return 0; // EOF (Ligação fechada)
        else {
            if (errno == EINTR) continue; // Sinal interrompeu, tentar de novo
            return -1; // Erro real
        }
    }

    // 2. O Buffer encheu (i == size - 1). 
    //    Temos de verificar se o PRÓXIMO caracter é o delimitador.
    //    Se for, está tudo bem (a string cabia à justa).
    //    Se não for, a string é demasiado grande para o buffer.

    n = read(fd, &c, 1);

    if (n == 1) {
        if (strchr(delimiters, c) != NULL) {
            // SUCESSO! Era mesmo o delimitador.
            // Consumimos o delimitador do socket e retornamos a string limpa.
            buffer[i] = '\0';
            return i;
        } else {
            // ERRO! O caracter lido NÃO é um delimitador.
            // Significa que o token é maior que o buffer (Overflow).
            // Opcional: Podes querer consumir o resto do lixo ou fechar a conexão.
            // Aqui retornamos erro para o handler fechar a conexão.
            return -1; 
        }
    } else {
        // EOF ou Erro ao tentar ler o delimitador final
        return (n == 0) ? 0 : -1;
    }
}

// --- NOVA FUNÇÃO AUXILIAR: LER SOCKET E GRAVAR NO DISCO ---
// Retorna 0 em sucesso, -1 em erro // TODO VERIFICAR ISTO Q FOI O CHAT Q FEZ
int receive_and_save_file(int socket_fd, char *filename, int file_size) {
    
    // 1. Validação de Segurança
    if (file_size > EVENT_FILE_MAX_SIZE) { // 10MB [cite: 260]
        printf("[Security] File too big: %d bytes\n", file_size);
        return -1;
    }

    // 2. Abrir ficheiro para escrita binária ("wb")
    // O enunciado diz para guardar com o nome "Fname" 
    FILE *fp = fopen(filename, "wb");
    if (!fp) {
        perror("[File] Cannot open file to save upload");
        return -1;
    }

    // 3. Ler do Socket e Escrever no Ficheiro em blocos
    char buffer[TCP_CHUNK_SIZE]; // Buffer temporário de 4KB TODO VER SE N QUERO METER AQUI A CONSTANTE TCP_CHUNK_SIZE
    int remaining = file_size;
    
    while (remaining > 0) {
        // Ler no máximo o tamanho do buffer ou o que falta
        int to_read = (remaining < (int)sizeof(buffer)) ? remaining : (int)sizeof(buffer);
        
        ssize_t n = read(socket_fd, buffer, to_read);
        if (n <= 0) {
            if (n < 0 && errno == EINTR) continue;
            fclose(fp);
            unlink(filename); // Apagar ficheiro incompleto
            return -1;
        }

        // Escrever no disco
        if (fwrite(buffer, 1, n, fp) != (size_t)n) {
            perror("[File] Write error");
            fclose(fp);
            unlink(filename);
            return -1;
        }
        
        remaining -= n;
    }

    fclose(fp);
    return 0;
}



// --- DISPATCHER TCP ---
// No TCP, lemos primeiro o comando (3 letras) e depois passamos o controlo
// para a função específica ler o resto do socket.
int process_tcp_request(int client_fd) {
    // 1. Buffer de segurança (10 bytes chega para ler "CRE", "HELP", "CREAA")
    char command_buf[10];
    int status = NO_ERR;

    // 2. Ler o primeiro token (até encontrar espaço, enter ou encher o buffer)
    // " \n\r" garante compatibilidade com Linux e Windows/Telnet
    status = read_until(client_fd, command_buf, sizeof(command_buf), " \n\r");
    // TODO TRATAR ERROS AQUI
    // 3. Verificação de Erros de Leitura
    if (status <= 0) {
        // status == 0: Cliente fechou conexão (EOF)
        // status == -1: Erro no socket TODO LIDAR COM ERROS
        // Em ambos os casos, retornamos -1 para a thread fechar o socket.
        return -1; 
    }

    CommandCode cmd = get_tcp_command(command_buf);

    switch (cmd) {
        case CMD_CRE: return handle_cre(client_fd); 
        case CMD_CLS: return handle_cls(client_fd);
        case CMD_LST: return handle_lst(client_fd);
        case CMD_SED: return handle_sed(client_fd);
        case CMD_RID: return handle_rid(client_fd);
        case CMD_CPS: return handle_cps(client_fd);
        case CMD_UNKNOWN:
        default:
            log_tcp_request(client_fd, command_buf, NULL);
            send_tcp_response(client_fd, "ERR\n");
            return -1; // ERRO DE COMANDO DESCONHECIDO
    }
}

void log_tcp_request(int fd, const char *command, const char *uid) {
    if (!settings.verbose_mode) return;

    struct sockaddr_in addr;
    socklen_t len = sizeof(addr);
    
    // Obter IP e Porto do socket conectado
    if (getpeername(fd, (struct sockaddr *)&addr, &len) == -1) {
        printf("[REQUEST TCP] %s | UID: %s | (Unknown Peer)\n", command, uid ? uid : "N/A");
        return;
    }

    char ip_str[INET_ADDRSTRLEN];
    inet_ntop(AF_INET, &addr.sin_addr, ip_str, sizeof(ip_str));

    printf("[REQUEST TCP] %s from %s:%d | UID: %s\n", command, ip_str, ntohs(addr.sin_port), uid ? uid : "N/A"); // N/A usado para comandos sem UID (tipo LST)
}

// --- MAPPER DE COMANDOS ---
CommandCode get_tcp_command(const char *code_str) {
    if (strcmp(code_str, "CRE") == 0) return CMD_CRE;
    if (strcmp(code_str, "CLS") == 0) return CMD_CLS;
    if (strcmp(code_str, "LST") == 0) return CMD_LST;
    if (strcmp(code_str, "SED") == 0) return CMD_SED;
    if (strcmp(code_str, "RID") == 0) return CMD_RID;
    if (strcmp(code_str, "CPS") == 0) return CMD_CPS;
    return CMD_UNKNOWN;
}