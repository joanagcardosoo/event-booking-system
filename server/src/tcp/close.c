#include "../../include/constants.h"
#include "../../include/prototypes.h"
#include "../../include/globals.h"


// --- 2. PARSING E VALIDAÇÃO ---
int read_validate_cls(int fd, CloseArgs *args) {
    // Leitura sequencial do TCP stream
    // CLS UID password EID\n
    
    if (read_until(fd, args->uid, sizeof(args->uid), " ") <= 0) return ERR_SOCKET_READ;
    if (read_until(fd, args->pass, sizeof(args->pass), " ") <= 0) return ERR_SOCKET_READ;
    
    // O EID é o último, termina com \n
    if (read_until(fd, args->eid, sizeof(args->eid), "\n") <= 0) return ERR_SOCKET_READ;

    // --- Validações de Formato (Sanity Checks) ---

    // A. UID (6 digitos)
    if (strlen(args->uid) != UID_LENGTH || strspn(args->uid, NUMERIC) != UID_LENGTH) {
        if (settings.verbose_mode) printf("[CLS] Invalid UID format: %s\n", args->uid);
        return ERR_PROTO_FORMAT;
    }

    // B. Password (8 alfanuméricos)
    if (strlen(args->pass) != PASS_LENGTH) return ERR_PROTO_FORMAT;
    for (int i=0; i<PASS_LENGTH; i++) {
        if (!isalnum(args->pass[i])) return ERR_PROTO_FORMAT;
    }

    // C. EID (3 digitos)
    // O enunciado diz "EID is a 3-digit number from 001 till 999" [cite: 191]
    if (strlen(args->eid) != EID_LENGTH || strspn(args->eid, NUMERIC) != EID_LENGTH) {
        if (settings.verbose_mode) printf("[CLS] Invalid EID format: %s\n", args->eid);
        return ERR_PROTO_FORMAT;
    }

    return NO_ERR;
}


// --- 3. LÓGICA DE NEGÓCIO ---
int perform_cls_logic(int fd, CloseArgs *args) {
    char response[64];
    int status = NO_ERR;

    pthread_mutex_lock(&state_lock);

    User *u = db_find_user(args->uid);
    Event *ev = db_find_event(args->eid); // Assumindo que tens esta função auxiliar

    // 1. Validar Utilizador e Login
    if (!u) {
        // Enunciado: "NOK if the user UID does not exist" [cite: 199]
        strcpy(response, "RCL NOK\n");
        status = ERR_CLS_USER_ERR;
    }
    else if (!u->logged_in) {
        // Enunciado: "NLG if the user was not logged in" [cite: 200]
        strcpy(response, "RCL NLG\n");
        status = ERR_CLS_NOT_LOGGED;
    }
    else if (strcmp(u->password, args->pass) != 0) {
        // Enunciado: "NOK if password is incorrect" [cite: 199]
        strcpy(response, "RCL NOK\n");
        status = ERR_CLS_USER_ERR;
    }
    
    // 2. Validar Existência do Evento
    else if (!ev) {
        // Enunciado: "NOE if the event EID does not exist" [cite: 201]
        strcpy(response, "RCL NOE\n");
        status = ERR_CLS_EVENT_NOT_FOUND;
    }

    // 3. Validar Propriedade (Ownership)
    else if (strcmp(ev->owner_uid, args->uid) != 0) {
        // Enunciado: "EOW if the event is not created by user UID" [cite: 202]
        strcpy(response, "RCL EOW\n");
        status = ERR_CLS_NOT_OWNER;
    }

    // 4. Validar se JÁ estava fechado
    else if (ev->closed) {
        // Enunciado: "CLO if the event was previously closed" [cite: 204]
        strcpy(response, "RCL CLO\n");
        status = ERR_CLS_ALREADY_CLOSED;
    }
    
    // 5. Validar se data já passou
    else {
        // Precisamos converter as strings da struct Event para int para usar o check
        int dd, mm, yyyy, hh, min;
        sscanf(ev->date, "%d-%d-%d", &dd, &mm, &yyyy);
        sscanf(ev->time, "%d:%d", &hh, &min);

        // check_future retorna ERR_DATE_IN_PAST se já passou
        if (check_date_is_future(dd, mm, yyyy, hh, min) == ERR_DATE_IN_PAST) {
            // Enunciado: "PST if the event was already in the past" [cite: 203]
            strcpy(response, "RCL PST\n");
            status = ERR_CLS_DATE_PAST;
        }
        
        // 6. Validar Lotação Esgotada
        else if (ev->reserved_seats >= ev->max_seats) {
             // Enunciado: "SLD if event is already sold out" [cite: 202]
             strcpy(response, "RCL SLD\n");
             status = ERR_CLS_SOLD_OUT;
             // Nota: O enunciado diz que se estiver sold out retornamos SLD.
             // Não deixa explícito se o fechamos ou não. Geralmente, SLD é um estado "final" implícito.
        }
        
        // 7. SUCESSO: Fechar o Evento
        else {
            // Enunciado: "OK if event ... could be successfully closed" [cite: 198]
            ev->closed = 1; // Atualiza a flag na struct
            strcpy(response, "RCL OK\n");
            status = NO_ERR;
        }
    }

    pthread_mutex_unlock(&state_lock);
    
    if (settings.verbose_mode && status == NO_ERR)
        printf("[CLOSE] Event closed successfully: EID %s (User %s)\n", args->eid, args->uid);

    // Envia resposta TCP
    send_tcp_response(fd, response);

    return status;
}


// --- 4. HANDLER PRINCIPAL ---
int handle_cls(int fd) {
    CloseArgs args;
    int status;

    // FASE 1: Parser
    status = read_validate_cls(fd, &args);
    if (status != NO_ERR) {
        send_tcp_response(fd, "ERR\n");
        return status;
    }

    // FASE 2: Lógica
    return perform_cls_logic(fd, &args);
}