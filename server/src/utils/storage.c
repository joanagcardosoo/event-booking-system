#include <stdio.h>
#include <stdlib.h>
#include "state.h"

// Salva o estado atual num ficheiro binário
void save_state() {
    FILE *fp = fopen(STATE_FILENAME, "wb"); // "wb" = Write Binary
    if (!fp) {
        perror("Error saving server state");
        return;
    }

    // Escreve a struct inteira de uma vez
    // Isto inclui os users, os events e as reservas todas
    size_t written = fwrite(&server_state, sizeof(ServerState), 1, fp);
    
    if (written == 1) {
        printf("\n[Storage] Server state saved successfully to '%s'.\n", STATE_FILENAME);
        printf(" - Users: %d\n", server_state.num_users);
        printf(" - Events: %d\n", server_state.num_events);
    } else {
        printf("\n[Storage] Error: Failed to write complete state.\n");
    }

    fclose(fp);
}

// Carrega o estado do ficheiro (se existir)
void load_state() {
    FILE *fp = fopen(STATE_FILENAME, "rb"); // "rb" = Read Binary
    
    // Se o ficheiro não existe, começamos do zero
    if (!fp) {
        printf("[Storage] No previous state found. Starting fresh.\n");
        server_state.num_users = 0;
        server_state.num_events = 0;
        return;
    }

    // Lemos os dados diretamente para a memória global
    size_t read = fread(&server_state, sizeof(ServerState), 1, fp);
    
    if (read == 1) {
        printf("[Storage] State loaded successfully.\n");
        printf(" - Users loaded: %d\n", server_state.num_users);
        printf(" - Events loaded: %d\n", server_state.num_events);
        
        // RESET DE SEGURANÇA:
        // Quando o servidor reinicia, ninguém deve estar "logado", mesmo que estivessem antes.
        for(int i = 0; i < server_state.num_users; i++) {
            server_state.users[i].logged_in = 0;
        }
        
    } else {
        printf("[Storage] Warning: Corrupted state file. Starting fresh.\n");
        server_state.num_users = 0;
        server_state.num_events = 0;
    }

    fclose(fp);
}