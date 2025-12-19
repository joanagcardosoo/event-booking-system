#include "../../include/constants.h"
#include "../../include/prototypes.h"
#include "../../include/globals.h"

// --- HANDLER LST ---
int handle_lst(int fd) {
    // Não há argumentos para ler no LST, apenas o comando.

    pthread_mutex_lock(&state_lock);

    // CASO 1: Sem eventos criados -> NOK [cite: 209]
    if (server_state.events_head == NULL) {
        pthread_mutex_unlock(&state_lock);
        send_tcp_response(fd, "RLS NOK\n");
        return NO_ERR; // TODO ERROR HANDLING NO LIST.C INTEIRO E EM TODAS AS OUTRAS INTEIRAS
    }

    // CASO 2: Existem eventos -> OK [cite: 210]
    send_tcp_response(fd, "RLS OK");

    Event *curr = server_state.events_head;
    char chunk[128]; 

    while (curr != NULL) {
        int state = compute_event_state_tcp(curr);

        // Formato: [ EID name state event_date ]
        // O enunciado diz "separated by single spaces" [cite: 212]
        // E data no formato "dd-mm-yyyy hh:mm" 
        
        memset(chunk, 0, sizeof(chunk));
        
        // Nota o espaço " " no início para separar do "OK" ou do evento anterior
        snprintf(chunk, sizeof(chunk), " %s %s %d %s %s", 
                 curr->eid, 
                 curr->title, 
                 state, 
                 curr->date, 
                 curr->time);

        // Enviar por pedaços (Streaming)
        send_tcp_response(fd, chunk);

        curr = curr->next;
    }

    // Terminar com newline [cite: 215]
    send_tcp_response(fd, "\n");

    pthread_mutex_unlock(&state_lock);

    if (settings.verbose_mode)
        printf("[TCP] List of events sent to client.\n");

    return 0;
}

int compute_event_state_tcp(Event *event) {
    int dd, mm, yyyy, hh, min;
    sscanf(event->date, "%d-%d-%d", &dd, &mm, &yyyy);
    sscanf(event->time, "%d:%d", &hh, &min);

    // 1. Passado (Prioridade Máxima)
    if (check_date_is_future(dd, mm, yyyy, hh, min) == ERR_DATE_IN_PAST)
        return EVENT_STATE_PAST; // 0

    if (event->reserved_seats >= event->max_seats)
        return EVENT_STATE_FULL; // 2

    if (event->closed)
        return EVENT_STATE_CLOSED; // 3

    // 4. Disponível
    return EVENT_STATE_UPCOMING; // 1
}