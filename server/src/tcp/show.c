#include "../../include/constants.h"
#include "../../include/prototypes.h"
#include "../../include/globals.h"

// --- PARSING ---
int read_validate_sed(int fd, ShowArgs *args) {
    // Protocolo: SED EID\n
    if (read_until(fd, args->eid, sizeof(args->eid), " \n") <= 0) return ERR_SOCKET_READ;

    if (strlen(args->eid) != EID_LENGTH || strspn(args->eid, NUMERIC) != EID_LENGTH) {
        if (settings.verbose_mode) printf("[SED] Invalid EID format: %s\n", args->eid);
        return ERR_PROTO_FORMAT;
    }
    return NO_ERR;
}

int perform_sed_logic(int fd, ShowArgs *args) {
    char header[512]; // Aumentei um pouco por segurança
    char filepath[256];
    struct stat st;
    int file_fd = -1;
    
    // Variáveis locais da BD
    char uid[UID_LENGTH + 1];
    char title[EVENT_NAME_LENGTH + 1];
    char date[DATE_LENGTH + 1];
    char time[TIME_LENGTH + 1];
    char fname[EVENT_FNAME_LENGTH + 1];
    int max_seats;
    int reserved;

    // --- 1. ZONA CRÍTICA (BD e Verificação de Ficheiro) ---
    pthread_mutex_lock(&state_lock);
    Event *ev = db_find_event(args->eid);

    if (!ev) {
        pthread_mutex_unlock(&state_lock);
        send_tcp_response(fd, "RSE NOK\n");
        return ERR_DB_EVENT_NOT_FOUND;
    }

    // Copiar dados
    strcpy(uid, ev->owner_uid);
    strcpy(title, ev->title);
    strcpy(date, ev->date);
    strcpy(time, ev->time);
    strcpy(fname, ev->description_filename);
    max_seats = ev->max_seats;
    reserved = ev->reserved_seats;

    sprintf(filepath, "event_files/%s", fname);
    
    // Abrir ficheiro e verificar stats DENTRO do mutex
    // Isto evita "Race Conditions" (ex: ficheiro apagado entre o find e o open)
    file_fd = open(filepath, O_RDONLY);
    if (file_fd < 0) {
        pthread_mutex_unlock(&state_lock);
        perror("[SED] File missing on disk");
        send_tcp_response(fd, "RSE NOK\n");
        return ERR_FILE_OPEN;
    }

    if (fstat(file_fd, &st) < 0) {
        close(file_fd);
        pthread_mutex_unlock(&state_lock);
        send_tcp_response(fd, "RSE NOK\n");
        return ERR_FILE_READ;
    }

    pthread_mutex_unlock(&state_lock); 
    // --- FIM DA ZONA CRÍTICA ---


    // --- 2. ENVIAR CABEÇALHO ---
    // Protocolo: RSE OK UID title date time max reserved Fname Fsize data
    // Nota: Deixar espaço " " no fim para separar o Fsize dos dados binários
    snprintf(header, sizeof(header), "RSE OK %s %s %s %s %d %d %s %ld ", 
             uid, title, date, time, max_seats, reserved, fname, st.st_size);

    if (send_tcp_response(fd, header) < 0) {
        close(file_fd);
        return ERR_SOCKET_WRITE;
    }

    // --- 3. ENVIAR FICHEIRO (Loop Robusto com sendfile) ---
    // É aqui que fazemos "igual ao safe": garantimos que tudo segue
    
    off_t offset = 0;          // Onde começamos a ler no ficheiro
    size_t remain = st.st_size; // Quantos bytes faltam enviar

    while (remain > 0) {
        // sendfile(out_fd, in_fd, offset_ptr, count)
        // O offset é atualizado automaticamente pelo kernel
        ssize_t sent = sendfile(fd, file_fd, &offset, remain);

        if (sent <= 0) {
            // Se der erro ou 0 (EOF prematuro)
            if (sent < 0) perror("[SED] Sendfile error");
            break; // Sai do loop e fecha
        }

        remain -= sent; // Atualiza o que falta
    }

    // Validação final (Opcional, mas boa para debug)
    if (remain > 0) {
        if (settings.verbose_mode) 
            printf("[SED] Error: Incomplete transfer. Remaining: %ld bytes\n", remain);
        // Não enviamos mensagem de erro porque o header "OK" já seguiu.
        // O cliente vai notar pelo tamanho recebido.
    } else {
        // Enviar \n final (Opcional no protocolo binário, mas comum)
        send_tcp_response(fd, "\n");
        
        if (settings.verbose_mode)
            printf("[SED] Sent '%s' (%ld bytes) for EID %s\n", fname, st.st_size, args->eid);
    }

    close(file_fd);
    return 0;
}

// --- HANDLER PRINCIPAL ---
int handle_sed(int fd) {
    ShowArgs args;
    int status = read_validate_sed(fd, &args);
    if (status != NO_ERR) {
        send_tcp_response(fd, "ERR\n");
        return status;
    }
    return perform_sed_logic(fd, &args);
}