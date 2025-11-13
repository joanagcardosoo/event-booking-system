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
// include also common.h if needed

#define ERR_INPUT -1

// TODO TIRAR ISTO DAQUI
#define PORT 58024 // O número do port é 58000 + o número do grupoz

#define MAX_COMMAND_SIZE 1024 //TODO ISTO É SO SIMBOLICO, DIZER ISSO em comentário

typedef enum {
    CMD_LOGIN,
    CMD_LOGOUT,
    CMD_UNREGISTER,
    CMD_EXIT,
    CMD_CREATE,
    CMD_CLOSE,
    CMD_MYEVENTS,
    CMD_LIST,
    CMD_SHOW,
    CMD_RESERVE,
    CMD_MYRESERVATIONS,
    CMD_CHANGEPASS,
    CMD_UNKNOWN
} CommandCode;

#endif // __CONSTANTS_H__