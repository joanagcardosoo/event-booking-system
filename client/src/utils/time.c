#include "../../include/constants.h"
#include "../../include/globals.h"
#include "../../include/prototypes.h"
// TODO  no projto todo validar datas enviadas e recebidas pelo servidor
// TODO METER NO COMMON.C

/**
 * @brief Checks if a given year is a leap year.
 * * @param year The year to check.
 * @return 1 if it is a leap year, 0 otherwise.
 * // TODO fazer docstrings no projeto todo e tudo em ingles
 */
int is_leap_year(int year) {
    return (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
}

/**
 * @brief Returns the number of days in a specific month of a given year.
 * * Account for leap years when checking February.
 * * @param month The month (1-12).
 * @param year The year.
 * @return The number of days in that month.
 */
int get_days_in_month(int month, int year) {
    switch (month) {
        case 2: // Fevereiro
            return is_leap_year(year) ? 29 : 28;
        case 4: case 6: case 9: case 11: // Abril, Junho, Setembro, Novembro
            return 30;
        default: // Janeiro, Março, Maio, Julho, Agosto, Outubro, Dezembro
            return 31;
    }
}

/**
 * @brief Validates a date and time string in "dd-mm-yyyy hh:mm" format.
 * * Performs structural validation, component range checks, and optionally 
 * verifies if the date is in the future relative to the current system time.
 * * @param date_str The date part string (e.g., "25-12-2025").
 * @param time_str The time part string (e.g., "14:30").
 * @param check_future Flag to enable/disable checking if the date is in the past.
 * @return 0 on success, or a specific error code (ERR_INVALID_DATE_FORMAT, ERR_INVALID_YEAR, etc.).
 */
int validate_datetime(const char *date_str, const char *time_str, int check_future) {
    int dd, mm, yyyy, hh, min;

    // Verify date format "dd-mm-yyyy"
    if (strlen(date_str) != 10 || date_str[2] != '-' || date_str[5] != '-')
        return ERR_INVALID_DATE_FORMAT;

    // Verify time format "hh:mm"
    if (strlen(time_str) != 5 || time_str[2] != ':')
        return ERR_INVALID_DATE_FORMAT;
    
    // Parse date and time components
    if (sscanf(date_str, "%d-%d-%d", &dd, &mm, &yyyy) != 3)
        return ERR_INVALID_DATE_FORMAT;

    if (sscanf(time_str, "%d:%d", &hh, &min) != 2)
        return ERR_INVALID_DATE_FORMAT;

    // Validate basic limits
    if (yyyy < 1900 || yyyy > 3000) return ERR_INVALID_YEAR; // Reasonable limit TODO PERGUNTAR AO BRANQUINHO
    if (mm < 1 || mm > 12) return ERR_INVALID_MONTH; // TODO MUDAR ESTES NUMEROS TODOS PARA CONSTANTES
    if (dd < 1 || dd > 31) return ERR_INVALID_DAY;
    if (hh < 0 || hh > 23) return ERR_INVALID_HOUR;
    if (min < 0 || min > 59) return ERR_INVALID_MINUTE;

    if (dd > get_days_in_month(mm, yyyy)) return ERR_INVALID_DAY; // TODO METER NO ERRO "THE GIVEN DAY DOESNT EXIST" OU ASSIM, OU MANDAR PRO PERROR O DAY E DAR PRINT DO DAY LA NO PERROR ou no stderr ja ns como se fazia

    // Check if the date is in the future
    if (check_future) {
        time_t now = time(NULL);
        struct tm event_tm = {0};
        event_tm.tm_year = yyyy - 1900; // tm_year is years since 1900
        event_tm.tm_mon = mm - 1;   // tm_mon is 0-11
        event_tm.tm_mday = dd;
        event_tm.tm_hour = hh;
        event_tm.tm_min = min;
        event_tm.tm_isdst = -1; // The system decides if summer time is in effect TODO PERGUNTAR AO BRAQNUINHO SE É OK

        time_t event_time = mktime(&event_tm);
        if (event_time != -1 && difftime(event_time, now) < 0) 
            return ERR_DATE_IN_PAST;
    }

    return 0; // Data válida!
}