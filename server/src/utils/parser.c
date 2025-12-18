#include "../../include/constants.h"
#include "../../include/prototypes.h"
#include "../../include/globals.h"


// por isto para um parses.c? ou globals.h?
// ESTA FUNCAO É EXATAMENTE A USADA NO CLIENT, GUARDA-LA NO GLOBALS? TODO
int parse_uid_pass(const char *input, char *uid_out, char *pass_out) {

    char temp_uid[MAX_INPUT_SSCANF];
    char temp_pass[MAX_INPUT_SSCANF]; // 255 é NUMERO HIPOTETICO SUFICIENTE
    char dummy[2]; // Para apanhar lixo extra

    int items_parsed = sscanf(input, "%*s %255s %255s %1s", temp_uid, temp_pass, dummy);

    if (items_parsed < 2) return -1; // return ERR_TOO_FEW_ARGS; TODO
    if (items_parsed > 2) return -1; // return ERR_TOO_MANY_ARGS; TODO fazer erros


    // Validação UID: Tem de ter tamanho 6 e ser numérico

    if (strlen(temp_uid) != UID_LENGTH || strspn(temp_uid, NUMERIC) != UID_LENGTH)
        return -1; // return ERR_INVALID_UID; TODO

    // Validação Password: Tem de ter tamanho 8 e ser alfanumérica
    if (strlen(temp_pass) != PASS_LENGTH || strspn(temp_pass, ALPHANUMERIC) != PASS_LENGTH)
        return -1; // return ERR_INVALID_PASS; TODO

    strcpy(uid_out, temp_uid);
    strcpy(pass_out, temp_pass);

    return 0;
}