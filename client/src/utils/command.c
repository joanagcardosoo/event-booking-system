#include "../../include/constants.h"
#include "../../include/prototypes.h"
#include "../../include/globals.h"

CommandCode get_command_code(const char *command_str) {
    if (strncmp(command_str, "login", 5) == 0) return CMD_LOGIN;
    if (strncmp(command_str, "logout", 6) == 0) return CMD_LOGOUT;
    if (strncmp(command_str, "unregister", 10) == 0) return CMD_UNREGISTER;
    if (strncmp(command_str, "exit", 4) == 0) return CMD_EXIT;
    if (strncmp(command_str, "create", 6) == 0) return CMD_CREATE;
    if (strncmp(command_str, "close", 5) == 0) return CMD_CLOSE;
    if (strncmp(command_str, "list", 4) == 0) return CMD_LIST;
    if (strncmp(command_str, "show", 4) == 0) return CMD_SHOW;
    if (strncmp(command_str, "reserve", 7) == 0) return CMD_RESERVE;
    if (strncmp(command_str, "changePass", 10) == 0) return CMD_CHANGEPASS;
    if (strncmp(command_str, "myevents", 8) == 0 || strncmp(command_str, "mye", 3) == 0) return CMD_MYEVENTS;
    if (strncmp(command_str, "myreservations", 14) == 0 || strncmp(command_str, "myr", 3) == 0) return CMD_MYRESERVATIONS;

    return CMD_UNKNOWN;
}

int process_command(CommandCode command, const char *input) {
    
    int status = NO_ERR;

    switch (command) {
        case CMD_LOGIN:
            status = login(input);
            break;
        case CMD_LOGOUT:
            printf("Processing LOGOUT command with input: %s\n", input);
            break;
        case CMD_UNREGISTER:
            printf("Processing UNREGISTER command with input: %s\n", input);
            break;
        case CMD_CREATE:
            printf("Processing CREATE command with input: %s\n", input);
            break;
        case CMD_CLOSE:
            printf("Processing CLOSE command with input: %s\n", input);
            break;
        case CMD_MYEVENTS:
            printf("Processing MYEVENTS command with input: %s\n", input);
            break;
        case CMD_LIST:
            printf("Processing LIST command with input: %s\n", input);
            break;
        case CMD_SHOW:
            printf("Processing SHOW command with input: %s\n", input);
            break;
        case CMD_RESERVE:
            printf("Processing RESERVE command with input: %s\n", input);
            break;
        case CMD_MYRESERVATIONS:
            printf("Processing MYRESERVATIONS command with input: %s\n", input);
            break;
        case CMD_CHANGEPASS:
            printf("Processing CHANGEPASS command with input: %s\n", input);
            break;
        case CMD_EXIT:
            printf("Processing EXIT command with input: %s\n", input);
            if (status) { // Added error handling for EXIT command
                handle_error(status);
                break;
            }
            return CMD_EXIT;
        case CMD_UNKNOWN:
        default:
            printf("Unknown command: %s\n", input);
            return 0;
    }
    if (status) handle_error(status);
    return 0;
}