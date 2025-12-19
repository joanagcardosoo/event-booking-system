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
#include <ctype.h> 
#include <dirent.h>

#include "../../common/common.h"

// --- LIMITES PARSER
#define MAX_INPUT_SSCANF 256 // TODO dzr q é simbolico NAO SEI SE QUERO ISTO AQUI OU NO COMMON

// --- REDE ---
#define MAX_TASK_QUEUE 100

// --- ESTRUTURAS DE DADOS (DATABASE - LISTAS LIGADAS) ---

// 1. Reserva (Nó da Lista dentro do Evento)

typedef struct Reservation {
    char uid[UID_LENGTH + 1];
    char eid[EID_LENGTH + 1];

    int num_seats;
    char timestamp[RESERVATION_DATETIME_LENGTH]; // TODO MUDAR ISTO PRA CONSTANTE DD-MM-YYYY HH:MM:SS
    
    struct Reservation *next; // Ponteiro para a próxima reserva
} Reservation;

// 2. Utilizador (Nó da Lista)

typedef struct User {
    char uid[UID_LENGTH + 1];
    char password[PASS_LENGTH + 1];
    int logged_in;

    Reservation *reservations_head; // LIFO
    int num_reservations;

    struct User *next; // Ponteiro para o próximo user
} User;


// 3. Evento (Nó da Lista)

typedef struct Event {
    char eid[EID_LENGTH + 1];                       // ID do evento (ex: "001")
    char title[EVENT_NAME_LENGTH + 1];                   // Nome curto (ex: "Concerto")
    char description_filename[EVENT_FNAME_LENGTH + 1]; // Nome do ficheiro no disco (ex: "poster.jpg")
    
    char original_filename[EVENT_FNAME_LENGTH + 1]; // Nome original do ficheiro (ex: "my_concert_poster.jpg")

    char date[DATE_LENGTH + 1];                     // "01-01-2025"
    char time[TIME_LENGTH + 1];                     // "20:00"
    char owner_uid[UID_LENGTH + 1];                 // Quem criou (ex: "123456")
    
    int max_seats;                            // Lotação total
    int reserved_seats;                       // Quantos já reservaram (cache para rapidez)
    int closed;
    
    Reservation *reservations_head; // FIFO
    int num_reservations;
    
    // Próximo Evento na lista global
    struct Event *next;
} Event;

typedef enum {
    EVENT_STATE_PAST = 0,
    EVENT_STATE_UPCOMING = 1,
    EVENT_STATE_FULL = 2,
    EVENT_STATE_CLOSED = 3
} EventState;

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
    char udp_data[NET_BUFFER_SIZE];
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

typedef struct { // TODO TALVEZ ISTO POSSO METER SÓ NO CHANGEPASS.C ou no PROTOTYPES.C
    char uid[UID_LENGTH + 1];
    char old_pass[PASS_LENGTH + 1];
    char new_pass[PASS_LENGTH + 1];
} ChangePassArgs;

typedef struct { // TODO TALVEZ ISTO POSSO METER SÓ NO CLOSE.C ou no PROTOTYPES.C
    char uid[UID_LENGTH + 1];
    char pass[PASS_LENGTH + 1];
    char eid[EID_LENGTH + 1];
} CloseArgs;

typedef struct {
    char uid[UID_LENGTH + 1];
    char pass[PASS_LENGTH + 1];
    char eid[EID_LENGTH + 1];
    int seats; // Número de lugares a reservar
} ReserveArgs;

typedef struct {
    char eid[EID_LENGTH + 1];
} ShowArgs;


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
    ERR_SOCKET_READ,
    ERR_SOCKET_WRITE, // TODO NAO SEI SE OS QUERO AQUI, VERIFICAR SE USO TODAS AS MINHAS CONSTANTS
    ERR_SOCKET_CLOSE,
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
    ERR_DB_EVENT_LIMIT, // Limite de eventos atingido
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
    ERR_FILE_RENAME,
    ERR_FILE_CREATE, // TODO VER SE USO ISTO ALGURES

    // --- ERROS DE MEMÓRIA ---
    ERR_MALLOC_FAIL,

    // --- ERROS DE ARGUMENTOS / CONFIGURAÇÃO ---
    ERR_ARGS_USAGE,         // Erro genérico de utilização (flag desconhecida)
    ERR_ARGS_INVALID_PORT,  // Porta fora do range ou não numérica
    ERR_ARGS_UNEXPECTED,    // Argumentos "soltos" não esperados

        // Time related errors
    ERR_INVALID_DATE_FORMAT,  // Formato errado (não é dd-mm-yyyy hh:mm)
    ERR_INVALID_DAY,          // Dia fora do intervalo (ex: 32)
    ERR_INVALID_MONTH,        // Mês fora do intervalo (ex: 13)
    ERR_INVALID_YEAR,         // Ano inválido (ex: passado ou muito longe)
    ERR_INVALID_HOUR,         // Hora inválida (ex: 25:00)
    ERR_INVALID_MINUTE,       // Minuto inválido (ex: 61)
    ERR_DATE_IN_PAST,

    ERR_CHG_USER_NOT_FOUND, // Para retornar NID
    ERR_CHG_NOT_LOGGED,     // Para retornar NLG
    ERR_CHG_WRONG_PASS,     // Para retornar NOK

    ERR_CLS_EVENT_NOT_FOUND,  // NOE
    ERR_CLS_NOT_OWNER,       // EOW
    ERR_CLS_SOLD_OUT,        // SLD
    ERR_CLS_ALREADY_CLOSED,  // CLO
    ERR_CLS_DATE_PAST,       // PST
    ERR_CLS_USER_ERR,        // NOK (User não existe ou pass errada)
    ERR_CLS_NOT_LOGGED,      // NLG


    // Reserve related errors
    ERR_RID_NLG,   // Not Logged In
    ERR_RID_WRP,   // Wrong Password
    ERR_RID_NOK,   // Event not active / does not exist
    ERR_RID_CLS,   // Event Closed
    ERR_RID_SLD,   // Sold Out
    ERR_RID_PST,   // Past Event
    ERR_RID_REJ   // Rejected (Not enough seats)

} ErrorCode; // TODO MUDAR NOME PRA SERVER ERROR CODE E CLIENT ERROR CODE ?

#endif // __CONSTANTS_H__