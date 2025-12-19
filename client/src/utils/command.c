#include "../../include/constants.h"
#include "../../include/prototypes.h"
#include "../../include/globals.h"

/**
 * @brief Identifies the command code based on the first word of the input string.
 *
 * This function extracts the first word from the user input and compares it 
 * against the known command list (login, logout, create, etc.) to return 
 * the corresponding CommandCode enum.
 *
 * @param command_str The raw input string entered by the user.
 * @return The identified CommandCode, or CMD_UNKNOWN if no match is found.
 */
CommandCode get_command_code(const char *command_str) {
    
    char command_word[MAX_COMMAND_SIZE]; // Buffer para a palavra do comando
    // TODO dar erro se o comando for maior que max command size, e faz isto pros outros max todos no projeto
    if (sscanf(command_str, "%1023s", command_word) != 1)
        return CMD_UNKNOWN;

    if (strcmp(command_word, "login") == 0) return CMD_LOGIN;
    if (strcmp(command_word, "logout") == 0) return CMD_LOGOUT;
    if (strcmp(command_word, "unregister") == 0) return CMD_UNREGISTER;
    if (strcmp(command_word, "create") == 0) return CMD_CREATE;
    if (strcmp(command_word, "close") == 0) return CMD_CLOSE;
    if (strcmp(command_word, "list") == 0) return CMD_LIST;
    if (strcmp(command_word, "show") == 0) return CMD_SHOW;
    if (strcmp(command_word, "reserve") == 0) return CMD_RESERVE;
    if (strcmp(command_word, "changePass") == 0) return CMD_CHANGEPASS; // O PASS TEM QUE TER O P MAIUSCULA ???? TODO, ja agr ver se os outros comandos todos sao case sensitive ou nao
    if (strcmp(command_word, "myevents") == 0 || strcmp(command_word, "mye") == 0) return CMD_MYEVENTS;
    if (strcmp(command_word, "myreservations") == 0 || strcmp(command_word, "myr") == 0) return CMD_MYRESERVATIONS;
    if (strcmp(command_word, "help") == 0) return CMD_HELP;
    if (strcmp(command_word, "whoami") == 0) return CMD_WHOAMI;
    if (strcmp(command_word, "exit") == 0) return CMD_EXIT;

    return CMD_UNKNOWN;
}

/**
 * @brief Routes the identified command to its specific handler and manages error reporting.
 *
 * This dispatcher uses a switch statement to call the appropriate handler 
 * for the given CommandCode. It also triggers specific error-handling 
 * functions if the handlers return a non-zero status.
 *
 * @param command The CommandCode returned by get_command_code.
 * @param input The full original input string for further parsing by handlers.
 * @return 0 on success, or CMD_EXIT if the exit command was successfully processed.
 */
int process_command(CommandCode command, const char *input) {
    
    int status = NO_ERR; // TODO TORNAR O STATUS NUM GLOBAL

    switch (command) {
        case CMD_LOGIN:
            status = handle_login(input);
            if (status) handle_login_error(status);
            break;
        case CMD_LOGOUT:
            status = handle_logout(input);
            if (status) handle_logout_error(status); 
            break;
        case CMD_UNREGISTER:
            status = handle_unregister(input);
            if (status) handle_unregister_error(status);
            break;
        case CMD_CREATE:
            status = handle_create(input);
            if (status) handle_create_error(status);
            break;
        case CMD_CLOSE:
            status = handle_close(input);
            if (status) handle_close_error(status);
            break;
        case CMD_MYEVENTS:
            status = handle_myevents(input);
            if (status) handle_myevents_error(status);
            break;
        case CMD_LIST:
            status = handle_list(input);
            if (status) handle_list_error(status);
            break;
        case CMD_SHOW:
            status = handle_show(input);
            if (status) handle_show_error(status);
            break;
        case CMD_RESERVE:
            status = handle_reserve(input);
            if (status) handle_reserve_error(status);
            break;
        case CMD_MYRESERVATIONS:
            status = handle_myreservations(input);
            if (status) handle_myreservations_error(status);
            break;
        case CMD_CHANGEPASS:
            status = handle_changePass(input);
            if (status) handle_changePass_error(status);
            break;
        case CMD_EXIT:
            status = handle_exit(input);
            if (status != CMD_EXIT) {
                handle_exit_error(status);
                break;
            }
            return CMD_EXIT;
        case CMD_HELP:
            print_help();
            break;
        case CMD_WHOAMI:
            status = handle_whoami(input);
            if (status) handle_whoami_error(status);
            break;
        case CMD_UNKNOWN:
        default:
            printf("Unknown command: %s\n", input); 
            break;
    }
    return 0;
}