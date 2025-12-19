#include "../../include/constants.h"
#include "../../include/prototypes.h"
#include "../../include/globals.h"

/**
 * @brief Parses and validates UID and password from a command input string.
 *
 * Extracts the second and third space-separated tokens from the input as UID and password,
 * then validates them:
 * - UID: Must be exactly 6 characters, all numeric.
 * - Password: Must be exactly 8 characters, all alphanumeric.
 *
 * @param input The command input string to parse.
 * @param uid_out Buffer to store the validated UID (assumed to be at least UID_LENGTH + 1).
 * @param pass_out Buffer to store the validated password (assumed to be at least PASS_LENGTH + 1).
 * @return 0 on successful parse and validation, -1 if validation fails.
 */
int parse_uid_pass(const char *input, char *uid_out, char *pass_out) {

    char temp_uid[MAX_INPUT_SSCANF];
    char temp_pass[MAX_INPUT_SSCANF];
    char dummy[2];

    int items_parsed = sscanf(input, "%*s %255s %255s %1s", temp_uid, temp_pass, dummy);

    if (items_parsed < 2) return -1; 
    if (items_parsed > 2) return -1; 

    if (strlen(temp_uid) != UID_LENGTH || strspn(temp_uid, NUMERIC) != UID_LENGTH)
        return -1; 

    if (strlen(temp_pass) != PASS_LENGTH || strspn(temp_pass, ALPHANUMERIC) != PASS_LENGTH)
        return -1;

    strcpy(uid_out, temp_uid);
    strcpy(pass_out, temp_pass);

    return 0;
}

/**
 * @brief Computes the current state of an event.
 *
 * This function determines the event state based on:
 * - The event date and time.
 * - Whether the event is closed by the owner.
 * - The number of reserved seats.
 *
 * Possible states:
 * - EVENT_STATE_PAST     : Event date already passed.
 * - EVENT_STATE_FULL     : Event in the future but fully booked.
 * - EVENT_STATE_CLOSED   : Event closed by its owner.
 * - EVENT_STATE_UPCOMING : Event in the future and accepting reservations.
 *
 * @param event Pointer to the event structure.
 * @return Integer representing the event state.
 */
int compute_event_state(Event *event) {
    int dd, mm, yyyy, hh, min;
    sscanf(event->date, "%d-%d-%d", &dd, &mm, &yyyy);
    sscanf(event->time, "%d:%d", &hh, &min);

    if (check_date_is_future(dd, mm, yyyy, hh, min) == ERR_DATE_IN_PAST)
        return EVENT_STATE_PAST;

    if (event->reserved_seats >= event->max_seats)
        return EVENT_STATE_FULL;

    if (event->closed)
        return EVENT_STATE_CLOSED;

    return EVENT_STATE_UPCOMING;
}