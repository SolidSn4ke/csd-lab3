#include "mcp79411.h"
#include <stddef.h>

bool rtc_datetime_valid(const rtc_datetime_t *dt) {
    static const uint8_t month_days[] = {
        31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31
    };
    if (dt == NULL || dt->year < 2000 || dt->year > 2099 ||
        dt->month < 1 || dt->month > 12 ||
        dt->weekday < 1 || dt->weekday > 7 ||
        dt->hour > 23 || dt->minute > 59 || dt->second > 59) {
        return false;
    }
    unsigned max_day = month_days[dt->month - 1];
    if (dt->month == 2 && dt->year % 4 == 0) max_day++;
    return dt->day >= 1 && dt->day <= max_day;
}

