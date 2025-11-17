#ifndef __GLOBALS_H__
#define __GLOBALS_H__

#include "constants.h"

extern char* ESIP;      // Server IP address
extern int ESPORT;      // Server port
extern char UID[UID_LENGTH + 1];         // Logged-in user ID
extern char PASSWORD[PASS_LENGTH + 1];   // Logged-in user password
extern int LOGGED_IN;   // Login status flag
extern struct addrinfo *res; // Address info for server

#endif // __GLOBALS_H__