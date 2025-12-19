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
void add_user_to_list(User *user);
void add_event_to_list(Event *event);
void add_reservation_to_event(Event *event, Reservation *res);
void add_reservation_to_user(User *user, Reservation *res);
int load_state();
int save_state();
void clean_server_state();

// --- event_loop.c ---
void run_server_loop();

// --- HANDLERS (Operações) ---

int read_until(int fd, char *buffer, int size, char *delimiters);

// --- tcp.c ---
int send_tcp_response(int client_fd, const char *message);
int read_until(int fd, char *buffer, int size, char *delimiters);
int receive_and_save_file(int socket_fd, char *filename, int file_size);
int process_tcp_request(int client_fd); // TODO PORQUE QUE ESTE RETORNA INT E O DO UDP RETORNA VOID
void log_tcp_request(int fd, const char *command, const char *uid);
CommandCode get_tcp_command(const char *code_str);

// --- create.c ---
int handle_cre(int fd);

// --- list.c ---
int handle_lst(int fd);
int compute_event_state_tcp(Event *event);

// --- show.c ---
int handle_sed(int fd);
int read_validate_sed(int fd, ShowArgs *args);
int perform_sed_logic(int fd, ShowArgs *args);

// -- changePass.c ---
int read_validate_cps(int fd, ChangePassArgs *args);
int perform_cps_logic(int fd, ChangePassArgs *args);
int handle_cps(int fd);

// --- close.c ---
int read_validate_cls(int fd, CloseArgs *args);
int perform_cls_logic(int fd, CloseArgs *args);
int handle_cls(int fd);

// --- reserve.c ---
int read_validate_rid(int fd, ReserveArgs *args);
int perform_rid_logic(int fd, ReserveArgs *args);
int handle_rid(int fd);

// --- udp.c ---
void send_udp_response(int udp_socket, struct sockaddr_in *client_addr, socklen_t addr_len, const char *message);
int process_udp_request(int udp_fd, struct sockaddr_in *client_addr, socklen_t addr_len, char *buffer);
void log_udp_request(struct sockaddr_in *addr, const char *command, const char *uid);
CommandCode get_udp_command(const char *code_str);


// --- login.c ---
int handle_lin(int fd, struct sockaddr_in *addr, socklen_t len, char *buffer);
void login(int udp_fd, struct sockaddr_in *addr, socklen_t len, char *uid, char *password);

// --- logout.c ---
int handle_lou(int fd, struct sockaddr_in *addr, socklen_t len, char *buffer);
void logout(int udp_fd, struct sockaddr_in *addr, socklen_t len, char *uid, char *password);

// --- unregister.c ---
int handle_unr(int fd, struct sockaddr_in *addr, socklen_t len, char *buffer);
void unregister(int udp_fd, struct sockaddr_in *addr, socklen_t len, char *uid, char *password);

// --- myevents.c ---
int handle_lme(int fd, struct sockaddr_in *addr, socklen_t len, char *buffer);
int myevents(int udp_fd, struct sockaddr_in *addr, socklen_t len, char *uid, char *password);
int compute_event_state(Event *event);

// --- myreservations.c ---
int handle_lmr(int fd, struct sockaddr_in *addr, socklen_t len, char *buffer);
int myreservations(int udp_fd, struct sockaddr_in *addr, socklen_t len, char *uid, char *password);

// parser
int parse_uid_pass(const char *input, char *uid_out, char *pass_out);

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
Event* db_create_event(char *title, char *desc_file, char *original_fname, char *date, char *time, char *owner_uid, int max_seats);
// Reservations
int db_add_reservation(Event *event, User *user, int num_seats);

// Signals
void handle_sig(int sig);

// Errors
void handle_load_state_error(ErrorCode code);
void handle_load_arguments_error(ErrorCode code);
void handle_setup_server_error(ErrorCode code);
void handle_udp_error(ErrorCode code);
void handle_tcp_error(ErrorCode code);
void handle_create_error(ErrorCode code); // TODO MUDAR NOME DA FUNC PRA SIGLA DO CREATE TIPO NO CPS PRO CHANGE PASSWORD
void handle_time_error(ErrorCode code);
void handle_cps_error(ErrorCode code); 
void handle_close_error(ErrorCode code); // TODO MUDAR NOME DA FUNC PRA SIGLA DO CLOSE TIPO NO CPS PRO CHANGE PASSWORD
void handle_reserve_error(ErrorCode code);

// Datetime utils
int is_leap_year(int year);
int get_days_in_month(int month, int year);
int validate_datetime(const char *date_str, const char *time_str, int check_future);
int check_date_is_future(int day, int month, int year, int hour, int minute);

#endif // __PROTOTYPES_H__