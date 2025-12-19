#include "../../include/constants.h"
#include "../../include/globals.h"
#include "../../include/prototypes.h"

/**
 * @brief Checks if a given year is a leap year.
 * @param year The year to check.
 * @return 1 if it is a leap year, 0 otherwise.
 */
int is_leap_year(int year) {
    return (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
}

/**
 * @brief Returns the number of days in a specific month of a given year.
 * * Accounts for leap years when checking February.
 * * @param month The month (1-12).
 * @param year The year.
 * @return The number of days in that month.
 */
int get_days_in_month(int month, int year) {
    switch (month) {
        case 2: // February
            return is_leap_year(year) ? 29 : 28;
        case 4: case 6: case 9: case 11: // April, June, September, November
            return 30;
        default: // January, March, May, July, August, October, December
            return 31;
    }
}

/**
 * @brief Validates a date and time string in "dd-mm-yyyy hh:mm" format.
 * * Performs structural validation, component range checks, and optionally 
 * verifies if the date is in the future relative to the current system time.
 * * @param date_str The date string (e.g., "25-12-2025").
 * @param time_str The time string (e.g., "14:30").
 * @param check_future Flag to enable/disable checking if the date is in the past.
 * @return 0 on success, or a specific error code.
 */
int validate_datetime(const char *date_str, const char *time_str, int check_future) {
    int dd, mm, yyyy, hh, min;
    int status = NO_ERR;

    // Verify date format structure
    if (strlen(date_str) != 10 || date_str[2] != '-' || date_str[5] != '-')
        return ERR_INVALID_DATE_FORMAT;

    // Verify time format structure
    if (strlen(time_str) != 5 || time_str[2] != ':')
        return ERR_INVALID_DATE_FORMAT;
    
    // Parse numeric components
    if (sscanf(date_str, "%d-%d-%d", &dd, &mm, &yyyy) != 3)
        return ERR_INVALID_DATE_FORMAT;

    if (sscanf(time_str, "%d:%d", &hh, &min) != 2)
        return ERR_INVALID_DATE_FORMAT;

    // Validate logical ranges
    if (yyyy < 1800 || yyyy > 3000) return ERR_INVALID_YEAR;
    if (mm < 1 || mm > 12) return ERR_INVALID_MONTH;
    if (dd < 1 || dd > 31) return ERR_INVALID_DAY;
    if (hh < 0 || hh > 23) return ERR_INVALID_HOUR;
    if (min < 0 || min > 59) return ERR_INVALID_MINUTE;

    // Check month-specific day limits
    if (dd > get_days_in_month(mm, yyyy)) return ERR_INVALID_DAY;

    // Optional future date validation
    if (check_future) {
        status = check_date_is_future(dd, mm, yyyy, hh, min);
        if (status) return status;
    }

    return 0;
}

/**
 * @brief Utility function to check if a specific timestamp is in the future.
 * * Converts the components to time_t and compares them with the current system time.
 * * @param dd Day.
 * @param mm Month.
 * @param yyyy Year.
 * @param hh Hour.
 * @param min Minute.
 * @return 0 if future, ERR_DATE_IN_PAST if not.
 */
int check_date_is_future(int dd, int mm, int yyyy, int hh, int min) {
    time_t now = time(NULL);
    struct tm event_tm = {0};
    
    event_tm.tm_year = yyyy - 1900; // Years since 1900
    event_tm.tm_mon = mm - 1;       // Months 0-11
    event_tm.tm_mday = dd;
    event_tm.tm_hour = hh;
    event_tm.tm_min = min;
    event_tm.tm_isdst = -1; // Let system determine DST

    time_t event_time = mktime(&event_tm);
    if (event_time != -1 && difftime(event_time, now) < 0) 
        return ERR_DATE_IN_PAST; 

    return 0;
}