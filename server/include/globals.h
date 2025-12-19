#ifndef __GLOBALS_H__
#define __GLOBALS_H__

#include "constants.h"

/**
 * @brief Global server settings and network infrastructure.
 * * Contains port configurations, socket file descriptors, and the 
 * file descriptor sets used by the select() system call.
 */
extern ServerSettings settings;

/**
 * @brief Global server state and database protection.
 * * server_state: Holds the heads of the User and Event linked lists.
 * state_lock: Global mutex used to synchronize access to the linked lists across worker threads.
 */
extern ServerState server_state;
extern pthread_mutex_t state_lock; 

/**
 * @brief Server shutdown control flag.
 * * A thread-safe atomic flag set by signal handlers (e.g., SIGINT) 
 * to initiate a graceful shutdown of the event loop.
 */
extern volatile sig_atomic_t stop_server;

#endif // __GLOBALS_H__