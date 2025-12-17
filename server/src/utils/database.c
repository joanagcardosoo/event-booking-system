#include "../../include/prototypes.h" // TODO VERIFICAR SE ESTES INCLUDES ESTAO NA MESMA ORDEM EM TODOS OS FICHEIROS
#include "../../include/constants.h"
#include "../../include/globals.h"

// ==========================================
//                 USERS
// ==========================================

// Procura um user na lista (NÃO usa mutex, o caller tem de proteger!)
User* db_find_user(char *uid) {
    User *curr = server_state.users_head;
    while (curr != NULL) {
        if (strcmp(curr->uid, uid) == 0) return curr;
        curr = curr->next;
    }
    return NULL;
}

// Cria e adiciona um user ao fim da lista
User* db_create_user(char *uid, char *pass) {
    User *new_user = malloc(sizeof(User));
    if (!new_user) return NULL;

    strncpy(new_user->uid, uid, UID_LENGTH + 1);
    strncpy(new_user->password, pass, PASS_LENGTH + 1);
    new_user->logged_in = 0;
    new_user->next = NULL;

    if (server_state.users_head == NULL) {
        server_state.users_head = new_user;
    } else {
        User *curr = server_state.users_head;
        while (curr->next != NULL) curr = curr->next;
        curr->next = new_user;
    }
    server_state.num_users++;
    return new_user;
}

int db_delete_user(char *uid) {
    User *curr = server_state.users_head;
    User *prev = NULL;

    while (curr != NULL) {
        if (strcmp(curr->uid, uid) == 0) {
            if (prev == NULL) server_state.users_head = curr->next;
            else prev->next = curr->next;
            
            free(curr);
            server_state.num_users--;
            return 1; // Sucesso
        }
        prev = curr;
        curr = curr->next;
    }
    return 0; // Não encontrado
}

// ==========================================
//                 EVENTS
// ==========================================

// Procura Evento pelo EID (ex: "001")
Event* db_find_event(char *eid) {
    Event *curr = server_state.events_head;
    while (curr != NULL) {
        if (strcmp(curr->eid, eid) == 0) return curr;
        curr = curr->next;
    }
    return NULL;
}


// Cria um novo evento e adiciona ao fim da lista
// Retorna o ponteiro para o novo evento ou NULL se falhar
Event* db_create_event(char *title, char *desc_file, char *date, char *time, int duration, char *owner_uid, int max_seats) {
    
    // 1. Verificar Limite do Protocolo (Max 999 eventos)
    // O enunciado define o EID como 3 dígitos (001-999)
    if (server_state.num_events >= 999) {
        // Opcional: Podes definir um erro global aqui ou apenas retornar NULL
        return NULL;  // TODO DEFINIR ERRO GLOBAL
    }
    
    Event *new_event = malloc(sizeof(Event));
    if (!new_event) return NULL;

    // Gerar EID (Simples: num_events + 1)
    // Nota: Em projeto real, terias de ver qual o maior ID atual para não repetir se apagares eventos do meio.
    // Mas para este projeto, num_events + 1 costuma servir se não implementares "remover evento".
    int next_id = server_state.num_events + 1;


    // 3. RESOLUÇÃO DO WARNING (Truncation) TENTAR MESMO ARRANJAR OUTRA SOLUCAO TODO
    // O GCC reclama que 'int' pode ser maior que 999. Nós sabemos que não é (por causa do if acima).
    // Usamos PRAGMA para silenciar o aviso só aqui.
    #pragma GCC diagnostic push // TODO IMPORTANTE!!!!! TESTAR NO SIGMA SE ISTO FUNCIONA
    #pragma GCC diagnostic ignored "-Wformat-truncation"
    
    snprintf(new_event->eid, sizeof(new_event->eid), "%03d", next_id);
    
    #pragma GCC diagnostic pop
    // FIM DA RESOLUÇÃO


    strncpy(new_event->title, title, TITLE_SIZE);
    new_event->title[TITLE_SIZE - 1] = '\0';

    strncpy(new_event->description_filename, desc_file, FILENAME_SIZE);
    new_event->description_filename[FILENAME_SIZE - 1] = '\0';

    strncpy(new_event->date, date, DATE_SIZE);
    new_event->date[DATE_SIZE - 1] = '\0';

    strncpy(new_event->time, time, TIME_SIZE);
    new_event->time[TIME_SIZE - 1] = '\0';

    new_event->duration = duration;
    
    strncpy(new_event->owner_uid, owner_uid, UID_LENGTH + 1);
    new_event->owner_uid[UID_LENGTH] = '\0';
    
    new_event->max_seats = max_seats;
    new_event->reserved_seats = 0;
    new_event->reservations_head = NULL; // Lista de reservas começa vazia
    new_event->next = NULL;

    // Adicionar à lista global de eventos
    if (server_state.events_head == NULL) {
        server_state.events_head = new_event;
    } else {
        Event *curr = server_state.events_head;
        while (curr->next != NULL) curr = curr->next;
        curr->next = new_event;
    }
    server_state.num_events++;
    
    return new_event;
}

// ==========================================
//              RESERVATIONS
// ==========================================

// Verifica se um user já tem reserva num evento específico
int db_user_has_reservation(Event *event, char *uid) {
    Reservation *curr = event->reservations_head;
    while (curr != NULL) {
        if (strcmp(curr->uid, uid) == 0) return 1; // True
        curr = curr->next;
    }
    return 0; // False
}

// Adiciona uma reserva a um evento
int db_add_reservation(Event *event, char *uid) {
    // Verificar se está cheio
    if (event->reserved_seats >= event->max_seats) return -1;

    Reservation *new_res = malloc(sizeof(Reservation));
    if (!new_res) return -1;

    strncpy(new_res->uid, uid, UID_LENGTH + 1);
    new_res->next = NULL;

    // Adicionar à lista de reservas do evento
    if (event->reservations_head == NULL) {
        event->reservations_head = new_res;
    } else {
        Reservation *curr = event->reservations_head;
        while (curr->next != NULL) curr = curr->next;
        curr->next = new_res;
    }
    event->reserved_seats++;
    return 0; // Sucesso
}