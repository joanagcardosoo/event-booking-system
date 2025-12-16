#ifndef __GLOBALS_H__
#define __GLOBALS_H__

#include "constants.h" // Caminho relativo correto para constants.h

// 1. A Super Struct (Config + Sockets + Select Sets)
extern ServerSettings settings;

// 2. Base de Dados (Listas Ligadas)
extern ServerState server_state;
extern pthread_mutex_t state_lock; // Para proteger a BD

// 3. Thread Pool (Fila e Sincronização)
extern TaskQueue task_queue;
extern pthread_mutex_t queue_mutex;
extern pthread_cond_t queue_cond;

// 4. Threads (Array de IDs)
extern pthread_t *thread_pool;

#endif // __GLOBALS_H__