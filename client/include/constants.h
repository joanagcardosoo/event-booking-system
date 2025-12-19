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
#include <sys/stat.h>  // Para mkdir
#include <sys/types.h> // Para mkdir
#include <unistd.h>    // Para access
//TODO meter estes includes no common.h se forem comuns client/server
// TODO VER QUAIS SAO NECESSARIOS AQUI


#include "../../common/common.h"

// TODO dizer q isto é simbolico
#define MAX_COMMAND_SIZE 1024 

// TODO dizer q isto é simbolico
#define MAX_INPUT_SSCANF 256 

// UDP/TCP timeout seconds.
#define TV_SEC 5


 // UDP/TCP timeout microseconds.
#define TV_USEC 0

// Flag to trigger date validation against current system time.
// nao sei se é fixe ter isto so aqui como umn define TODO
#define CHECK_FUTURE 1 

/**
 * @brief Command codes returned by the command parser to the main loop.
 */
typedef enum {
    CMD_EXIT = -1, /**< Signal to terminate the application. // -1 so it does not clash with any error code */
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
    CMD_WHOAMI,
    CMD_UNKNOWN
} CommandCode;

/**
 * @brief Error codes used throughout the application for validation and networking.
 * // TODO reorganizar estes erros por secções (Ver onde uso cada um) para ficar bonitinho
 */
typedef enum {
    NO_ERR = 0, /**< No error encountered */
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
    ERR_TCP_SOCKET_OPTIONS,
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

    // List related errors
    ERR_NO_EVENTS,

    // Login related errors
    ERR_ALREADY_LOGGED_IN,

    // Time related errors
    ERR_INVALID_DATE_FORMAT,  /**< Wrong format (not dd-mm-yyyy hh:mm) */
    ERR_INVALID_DAY,          /**< Day out of range (e.g., 32) */
    ERR_INVALID_MONTH,        /**< Month out of range (e.g., 13) */
    ERR_INVALID_YEAR,         /**< Invalid year (e.g., past or too far) */
    ERR_INVALID_HOUR,         /**< Invalid hour (e.g., 25:00) */
    ERR_INVALID_MINUTE,       /**< Invalid minute (e.g., 61) */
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
    ERR_FILE_WRITE,

    ERR_PROTO_SERVER_REPLY

} ErrorCode; 

#endif // __CONSTANTS_H__