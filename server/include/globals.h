#ifndef __GLOBALS_H__
#define __GLOBALS_H__

#include "constants.h"

// TODO REVER ISTO TUDO

// 1. A Super Struct (Config + Sockets + Select Sets)
extern ServerSettings settings;

// 2. Base de Dados (Listas Ligadas + Trinco Global)
// (Isto é global porque a lógica de negócio precisa de aceder a isto em todo o lado)
extern ServerState server_state;
extern pthread_mutex_t state_lock; 

// 3. Flag de Paragem do Servidor (Sinal)
extern volatile sig_atomic_t stop_server;

#endif // __GLOBALS_H__