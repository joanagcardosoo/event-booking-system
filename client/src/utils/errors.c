#include "../../include/constants.h"
#include "../../include/prototypes.h"
#include "../../include/globals.h"

// ----------- UDP Errors -----------

/**
 * @brief Handles generic UDP networking errors.
 * @param error_code The specific UDP error constant.
 * // TODO: MUDAR O TIPO DOS ERROR CODE DO ARGUMENTO PARA ERRORCODE 
 */
void handle_udp_error(int error_code) {
    switch (error_code) {
        case ERR_UDP_SOCKET_CREATION:
            perror("Error: Unable to create UDP socket");
            break;
        case ERR_UDP_SOCKET_OPTIONS:
            perror("Error: Unable to set UDP socket timeout option");
            break;
        case ERR_UDP_INVALID_IP:
            printf("Error: The provided IP address is not valid.\n");
            break;
        case ERR_UDP_INET_PTON:
            perror("Error: inet_pton failed to convert IP address");
            break;
        case ERR_UDP_SENDTO:
            perror("Error: Failed to send UDP message");
            break;
        case ERR_UDP_RESPONSE_TIMEOUT:
            printf("Error: Timeout while waiting for UDP response.\n");
            break;
        case ERR_UDP_RECVFROM:
            perror("Error: Failed to receive UDP response");
            break;
        default:
            printf("Error: Unknown UDP error occurred.\n");
            break;
    }
}

/**
 * @brief Handles errors specific to the 'login' command.
 */
void handle_login_error(int error_code) {
    if (error_code >= ERR_UDP_SOCKET_CREATION && error_code <= ERR_UDP_RECVFROM)
        handle_udp_error(error_code);
    else {
        switch (error_code) {
            case ERR_TOO_FEW_ARGS:
                printf("Error: Too few arguments for 'login'. Usage: login <UID> <password>\n");
                break;
            case ERR_TOO_MANY_ARGS:
                printf("Error: Too many arguments for 'login'. Usage: login <UID> <password>\n");
                break;
            case ERR_INVALID_UID:
                printf("Error: Invalid UID format. UID must be 6 numeric digits.\n");
                break;
            case ERR_INVALID_PASS:
                printf("Error: Invalid password format. Password must be 8 alphanumeric characters.\n");
                break;
            case ERR_ALREADY_LOGGED_IN:
                printf("Error: You are already logged in. Please logout before logging in again.\n");
                break;
            case ERR_UNKNOWN_SERVER_REPLY:
                printf("Error: Unknown server reply during login.\n");
                break;
            case ERR_PROTO_SERVER_REPLY:
                printf("Error: Protocol syntax error in server reply during login.\n");
                break;
            default:
                printf("Error: Unknown login error occurred.\n");
                break;
        }
    }
}

/**
 * @brief Handles errors specific to the 'logout' command.
 */
void handle_logout_error(int error_code) {
    if (error_code >= ERR_UDP_SOCKET_CREATION && error_code <= ERR_UDP_RECVFROM)
        handle_udp_error(error_code);
    else {
        switch (error_code) {
            case ERR_UNKNOWN_SERVER_REPLY:
                printf("Error: Unknown server reply during logout.\n");
                break;
            case ERR_NOT_LOGGED_IN:
                printf("Error: You are not logged in.\n");
                break;
            case ERR_TOO_MANY_ARGS:
                printf("Error: 'logout' command does not take any arguments.\n");
                break;
            case ERR_PROTO_SERVER_REPLY:
                printf("Error: Protocol syntax error in server reply during logout.\n");
                break;
            default:
                printf("Error: Unknown logout error occurred.\n");
                break;
        }
    }
}

/**
 * @brief Handles errors specific to the 'myevents' command.
 */
void handle_myevents_error(int error_code) {
    if (error_code >= ERR_UDP_SOCKET_CREATION && error_code <= ERR_UDP_RECVFROM)
        handle_udp_error(error_code);
    else {
        switch (error_code) {
            case ERR_UNKNOWN_SERVER_REPLY:
                printf("Error: Unknown server reply during myevents.\n");
                break;
            case ERR_TOO_MANY_ARGS:
                printf("Error: 'myevents' command does not take any arguments.\n");
                break;
            case ERR_NOT_LOGGED_IN:
                printf("Error: You are not logged in.\n");
                break;
            case ERR_WRONG_PASSWORD:
                printf("Error: Wrong password.\n");
                break;
            case ERR_PROTO_SERVER_REPLY:
                printf("Error: Protocol syntax error in server reply during myevents.\n");
                break;
            default:
                printf("Error: Unknown myevents error occurred.\n");
                break;
        }
    }
}

/**
 * @brief Handles errors specific to the 'myreservations' command.
 */
void handle_myreservations_error(int error_code) {
    if (error_code >= ERR_UDP_SOCKET_CREATION && error_code <= ERR_UDP_RECVFROM)
        handle_udp_error(error_code);
    else {
        switch (error_code) {
            case ERR_UNKNOWN_SERVER_REPLY:
                printf("Error: Unknown server reply during myreservations.\n");
                break;
            case ERR_TOO_MANY_ARGS:
                printf("Error: 'myreservations' command does not take any arguments.\n");
                break;
            case ERR_NOT_LOGGED_IN:
                printf("Error: You are not logged in.\n");
                break;
            case ERR_WRONG_PASSWORD:
                printf("Error: Wrong password.\n");
                break;
            case ERR_PROTO_SERVER_REPLY:
                printf("Error: Protocol syntax error in server reply during myreservations.\n");
                break;
            default:
                printf("Error: Unknown myreservations error occurred.\n");
                break;
        }
    }
}

/**
 * @brief Handles errors specific to the 'unregister' command.
 */
void handle_unregister_error(int error_code) {
    if (error_code >= ERR_UDP_SOCKET_CREATION && error_code <= ERR_UDP_RECVFROM)
        handle_udp_error(error_code);
    else {
        switch (error_code) {
            case ERR_UNKNOWN_SERVER_REPLY:
                printf("Error: Unknown server reply during unregister.\n");
                break;
            case ERR_NOT_LOGGED_IN:
                printf("Error: You are not logged in.\n");
                break;
            case ERR_TOO_MANY_ARGS:
                printf("Error: 'unregister' command does not take any arguments.\n");
                break;
            case ERR_PROTO_SERVER_REPLY:
                printf("Error: Protocol syntax error in server reply during unregister.\n");
                break;
            default:
                printf("Error: Unknown unregister error occurred.\n");
                break;
        }
    }
}

// ----------- TCP Errors -----------

/**
 * @brief Handles generic TCP networking errors.
 */
void handle_tcp_error(int error_code) { // TODO talvez misturar com handle_udp_error e fazer uma handle_connection_error
    switch (error_code) {
        case ERR_TCP_SOCKET_CREATION:
            perror("Error: Unable to create TCP socket");
            break;
        case ERR_TCP_SOCKET_OPTIONS:
            perror("Error: Unable to set TCP socket timeout option");
            break;
        // TODO estes dois erros abaixo podem ser juntados com os erros da funcao handle_udp_error
        case ERR_TCP_INVALID_IP:
            printf("Error: The provided IP address is not valid.\n");
            break;
        case ERR_TCP_INET_PTON:
            perror("Error: inet_pton failed to convert IP address");
            break;
        case ERR_TCP_CONNECTION:
            perror("Error: Failed to connect to TCP server");
            break;
        case ERR_TCP_WRITE:
            perror("Error: Failed to write to TCP socket");
            break;
        case ERR_TCP_READ:
            perror("Error: Failed to read from TCP socket");
            break;
        default:
            printf("Error: Unknown TCP error occurred.\n");
            break;
    }
}

/**
 * @brief Handles errors specific to the 'changePass' command.
 */
void handle_changePass_error(int error_code) {
    if (error_code >= ERR_TCP_SOCKET_CREATION && error_code <= ERR_TCP_READ)
        handle_tcp_error(error_code);
    else {
        switch (error_code) {
            case ERR_TOO_FEW_ARGS:
                printf("Error: Too few arguments for 'changePass'. Usage: changePass <old_password> <new_password>\n");
                break;
            case ERR_TOO_MANY_ARGS:
                printf("Error: Too many arguments for 'changePass'. Usage: changePass <old_password> <new_password>\n");
                break;
            case ERR_INVALID_PASS:
                printf("Error: Invalid password format. Password must be 8 alphanumeric characters.\n");
                break;
            case ERR_NOT_LOGGED_IN:
                printf("Error: You must be logged in to change your password.\n");
                break;
            case ERR_WRONG_PASSWORD:
                printf("Error: The old password provided is incorrect.\n");
                break;
            case ERR_UNKNOWN_UID:
                printf("Error: Unknown User ID (Probably Serverside Problem TODO VER ESTE ERRO).\n");
                break;
            case ERR_UNKNOWN_SERVER_REPLY:
                printf("Error: Unknown server reply during changePass.\n");
                break;
            case ERR_PROTO_SERVER_REPLY:
                printf("Error: Protocol syntax error in server reply during changePass.\n");
                break;
            default:
                printf("Error: Unknown changePass error occurred.\n");
                break;
        }
    }
}

/**
 * @brief Handles errors specific to the 'create' command.
 */
void handle_create_error(int error_code) {
    if (error_code >= ERR_TCP_SOCKET_CREATION && error_code <= ERR_TCP_READ)
        handle_tcp_error(error_code);
    else if (error_code >= ERR_INVALID_DATE_FORMAT && error_code <= ERR_DATE_IN_PAST)
        handle_time_error(error_code);
    else if (error_code >= ERR_FILE_OPEN && error_code <= ERR_FILE_WRITE)
        handle_file_error(error_code);
    else {
        switch (error_code) {
            case ERR_TOO_FEW_ARGS:
                printf("Error: Too few arguments for 'create'. Usage: create <event_name> <event_fname> <event_date> <num_atendees>\n");
                break;
            case ERR_TOO_MANY_ARGS:
                printf("Error: Too many arguments for 'create'. Usage: create <event_name> <event_fname> <event_date> <num_atendees>\n");
                break;
            case ERR_INVALID_EVENT_NAME:
                printf("Error: Invalid event name. Must be up to 10 alphanumeric characters.\n");
                break;            
            case ERR_INVALID_EVENT_FNAME:
                printf("Error: Invalid filename. Max 24 chars, must have a 3-letter extension (e.g., .txt).\n");
                break;            
            case ERR_INVALID_NUM_ATENDEES:
                printf("Error: Invalid number of attendees. Must be an integer between 10 and 999.\n");
                break;
            case ERR_NOT_LOGGED_IN:
                printf("Error: You must be logged in to create an event.\n");
                break;
            case ERR_WRONG_PASSWORD:
                printf("Error: Wrong password.\n");
                break;
            case ERR_UNKNOWN_SERVER_REPLY:
                printf("Error: Unknown server reply during create.\n");
                break;
            case ERR_CREATE_FAILED: 
                printf("Error: Operation refused. Server could not authenticate User ID or Password.\n");
                break;
            case ERR_PROTO_SERVER_REPLY:
                printf("Error: Protocol syntax error in server reply during create.\n");
                break;
            default:
                printf("Error: Unknown create error occurred.\n");
                break;
        }
    }
}

/**
 * @brief Handles errors specific to the 'close' command.
 */
void handle_close_error(int error_code) {  
    if (error_code >= ERR_TCP_SOCKET_CREATION && error_code <= ERR_TCP_READ)
        handle_tcp_error(error_code);
    else {
        switch (error_code) {
            case ERR_TOO_FEW_ARGS:
                printf("Error: Too few arguments for 'close'. Usage: close <EID>\n");
                break;
            case ERR_TOO_MANY_ARGS:
                printf("Error: Too many arguments for 'close'. Usage: close <EID>\n");
                break;
            case ERR_INVALID_EID:
                printf("Error: Invalid EID format. EID must be 3 numeric digits between 001 and 999.\n");
                break;
            case ERR_NOT_LOGGED_IN:
                printf("Error: You must be logged in to close an event.\n");
                break;
            case ERR_UNKNOWN_EVENT:
                printf("Error: Event not found. The provided EID does not exist.\n");
                break;
            case ERR_EVENT_NOT_OWNER:
                printf("Error: Permission denied. You are not the owner of this event.\n");
                break;
            case ERR_SOLD_OUT:
                printf("Error: Cannot close event that is already sold out.\n");
                break;
            case ERR_PAST_EVENT:
                printf("Error: Cannot close event that has already ended.\n");
                break;
            case ERR_EVENT_ALREADY_CLOSED:
                printf("Error: Event is already closed.\n");
                break;
            case ERR_CLOSE_FAILED:
                printf("Error: Operation refused. Server could not authenticate User ID or Password.\n");
                break;
            case ERR_UNKNOWN_SERVER_REPLY:
                printf("Error: Unknown server reply during close.\n");
                break;
            case ERR_PROTO_SERVER_REPLY:
                printf("Error: Protocol syntax error in server reply during close.\n");
                break;
            default:
                printf("Error: Unknown close error occurred.\n");
                break;
        }
    }
}

/**
 * @brief Handles errors specific to the 'list' command.
 */
void handle_list_error(int error_code) {
    if (error_code >= ERR_TCP_SOCKET_CREATION && error_code <= ERR_TCP_READ)
        handle_tcp_error(error_code);
    else {
        switch (error_code) {
            case ERR_UNKNOWN_SERVER_REPLY:
                printf("Error: Unknown server reply during list.\n");
                break;
            case ERR_TOO_MANY_ARGS:
                printf("Error: 'list' command does not take any arguments.\n");
                break;
            case ERR_NO_EVENTS:
                printf("There are no events available at the moment.\n");
                break;
            case ERR_PROTO_SERVER_REPLY:
                printf("Error: Protocol syntax error in server reply during list.\n");
                break;
            default:
                printf("Error: Unknown list error occurred.\n");
                break;
        }
    }
}

/**
 * @brief Handles errors specific to the 'reserve' command.
 */
void handle_reserve_error(int error_code) {
    if (error_code >= ERR_TCP_SOCKET_CREATION && error_code <= ERR_TCP_READ)
        handle_tcp_error(error_code);
    else {
        switch (error_code) {
            case ERR_TOO_FEW_ARGS:
                printf("Error: Too few arguments for 'reserve'. Usage: reserve <EID> <seats>\n");
                break;
            case ERR_TOO_MANY_ARGS:
                printf("Error: Too many arguments for 'reserve'. Usage: reserve <EID> <seats>\n");
                break;
            case ERR_INVALID_EID:
                printf("Error: Invalid EID format. EID must be 3 numeric digits between 001 and 999.\n");
                break;
            case ERR_INVALID_SEATS:
                printf("Error: Invalid number of seats. Must be a positive integer.\n");
                break; // TODO ver se quero verificar que é um integer entre 1 e 999
            case ERR_NOT_LOGGED_IN:
                printf("Error: You must be logged in to make a reservation.\n");
                break;
            case ERR_WRONG_PASSWORD:
                printf("Error: Wrong password.\n");
                break;
            case ERR_UNKNOWN_EVENT:
                printf("Error: Event not found or is not active.\n");
                break;
            case ERR_EVENT_ALREADY_CLOSED:
                printf("Error: Reservation refused. The event was manually closed.\n");
                break;
            case ERR_SOLD_OUT:
                printf("Error: Reservation refused. The event is sold out.\n");
                break;
            case ERR_PAST_EVENT:
                printf("Error: Reservation refused. The event date has already passed.\n");
                break;
            case ERR_UNKNOWN_SERVER_REPLY:
                printf("Error: Received an unexpected response from the server.\n");
                break;
            case ERR_PROTO_SERVER_REPLY:
                printf("Error: Protocol syntax error in server reply during reserve.\n");
                break;
            default:
                printf("Error: Unknown reserve error occurred.\n");
                break;
        }
    }
}

/**
 * @brief Handles errors specific to the 'show' command.
 */
void handle_show_error(int error_code) {
    if (error_code >= ERR_TCP_SOCKET_CREATION && error_code <= ERR_TCP_READ)
        handle_tcp_error(error_code);
    else if (error_code >= ERR_FILE_OPEN && error_code <= ERR_FILE_WRITE)
        handle_file_error(error_code);
    else {
        switch (error_code) {
            case ERR_TOO_FEW_ARGS:
                printf("Error: Too few arguments for 'show'. Usage: show <EID>\n");
                break;
            case ERR_TOO_MANY_ARGS:
                printf("Error: Too many arguments for 'show'. Usage: show <EID>\n");
                break;
            case ERR_INVALID_EID:
                printf("Error: Invalid EID format. EID must be 3 numeric digits between 001 and 999.\n");
                break;
            case ERR_UNKNOWN_EVENT:
                printf("Error: Event not found. The provided EID does not exist.\n");
                break;
            case ERR_UNKNOWN_SERVER_REPLY:
                printf("Error: Unknown server reply during show.\n");
                break;
            case ERR_PROTO_SERVER_REPLY:
                printf("Error: Protocol syntax error in server reply during show.\n");
                break;
            default:
                printf("Error: Unknown show error occurred.\n");
                break;
        }
    }
}

// ----------- Other Errors -----------

/**
 * @brief Handles errors related to general connection issues.
 */
void handle_connection_error(int error_code) {
    // TODO, meter aqui os erros de conexao que podem acontecer tanto em TCP como em UDP
    printf("Error: Unknown connection error occurred.\n");
}

/**
 * @brief Handles errors specific to the 'exit' command.
 */
void handle_exit_error(int error_code) {
    switch (error_code) {
        case ERR_LOGGED_IN:
            printf("Error: Cannot exit while logged in. Please logout first.\n");
            break;
        case ERR_TOO_MANY_ARGS:
            printf("Error: 'exit' command does not take any arguments.\n");
            break;
        default:
            printf("Error: Unknown exit error occurred.\n");
            break;
    }
}

/**
 * @brief Handles file system and memory errors.
 */
void handle_file_error(int error_code) {
    switch (error_code) {
        case ERR_FILE_OPEN:
            printf("Error: Unable to open the specified file.\n");
            break;
        case ERR_FILE_CREATE: // TODO EM TODO O PROJETO, METER OS CASES PELA MESMA ORDEM QUE NO CONSTANTS.H
            printf("Error: Unable to create the specified file.\n");
            break;
        case ERR_MEMORY_ALLOCATION:
            printf("Error: Memory allocation failed.\n");
            break;
        case ERR_FILE_TOO_BIG:
            printf("Error: The specified file is too big.\n");
            break;
        case ERR_FILE_READ:
            printf("Error: Error reading the file.\n");
            break;
        case ERR_FILE_EMPTY:
            printf("Error: The specified file is empty.\n");
            break;
        case ERR_FILE_WRITE:
            printf("Error: Error writing to the file.\n");
            break;
        default:
            printf("Error: Unknown file error occurred.\n");
            break;
    }
}

/**
 * @brief Handles date and time validation errors.
 */
void handle_time_error(int error_code) {
    switch (error_code) {
        case ERR_INVALID_DATE_FORMAT:
            printf("Error: Invalid date format. Please use: dd-mm-yyyy hh:mm\n");
            break;
        case ERR_INVALID_DAY:
            printf("Error: Invalid day. Must be between 1 and the maximum days for the month.\n");
            break;
        case ERR_INVALID_MONTH:
            printf("Error: Invalid month. Must be between 01 and 12.\n");
            break;
        case ERR_INVALID_YEAR: // TODO PERGUNTAR SE O LIMITE É OK
            printf("Error: Invalid year. Must be between 1900 and 3000.\n");
            break;
        case ERR_INVALID_HOUR:
            printf("Error: Invalid hour. Must be between 00 and 23.\n");
            break;
        case ERR_INVALID_MINUTE:
            printf("Error: Invalid minute. Must be between 00 and 59.\n");
            break;
        case ERR_DATE_IN_PAST:
            printf("Error: You cannot schedule an event in the past.\n");
            break;
        default:
            printf("Error: Unknown time validation error occurred (%d).\n", error_code);
            break;
    }
}

/**
 * @brief Handles errors specific to the 'whoami' command.
 */
void handle_whoami_error(int error_code) {
    switch (error_code) {
        case ERR_TOO_MANY_ARGS:
            printf("Error: 'whoami' command does not take any arguments.\n");
            break;
        case ERR_NOT_LOGGED_IN:
            printf("Error: You are not logged in.\n");
            break;
        default:
            printf("Error: Unknown whoami error occurred.\n");
            break;
    }
}