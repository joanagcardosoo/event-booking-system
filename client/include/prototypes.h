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

//logout.c
int logout();

//unregister.c
int unregister();

//myevents.c
int myevents();

//myreservations.c
int myreservations();

/*----------UTILS----------*/

//commands.c
CommandCode get_command_code(const char *command_str);
int process_command(CommandCode command, const char *input);

//connection.c
void resolve_hostname(const char *hostname);
int load_address(int argc, char *argv[]);
void get_port(const char *port_string);

//errors.c
void handle_error(int error_code);
void handle_login_error(int error_code);
void handle_udp_error(int error_code);

//input.c
int process_input(char *input);

//parser.c
int parse_login(const char *input, char *uid_out, char *pass_out);

//signals.c
void handle_sigint(int sig);


#endif // __PROTOTYPES_H__