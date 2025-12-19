#include "../include/constants.h"
#include "../include/globals.h"
#include "../include/prototypes.h"

// --- FUNÇÕES AUXILIARES (Para adicionar às listas ao carregar) ---

// TODO FAZER COMMENTS E VER INCLUDES DESTE FICHEIRO E DE TODOS OS OUTROS

// TODO SERÁ QUE PODERIA FAZER DESTAS 3 PROXIMAS FUNCOES UMA SÓ FUNCAO GENERICA ????

// Adiciona user ao fim da lista (para manter ordem)
void add_user_to_list(User *new_user) {
    if (server_state.users_head == NULL) {
        server_state.users_head = new_user;
    } else {
        User *current = server_state.users_head;
        while (current->next != NULL) current = current->next;
        current->next = new_user;
    }
}

// Adiciona evento ao fim da lista
void add_event_to_list(Event *new_event) {
    if (server_state.events_head == NULL) {
        server_state.events_head = new_event;
    } else {
        Event *current = server_state.events_head;
        while (current->next != NULL) current = current->next;
        current->next = new_event;
    }
}

// Adiciona reserva a um evento
void add_reservation_to_event(Event *event, Reservation *new_res) {
    if (event->reservations_head == NULL) {
        event->reservations_head = new_res;
    } else {
        Reservation *curr = event->reservations_head;
        while (curr->next != NULL) curr = curr->next;
        curr->next = new_res;
    }
}

void add_reservation_to_user(User *user, Reservation *new_res) {
    if (user->reservations_head == NULL) {
        user->reservations_head = new_res;
    } else {
        Reservation *curr = user->reservations_head;
        while (curr->next != NULL) curr = curr->next;
        curr->next = new_res;
    }
}

// --- STORAGE: SAVE ---
int save_state() {
    // 1. Trancar a Base de Dados
    pthread_mutex_lock(&state_lock); // TODO VERIFICAR SE POSSO CHAMAR ISTO DENTRO DO SIGNAL PORQUE TENHO MEDO QUE DÊ DEADLOCK

    FILE *fp = fopen("server_state.dat", "wb");
    if (!fp) {
        pthread_mutex_unlock(&state_lock);
        return ERR_FILE_OPEN;
    }

    // 2. Gravar Contadores Globais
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

    // 3. Gravar USERS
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

    // 4. Gravar EVENTS e RESERVAS
    Event *curr_event = server_state.events_head;
    while (curr_event != NULL) {
        // Gravar o Evento
        if (fwrite(curr_event, sizeof(Event), 1, fp) != 1) {
            fclose(fp);
            pthread_mutex_unlock(&state_lock);
            return ERR_FILE_WRITE;
        }

        // Gravar as Reservas deste evento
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
    pthread_mutex_unlock(&state_lock); // Destrancar no fim
    
    return 0; //
}

// --- STORAGE: LOAD ---

int load_state() {

    // Reset estado inicial
    memset(&server_state, 0, sizeof(ServerState));

    FILE *fp = fopen("server_state.dat", "rb");


    // If the file does not exist, start with empty state
    if (!fp) {
        clear_event_files_dir();
        return ERR_FILE_OPEN; // Isto não é necessariamente um erro, porém pode ser tratado no errors.c TODO MUDAR ISTO SE QUISER
    }

    // 1. Ler Contadores
    if (fread(&server_state.num_users, sizeof(int), 1, fp) != 1) {
        fclose(fp); 
        return ERR_FILE_READ;
    }
    if (fread(&server_state.num_events, sizeof(int), 1, fp) != 1) {
        fclose(fp); 
        return ERR_FILE_READ;
    }

    int reservations;

    // 2. Ler USERS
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

        //new_user->logged_in = 0;     // Ninguém entra logado TODO VERIFICAR ISTO
        // TODO VER SE EU QUERO ISTO, ISTO CAUSA ESTE PROBLEMA:
        /*eu estou com um problema, quando tenho o cliente aberto e dou login, depois o server aceita o login e dps o server morre com control c, e dps qd volto a ligar o server (sem fechar o cliente) e dou logout no cliente, o server diz que ele n está logged in, sendo que no meu save state eu supostamente guardo a struct user que tem a flag a dizer q ele está logged in, porque que a flag muda qd reinicio o server*/
        
        // Limpar ponteiros
        new_user->next = NULL;       // O que veio do disco é lixo
        new_user->reservations_head = NULL; // O que veio do disco é lixo

                // Ler as reservas deste evento
        reservations = new_user->num_reservations;
        for (int j = 0; j < reservations; j++) {
            Reservation *new_res = (Reservation *)malloc(sizeof(Reservation));
            if (!new_res) { 
                // O new_event ainda não está na lista global, tem de ser libertado à mão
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
                free(new_user); // Liberta o user pai atual
                clean_server_state();
                fclose(fp); 
                return ERR_FILE_READ;
            }
            
            new_res->next = NULL; // Limpar ponteiro
            add_reservation_to_user(new_user, new_res);
        }

        add_user_to_list(new_user);
    }

    // 3. Ler EVENTOS e RESERVAS
    for (int i = 0; i < server_state.num_events; i++) {
        Event *new_event = (Event *)malloc(sizeof(Event));
        if (!new_event) { 
            clean_server_state(); // Limpa Users e Eventos anteriores
            fclose(fp); 
            return ERR_MALLOC_FAIL; 
        }

        if (fread(new_event, sizeof(Event), 1, fp) != 1) {
            free(new_event);
            clean_server_state();
            fclose(fp); 
            return ERR_FILE_READ;
        }
        
        // Limpar ponteiros do evento
        new_event->next = NULL;
        new_event->reservations_head = NULL; 

        // Ler as reservas deste evento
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
                // O new_event ainda não está na lista global, tem de ser libertado à mão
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
                free(new_event); // Liberta o evento pai atual
                clean_server_state();
                fclose(fp); 
                return ERR_FILE_READ;
            }
            
            new_res->next = NULL; // Limpar ponteiro
            add_reservation_to_event(new_event, new_res);
        }

        add_event_to_list(new_event);
    }

    fclose(fp);

    return 0;
}

// Limpa toda a memória das listas ligadas // TODO VER COMO USAR ISTO NO SIGNAL
void clean_server_state() { // TODO VERIFICAR QUE SO USO ISTO NO LOAD STATE PRA EVITAR PROBLEMAS COM AS THREADS
    
    // Se o estado já estiver limpo, não faz nada
    if (server_state.users_head == NULL && server_state.events_head == NULL) return;

    // 1. Limpar USERS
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

    // 2. Limpar EVENTS e as suas RESERVAS
    Event *curr_e = server_state.events_head;
    while (curr_e != NULL) {
        // Antes de libertar o evento, temos de libertar as reservas dele!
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
 * @brief Deletes all files within the event_files directory.
 */
void clear_event_files_dir() {
    struct dirent *entry;
    DIR *dp = opendir("event_files");

    if (dp == NULL) return;

    while ((entry = readdir(dp))) {
        char path[512];
        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) continue;

        snprintf(path, sizeof(path), "event_files/%s", entry->d_name);
        unlink(path); // Apaga o ficheiro
    }

    closedir(dp);
    
}