#include "../../include/prototypes.h"
#include "../../include/constants.h"
#include "../../include/globals.h"

/* ---------- USER OPERATIONS ---------- */

/**
 * @brief Searches for a user in the global list by UID.
 * @note This function is not thread-safe; caller must lock state_lock.
 * @param uid User identifier to search for.
 * @return Pointer to User structure if found, NULL otherwise.
 */
User* db_find_user(char *uid) {
    User *curr = server_state.users_head;
    while (curr != NULL) {
        if (strcmp(curr->uid, uid) == 0) return curr;
        curr = curr->next;
    }
    return NULL;
}

/**
 * @brief Creates a new user and appends it to the global list.
 * @param uid User identifier.
 * @param pass User password.
 * @return Pointer to the newly created User, or NULL on allocation failure.
 */
User* db_create_user(char *uid, char *pass) {
    User *new_user = malloc(sizeof(User));
    if (!new_user) return NULL;

    // Initialize user data with protocol limits
    strncpy(new_user->uid, uid, UID_LENGTH);
    new_user->uid[UID_LENGTH] = '\0';
    strncpy(new_user->password, pass, PASS_LENGTH);
    new_user->password[PASS_LENGTH] = '\0';
    new_user->logged_in = 0;
    new_user->reservations_head = NULL; 
    new_user->num_reservations = 0;
    new_user->next = NULL;

    // Append to the end of the list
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

/**
 * @brief Deletes a user and releases all associated memory (including reservations).
 * @param uid User identifier to delete.
 * @return 1 on success, 0 if user was not found.
 */
int db_delete_user(char *uid) {
    User *curr = server_state.users_head;
    User *prev = NULL;

    while (curr != NULL) {
        if (strcmp(curr->uid, uid) == 0) {
            // Free all reservations associated with this user
            Reservation *res = curr->reservations_head;
            while (res != NULL) {
                Reservation *next = res->next;
                free(res);
                res = next;
            }
            
            // Remove user from linked list
            if (prev == NULL) server_state.users_head = curr->next;
            else prev->next = curr->next;
            
            free(curr);
            server_state.num_users--;
            return 1;
        }
        prev = curr;
        curr = curr->next;
    }
    return 0;
}

/* ---------- EVENT OPERATIONS ---------- */

/**
 * @brief Searches for an event in the global list by EID.
 * @param eid Event identifier (e.g., "001").
 * @return Pointer to Event structure if found, NULL otherwise.
 */
Event* db_find_event(char *eid) {
    Event *curr = server_state.events_head;
    while (curr != NULL) {
        if (strcmp(curr->eid, eid) == 0) return curr;
        curr = curr->next;
    }
    return NULL;
}

/**
 * @brief Creates a new event and appends it to the global list.
 * @note Enforces the maximum EID limit (999).
 * @return Pointer to new Event, or NULL on failure/limit reached.
 */
Event* db_create_event(char *title, char *desc_file, char *original_fname, char *date, char *time, char *owner_uid, int max_seats) {
    
    // Enforce protocol limit
    if (server_state.num_events >= MAX_EID) return NULL;
    
    Event *new_event = malloc(sizeof(Event));
    if (!new_event) return NULL;

    // Generate EID
    int next_id = server_state.num_events + 1;

    #pragma GCC diagnostic push 
    #pragma GCC diagnostic ignored "-Wformat-truncation"
    snprintf(new_event->eid, sizeof(new_event->eid), "%03d", next_id);
    #pragma GCC diagnostic pop

    // Copy strings using protocol constants
    strncpy(new_event->title, title, EVENT_NAME_LENGTH);
    new_event->title[EVENT_NAME_LENGTH] = '\0';

    strncpy(new_event->description_filename, desc_file, EVENT_FNAME_LENGTH);
    new_event->description_filename[EVENT_FNAME_LENGTH] = '\0';

    strncpy(new_event->original_filename, original_fname, EVENT_FNAME_LENGTH);
    new_event->original_filename[EVENT_FNAME_LENGTH] = '\0';

    strncpy(new_event->date, date, DATE_LENGTH);
    new_event->date[DATE_LENGTH] = '\0';

    strncpy(new_event->time, time, TIME_LENGTH);
    new_event->time[TIME_LENGTH] = '\0';

    strncpy(new_event->owner_uid, owner_uid, UID_LENGTH);
    new_event->owner_uid[UID_LENGTH] = '\0';
    
    new_event->max_seats = max_seats;
    new_event->reserved_seats = 0;
    new_event->num_reservations = 0;
    new_event->closed = FALSE;
    new_event->reservations_head = NULL;
    new_event->next = NULL;

    // Add to global list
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

/* ---------- RESERVATION OPERATIONS ---------- */

/**
 * @brief Adds a reservation to both an Event and a User.
 * @param event Target event.
 * @param user Reserving user.
 * @param num_seats Number of seats to book.
 * @return 0 on success, -1 if sold out or allocation fails.
 */
int db_add_reservation(Event *event, User *user, int num_seats) {
    // Capacity validation
    if (event->reserved_seats + num_seats > event->max_seats) {
        return -1; 
    }

    // Generate common timestamp
    char time_str[RESERVATION_DATETIME_LENGTH + 1];
    time_t now = time(NULL);
    struct tm *t = localtime(&now);
    strftime(time_str, sizeof(time_str), "%d-%m-%Y %H:%M:%S", t);

    // Add to Event list (FIFO/Append)
    Reservation *res_ev = malloc(sizeof(Reservation));
    if (!res_ev) return -1;

    strcpy(res_ev->uid, user->uid);
    strcpy(res_ev->eid, event->eid);
    res_ev->num_seats = num_seats;
    strcpy(res_ev->timestamp, time_str);
    res_ev->next = NULL;

    if (event->reservations_head == NULL) {
        event->reservations_head = res_ev;
    } else {
        Reservation *curr = event->reservations_head;
        while (curr->next != NULL) curr = curr->next;
        curr->next = res_ev;
    }
    
    event->reserved_seats += num_seats;
    event->num_reservations++;

    // Add to User list (LIFO for "Most Recent" display)
    Reservation *res_user = malloc(sizeof(Reservation));
    if (!res_user) {
        // Rollback Event list changes on failure
        event->reserved_seats -= num_seats;
        event->num_reservations--;

        if (event->reservations_head == res_ev) {
            event->reservations_head = NULL;
        } else {
            Reservation *prev = event->reservations_head;
            while (prev->next != res_ev) prev = prev->next;
            prev->next = NULL;
        }
        free(res_ev);
        return -1; 
    }

    *res_user = *res_ev; // Copy content
    
    // Insert at head for LIFO behavior
    res_user->next = user->reservations_head;
    user->reservations_head = res_user;
    user->num_reservations++;

    return 0;
}