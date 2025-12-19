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

    strncpy(new_user->uid, uid, UID_LENGTH);
    new_user->uid[UID_LENGTH] = '\0'; // Posição 6
    strncpy(new_user->password, pass, PASS_LENGTH);
    new_user->password[PASS_LENGTH] = '\0'; // Posição 8
    new_user->logged_in = 0;

    new_user->reservations_head = NULL; 
    new_user->num_reservations = 0;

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
            // Libertar todas as reservations do user
            Reservation *res = curr->reservations_head;
            while (res != NULL) {
                Reservation *next = res->next;
                free(res);
                res = next;
            }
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
// NOTA: Removi o argumento 'duration' porque não existe no protocolo CRE
Event* db_create_event(char *title, char *desc_file, char *date, char *time, char *owner_uid, int max_seats) {
    
    // 1. Verificar Limite do Protocolo (Max 999 eventos)
    if (server_state.num_events >= 999) {
        return NULL; 
    }
    
    Event *new_event = malloc(sizeof(Event));
    if (!new_event) return NULL;

    // 2. Gerar EID (001 a 999)
    int next_id = server_state.num_events + 1;

    // RESOLUÇÃO DO WARNING (Truncation) //TODO TENTAR REMOVER ISTO IMPORTANTE
    // O GCC reclama, mas nós garantimos com o if acima que next_id <= 999.
    #pragma GCC diagnostic push 
    #pragma GCC diagnostic ignored "-Wformat-truncation"
    snprintf(new_event->eid, sizeof(new_event->eid), "%03d", next_id);
    #pragma GCC diagnostic pop

    // 3. Copiar Strings usando as novas CONSTANTES (constants.h)
    
// 3. Copiar Strings (CORRIGIDO PARA A TUA STRUCT COM +1)
    
    // Title
    // Copiamos até EVENT_NAME_LENGTH caracteres. 
    // Como a struct tem EVENT_NAME_LENGTH + 1, o terminador fica no índice EVENT_NAME_LENGTH.
    strncpy(new_event->title, title, EVENT_NAME_LENGTH);
    new_event->title[EVENT_NAME_LENGTH] = '\0'; // Posição 10 (segura, pois array tem 11)

    // Filename
    strncpy(new_event->description_filename, desc_file, EVENT_FNAME_LENGTH);
    new_event->description_filename[EVENT_FNAME_LENGTH] = '\0'; // Posição 24

    // Date
    strncpy(new_event->date, date, DATE_LENGTH);
    new_event->date[DATE_LENGTH] = '\0'; // Posição 10 (exatamente onde queremos)

    // Time
    strncpy(new_event->time, time, TIME_LENGTH);
    new_event->time[TIME_LENGTH] = '\0'; // Posição 5

    // Owner UID
    strncpy(new_event->owner_uid, owner_uid, UID_LENGTH);
    new_event->owner_uid[UID_LENGTH] = '\0'; // Posição 6
    
    // Inteiros
    new_event->max_seats = max_seats;
    new_event->reserved_seats = 0;
    new_event->num_reservations = 0;
    new_event->closed = FALSE;
    
    // Inicializar Ponteiros
    new_event->reservations_head = NULL;
    new_event->next = NULL;

    // 4. Adicionar à lista global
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

// Adiciona uma reserva ao Evento E ao Utilizador (Histórico)
int db_add_reservation(Event *event, User *user, int num_seats) {
    // 1. Validação de Lotação
    if (event->reserved_seats + num_seats > event->max_seats) {
        return -1; 
    }

    // 2. Gerar Timestamp comum
    char time_str[20];
    time_t now = time(NULL);
    struct tm *t = localtime(&now);
    strftime(time_str, sizeof(time_str), "%d-%m-%Y %H:%M:%S", t);

    // ==========================================
    // PARTE A: Adicionar à lista do EVENTO
    // ==========================================
    Reservation *res_ev = malloc(sizeof(Reservation));
    if (!res_ev) return -1;

    strcpy(res_ev->uid, user->uid);
    strcpy(res_ev->eid, event->eid); // Preenchemos o EID
    res_ev->num_seats = num_seats;
    strcpy(res_ev->timestamp, time_str);
    res_ev->next = NULL;

    // Append (Fim da lista) - Opcional, podia ser head também
    if (event->reservations_head == NULL) {
        event->reservations_head = res_ev;
    } else {
        Reservation *curr = event->reservations_head;
        while (curr->next != NULL) curr = curr->next;
        curr->next = res_ev;
    }
    
    event->reserved_seats += num_seats; // Atualizar contador
    event->num_reservations++;

    // ==========================================
    // PARTE B: Adicionar à lista do USER (LIFO)
    // ==========================================
    Reservation *res_user = malloc(sizeof(Reservation));
    if (!res_user) {
        // 1. Reverter a contagem de lugares
        event->reserved_seats -= num_seats;
        event->num_reservations--;

        // 2. Remover o nó res_ev da lista do evento
        if (event->reservations_head == res_ev) {
            // Caso simples: era o único nó (cabeça)
            event->reservations_head = NULL;
        } else {
            // Caso comum: estava no fim. Temos de encontrar o anterior.
            Reservation *prev = event->reservations_head;
            while (prev->next != res_ev) {
                prev = prev->next;
            }
            prev->next = NULL;
        }
        free(res_ev);

        return -1; 
    }

    // Copiar dados
    *res_user = *res_ev; // Truque: Copia o conteúdo da struct toda
    
    // INSERT AT HEAD (LIFO - O segredo para o "Most Recent")
    res_user->next = user->reservations_head;
    user->reservations_head = res_user;
    user->num_reservations++;

    return 0;
}