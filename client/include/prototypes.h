#ifndef __PROTOTYPES_H__
#define __PROTOTYPES_H__

//tcp.c
int connect_to_server(const char *server_ip, int port);

//udp.c
int send_udp_message(const char *server_ip, int port, const char *message, char *response, int response_size);


#endif // __PROTOTYPES_H__