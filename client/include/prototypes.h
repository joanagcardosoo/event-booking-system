#ifndef __PROTOTYPES_H__
#define __PROTOTYPES_H__

#include "constants.h"

/*----------TCP----------*/

//tcp.c
int connect_to_server(const char *server_ip, int port, int *fd_out);
int send_tcp_bytes(int fd, const char *buffer, size_t len);
//int read_tcp_socket(int fd, char *buffer, size_t size); TODO TIRAR QD TESTAR O READ UNTIL
int read_until(int fd, char *buffer, size_t size, const char *delimiters);
int download_file_from_socket(int fd, const char *filename, long fsize);
void get_unique_filepath(const char *fname, char *output_path, size_t max_len);

//changepassword.c
int handle_changePass(const char *input);
int changePass(const char *old_password, const char *new_password);

//list.c
int handle_list(const char *input);
int list_events();

//create.c
int handle_create(const char *input);
int create_event(const char *name, const char *event_fname, const char *event_date, int num_atendees);

//close.c
int handle_close(const char *input);
int close_event(const char* eid);

//reserve.c
int handle_reserve(const char *input);
int reserve_event(const char *eid, int seats); // TODO talvez mudar o nome das funcs todas só pra "reserve" em vez de "reserve_event" em todo o projeto

//show.c
int handle_show(const char *input);
int show_event(const char* eid);

/*----------UDP----------*/

//udp.c
int send_udp_message(const char *server_ip, int port, const char *message, char *response, int response_size);

//login.c
int handle_login(const char *input);
int login(const char *uid, const char *password);

//logout.c
int handle_logout(const char *input);
int logout();

//unregister.c
int handle_unregister(const char *input);
int unregister();

//myevents.c
int handle_myevents(const char *input);
int myevents();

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
void handle_changePass_error(int error_code);
void handle_create_error(int error_code);
void handle_list_error(int error_code);
void handle_close_error(int error_code);
void handle_reserve_error(int error_code);
void handle_show_error(int error_code);
void handle_connection_error(int error_code);
void handle_exit_error(int error_code);
void handle_file_error(int error_code);
void handle_time_error(int error_code);
void handle_whoami_error(int error_code);

//exit.c
int handle_exit(const char *input);
int exit_application();

//input.c
int process_input(char *input);

//parser.c
int parse_login(const char *input, char *uid_out, char *pass_out);
int parse_changePass(const char *input, char *old_pass, char *new_pass);
int parse_create(const char *input, char *event_name_out, char *event_fname_out, char *event_date_out, int *num_atendees_out);
int parse_close(const char *input,  char *eid_out);
int parse_reserve(const char *input, char *eid_out, int *seats_out); // PARA ESTE FILE TODO, VERIFICAR Q AS FUNCS ESTAO NA MESMA ORDEM Q NO ACTUALLLY FICHEIRO, VER ISTO PRO PROTOTYPES.H INTEIRO
int parse_show(const char *input, char *eid_out);
const char* state_to_string(const char *state_code); 

//signals.c
void handle_sig(int sig);

//time.c
int is_leap_year(int year);
int get_days_in_month(int month, int year);
int validate_datetime(const char *date_str, const char *time_str, int check_future);


/*----------EXTRA----------*/

//help.c
void print_help();

//whoami.c
int handle_whoami(const char *input);
int whoami();


#endif // __PROTOTYPES_H__