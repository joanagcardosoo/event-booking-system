#ifndef __PROTOTYPES_H__
#define __PROTOTYPES_H__

#include "constants.h"

/*----------TCP----------*/

//tcp.c
int connect_to_server(const char *server_ip, int port);

/*----------UDP----------*/

//udp.c
int send_udp_message(const char *server_ip, int port, const char *message, char *response, int response_size);

//login.c
int login(const char *input);
void login_response(const char *resp, const char *uid, const char *password);

/*----------UTILS----------*/

//commands.c
CommandCode get_command_code(const char *command_str);
int process_command(CommandCode command, const char *input);

//errors.c
void handle_error(int error_code);
void handle_login_error(int error_code);
void handle_udp_error(int error_code);

//input.c
int process_input(char *input);

//parser.c
int parse_login(const char *input, char *uid_out, char *pass_out);


#endif // __PROTOTYPES_H__