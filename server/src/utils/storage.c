#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../include/constants.h"
#include "../include/globals.h"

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
        Reservation *current = event->reservations_head;
        while (current->next != NULL) current = current->next;
        current->next = new_res;
    }
}

// --- STORAGE: SAVE ---

void save_state() {
    FILE *fp = fopen("server_state.dat", "wb");
    if (!fp) {
        perror("[Storage] Error opening file for write");
        return; // TODO METER ISTO NO ERRORS.C
    }

    // 1. Gravar Contadores Globais (Para sabermos quantos loops fazer ao ler)
    fwrite(&server_state.num_users, sizeof(int), 1, fp);
    fwrite(&server_state.num_events, sizeof(int), 1, fp);

    // 2. Gravar USERS
    User *curr_user = server_state.users_head;
    while (curr_user != NULL) {
        // Gravamos a struct toda. O ponteiro 'next' vai lixo para o disco, 
        // mas ignoramo-lo ao ler. É mais simples que gravar campo a campo.
        fwrite(curr_user, sizeof(User), 1, fp);
        curr_user = curr_user->next;
    }

    // 3. Gravar EVENTS e RESERVAS
    Event *curr_event = server_state.events_head;
    while (curr_event != NULL) {
        // Gravar o Evento
        fwrite(curr_event, sizeof(Event), 1, fp);

        // Gravar as Reservas deste evento (sabemos quantas são pelo reserved_seats)
        Reservation *curr_res = curr_event->reservations_head;
        while (curr_res != NULL) {
            fwrite(curr_res, sizeof(Reservation), 1, fp);
            curr_res = curr_res->next;
        }

        curr_event = curr_event->next;
    }

    if (settings.verbose_mode) {
        printf("[Storage] State saved. Users: %d, Events: %d\n", 
               server_state.num_users, server_state.num_events);
    }
    fclose(fp);
}

// --- STORAGE: LOAD ---

void load_state() {

    // Reset estado inicial
    memset(&server_state, 0, sizeof(ServerState));

    FILE *fp = fopen("server_state.dat", "rb");

    if (!fp) {
        printf("[Storage] No previous state found. Starting fresh.\n");
        return; // TODO meter func a dar return a int e meter erros possiveis
    }

    // 1. Ler Contadores
    fread(&server_state.num_users, sizeof(int), 1, fp);
    fread(&server_state.num_events, sizeof(int), 1, fp);

    // 2. Ler USERS
    for (int i = 0; i < server_state.num_users; i++) {
        User *new_node = (User *)malloc(sizeof(User));
        fread(new_node, sizeof(User), 1, fp);
        
        // CORREÇÃO DOS PONTEIROS (Obrigatório!)
        new_node->next = NULL;       // O que veio do disco é lixo
        new_node->logged_in = 0;     // Ninguém entra logado TODO VERIFICAR ISTO
        
        add_user_to_list(new_node);
    }

    // 3. Ler EVENTOS e RESERVAS
    for (int i = 0; i < server_state.num_events; i++) {
        Event *new_event = (Event *)malloc(sizeof(Event));
        fread(new_event, sizeof(Event), 1, fp);
        
        // Limpar ponteiros do evento
        new_event->next = NULL;
        new_event->reservations_head = NULL; 

        // Ler as reservas deste evento
        int seats = new_event->reserved_seats;
        for (int j = 0; j < seats; j++) {
            Reservation *new_res = (Reservation *)malloc(sizeof(Reservation));
            fread(new_res, sizeof(Reservation), 1, fp);
            
            new_res->next = NULL; // Limpar ponteiro
            add_reservation_to_event(new_event, new_res);
        }

        add_event_to_list(new_event);
    }

    printf("[Storage] State loaded. Users: %d, Events: %d\n", 
           server_state.num_users, server_state.num_events);
    
    fclose(fp);
}