#ifndef __COMMON_H__
#define __COMMON_H__

/* --- 1. BIBLIOTECAS PADRÃO PARTILHADAS --- */
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <errno.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <signal.h>
#include <time.h>
#include <sys/time.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <dirent.h>
#include <ctype.h>
#include <getopt.h>

                         
#define DEFAULT_PORT 58024  // base port 58000 + group number 24
#define DEFAULT_IP "127.0.0.1"

#define MAX_PORT 65535

#define FALSE 0
#define TRUE 1

#define NUMERIC "0123456789"
#define ALPHANUMERIC "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789"

#define UID_LENGTH 6
#define PASS_LENGTH 8
#define DATE_LENGTH 10         // 10 caracteres + '\0'
#define TIME_LENGTH 5          // 5 caracteres + '\0' 
#define EVENT_NAME_LENGTH 10
#define EVENT_DATETIME_LENGTH 16 // "DD-MM-YYYY HH:MM"
#define RESERVATION_DATETIME_LENGTH 20 // "DD-MM-YYYY HH:MM:SS"
#define EVENT_FNAME_LENGTH 24 
#define EVENT_FILE_MAX_SIZE 10 * 1000 * 1000 // 10 MB
#define EVENT_MIN_ATTENDEES 10
#define EVENT_MAX_ATTENDEES 999
#define EID_LENGTH 3
#define MAX_SEATS_STR 15 
#define MAX_FSIZE_STR 15
#define FNAME_CHARS "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_." // ALPHANUMERIC + '-','_','.'

#define MIN_EID 1
#define MAX_EID 999

// --- BUFFERS DE REDE ---
// Devem ser iguais no Cliente e no Servidor para evitar truncagem (UDP) 
// ou dessincronização.

// UDP: Suficiente para as listas de 50 itens pedidas no enunciado
// Se cada linha tiver ~50 bytes * 50 linhas = 2500 bytes. 4096 chega e sobra.
#define NET_BUFFER_SIZE 4096 

// TCP: Tamanho do chunk de leitura/escrita. 
// Nota: O ficheiro pode ter 10MB, mas lemos aos bocados de 4KB.
#define TCP_CHUNK_SIZE 8192 //8192 bytes = 8KB



#endif // __COMMON_H__