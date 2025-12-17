#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <pthread.h>

#include "../../include/constants.h"
#include "../../include/prototypes.h"
#include "../../include/globals.h"

// Mutex ESTÁTICO (só visível neste ficheiro) para proteger a escrita UDP
static pthread_mutex_t udp_write_mutex = PTHREAD_MUTEX_INITIALIZER;


void send_udp_response(int udp_socket, struct sockaddr_in *client_addr, socklen_t addr_len, const char *message) {
    // AQUI SIM, precisamos de mutex porque o udp_socket é PARTILHADO
    pthread_mutex_lock(&udp_write_mutex);
    
    if (sendto(udp_socket, message, strlen(message), 0, (struct sockaddr *)client_addr, addr_len) < 0) {
        perror("[UDP] Failed to send response");
    } else {
        // if (settings.verbose_mode) printf("[UDP Sent] %s", message);
    }
    
    pthread_mutex_unlock(&udp_write_mutex);
}