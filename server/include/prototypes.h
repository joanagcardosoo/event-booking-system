#ifndef __PROTOTYPES_H__
#define __PROTOTYPES_H__

#include "constants.h"


//connection.c
void setup_server(int port);
int setup_tcp(int port);
int setup_udp(int port);

//event_loop.c
void run_server_loop();


//tcp_master.c

//int init_tcp_master(int port);

#endif // __PROTOTYPES_H__