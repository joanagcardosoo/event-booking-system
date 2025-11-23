#ifndef __CONSTANTS_H__
#define __CONSTANTS_H__ 

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>

#include "../../common/common.h"

typedef enum {
    NO_ERR = 0, // No error
    ERR_TCP_MASTER_INIT
} ErrorCode;

#endif