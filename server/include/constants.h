#ifndef __CONSTANTS_H__
#define __CONSTANTS_H__

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <errno.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <netinet/in.h>
#include <time.h>
#include <signal.h>
#include <sys/stat.h>
#include <sys/select.h>
#include <pthread.h>
#include <fcntl.h>
#include <sys/sendfile.h> 

#include "../../common/common.h"

// --- LIMITES PARSER
#define MAX_INPUT_SSCANF 256 // TODO dzr q é simbolico


// ==========================================
//        LIMITES DO PROTOCOLO (BUFFER SIZES) TODO EU N QUERO TER 
// ==========================================
// Nota: Todos os tamanhos incluem +1 para o terminador '\0'

// UID: "a 6-digit IST student number" [cite: 16]
#define UID_SIZE 6           // 6 dígitos + '\0'

// Password: "8 alphanumeric characters" [cite: 16]
#define PASS_SIZE 8          // 8 caracteres + '\0'

// EID: "a 3-digit number" [cite: 19]
#define EID_SIZE 3           // 3 dígitos + '\0'

// Event Name: "maximum of 10 characters" [cite: 182]
#define TITLE_SIZE 10       // 10 caracteres + '\0'

// Filename: "limited to a total of 24... characters" [cite: 259]
// Usa apenas ESTA constante para o ficheiro, apaga as outras confusões.
#define FILENAME_MAX_SIZE 24 // 24 caracteres + '\0'

// Date: "dd-mm-yyyy" (10 chars) [cite: 183]
#define DATE_SIZE 10         // 10 caracteres + '\0'

// Time: "hh:mm" (5 chars) [cite: 183]
#define TIME_SIZE 5          // 5 caracteres + '\0'


// --- BUFFERS ---
#define MAX_UDP_BUFFER 4096
#define MAX_TCP_BUFFER 4096
#define MAX_TASK_QUEUE 100


#define MAX_PAYLOAD_SIZE (10 * 1024 * 1024) // 10MB TODO VERIFICAR SE É ISTO OU O 1000*1000*10

// --- ESTRUTURAS DE DADOS (DATABASE - LISTAS LIGADAS) ---

// 1. Utilizador (Nó da Lista)

typedef struct User {
    char uid[UID_SIZE + 1];
    char password[PASS_SIZE + 1];
    int logged_in;
    struct User *next; // Ponteiro para o próximo user
} User;

// 2. Reserva (Nó da Lista dentro do Evento)

typedef struct Reservation {
    char uid[UID_SIZE + 1];
    struct Reservation *next; // Ponteiro para a próxima reserva
} Reservation;


// 3. Evento (Nó da Lista)

typedef struct Event {
    char eid[EID_SIZE + 1];                       // ID do evento (ex: "001")
    char title[TITLE_SIZE + 1];                   // Nome curto (ex: "Concerto")
    char description_filename[FILENAME_MAX_SIZE + 1]; // Nome do ficheiro no disco (ex: "poster.jpg")
    
    char date[DATE_SIZE + 1];                     // "01-01-2025"
    char time[TIME_SIZE + 1];                     // "20:00"
    char owner_uid[UID_SIZE + 1];                 // Quem criou (ex: "123456")
    
    int max_seats;                            // Lotação total
    int reserved_seats;                       // Quantos já reservaram (cache para rapidez)
    
    // Lista de Reservas (Quem vai ao evento)
    Reservation *reservations_head;
    
    // Próximo Evento na lista global
    struct Event *next;
} Event;

#define FILENAME_MAX_SIZE 24 // [cite: 259]

// 4. Estado Global
typedef struct {
    // Cabeças das Listas (Em vez de arrays fixos)
    User *users_head;
    Event *events_head;
    // Contadores (Opcional, mas útil)
    int num_users;
    int num_events;
} ServerState;

// --- ESTRUTURAS DA THREAD POOL (Lógica do teu Colega) ---

typedef enum {
    JOB_UDP,
    JOB_TCP
} TaskType;



typedef struct {
    TaskType type;
    int socket_fd;
    struct sockaddr_in client_addr;
    socklen_t addr_len;
    char udp_data[MAX_UDP_BUFFER];
} Task;

typedef struct {
    Task tasks[MAX_TASK_QUEUE]; // Array circular para a Queue (Isto pode ser fixo, é só buffer)
    int front;
    int rear;
    int count;
    pthread_mutex_t lock;
    pthread_cond_t cond;
} TaskQueue;

typedef struct {
    // --- Configuração ---
    int verbose_mode;
    int ESport;
    // --- Rede e Runtime ---
    int udp_socket;
    int tcp_socket;
    struct timeval timeout;
    fd_set read_fds; // O conjunto mestre
    fd_set temp_fds; // O conjunto temporário
    int max_fd; // Necessário para o select
} ServerSettings;

typedef enum {
    CMD_UNKNOWN,

    // --- UDP (User Management)
    CMD_LIN, // Login
    CMD_LOU, // Logout
    CMD_UNR, // Unregister
    CMD_LME, // List My Events
    CMD_LMR, // List My Reservations
    
    // --- TCP (Event Management)
    CMD_CRE, // Create
    CMD_CLS, // Close
    CMD_LST, // List All
    CMD_SED, // Show Event Data
    CMD_RID, // Reserve ID
    CMD_CPS  // Change Pass
} CommandCode;

// --- CÓDIGOS DE ERRO (SERVER-SIDE) ---
typedef enum { // TODO ORGANIZAR ISTO TUDO PELA ORDEM CERTA E VER SE EU ACTUALLY USO TODOS
    NO_ERR = 0,

    // --- ERROS DE SISTEMA / REDE ---
    ERR_SOCKET_CREATE,
    ERR_SOCKET_BIND,
    ERR_SOCKET_LISTEN,
    ERR_SOCKET_OPT,     // setsockopt
    ERR_SELECT_FAIL,
    ERR_ACCEPT_FAIL,
    ERR_RECV_FAIL,
    ERR_SEND_FAIL,
    ERR_THREAD_CREATE,

    // --- ERROS DE ARGUMENTOS / CONFIGURAÇÃO ---
    ERR_ARGS_INVALID,   // Porta inválida, flag desconhecida
    ERR_PORT_RANGE,

    // --- ERROS DE PROTOCOLO (CLIENTE MANDOU LIXO) ---
    ERR_PROTO_FORMAT,   // Mensagem mal formatada (sscanf falhou)
    ERR_PROTO_CMD,      // Comando desconhecido

    // --- ERROS DE NEGÓCIO (DATABASE) ---
    // Login/User
    ERR_DB_USER_EXISTS,
    ERR_DB_USER_NOT_FOUND,
    ERR_DB_PASS_WRONG,
    ERR_DB_NOT_LOGGED,
    
    // Eventos
    ERR_DB_EVENT_NOT_FOUND,
    ERR_DB_EVENT_EXISTS,
    ERR_DB_EVENT_OWNER,   // Tentou fechar evento que não é dele
    ERR_DB_EVENT_FULL,    // Evento cheio (Sold Out)
    ERR_DB_EVENT_CLOSED,  // Evento já fechado manualmente
    ERR_DB_EVENT_PAST,    // Data já passou

    // Reservas
    ERR_DB_RES_ALREADY,   // Já tem reserva (opcional)
    ERR_DB_RES_LIMIT,     // Limite de reservas excedido

    // --- ERROS DE FICHEIROS ---
    ERR_FILE_OPEN,
    ERR_FILE_WRITE,
    ERR_FILE_READ,
    ERR_FILE_SIZE,        // Ficheiro demasiado grande (>10MB)

    // --- ERROS DE MEMÓRIA ---
    ERR_MALLOC_FAIL,

    // --- ERROS DE ARGUMENTOS / CONFIGURAÇÃO ---
    ERR_ARGS_USAGE,         // Erro genérico de utilização (flag desconhecida)
    ERR_ARGS_INVALID_PORT,  // Porta fora do range ou não numérica
    ERR_ARGS_UNEXPECTED    // Argumentos "soltos" não esperados

} ErrorCode; // TODO MUDAR NOME PRA SERVER ERROR CODE E CLIENT ERROR CODE ?

#endif // __CONSTANTS_H__