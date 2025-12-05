#ifndef __GLOBALS_H__
#define __GLOBALS_H__

#include "constants.h"

static int tcp_master_socket_fd = -1;
static int udp_socket_fd = -1;

extern int tcp_clients[MAX_CLIENTS];

#endif // __GLOBALS_H__