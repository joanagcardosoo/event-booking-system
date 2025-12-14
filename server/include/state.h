#ifndef STATE_H
#define STATE_H

#include <stdio.h>
#include <string.h>

// TODO EU N QUERO ESTE FICHEIRO METER SO TUDO NO CONTSTANTS E NO PROTOTYPES

#define MAX_USERS 50 // TODO NAO DEVO QUERER ESTES DOIS
#define MAX_EVENTS 100
#define MAX_RESERVATIONS_PER_EVENT 100 // Limite de reservas por evento
#define STATE_FILENAME "server_state.dat" // Nome do ficheiro no disco, TODO FAZER TAMBEM COM QUE ELE GUARDE BACKUPS

// --- Estruturas de Dados ---

typedef struct {
    char uid[6];        // 5 chars + \0
    char password[9];   // 8 chars + \0
    int logged_in;      // 0 ou 1
} User;

typedef struct {
    char eid[4];        // "001"
    char title[25];     // Aumentei um pouco para segurança
    char description_filename[25];
    char date[11];      // "DD-MM-YYYY"
    char time[6];       // "HH:MM"
    int duration;       // Em minutos (opcional, mas boa pratica)
    char owner_uid[6];
    int max_seats;
    int reserved_seats;
    
    // Lista de UIDs que reservaram este evento
    // Array fixo é MUITO mais fácil de gravar em binário que listas ligadas
    char reservations[MAX_RESERVATIONS_PER_EVENT][6]; 
} Event;

// --- Estado Global ---
typedef struct {
    User users[MAX_USERS];
    Event events[MAX_EVENTS];
    int num_users;
    int num_events;
    int verbose_mode; 
    int port;         
} ServerState;

// Declaração da variável global
extern ServerState server_state;

// Funções de Storage
void save_state();
void load_state();

#endif