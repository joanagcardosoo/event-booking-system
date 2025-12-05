#ifndef __CONSTANTS_H__
#define __CONSTANTS_H__ 

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/select.h>
#include <netinet/in.h>
#include <errno.h>


#include "../../common/common.h"

#define MAX_CLIENTS FD_SETSIZE

typedef enum {
    NO_ERR = 0, // No error
    ERR_TCP_MASTER_INIT
} ErrorCode;

#endif