#ifndef __PROTOTYPES_H__
#define __PROTOTYPES_H__

#include "constants.h"
#include "globals.h"

// --- connection.c ---
int load_arguments(int argc, char *argv[]);
int setup_server(int port);
int setup_tcp(int port);
int setup_udp(int port);

// --- signal.c ---
void handle_sig(int sig);

// --- storage.c (Isto resolve o warning do main.c) ---
int load_state();
int save_state();
void clean_server_state();

// --- event_loop.c ---
void run_server_loop();

// --- HANDLERS (Operações) ---
// Adiciona isto para o compilador não reclamar
int read_until(int fd, char *buffer, int size, char *delimiters);
void handle_lou(int fd, struct sockaddr_in *addr, socklen_t len, char *buffer);
void handle_unr(int fd, struct sockaddr_in *addr, socklen_t len, char *buffer);
void handle_lme(int fd, struct sockaddr_in *addr, socklen_t len, char *buffer);
void handle_lmr(int fd, struct sockaddr_in *addr, socklen_t len, char *buffer);

int handle_cre(int fd);
int handle_cls(int fd);
int handle_lst(int fd);
int handle_sed(int fd);
int handle_rid(int fd);
int handle_cps(int fd);

// --- tcp.c ---
int send_tcp_response(int client_fd, const char *message);
int read_until(int fd, char *buffer, int size, char *delimiters);
int read_exact(int fd, char *buffer, int size);
int process_tcp_request(int client_fd); // TODO PORQUE QUE ESTE RETORNA INT E O DO UDP RETORNA VOID
CommandCode get_tcp_command(const char *code_str);

// --- udp.c ---
void send_udp_response(int udp_socket, struct sockaddr_in *client_addr, socklen_t addr_len, const char *message);
void process_udp_request(int udp_fd, struct sockaddr_in *client_addr, socklen_t addr_len, char *buffer);
CommandCode get_udp_command(const char *code_str);

// --- login.c ---
void handle_lin(int fd, struct sockaddr_in *addr, socklen_t len, char *buffer);
void login(int udp_fd, struct sockaddr_in *addr, socklen_t len, char *uid, char *password);
int parse_lin(const char *input, char *uid_out, char *pass_out);


// --- thread_pool.c ---
int init_thread_pool(int num_threads);
int push_task(TaskType type, int fd, char *data, struct sockaddr_in addr);

// --- commands.c ---
CommandCode get_command_code(const char *command_str);
int process_command(CommandCode command, const char *input);

// --- DATABASE HELPERS (database.c) ---
// Users
User* db_find_user(char *uid);
User* db_create_user(char *uid, char *pass);
int db_delete_user(char *uid);

// Events
Event* db_find_event(char *eid);
Event* db_create_event(char *title, char *desc_file, char *date, char *time, int duration, char *owner_uid, int max_seats);

// Reservations
int db_user_has_reservation(Event *event, char *uid);
int db_add_reservation(Event *event, char *uid);

// Signals
void handle_sig(int sig);

// Errors
void handle_load_state_error(ErrorCode code);
void handle_load_arguments_error(ErrorCode code);
void handle_setup_server_error(ErrorCode code);

#endif // __PROTOTYPES_H__