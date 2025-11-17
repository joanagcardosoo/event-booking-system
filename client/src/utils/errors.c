#include "../../include/constants.h"
#include "../../include/prototypes.h"
#include "../../include/globals.h"

void handle_error(int error_code) { 

    if (error_code >= ERR_TOO_FEW_ARGS && error_code <= ERR_INVALID_PASS)
        handle_login_error(error_code);

    else if (error_code >= ERR_UDP_SOCKET_CREATION && error_code <= ERR_UDP_RECVFROM)
        handle_udp_error(error_code);
    else if (error_code == ERR_UNKNOWN_SERVER_REPLY)
        printf("Error: Unknown server reply.\n");
    else if (error_code == ERR_NOT_LOGGED_IN)
        printf("Error: You are not logged in.\n");
    else 
        printf("Error: Unknown error code %d\n", error_code);
}

void handle_login_error(int error_code) {
    switch (error_code) {
        case ERR_TOO_FEW_ARGS:
            printf("Error: Too few arguments for login. Usage: login <UID> <password>\n");
            break;
        case ERR_TOO_MANY_ARGS:
            printf("Error: Too many arguments for login. Usage: login <UID> <password>\n");
            break;
        case ERR_INVALID_UID:
            printf("Error: Invalid UID format. UID must be 6 numeric digits.\n");
            break;
        case ERR_INVALID_PASS:
            printf("Error: Invalid password format. Password must be 8 alphanumeric characters.\n");
            break;
        default:
            printf("Error: Unknown login error occurred.\n");
            break;
    }
}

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
