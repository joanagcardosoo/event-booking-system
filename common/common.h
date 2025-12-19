#ifndef __COMMON_H__
#define __COMMON_H__
                         
#define DEFAULT_PORT 58024  // base port 58000 + group number 24
#define DEFAULT_IP "127.0.0.1" // IP address of the tejo server, nao é este, encontrar-lo TODO

#define MAX_PORT 65535

#define FALSE 0
#define TRUE 1

#define NUMERIC "0123456789"
#define ALPHANUMERIC "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789"

// TODO METER TODOS ESTES NO COMMON.H SE FOREM USADOS NOS DOIS LADOS
#define UID_LENGTH 6
#define PASS_LENGTH 8
#define DATE_LENGTH 10         // 10 caracteres + '\0'
#define TIME_LENGTH 5          // 5 caracteres + '\0' TODO VALE APENA TER ISTO E O DATETIME ABAIXO ?
#define EVENT_NAME_LENGTH 10
#define EVENT_DATETIME_LENGTH 16 // "DD-MM-YYYY HH:MM"
#define RESERVATION_DATETIME_LENGTH 20 // "DD-MM-YYYY HH:MM:SS"
#define EVENT_FNAME_LENGTH 24 //(plus ‘-‘, ‘_’ and ‘.’) wth does this mean TODO perguntar ao braqnuinho
#define EVENT_FILE_MAX_SIZE 10 * 1000 * 1000 // em Bytes // 10 MB TODO VERIFICAR SE É ISTO OU O 1024*1024*10
#define EVENT_MIN_ATTENDEES 10
#define EVENT_MAX_ATTENDEES 999
#define EID_LENGTH 3 // TODO REORGANIZAR ESTES DEFINES E METER LOS NUMA ORDEM BONITA
#define FNAME_CHARS "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_." // ALPHANUMERIC + '-','_','.' TODO VER SE QUEREMOS
#define MAX_FSIZE_LENGTH 8 //digits // TODO VER PQ Q EU TENHO ISTO E OUTRO IGUAL EM CIMA q diz 24

// --- BUFFERS DE REDE ---
// Devem ser iguais no Cliente e no Servidor para evitar truncagem (UDP) 
// ou dessincronização.

// UDP: Suficiente para as listas de 50 itens pedidas no enunciado [cite: 33, 108]
// Se cada linha tiver ~50 bytes * 50 linhas = 2500 bytes. 4096 chega e sobra.
#define NET_BUFFER_SIZE 4096 

// TCP: Tamanho do chunk de leitura/escrita. 
// Nota: O ficheiro pode ter 10MB, mas lemos aos bocados de 4KB.
#define TCP_CHUNK_SIZE 8192 //8192 bytes = 8KB



#endif // __COMMON_H__