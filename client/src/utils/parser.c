#include "../../include/constants.h"
#include "../../include/prototypes.h"
#include "../../include/globals.h"

/**
 * @brief Parses the 'login' command input.
 * * Extracts UID and password, validating their lengths and formats (numeric for UID, 
 * alphanumeric for password).
 * * @param input Raw input string.
 * @param uid_out Buffer to store the validated UID.
 * @param pass_out Buffer to store the validated password.
 * @return 0 on success, or an error code (ERR_TOO_FEW_ARGS, ERR_TOO_MANY_ARGS, ERR_INVALID_UID, ERR_INVALID_PASS).
 */
int parse_login(const char *input, char *uid_out, char *pass_out) {

    char temp_uid[MAX_INPUT_SSCANF];
    char temp_pass[MAX_INPUT_SSCANF]; // 255 é NUMERO HIPOTETICO SUFICIENTE
    char dummy[2]; // Para apanhar lixo extra

    int items_parsed = sscanf(input, "%*s %255s %255s %1s", temp_uid, temp_pass, dummy);

    if (items_parsed < 2) return ERR_TOO_FEW_ARGS;
    if (items_parsed > 2) return ERR_TOO_MANY_ARGS;

    // Validação UID: Tem de ter tamanho 6 e ser numérico
    if (strlen(temp_uid) != UID_LENGTH || strspn(temp_uid, NUMERIC) != UID_LENGTH)
        return ERR_INVALID_UID;

    // Validação Password: Tem de ter tamanho 8 e ser alfanumérica
    if (strlen(temp_pass) != PASS_LENGTH || strspn(temp_pass, ALPHANUMERIC) != PASS_LENGTH)
        return ERR_INVALID_PASS;

    strcpy(uid_out, temp_uid);
    strcpy(pass_out, temp_pass);

    return 0;
}

/**
 * @brief Parses the 'create' command input for event registration.
 * * Validates event name, filename (including 3-letter extension), date/time format, 
 * and the number of attendees within the allowed range.
 * * @param input Raw input string.
 * @param event_name_out Buffer for the event name.
 * @param event_fname_out Buffer for the event filename.
 * @param event_date_out Buffer for the formatted date string.
 * @param num_atendees_out Pointer to store the number of attendees.
 * @return 0 on success, or the corresponding validation error code.
 */
int parse_create(const char *input, char *event_name_out, char *event_fname_out, char *event_date_out, int *num_atendees_out) {
    
    char event_name[MAX_INPUT_SSCANF];
    char event_fname[MAX_INPUT_SSCANF];
    char date_part[MAX_INPUT_SSCANF];
    char time_part[MAX_INPUT_SSCANF];
    char num_atendees_str[MAX_INPUT_SSCANF];
    int atendees_val;
    char dummy[2];
    int status;

    // devia estar a verificar se entre DD-MM-YYYY HH:MM há 1 só espaço? TODO, perguntar ao branquinho
    int items_parsed = sscanf(input, "%*s %255s %255s %255s %255s %255s %1s", event_name, event_fname, date_part, time_part, num_atendees_str, dummy); // TODO: BRANQUINHO VAIS ME CHATEAR POR TER LINHAS GRANDES?

    if (items_parsed < 5) return ERR_TOO_FEW_ARGS;
    if (items_parsed > 5) return ERR_TOO_MANY_ARGS;

    size_t name_len = strlen(event_name);
    if (name_len > EVENT_NAME_LENGTH || name_len == 0 || strspn(event_name, ALPHANUMERIC) != name_len)
        return ERR_INVALID_EVENT_NAME;

    size_t fname_len = strlen(event_fname);
    if (fname_len > EVENT_FNAME_LENGTH || fname_len == 0 || strspn(event_fname, FNAME_CHARS) != fname_len)
        return ERR_INVALID_EVENT_FNAME;

    char *dot = strrchr(event_fname, '.');
    if (!dot || strlen(dot + 1) != 3)
        return ERR_INVALID_EVENT_FNAME;

    status = validate_datetime(date_part, time_part, 1);
    if (status != 0) return status;
    
    if (strspn(num_atendees_str, NUMERIC) != strlen(num_atendees_str))
        return ERR_INVALID_NUM_ATENDEES;

    atendees_val = atoi(num_atendees_str);
    if (atendees_val < EVENT_MIN_ATTENDEES || atendees_val > EVENT_MAX_ATTENDEES)
        return ERR_INVALID_NUM_ATENDEES;

    strcpy(event_name_out, event_name);
    strcpy(event_fname_out, event_fname);
    snprintf(event_date_out, EVENT_DATETIME_LENGTH + 1, "%.10s %.5s", date_part, time_part);
    *num_atendees_out = atendees_val;

    return 0;
}

/**
 * @brief Parses the 'changePass' command input.
 * * Validates that both old and new passwords meet the alphanumeric and length requirements.
 * * @param input Raw input string.
 * @param old_pass Buffer for the old password.
 * @param new_pass Buffer for the new password.
 * @return 0 on success, or an error code.
 */
int parse_changePass(const char *input, char *old_pass, char *new_pass) {
    char temp_old[MAX_INPUT_SSCANF];
    char temp_new[MAX_INPUT_SSCANF];
    char dummy[2];
    int items_parsed;

    items_parsed = sscanf(input, "%*s %255s %255s %1s", temp_old, temp_new, dummy);

    if (items_parsed < 2) return ERR_TOO_FEW_ARGS;
    if (items_parsed > 2) return ERR_TOO_MANY_ARGS;

    if (strlen(temp_old) != PASS_LENGTH || strspn(temp_old, ALPHANUMERIC) != PASS_LENGTH)
        return ERR_INVALID_PASS; // TODO eu diria q posso so deixar os dois como invalid pass, n preciso de separar entre invalid old e invalid new pass
        
    if (strlen(temp_new) != PASS_LENGTH || strspn(temp_new, ALPHANUMERIC) != PASS_LENGTH)
        return ERR_INVALID_PASS; // TODO eu diria q posso so deixar os dois como invalid pass, n preciso de separar entre invalid old e invalid new pass

    strcpy(old_pass, temp_old);
    strcpy(new_pass, temp_new);
    return 0;
}

/**
 * @brief Parses the 'reserve' command input.
 * * Extracts and validates the Event ID (EID) and the number of seats requested.
 * * @param input Raw input string.
 * @param eid_out Buffer to store the validated EID.
 * @param seats_out Pointer to store the number of seats.
 * @return 0 on success, or an error code.
 */
int parse_reserve(const char *input, char *eid_out, int *seats_out) {
    char eid_str[MAX_INPUT_SSCANF];
    char seats_str[MAX_INPUT_SSCANF];
    char dummy[2];
    int items_parsed;

    // Parse: reserve <EID> <seats>
    items_parsed = sscanf(input, "%*s %127s %127s %1s", eid_str, seats_str, dummy);

    if (items_parsed < 2) return ERR_TOO_FEW_ARGS;
    if (items_parsed > 2) return ERR_TOO_MANY_ARGS;

    if (strlen(eid_str) != 3 || strspn(eid_str, NUMERIC) != strlen(eid_str))
        return ERR_INVALID_EID;

    int eid_int = atoi(eid_str);
    if (eid_int < 1 || eid_int > 999) // TODO talvez meter estes numeros como defines de constantes
        return ERR_INVALID_EID;
    
    // Validar Lugares (Numérico e > 0)
    if (strspn(seats_str, NUMERIC) != strlen(seats_str))
        return ERR_INVALID_SEATS; // TODO METER ESTE RETURN NA LINHA ACIMA ( E O DE CIMA TB)
    
    int seats = atoi(seats_str);
    if (seats < 1) return ERR_INVALID_SEATS; // Mínimo 1 lugar

    strcpy(eid_out, eid_str);
    *seats_out = seats;

    return 0;
}

/**
 * @brief Parses the 'close' command input.
 * * Extracts and validates the 3-digit Event ID.
 * * @param input Raw input string.
 * @param eid_out Buffer to store the validated EID.
 * @return 0 on success, or an error code.
 */
int parse_close(const char *input, char *eid_out) {
    char eid_str[MAX_INPUT_SSCANF];
    char dummy[2];

    int items_parsed = sscanf(input, "%*s %255s %1s", eid_str, dummy);

    if (items_parsed < 1) return ERR_TOO_FEW_ARGS;
    if (items_parsed > 1) return ERR_TOO_MANY_ARGS;

    if (strlen(eid_str) != 3 || strspn(eid_str, NUMERIC) != strlen(eid_str))
        return ERR_INVALID_EID;

    int eid_int = atoi(eid_str);
    if (eid_int < 1 || eid_int > 999) // TODO talvez meter estes numeros como defines de constantes
        return ERR_INVALID_EID;
        
    strcpy(eid_out, eid_str);

    return 0;
}

/**
 * @brief Parses the 'show' command input.
 * * Extracts and validates the 3-digit Event ID.
 * // TODO MAIS VALE TER ESTES DOIS CODIGOS IGUAIS (PARSE CLOSE E SHOW) OU FAZER SO UMA FUNCAO PROS DOIS
 * * @param input Raw input string.
 * @param eid_out Buffer to store the validated EID.
 * @return 0 on success, or an error code.
 */
int parse_show(const char *input, char *eid_out) {
    char eid_str[MAX_INPUT_SSCANF];
    char dummy[2];

    int items_parsed = sscanf(input, "%*s %255s %1s", eid_str, dummy);

    if (items_parsed < 1) return ERR_TOO_FEW_ARGS;
    if (items_parsed > 1) return ERR_TOO_MANY_ARGS;

    if (strlen(eid_str) != 3 || strspn(eid_str, NUMERIC) != strlen(eid_str))
        return ERR_INVALID_EID;

    int eid_int = atoi(eid_str);
    if (eid_int < 1 || eid_int > 999) // TODO talvez meter estes numeros como defines de constantes
        return ERR_INVALID_EID;
        
    strcpy(eid_out, eid_str);

    return 0;
}

/**
 * @brief Converts a numeric state code to a human-readable status string.
 * * @param state_code String representing the status (0-3).
 * @return A descriptive status string or "UNKNOWN STATUS".
 */
const char* state_to_string(const char *state_code) {
    if (strcmp(state_code, "0") == 0) return "EXPIRED (Date has passed)";
    if (strcmp(state_code, "1") == 0) return "OPEN (Accepting reservations)";
    if (strcmp(state_code, "2") == 0) return "SOLD OUT (Full capacity)";
    if (strcmp(state_code, "3") == 0) return "CLOSED (Manually closed by owner)";
    return "UNKNOWN STATUS";  // Meter estas strings todas num messages.c/h TODO
}