#include "../../include/constants.h"
#include "../../include/prototypes.h"
#include "../../include/globals.h"

/**
 * @brief Main handler for the List Events (LST) TCP command.
 *
 * Iterates through all registered events and sends their details (EID, title, state, date, time)
 * to the client using a streaming approach (chunk by chunk)[cite: 26, 28].
 *
 * @param fd TCP socket file descriptor.
 * @return 0 on success.
 */
int handle_lst(int fd) {

    log_tcp_request(fd, "LST", NULL);

    pthread_mutex_lock(&state_lock);

    if (server_state.events_head == NULL) {
        pthread_mutex_unlock(&state_lock);
        send_tcp_response(fd, "RLS NOK\n");
        return 0;
    }

    send_tcp_response(fd, "RLS OK");

    Event *curr = server_state.events_head;
    char chunk[128]; 

    while (curr != NULL) {
        int state = compute_event_state(curr);
        
        memset(chunk, 0, sizeof(chunk));

        // The space " " at the beginning to separate from "OK" or previous event
        snprintf(chunk, sizeof(chunk), " %s %s %d %s %s", 
                 curr->eid, 
                 curr->title, 
                 state, 
                 curr->date, 
                 curr->time);

        send_tcp_response(fd, chunk);

        curr = curr->next;
    }
    send_tcp_response(fd, "\n");

    pthread_mutex_unlock(&state_lock);

    return 0;
}