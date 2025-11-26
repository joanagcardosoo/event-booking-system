#include "../../include/constants.h"
#include "../../include/prototypes.h"
#include "../../include/globals.h"

int parse_login(const char *input, char *uid_out, char *pass_out) {
    
    char dummy[2]; // Para capturar argumentos extras
    int items_parsed;

    items_parsed = sscanf(input, "%*s %6s %8s %1s", uid_out, pass_out, dummy);

    if (items_parsed < 2) {
        return ERR_TOO_FEW_ARGS;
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

int parse_create(const char *input, char *event_name_out, char *event_fname_out, char *event_date_out, int *num_atendees_out) {
    
    return 0;
}