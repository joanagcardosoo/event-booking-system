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
    
    // Opcional: Se quiseres debug
    // if (settings.verbose_mode) printf("[TCP Sent] %s", message);
    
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

// --- LER N BYTES EXATOS ---
// Útil se quiseres ler o resto da mensagem ou ficheiros
int read_exact(int fd, char *buffer, int size) {
    int total_read = 0;
    while (total_read < size) {
        ssize_t n = read(fd, buffer + total_read, size - total_read);
        if (n <= 0) {
             if (n < 0 && errno == EINTR) continue;
             return -1; // Erro ou EOF inesperado TODO VER ESTE ERRO
        }
        total_read += n;
    }
    buffer[total_read] = '\0';
    return total_read;
}

// Retorna o buffer com os dados ou NULL em caso de erro.
// O caller é responsável por fazer free() do retorno!
char* tcp_read_payload_safe(int fd, int payload_size) {
    
    // 1. Validação de Segurança (Obrigatório!)
    if (payload_size <= 0) return NULL;
    
    if (payload_size > MAX_PAYLOAD_SIZE) {
        printf("[Security] Payload too big: %d bytes (Max: 10MB)\n", payload_size);
        return NULL; // Rejeitamos
    }

    // 2. Alocar Memória
    // +1 para garantir que temos sempre string terminada se for texto
    char *buffer = malloc(payload_size + 1); 
    if (!buffer) {
        printf("[System] Malloc failed for payload\n");
        return NULL;
    }

    // 3. Ler Exatamente N bytes (usando a tua função read_exact)
    if (read_exact(fd, buffer, payload_size) != payload_size) {
        printf("[TCP] Failed to read full payload\n");
        free(buffer);
        return NULL;
    }

    // 4. Segurança Final
    buffer[payload_size] = '\0'; 
    return buffer;
}

int tcp_send_file_safe(int socket_fd, char *filename) {
    struct stat st;
    
    // 1. Verificar se ficheiro existe e tamanho
    if (stat(filename, &st) < 0) {
        perror("[File] Stat failed");
        return -1; // Ficheiro não existe
    }

    if (st.st_size > MAX_PAYLOAD_SIZE) {
        printf("[Security] File on disk is too big to send (%ld bytes)\n", st.st_size);
        return -2; // Erro de tamanho
    }

    int file_fd = open(filename, O_RDONLY);
    if (file_fd < 0) return -1;

    // 2. Enviar Cabeçalho (Protocolo: "R... size data")
    // Opcional: depende do teu enunciado se tens de mandar o tamanho antes
    char header[64];
    sprintf(header, "R_SHOW OK %ld\n", st.st_size);
    send_tcp_response(socket_fd, header);

    // 3. Enviar o Ficheiro
    // Em Linux, sendfile() copia do disco direto para a rede (Zero Copy). É muito rápido.
    // Se não quiseres usar sendfile, tens de fazer loop de read/write.
    ssize_t sent_bytes = sendfile(socket_fd, file_fd, NULL, st.st_size);
    
    if (sent_bytes != st.st_size) {
        perror("[TCP] Sendfile incomplete");
    }

    close(file_fd);
    return 0;
}

// --- NOVA FUNÇÃO AUXILIAR: LER SOCKET E GRAVAR NO DISCO ---
// Retorna 0 em sucesso, -1 em erro // TODO VERIFICAR ISTO Q FOI O CHAT Q FEZ
int receive_and_save_file(int socket_fd, char *filename, int file_size) {
    
    // 1. Validação de Segurança
    if (file_size > MAX_PAYLOAD_SIZE) { // 10MB [cite: 260]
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
    if (settings.verbose_mode) 
        printf("[File] Saved %s (%d bytes)\n", filename, file_size);
        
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
        default:
            send_tcp_response(client_fd, "ERR\n");
            if (settings.verbose_mode)
                printf("[TCP] Unknown command received: %s\n", command_buf);
            return -1; // TODO TORNAR ISTO NUM ERRO
    }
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

int handle_cls(int fd) { (void)fd; printf("TODO: Close\n"); return 0; }
int handle_lst(int fd) { (void)fd; printf("TODO: List\n"); return 0; }
int handle_sed(int fd) { (void)fd; printf("TODO: Show Data\n"); return 0; }
int handle_rid(int fd) { (void)fd; printf("TODO: Reserve\n"); return 0; }
int handle_cps(int fd) { (void)fd; printf("TODO: Change Pass\n"); return 0; }