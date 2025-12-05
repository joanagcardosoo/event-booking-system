#ifndef __PROTOTYPES_H__
#define __PROTOTYPES_H__

#include "constants.h"
#include "globals.h"

//signal.c
void handle_sig(int sig);

//connection.c
int setup_server(int port);
int setup_tcp(int port);
int setup_udp(int port);

//event_loop.c
void run_server_loop();

void handle_udp_message(); // prototipo temporario
int handle_tcp_message(int fd); // prototipo temporario


//tcp_master.c

//int init_tcp_master(int port);

#endif // __PROTOTYPES_H__