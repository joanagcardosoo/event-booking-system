#include "../../include/constants.h"
#include "../../include/prototypes.h"
#include "../../include/globals.h"

int parse_login(const char *input, char *uid_out, char *pass_out) {
    
    char dummy[2]; // Para capturar argumentos extras
    int items_parsed;

    items_parsed = sscanf(input, "%*s %6s %8s %1s", uid_out, pass_out, dummy);

    if (items_parsed < 2) {
        return ERR_TOO_FEW_ARGS; // estes erros nao estao a ser imprimidos ns porque TODO
    }

    if (items_parsed > 2) {
        return ERR_TOO_MANY_ARGS;
    }

    // UID: 6 dígitos numéricos
    if (strspn(uid_out, NUMERIC) != UID_LENGTH || strlen(uid_out) != UID_LENGTH) {
        return ERR_INVALID_UID;
    }

    // Password: 8 caracteres alfanuméricos
    if (strspn(pass_out, ALPHANUMERIC) != PASS_LENGTH || strlen(pass_out) != PASS_LENGTH) {
        return ERR_INVALID_PASS;
    }


    // TODO ISTO NAO FUNCIONA SE HOUVER DEMASIADOS CARACTERES
    return 0;   
}

int parse_create(const char *input,
                 char *event_name_out,
                 char *event_fname_out,
                 char *event_date_out,
                 int *num_atendees_out)
{
    char dummy[2];
    char event_name[MAX_INPUT_SSCANF]; // para poder pôr 1 extra no sscanf e ver se há chars a mais em cada token + \0
    char event_fname[MAX_INPUT_SSCANF];
    char date_part[MAX_INPUT_SSCANF];
    char time_part[MAX_INPUT_SSCANF];
    char num_atendees_str[MAX_INPUT_SSCANF];
    int items_parsed;

    // devia estar a verificar se entre DD-MM-YYYY HH:MM há 1 só espaço? TODO
    items_parsed = sscanf(
        input,
        "%*s %99s %99s %99s %99s %99s %1s",
        event_name,
        event_fname,
        date_part,
        time_part,
        num_atendees_str,
        dummy
    );

    printf("Items parsed: %d\n", items_parsed); // TODO remover depois de testar

    if (items_parsed < 5) {
        printf("Items parsed less than 5\n"); // TODO remover depois de testar
        return ERR_TOO_FEW_ARGS;
    }           
    if (items_parsed > 5)  {
        printf("Items parsed more than 5\n"); // TODO remover depois de testar
        return ERR_TOO_MANY_ARGS;
    }

    size_t name_len = strlen(event_name);
    if (name_len > EVENT_NAME_LENGTH ||
        name_len == 0 || 
        strspn(event_name, ALPHANUMERIC) != name_len ) {
        printf("Invalid event name length or characters\n"); // TODO remover depois de testar
        return ERR_INVALID_EVENT_NAME;
    }

    strcpy(event_name_out, event_name);

    size_t fname_len = strlen(event_fname);
    if (fname_len > EVENT_FNAME_LENGTH ||
        fname_len == 0 ||
        strspn(event_fname, FNAME_CHARS) != fname_len) {
        printf("Invalid event filename length or characters\n"); // TODO remover depois de testar
        return ERR_INVALID_EVENT_FNAME;
    }

    char *dot = strrchr(event_fname, '.');
    if (!dot || strlen(dot + 1) != 3){
        printf("Invalid event filename extension length\n"); // TODO remover depois de testar
        return ERR_INVALID_EVENT_FNAME;
    }
    
    strcpy(event_fname_out, event_fname);
 
    // TODO devia verificar se o ficheiro fname existe aqui? e já agora se tem as dimensoes certas?
    // ou posso deixar para a create_event? já que lá ja vou ter de abrir o ficheiro de qualquer maneira

    int DD, MM, YYYY, hh, mm;

    if (strlen(date_part) != 10 || strlen(time_part) != 5) {
        printf("Invalid event date total length\n"); // TODO remover depois de testar
        return ERR_INVALID_EVENT_DATE;
    }

    if (sscanf(date_part, "%2d-%2d-%4d",
               &DD, &MM, &YYYY) != 3){
        printf("Invalid event date format\n"); // TODO remover depois de testar
        return ERR_INVALID_EVENT_DATE;
    }
    if (sscanf(time_part, "%2d:%2d",
               &hh, &mm) != 2){ 
        printf("Invalid event time format\n"); // TODO remover depois de testar
        return ERR_INVALID_EVENT_DATE;  
    }
    // TODO devia estar a verificar tipo qnts dias tem o mês, anos bissextos, etc? para ver se é valid

    if (DD < 1 || DD > 31) return ERR_INVALID_EVENT_DATE;
    if (MM < 1 || MM > 12) return ERR_INVALID_EVENT_DATE;
    if (YYYY < 1) return ERR_INVALID_EVENT_DATE;
    if (hh < 0 || hh > 23) return ERR_INVALID_EVENT_DATE;
    if (mm < 0 || mm > 59) return ERR_INVALID_EVENT_DATE;

    snprintf(event_date_out, EVENT_DATE_LENGTH + 1,
         "%.*s %.*s", 10, date_part, 5, time_part);

    if (strspn(num_atendees_str, NUMERIC) != strlen(num_atendees_str))
        return ERR_INVALID_NUM_ATENDEES;
    
    *num_atendees_out = atoi(num_atendees_str);
    printf("Number of attendees: %d\n", *num_atendees_out); // TODO remover depois de testar

    if (*num_atendees_out < EVENT_MIN_ATTENDEES ||
        *num_atendees_out > EVENT_MAX_ATTENDEES) {
        printf("Invalid number of attendees range\n"); // TODO remover depois de testar
        return ERR_INVALID_NUM_ATENDEES;
    }

    return 0;
}
