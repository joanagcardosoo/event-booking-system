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

#define MAX_CLIENTS FD_SETSIZE // Maximum number of simultaneous TCP clients TODO NAO SEI SE QUERO DEIXAR COMO ESTE NUMERO ELE É GIGANTE POSSO METER UM NUM MAIS PEQUNEO


// Muda o MAX_CLIENTS para algo gerível
//#define MAX_CLIENTS 30  // TODO NAO QUERO ISTO E VER O DEFAULT PORT
//#define DEFAULT_PORT 58011 // 58000 + GN (Teu grupo)

// Adiciona os tamanhos buffers
#define MAX_UDP_BUFFER 4096
#define MAX_TCP_BUFFER 4096


typedef enum {
    NO_ERR = 0, // No error
    ERR_TCP_MASTER_INIT
} ErrorCode;

#endif