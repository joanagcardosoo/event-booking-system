#ifndef __PROTOTYPES_H__
#define __PROTOTYPES_H__

#include "constants.h"

/*----------TCP----------*/

//tcp.c
int connect_to_server(const char *server_ip, int port, int *fd_out);
int send_tcp_message(int fd, const char *message);
int send_tcp_bytes(int fd, const char *buffer, size_t len);
int read_tcp_socket(int fd, char *buffer, size_t size);

//list.c
int handle_list(const char *input);
int list_events();

int handle_create(const char *input);
int create_event(const char *event_name, const char *event_fname, const char *event_date, int num_atendees);

/*----------UDP----------*/

//udp.c
int send_udp_message(const char *server_ip, int port, const char *message, char *response, int response_size);

//login.c
int handle_login(const char *input);
int login(const char *uid, const char *password);
void login_response(const char *resp, const char *uid, const char *password);

//logout.c
int handle_logout(const char *input);
int logout();

//unregister.c
int handle_unregister(const char *input);
int unregister();

//myevents.c
int handle_myevents(const char *input);
int myevents();
const char* state_to_string(const char *state_code);

//myreservations.c
int handle_myreservations(const char *input);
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
void handle_udp_error(int error_code);
void handle_login_error(int error_code);
void handle_logout_error(int error_code);
void handle_myevents_error(int error_code);
void handle_myreservations_error(int error_code);
void handle_unregister_error(int error_code);
void handle_tcp_error(int error_code);
void handle_list_error(int error_code);
void handle_connection_error(int error_code);
void handle_exit_error(int error_code);

//exit.c
int handle_exit(const char *input);
int exit_application();

//input.c
int process_input(char *input);

//parser.c
int parse_login(const char *input, char *uid_out, char *pass_out);
int parse_create(const char *input, char *event_name_out, char *event_fname_out, char *event_date_out, int *num_atendees_out);


//signals.c
void handle_sig(int sig);

/*----------EXTRA----------*/

//help.c
void print_help();


#endif // __PROTOTYPES_H__