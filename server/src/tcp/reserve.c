#include "../../include/constants.h"
#include "../../include/prototypes.h"
#include "../../include/globals.h"


// --- 2. PARSING E VALIDAÇÃO ---
int read_validate_rid(int fd, ReserveArgs *args) {
    char seats_str[10]; // Buffer temporário para ler o número de pessoas

    // Leitura sequencial do TCP stream
    // Protocolo: RID UID password EID seats\n [cite: 235]
    
    // Ler UID (termina com espaço)
    if (read_until(fd, args->uid, sizeof(args->uid), " ") <= 0) return ERR_SOCKET_READ;
    
    // Ler Password (termina com espaço)
    if (read_until(fd, args->pass, sizeof(args->pass), " ") <= 0) return ERR_SOCKET_READ;
    
    // Ler EID (termina com espaço)
    if (read_until(fd, args->eid, sizeof(args->eid), " ") <= 0) return ERR_SOCKET_READ;

    // Ler seats (termina com \n)
    if (read_until(fd, seats_str, sizeof(seats_str), "\n") <= 0) return ERR_SOCKET_READ;

    // --- Validações de Formato ---

    // A. UID (6 digitos)
    if (strlen(args->uid) != UID_LENGTH || strspn(args->uid, NUMERIC) != UID_LENGTH) {
        if (settings.verbose_mode) printf("[RID] Invalid UID format: %s\n", args->uid);
        return ERR_PROTO_FORMAT;
    }

    // B. Password (8 alfanuméricos)
    if (strlen(args->pass) != PASS_LENGTH) return ERR_PROTO_FORMAT;
    for (int i=0; i<PASS_LENGTH; i++) {
        if (!isalnum(args->pass[i])) return ERR_PROTO_FORMAT;
    }

    // C. EID (3 digitos)
    if (strlen(args->eid) != EID_LENGTH || strspn(args->eid, NUMERIC) != EID_LENGTH) {
        if (settings.verbose_mode) printf("[RID] Invalid EID format: %s\n", args->eid);
        return ERR_PROTO_FORMAT;
    }

    // D. seats (Número entre 1 e 999) [cite: 237]
    // Primeiro verificamos se é numérico
    if (strspn(seats_str, NUMERIC) != strlen(seats_str)) return ERR_PROTO_FORMAT;
    args->seats = atoi(seats_str);
    if (args->seats < 1 || args->seats > 999) {
        if (settings.verbose_mode) printf("[RID] Invalid seat number: %d\n", args->seats);
        return ERR_PROTO_FORMAT;
    }

    return NO_ERR;
}


// --- 3. LÓGICA DE NEGÓCIO ---
int perform_rid_logic(int fd, ReserveArgs *args) {
    char response[64];
    int status = NO_ERR;

    pthread_mutex_lock(&state_lock);

    User *u = db_find_user(args->uid);
    Event *ev = db_find_event(args->eid);

    // 1. Validar Utilizador e Login
    if (!u) {
        // Se user não existe, tratamos como não logado (NLG) neste contexto ou erro genérico
        // O enunciado diz explicitamente: "NLG if user was not logged in" [cite: 240]
        strcpy(response, "RRI NLG\n");
        status = ERR_RID_NLG;
    }
    else if (!u->logged_in) {
        // "NLG if user was not logged in" [cite: 240]
        strcpy(response, "RRI NLG\n");
        status = ERR_RID_NLG;
    }
    else if (strcmp(u->password, args->pass) != 0) {
        // "WRP if password is incorrect" [cite: 248]
        strcpy(response, "RRI WRP\n");
        status = ERR_RID_WRP;
    }

    // 2. Validar Evento e Estado
    else if (!ev) {
        // "NOK if event EID is not active" (assumimos que não existir = não ativo) [cite: 239]
        strcpy(response, "RRI NOK\n");
        status = ERR_RID_NOK;
    }
    else if (ev->closed) {
        // "CLS if the event is closed" [cite: 242]
        strcpy(response, "RRI CLS\n");
        status = ERR_RID_CLS;
    }
    else {
        // Verificar Data (PST)
        int dd, mm, yyyy, hh, min;
        sscanf(ev->date, "%d-%d-%d", &dd, &mm, &yyyy);
        sscanf(ev->time, "%d:%d", &hh, &min);

        if (check_date_is_future(dd, mm, yyyy, hh, min) == ERR_DATE_IN_PAST) {
            // "PST if the event's date has passed" [cite: 247]
            strcpy(response, "RRI PST\n");
            status = ERR_RID_PST;
        }
        else if (ev->reserved_seats >= ev->max_seats) {
            // "SLD if the event is sold out" [cite: 243]
            strcpy(response, "RRI SLD\n");
            status = ERR_RID_SLD;
        }
        else {
            // 3. Verificar Lotação para a Quantidade Pedida (REJ)
            int available = ev->max_seats - ev->reserved_seats;
            
            if (args->seats > available) {
                // "REJ if reservation was rejected... reply also includes number of remaining seats" [cite: 244, 245]
                snprintf(response, sizeof(response), "RRI REJ %d\n", available);
                status = ERR_RID_REJ;
            }
            else {
                // 4. SUCESSO: Efetuar Reserva
                // Chamamos a função atualizada que insere no Evento e no User (LIFO)
                if (db_add_reservation(ev, u, args->seats) == 0) {
                    // "ACC if the reservation can be fulfilled" [cite: 241]
                    strcpy(response, "RRI ACC\n");
                    status = NO_ERR;
                } else {
                    // Caso raro (malloc fail)
                    strcpy(response, "ERR\n"); // Erro genérico
                    status = ERR_MALLOC_FAIL;
                }
            }
        }
    }

    pthread_mutex_unlock(&state_lock);

    // Envia resposta TCP
    send_tcp_response(fd, response);
    
    if (settings.verbose_mode && status == NO_ERR) {
        printf("[RESERVE] User %s reserved %d seats for event %s\n", args->uid, args->seats, args->eid);
    }

    return status;
}


// --- 4. HANDLER PRINCIPAL ---
int handle_rid(int fd) {
    ReserveArgs args;
    int status;

    // FASE 1: Parser
    status = read_validate_rid(fd, &args);
    if (status != NO_ERR) {
        // Sintaxe incorreta retorna ERR no status field [cite: 263]
        send_tcp_response(fd, "ERR\n");
        return status;
    }

    // FASE 2: Lógica
    return perform_rid_logic(fd, &args);
}