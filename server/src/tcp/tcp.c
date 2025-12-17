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

    while (i < size - 1) {
        n = read(fd, &c, 1);
        printf("Read byte: '%c' (n=%d)\n", c, n); // DEBUG
        
        if (n == 1) {
            // Verifica se o caracter lido é um dos delimitadores
            if (strchr(delimiters, c) != NULL) {
                // Encontrámos o fim! 
                // Não guardamos o delimitador no buffer de retorno (opção de design)
                break; 
            }
            buffer[i++] = c;
        } else if (n == 0) {
            return 0; // EOF (Cliente fechou a conexão)
        } else {
            if (errno == EINTR) continue;
            return -1; // Erro de leitura
        }
    }
    printf("Total bytes read before delimiter: %d\n", i); // DEBUG
    buffer[i] = '\0';
    printf("Buffer content: '%s'\n", buffer); // DEBUG
    return i; // Retorna número de bytes lidos
}

// --- LER N BYTES EXATOS ---
// Útil se quiseres ler o resto da mensagem ou ficheiros
int read_exact(int fd, char *buffer, int size) {
    int total_read = 0;
    while (total_read < size) {
        ssize_t n = read(fd, buffer + total_read, size - total_read);
        if (n <= 0) return n; // Erro ou EOF
        total_read += n;
    }
    buffer[total_read] = '\0';
    return total_read;
}