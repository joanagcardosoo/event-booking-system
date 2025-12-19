#include "../include/constants.h"
#include "../include/globals.h"
#include "../include/prototypes.h"

/* ---------- LIST HELPER FUNCTIONS ---------- */

/**
 * @brief Adds a user to the end of the global list to preserve order during loading.
 * @param new_user Pointer to the User structure to add.
 */
void add_user_to_list(User *new_user) {
    if (server_state.users_head == NULL) {
        server_state.users_head = new_user;
    } else {
        User *current = server_state.users_head;
        while (current->next != NULL) current = current->next;
        current->next = new_user;
    }
}

/**
 * @brief Adds an event to the end of the global list.
 * @param new_event Pointer to the Event structure to add.
 */
void add_event_to_list(Event *new_event) {
    if (server_state.events_head == NULL) {
        server_state.events_head = new_event;
    } else {
        Event *current = server_state.events_head;
        while (current->next != NULL) current = current->next;
        current->next = new_event;
    }
}

/**
 * @brief Appends a reservation to an event's linked list.
 * @param event Pointer to the parent Event.
 * @param new_res Pointer to the Reservation to add.
 */
void add_reservation_to_event(Event *event, Reservation *new_res) {
    if (event->reservations_head == NULL) {
        event->reservations_head = new_res;
    } else {
        Reservation *curr = event->reservations_head;
        while (curr->next != NULL) curr = curr->next;
        curr->next = new_res;
    }
}

/**
 * @brief Appends a reservation to a user's historical list.
 * @param user Pointer to the parent User.
 * @param new_res Pointer to the Reservation to add.
 */
void add_reservation_to_user(User *user, Reservation *new_res) {
    if (user->reservations_head == NULL) {
        user->reservations_head = new_res;
    } else {
        Reservation *curr = user->reservations_head;
        while (curr->next != NULL) curr = curr->next;
        curr->next = new_res;
    }
}

/* ---------- STORAGE: SAVE ---------- */

/**
 * @brief Persists the current server state (users, events, and reservations) to disk.
 * @note Uses pthread_mutex_lock to ensure data consistency during the write process.
 * @return 0 on success, or error code (ERR_FILE_OPEN, ERR_FILE_WRITE).
 */
int save_state() {
    // Lock database for safe writing
    pthread_mutex_lock(&state_lock); 

    FILE *fp = fopen("server_state.dat", "wb");
    if (!fp) {
        pthread_mutex_unlock(&state_lock);
        return ERR_FILE_OPEN;
    }

    // Save global counters
    if (fwrite(&server_state.num_users, sizeof(int), 1, fp) != 1) {
        fclose(fp);
        pthread_mutex_unlock(&state_lock);
        return ERR_FILE_WRITE;
    }
    if (fwrite(&server_state.num_events, sizeof(int), 1, fp) != 1) {
        fclose(fp);
        pthread_mutex_unlock(&state_lock);
        return ERR_FILE_WRITE;
    }

    // Save User data and their respective historical reservations
    User *curr_user = server_state.users_head;
    while (curr_user != NULL) {
        if (fwrite(curr_user, sizeof(User), 1, fp) != 1) {
            fclose(fp);
            pthread_mutex_unlock(&state_lock);
            return ERR_FILE_WRITE;
        }

        Reservation *curr_res = curr_user->reservations_head;
        while (curr_res != NULL) {
            if (fwrite(curr_res, sizeof(Reservation), 1, fp) != 1) {
                fclose(fp);
                pthread_mutex_unlock(&state_lock);
                return ERR_FILE_WRITE;
            }
            curr_res = curr_res->next;
        }
        curr_user = curr_user->next;
    }

    // Save Event data and their respective associated reservations
    Event *curr_event = server_state.events_head;
    while (curr_event != NULL) {
        if (fwrite(curr_event, sizeof(Event), 1, fp) != 1) {
            fclose(fp);
            pthread_mutex_unlock(&state_lock);
            return ERR_FILE_WRITE;
        }

        Reservation *curr_res = curr_event->reservations_head;
        while (curr_res != NULL) {
            if (fwrite(curr_res, sizeof(Reservation), 1, fp) != 1) {
                fclose(fp);
                pthread_mutex_unlock(&state_lock);
                return ERR_FILE_WRITE;
            }
            curr_res = curr_res->next;
        }
        curr_event = curr_event->next;
    }

    fclose(fp);
    pthread_mutex_unlock(&state_lock); // Unlock database after finishing
    
    return 0;
}

/* ---------- STORAGE: LOAD ---------- */

/**
 * @brief Loads the server state from the binary data file.
 * @note Reconstructs all linked lists and restores pointers cleared during serialization.
 * @return 0 on success, or error code (ERR_FILE_READ, ERR_MALLOC_FAIL).
 */
int load_state() {
    // Reset initial state structure
    memset(&server_state, 0, sizeof(ServerState));

    FILE *fp = fopen("server_state.dat", "rb");

    // If file is missing, assume first-time run and clear file directory
    if (!fp) {
        clear_event_files_dir();
        return ERR_FILE_OPEN;
    }

    // Load global object counters
    if (fread(&server_state.num_users, sizeof(int), 1, fp) != 1) {
        fclose(fp); 
        return ERR_FILE_READ;
    }
    if (fread(&server_state.num_events, sizeof(int), 1, fp) != 1) {
        fclose(fp); 
        return ERR_FILE_READ;
    }

    int reservations;

    // Load Users and their historical reservations
    for (int i = 0; i < server_state.num_users; i++) {
        User *new_user = (User *)malloc(sizeof(User));
        if (!new_user) {
            clean_server_state();
            fclose(fp);
            return ERR_MALLOC_FAIL;
        }

        if (fread(new_user, sizeof(User), 1, fp) != 1) {
            free(new_user);
            clean_server_state();
            fclose(fp);
            return ERR_FILE_READ;
        }

        // Clean memory pointers restored from disk
        new_user->next = NULL;
        new_user->reservations_head = NULL;

        reservations = new_user->num_reservations;
        for (int j = 0; j < reservations; j++) {
            Reservation *new_res = (Reservation *)malloc(sizeof(Reservation));
            if (!new_res) { 
                // Manual rollback of current partial user reservations
                Reservation *tmp = new_user->reservations_head;
                while (tmp) {
                    Reservation *next = tmp->next;
                    free(tmp);
                    tmp = next;
                }
                free(new_user); 
                clean_server_state(); 
                fclose(fp); 
                return ERR_MALLOC_FAIL; 
            }
            if (fread(new_res, sizeof(Reservation), 1, fp) != 1) {
                free(new_res);
                Reservation *tmp = new_user->reservations_head;
                while (tmp) {
                    Reservation *next = tmp->next;
                    free(tmp);
                    tmp = next;
                }
                free(new_user);
                clean_server_state();
                fclose(fp); 
                return ERR_FILE_READ;
            }
            
            new_res->next = NULL;
            add_reservation_to_user(new_user, new_res);
        }
        add_user_to_list(new_user);
    }

    // Load Events and their specific associated reservations
    for (int i = 0; i < server_state.num_events; i++) {
        Event *new_event = (Event *)malloc(sizeof(Event));
        if (!new_event) { 
            clean_server_state(); 
            fclose(fp); 
            return ERR_MALLOC_FAIL; 
        }

        if (fread(new_event, sizeof(Event), 1, fp) != 1) {
            free(new_event);
            clean_server_state();
            fclose(fp); 
            return ERR_FILE_READ;
        }
        
        new_event->next = NULL;
        new_event->reservations_head = NULL; 

        reservations = new_event->num_reservations;
        for (int j = 0; j < reservations; j++) {
            Reservation *new_res = (Reservation *)malloc(sizeof(Reservation));
            if (!new_res) { 
                Reservation *tmp = new_event->reservations_head;
                while (tmp) {
                    Reservation *next = tmp->next;
                    free(tmp);
                    tmp = next;
                }
                free(new_event); 
                clean_server_state(); 
                fclose(fp); 
                return ERR_MALLOC_FAIL; 
            }
            if (fread(new_res, sizeof(Reservation), 1, fp) != 1) {
                free(new_res);
                Reservation *tmp = new_event->reservations_head;
                while (tmp) {
                    Reservation *next = tmp->next;
                    free(tmp);
                    tmp = next;
                }
                free(new_event);
                clean_server_state();
                fclose(fp); 
                return ERR_FILE_READ;
            }
            
            new_res->next = NULL;
            add_reservation_to_event(new_event, new_res);
        }
        add_event_to_list(new_event);
    }

    fclose(fp);
    return 0;
}

/**
 * @brief Releases all allocated memory for user and event linked lists.
 * @note This includes freeing every reservation node attached to these objects.
 */
void clean_server_state() {
    // Skip if state is already clean
    if (server_state.users_head == NULL && server_state.events_head == NULL) return;

    // Clean Users and their historical reservations
    User *curr_u = server_state.users_head;
    while (curr_u != NULL) {
        Reservation *curr_r = curr_u->reservations_head;
        while (curr_r != NULL) {
            Reservation *next_r = curr_r->next;
            free(curr_r);
            curr_r = next_r;
        }
        User *next = curr_u->next;
        free(curr_u);
        curr_u = next;
    }
    server_state.users_head = NULL;
    server_state.num_users = 0;

    // Clean Events and their associated reservations
    Event *curr_e = server_state.events_head;
    while (curr_e != NULL) {
        Reservation *curr_r = curr_e->reservations_head;
        while (curr_r != NULL) {
            Reservation *next_r = curr_r->next;
            free(curr_r);
            curr_r = next_r;
        }
        Event *next_e = curr_e->next;
        free(curr_e);
        curr_e = next_e;
    }
    server_state.events_head = NULL;
    server_state.num_events = 0;
}

/**
 * @brief Deletes all stored files within the event_files directory to reset storage.
 */
void clear_event_files_dir() {
    struct dirent *entry;
    DIR *dp = opendir("event_files");

    if (dp == NULL) return;

    while ((entry = readdir(dp))) {
        char path[512];
        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) continue;

        snprintf(path, sizeof(path), "event_files/%s", entry->d_name);
        unlink(path); // Remove the specific file
    }
    closedir(dp);
}