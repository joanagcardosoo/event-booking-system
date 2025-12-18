#include "../../include/constants.h"
#include "../../include/prototypes.h"
#include "../../include/globals.h"

int handle_cre(int fd) { // TODO idealmente separar isto num parser e na func em si
    char uid[UID_LENGTH + 1];
    char pass[PASS_LENGTH + 1];
    char name[EVENT_NAME_LENGTH + 1];
    char date[DATE_LENGTH + 1];
    char time[TIME_LENGTH + 1];
    char seats_str[10]; // TODO EU N QUERO Q ISTO SEJA 10 WTF MUDAR ISTO, METER CONSTANTE
    char fname[EVENT_FNAME_LENGTH + 1];
    char fsize_str[10]; // TODO EU N QUERO Q ISTO SEJA 10 WTF MUDAR ISTO, METER CONSTANTE
    int status = NO_ERR;

    // 1. LER ARGUMENTOS (Protocolo: CRE uid pass name date time dur seats Fname Fsize Fdata)
    // Atenção: A tua ordem de leitura tem de bater certo com o protocolo 
    // CRE UID password name event_date attendance_size Fname Fsize Fdata
    
    if (read_until(fd, uid, sizeof(uid), " ") <= 0) return ERR_SOCKET_READ;
    if (read_until(fd, pass, sizeof(pass), " ") <= 0) return ERR_SOCKET_READ;
    if (read_until(fd, name, sizeof(name), " ") <= 0) return ERR_SOCKET_READ;
    if (read_until(fd, date, sizeof(date), " ") <= 0) return ERR_SOCKET_READ; 
    if (read_until(fd, time, sizeof(time), " ") <= 0) return ERR_SOCKET_READ;
    if (read_until(fd, seats_str, sizeof(seats_str), " ") <= 0) return ERR_SOCKET_READ;
    if (read_until(fd, fname, sizeof(fname), " ") <= 0) return ERR_SOCKET_READ;
    if (read_until(fd, fsize_str, sizeof(fsize_str), " ") <= 0) return ERR_SOCKET_READ;

    int max_seats = atoi(seats_str);
    int file_len = atoi(fsize_str);

    // ==========================================
    //      VALIDAÇÃO DE FORMATO (Sanity Check) TODO TRATAR MELHOR DESTES ERROS
    // ==========================================
    
    // REGRA 1: UID deve ter exatamente 6 dígitos numéricos
    if (strlen(uid) != UID_LENGTH || strspn(uid, NUMERIC) != UID_LENGTH) {
        if (settings.verbose_mode) printf("[Validation] Invalid UID format: %s\n", uid);
        send_tcp_response(fd, "ERR\n");
        return ERR_PROTO_FORMAT;
    }

    // REGRA 2: Password deve ter exatamente 8 caracteres alfanuméricos
    if (strlen(pass) != PASS_LENGTH || strspn(pass, ALPHANUMERIC) != PASS_LENGTH) {
        if (settings.verbose_mode) printf("[Validation] Invalid Password format\n");
        send_tcp_response(fd, "ERR\n");
        return ERR_PROTO_FORMAT;
    }

    if (max_seats <= 0 || file_len < 0) {
        if (settings.verbose_mode) 
            printf("[Validation] Invalid numeric values (Seats: %d, Size: %d)\n", max_seats, file_len);
        send_tcp_response(fd, "ERR\n"); 
        return ERR_PROTO_FORMAT;
    }
    status = validate_datetime(date, time, 1);
    if (status) {
        if (status == ERR_DATE_IN_PAST) {
            if (settings.verbose_mode) 
                printf("[Validation] Event date/time is in the past: %s %s\n", date, time);
            send_tcp_response(fd, "RCE NOK\n");
        } else {
            if (settings.verbose_mode) 
                printf("[Validation] Invalid date/time format: %s %s\n", date, time);
            send_tcp_response(fd, "RCE ERR\n");
        }
        return status;
    }

    char temp_filepath[64];
    // Usamos o UID e o PID para garantir que o nome é único mesmo se o user tentar 2x rápido
    sprintf(temp_filepath, "event_files/temp_%s_%d.dat", uid, getpid());

    status = receive_and_save_file(fd, temp_filepath, file_len);
    if (status) {
        send_tcp_response(fd, "RCE NOK\n");
        return status;
    }
    pthread_mutex_lock(&state_lock);

    User *u = db_find_user(uid);
    
    // CASO 1: User não existe
    if (!u) {
        unlink(temp_filepath);              // 1. Limpar Lixo
        pthread_mutex_unlock(&state_lock);  // 2. Desbloquear
        send_tcp_response(fd, "RCE NLG\n"); // 3. Responder
        return ERR_DB_USER_NOT_FOUND;       // 4. Sair
    } 

    // CASO 2: Password errada
    if (strcmp(u->password, pass) != 0) {
        unlink(temp_filepath);              // 1. Limpar Lixo
        pthread_mutex_unlock(&state_lock);  // 2. Desbloquear
        send_tcp_response(fd, "RCE WRP\n"); // 3. Responder
        return ERR_DB_PASS_WRONG;           // 4. Sair
    }


    // CASO 3: Preparação para Criar (Sucesso na Auth)
    // A. Extensão
    char *ext = strrchr(fname, '.');
    if (!ext) ext = "";

    // B. Gerar Nome Final
    int next_id = server_state.num_events + 1;
    char final_filename[EVENT_FNAME_LENGTH + 1];
    snprintf(final_filename, sizeof(final_filename), "event_%03d%s", next_id, ext);
    
    // C. Criar na BD
    Event *ev = db_create_event(name, final_filename, date, time, uid, max_seats);
    // NAO SEI COMO DAR ERROR HANDLING DISTO TODO
    // Falha na criação (ex: limite de eventos)
    if (!ev) {
        unlink(temp_filepath);              // 1. Limpar Lixo
        pthread_mutex_unlock(&state_lock);  // 2. Desbloquear
        send_tcp_response(fd, "RCE NOK\n"); // 3. Responder
        return ERR_DB_EVENT_LIMIT;          // 4. Sair
    }

    // Sucesso na BD -> Renomear Ficheiro
    char final_filepath[128];
    sprintf(final_filepath, "event_files/%s", final_filename);
    
    if (rename(temp_filepath, final_filepath) != 0) {
        unlink(temp_filepath);              // 1. Limpar Lixo
        pthread_mutex_unlock(&state_lock);  // 2. Desbloquear
        send_tcp_response(fd, "RCE NOK\n"); // 3. Responder
        return ERR_FILE_RENAME;             // 4. Sair
    }

    // CASO 6: SUCESSO TOTAL
    // Prepara a resposta antes de destrancar para ser rápido
    char response[128];
    sprintf(response, "RCE OK %s\n", ev->eid);

    pthread_mutex_unlock(&state_lock);
    send_tcp_response(fd, response);

    if (settings.verbose_mode)
        printf("[TCP] Event created: %s (%s). File: event_files/%s\n", ev->eid, ev->title, ev->description_filename);
    
    return 0;
}