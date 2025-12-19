#ifndef __CONSTANTS_H__
#define __CONSTANTS_H__

#include "../../common/common.h"

#include <sys/select.h>
#include <pthread.h>
#include <fcntl.h>
#include <sys/sendfile.h>

/* ---------- PARSER LIMITS ---------- */
#define MAX_INPUT_SSCANF 256 

/* ---------- NETWORK CONSTANTS ---------- */
#define MAX_TASK_QUEUE 100

/* ---------- DATA STRUCTURES (DATABASE - LINKED LISTS) ---------- */

/**
 * @brief Reservation node within an Event's or User's linked list.
 */
typedef struct Reservation {
    char uid[UID_LENGTH + 1];
    char eid[EID_LENGTH + 1];
    int num_seats;
    char timestamp[RESERVATION_DATETIME_LENGTH];
    struct Reservation *next; 
} Reservation;

/**
 * @brief User node containing credentials and a history of reservations.
 */
typedef struct User {
    char uid[UID_LENGTH + 1];
    char password[PASS_LENGTH + 1];
    int logged_in;
    Reservation *reservations_head; // LIFO: Most recent first
    int num_reservations;
    struct User *next; 
} User;

/**
 * @brief Event node containing all event metadata and associated reservations.
 */
typedef struct Event {
    char eid[EID_LENGTH + 1];                       
    char title[EVENT_NAME_LENGTH + 1];                   
    char description_filename[EVENT_FNAME_LENGTH + 1]; // Local filename on disk
    char original_filename[EVENT_FNAME_LENGTH + 1];    // Original filename from client
    char date[DATE_LENGTH + 1];                     
    char time[TIME_LENGTH + 1];                     
    char owner_uid[UID_LENGTH + 1];                 
    int max_seats;                            
    int reserved_seats;                       // Cached count for performance
    int closed;                               // Manual close flag
    Reservation *reservations_head;           // FIFO list of bookings
    int num_reservations;
    struct Event *next;
} Event;

/**
 * @brief Enumeration of possible event states based on time and attendance.
 */
typedef enum {
    EVENT_STATE_PAST = 0,
    EVENT_STATE_UPCOMING = 1,
    EVENT_STATE_FULL = 2,
    EVENT_STATE_CLOSED = 3
} EventState;

/**
 * @brief Global server database container.
 */
typedef struct {
    User *users_head;
    Event *events_head;
    int num_users;
    int num_events;
} ServerState;

/* ---------- THREAD POOL STRUCTURES ---------- */

typedef enum {
    JOB_UDP,
    JOB_TCP
} TaskType;

/**
 * @brief Encapsulates a single work unit for the thread pool.
 */
typedef struct {
    TaskType type;
    int socket_fd;
    struct sockaddr_in client_addr;
    socklen_t addr_len;
    char udp_data[NET_BUFFER_SIZE];
} Task;

/**
 * @brief Circular buffer queue for thread pool tasks.
 */
typedef struct {
    Task tasks[MAX_TASK_QUEUE]; 
    int front;
    int rear;
    int count;
    pthread_mutex_t lock;
    pthread_cond_t cond;
} TaskQueue;

/**
 * @brief Global server runtime configuration and network sets.
 */
typedef struct {
    int verbose_mode;
    int ESport;
    int udp_socket;
    int tcp_socket;
    struct timeval timeout;
    fd_set read_fds; // Master set
    fd_set temp_fds; // Temporary set for select()
    int max_fd; 
} ServerSettings;

/* ---------- ARGUMENT CONTAINERS FOR TCP HANDLERS ---------- */

typedef struct {
    char uid[UID_LENGTH + 1];
    char old_pass[PASS_LENGTH + 1];
    char new_pass[PASS_LENGTH + 1];
} ChangePassArgs;

typedef struct {
    char uid[UID_LENGTH + 1];
    char pass[PASS_LENGTH + 1];
    char eid[EID_LENGTH + 1];
} CloseArgs;

typedef struct {
    char uid[UID_LENGTH + 1];
    char pass[PASS_LENGTH + 1];
    char eid[EID_LENGTH + 1];
    int seats; 
} ReserveArgs;

typedef struct {
    char eid[EID_LENGTH + 1];
} ShowArgs;

/**
 * @brief Internal command codes for request dispatching.
 */
typedef enum {
    CMD_UNKNOWN,
    // UDP Commands
    CMD_LIN, 
    CMD_LOU, 
    CMD_UNR, 
    CMD_LME, 
    CMD_LMR, 
    // TCP Commands
    CMD_CRE, 
    CMD_CLS, 
    CMD_LST, 
    CMD_SED, 
    CMD_RID, 
    CMD_CPS  
} CommandCode;

/* ---------- SERVER-SIDE ERROR CODES ---------- */

typedef enum {
    NO_ERR = 0,

    // System & Network Errors
    ERR_SOCKET_CREATE,
    ERR_SOCKET_BIND,
    ERR_SOCKET_LISTEN,
    ERR_SOCKET_OPT,     
    ERR_SOCKET_READ,
    ERR_SOCKET_WRITE,
    ERR_SOCKET_CLOSE,
    ERR_SELECT_FAIL,
    ERR_ACCEPT_FAIL,
    ERR_RECV_FAIL,
    ERR_SEND_FAIL,
    ERR_THREAD_CREATE,

    // Arguments & Configuration Errors
    ERR_ARGS_INVALID,   
    ERR_PORT_RANGE,
    ERR_ARGS_USAGE,         
    ERR_ARGS_INVALID_PORT,  
    ERR_ARGS_UNEXPECTED,    

    // Protocol Errors
    ERR_PROTO_FORMAT,   
    ERR_PROTO_CMD,      

    // Business Logic: Login/User
    ERR_DB_USER_EXISTS,
    ERR_DB_USER_NOT_FOUND,
    ERR_DB_PASS_WRONG,
    ERR_DB_NOT_LOGGED,
    
    // Business Logic: Events
    ERR_DB_EVENT_LIMIT, 
    ERR_DB_EVENT_NOT_FOUND,
    ERR_DB_EVENT_EXISTS,
    ERR_DB_EVENT_OWNER,   
    ERR_DB_EVENT_FULL,    
    ERR_DB_EVENT_CLOSED,  
    ERR_DB_EVENT_PAST,    

    // Business Logic: Reservations
    ERR_DB_RES_ALREADY,   
    ERR_DB_RES_LIMIT,     

    // Filesystem Errors
    ERR_FILE_OPEN,
    ERR_FILE_WRITE,
    ERR_FILE_READ,
    ERR_FILE_SIZE,        
    ERR_FILE_RENAME,
    ERR_FILE_CREATE,

    // Memory Errors
    ERR_MALLOC_FAIL,

    // Datetime Errors
    ERR_INVALID_DATE_FORMAT,  
    ERR_INVALID_DAY,          
    ERR_INVALID_MONTH,        
    ERR_INVALID_YEAR,         
    ERR_INVALID_HOUR,         
    ERR_INVALID_MINUTE,       
    ERR_DATE_IN_PAST,
    
    // Specialized Response Errors
    ERR_CHG_USER_NOT_FOUND, 
    ERR_CHG_NOT_LOGGED,     
    ERR_CHG_WRONG_PASS,     

    ERR_CLS_EVENT_NOT_FOUND,  
    ERR_CLS_NOT_OWNER,       
    ERR_CLS_SOLD_OUT,        
    ERR_CLS_ALREADY_CLOSED,  
    ERR_CLS_DATE_PAST,       
    ERR_CLS_USER_ERR,        
    ERR_CLS_NOT_LOGGED,      

    ERR_RID_NLG,   
    ERR_RID_WRP,   
    ERR_RID_NOK,   
    ERR_RID_CLS,   
    ERR_RID_SLD,   
    ERR_RID_PST,   
    ERR_RID_REJ   

} ErrorCode;
#endif // __CONSTANTS_H__