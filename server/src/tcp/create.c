#include "../../include/constants.h"
#include "../../include/prototypes.h"
#include "../../include/globals.h"


int handle_cre(int fd) {
    char uid[UID_SIZE + 1];
    char pass[PASS_SIZE + 1];
    char name[TITLE_SIZE + 1];
    char date[DATE_SIZE + 1];
    char time[TIME_SIZE + 1];
    char seats_str[10]; // TODO EU N QUERO Q ISTO SEJA 10 WTF MUDAR ISTO
    char fname[FILENAME_MAX_SIZE + 1];
    char fsize_str[10];
    
    // 1. LER ARGUMENTOS (Protocolo: CRE uid pass name date time dur seats Fname Fsize Fdata)
    // Atenção: A tua ordem de leitura tem de bater certo com o protocolo 
    // CRE UID password name event_date attendance_size Fname Fsize Fdata
    
    if (read_until(fd, uid, sizeof(uid), " ") <= 0) return -1;
    if (read_until(fd, pass, sizeof(pass), " ") <= 0) return -1;
    if (read_until(fd, name, sizeof(name), " ") <= 0) return -1;
    // O enunciado diz "event_date" (dd-mm-yyyy hh:mm). Pode vir separado por espaço.
    // Se o cliente mandar "01-01-2025 10:00", o read_until vai parar no espaço entre data e hora.
    if (read_until(fd, date, sizeof(date), " ") <= 0) return -1; // Lê data
    if (read_until(fd, time, sizeof(time), " ") <= 0) return -1; // Lê hora
    
    // O enunciado NÃO pede duração, pede só data e hora. Mas pede attendance_size.
    // Verifica se no teu constants.h tens duration ou não. O protocolo  NÃO TEM DURATION.
    // Tem apenas: UID, pass, name, event_date, attendance_size, Fname, Fsize.
    
    if (read_until(fd, seats_str, sizeof(seats_str), " ") <= 0) return -1; // attendance_size
    if (read_until(fd, fname, sizeof(fname), " ") <= 0) return -1;         // Fname
    if (read_until(fd, fsize_str, sizeof(fsize_str), " ") <= 0) return -1; // Fsize

    int max_seats = atoi(seats_str);
    int file_len = atoi(fsize_str);

    // 2. LÓGICA DE UPLOAD
    // Primeiro validamos o utilizador ANTES de guardar o ficheiro (para não encher o disco com lixo)
    char response[128];
    Event *ev = NULL;
    int success = 0;

    pthread_mutex_lock(&state_lock);
    User *u = db_find_user(uid);
    
    // Validar User
    if (!u) {
        strcpy(response, "RCE NLG\n"); // NLG: Not Logged/Unknown [cite: 188] diz NLG se not logged, mas precisamos ver se user existe
    } else if (strcmp(u->password, pass) != 0) {
        strcpy(response, "RCE WRP\n"); // Wrong Password [cite: 189]
    } else {
        // User OK. Agora sim, podemos consumir o ficheiro do socket.
        // TEMOS DE LER O FICHEIRO MESMO SE O USER DER ERRO? 
        // Sim, o protocolo TCP é stream. Se não leres os bytes do ficheiro, eles ficam lá a entupir 
        // o próximo comando.
        // TRUQUE: Libertar o mutex, ler o ficheiro, voltar a trancar.
    }
    pthread_mutex_unlock(&state_lock);

    // Se o user falhou, temos de "drenar" o socket (ler e deitar fora) ou fechar a conexão.
    // Como retornamos -1 no final em caso de erro, a conexão fecha e o lixo é descartado. 
    // Por isso, se a pass estiver mal, basta não chamar o receive_and_save_file e retornar -1?
    // Não, porque o cliente espera resposta "RCE WRP". Temos de ler tudo para poder responder.
    
    // Solução mais segura: Tentar guardar o ficheiro sempre. Se o user falhar, apagamos o ficheiro a seguir.
    
    if (receive_and_save_file(fd, fname, file_len) != 0) {
        // Falha no upload (tamanho ou disco)
        send_tcp_response(fd, "RCE NOK\n"); 
        return -1;
    }

    // 3. REGISTAR NA BD (Agora que o ficheiro já está no disco)
    pthread_mutex_lock(&state_lock);
    u = db_find_user(uid); // Procuramos outra vez para garantir que nada mudou entretanto
    
    if (!u || strcmp(u->password, pass) != 0) {
        // Se falhar agora, temos de apagar o ficheiro que criámos
        unlink(fname); 
        if (!u) strcpy(response, "RCE NLG\n"); // TODO VERIFICAR SE ELE ESTA LOGGED IN
        else strcpy(response, "RCE WRP\n");
    } 
    else {
        // Sucesso: Criar Evento
        // Nota: db_create_event agora recebe fname em vez de description texto
        ev = db_create_event(name, fname, date, time, uid, max_seats);
        
        if (ev) {
            sprintf(response, "RCE OK %s\n", ev->eid); // [cite: 190]
            success = 1;
        } else {
            unlink(fname); // Falha na BD -> Apagar ficheiro
            strcpy(response, "RCE NOK\n"); // [cite: 187]
        }
    }
    pthread_mutex_unlock(&state_lock);

    send_tcp_response(fd, response);
    
    if (settings.verbose_mode && success) 
        printf("[TCP] Event created: %s (File: %s)\n", ev->eid, fname);

    return 0;
}