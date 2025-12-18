#ifndef __CONSTANTS_H__
#define __CONSTANTS_H__

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <errno.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <netdb.h>
#include <signal.h>
#include <time.h>
#include <sys/time.h>
#include <dirent.h>
//TODO meter estes includes no common.h se forem comuns client/server
// TODO VER QUAIS SAO NECESSARIOS AQUI


#include "../../common/common.h"

#define MAX_COMMAND_SIZE 1024 //TODO ISTO É SO SIMBOLICO, DIZER ISSO em comentário
#define MAX_INPUT_SSCANF 256 // TODO dzr q é simbolico

#define TV_SEC 5
#define TV_USEC 0


// TODO METER TODOS ESTES NO COMMON.H SE FOREM USADOS NOS DOIS LADOS
#define UID_LENGTH 6
#define PASS_LENGTH 8
#define EVENT_NAME_LENGTH 10
#define EVENT_DATE_LENGTH 16 // "DD-MM-YYYY HH:MM"
#define EVENT_FNAME_LENGTH 24 //(plus ‘-‘, ‘_’ and ‘.’) wth does this mean TODO perguntar ao braqnuinho
#define EVENT_FILE_MAX_SIZE 10000000 // em Bytes // 10 MB TODO VERIFICAR SE É ISTO OU O 1024*1024*10
#define EVENT_MIN_ATTENDEES 10
#define EVENT_MAX_ATTENDEES 999
#define EID_LENGTH 3 // TODO REORGANIZAR ESTES DEFINES E METER LOS NUMA ORDEM BONITA
#define FNAME_CHARS "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_." // ALPHANUMERIC + '-','_','.' TODO VER SE QUEREMOS
#define MAX_FSIZE_LENGTH 8 //digits

#define MAX_TCP_MESSAGE_SIZE 8192 // TODO ISTO É SÓ SIMBOLICO, DIZER ISSO em comentário

#define MAX_UDP_RESPONSE_SIZE 4096 // TODO ISTO É SÓ SIMBOLICO, DIZER ISSO em comentário
#define MAX_TCP_RESPONSE_SIZE 8192 // TODO ISTO É SÓ SIMBOLICO, DIZER ISSO em comentário
// TODO VER SE PODEMOS SO METER VALORES SIMBOLICOS
// TODO O BRANQUINHO DISSE Q PODIAMOS USAR VALORES SIMBOLICOS, BORA SO METER UM COMMENT A AVISAR

#define CHECK_FUTURE 1 // nao sei se é fixe ter isto so aqui como umn define TODO

typedef enum {
    CMD_EXIT = -1, // -1 so it does not clash with any error code
    CMD_LOGIN,
    CMD_LOGOUT,
    CMD_UNREGISTER,
    CMD_CREATE,
    CMD_CLOSE,
    CMD_MYEVENTS,
    CMD_LIST,
    CMD_SHOW,
    CMD_RESERVE,
    CMD_MYRESERVATIONS,
    CMD_CHANGEPASS,
    CMD_HELP,
    CMD_UNKNOWN
} CommandCode;

typedef enum {
    NO_ERR = 0, // No error
    ERR_INPUT,
    ERR_TOO_FEW_ARGS,
    ERR_TOO_MANY_ARGS,
    ERR_INVALID_UID,
    ERR_INVALID_PASS,
    ERR_UDP_SOCKET_CREATION,
    ERR_UDP_SOCKET_OPTIONS,
    ERR_UDP_INVALID_IP,
    ERR_UDP_INET_PTON,
    ERR_UDP_SENDTO,
    ERR_UDP_RESPONSE_TIMEOUT,
    ERR_UDP_RECVFROM,
    ERR_UNKNOWN_SERVER_REPLY,
    ERR_LOGGED_IN,
    ERR_NOT_LOGGED_IN,
    ERR_WRONG_PASSWORD,
    ERR_UNKNOWN_UID,
    ERR_INVALID_SEATS,

    // TCP related errors
    ERR_TCP_SOCKET_CREATION,
    ERR_TCP_INVALID_IP,
    ERR_TCP_INET_PTON,
    ERR_TCP_CONNECTION,
    ERR_TCP_WRITE,
    ERR_TCP_READ,
    
    // Create related errors
    ERR_INVALID_EVENT_NAME,
    ERR_INVALID_EVENT_FNAME,
    ERR_INVALID_NUM_ATENDEES,
    ERR_CREATE_FAILED,

    // Time related errors
    ERR_INVALID_DATE_FORMAT,  // Formato errado (não é dd-mm-yyyy hh:mm)
    ERR_INVALID_DAY,          // Dia fora do intervalo (ex: 32)
    ERR_INVALID_MONTH,        // Mês fora do intervalo (ex: 13)
    ERR_INVALID_YEAR,         // Ano inválido (ex: passado ou muito longe)
    ERR_INVALID_HOUR,         // Hora inválida (ex: 25:00)
    ERR_INVALID_MINUTE,       // Minuto inválido (ex: 61)
    ERR_DATE_IN_PAST,
    
    // Close related errors // TODO ISTO meter noutro sitio QD FOR REORGANIZAR
    ERR_INVALID_EID,
    ERR_CLOSE_FAILED,
    ERR_UNKNOWN_EVENT,
    ERR_EVENT_NOT_OWNER,
    ERR_SOLD_OUT,
    ERR_PAST_EVENT,
    ERR_EVENT_ALREADY_CLOSED,

    // File Related Errors
    ERR_FILE_OPEN,
    ERR_FILE_EMPTY,
    ERR_FILE_CREATE,
    ERR_MEMORY_ALLOCATION,
    ERR_FILE_TOO_BIG,
    ERR_FILE_READ,
    ERR_FILE_WRITE

} ErrorCode; // TODO reorganizar estes erros por secções (Ver onde uso cada um) para ficar bonitinho

#endif // __CONSTANTS_H__