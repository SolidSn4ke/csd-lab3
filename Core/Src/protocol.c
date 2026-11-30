#include "protocol.h"
#include <stdio.h>
#include <string.h>

static bool parse_digits(const char *s, unsigned count, unsigned *value) {
    *value = 0;
    for (unsigned i = 0; i < count; ++i) {
        if (s[i] < '0' || s[i] > '9') return false;
        *value = *value * 10U + (unsigned)(s[i] - '0');
    }
    return true;
}

static bool parse_set(const char *s, rtc_datetime_t *dt) {
    // SET,YYYY-MM-DD,HH:MM:SS,W (25 characters)
    if (strlen(s) != 25 || s[8] != '-' || s[11] != '-' ||
        s[14] != ',' || s[17] != ':' || s[20] != ':' || s[23] != ',') {
        return false;
    }
    unsigned year, month, day, hour, minute, second, weekday;
    if (!parse_digits(s + 4, 4, &year) ||
        !parse_digits(s + 9, 2, &month) ||
        !parse_digits(s + 12, 2, &day) ||
        !parse_digits(s + 15, 2, &hour) ||
        !parse_digits(s + 18, 2, &minute) ||
        !parse_digits(s + 21, 2, &second) ||
        !parse_digits(s + 24, 1, &weekday)) return false;

    *dt = (rtc_datetime_t){
        .year = (uint16_t)year, .month = (uint8_t)month,
        .day = (uint8_t)day, .hour = (uint8_t)hour,
        .minute = (uint8_t)minute, .second = (uint8_t)second,
        .weekday = (uint8_t)weekday
    };
    return rtc_datetime_valid(dt);
}

static const char *rtc_error_response(rtc_result_t result) {
    switch (result) {
        case RTC_I2C_ERROR: return "ERR,I2C\n";
        case RTC_NOT_READY: return "ERR,RTC_NOT_READY\n";
        default: return "ERR,RTC\n";
    }
}

static void handle_get(char *response) {
    rtc_snapshot_t snapshot;
    rtc_result_t result = rtc_get_snapshot(&snapshot);
    if (result != RTC_OK) {
        strcpy(response, rtc_error_response(result));
        return;
    }
    const char *state;
    switch (snapshot.state) {
        case RTC_RUNNING: state = "RUNNING"; break;
        case RTC_STOPPED: state = "STOPPED"; break;
        case RTC_ERROR: state = "ERROR"; break;
        default: strcpy(response, "ERR,RTC\n"); return;
    }
    const rtc_datetime_t *dt = &snapshot.datetime;
    if (!rtc_datetime_valid(dt)) {
        strcpy(response, "ERR,RTC\n");
        return;
    }
    snprintf(response, PROTOCOL_RESPONSE_SIZE,
             "TIME,%04u-%02u-%02u,%02u:%02u:%02u,%u,%s,%u\n",
             (unsigned)dt->year, (unsigned)dt->month, (unsigned)dt->day,
             (unsigned)dt->hour, (unsigned)dt->minute, (unsigned)dt->second,
             (unsigned)dt->weekday, state, (unsigned)snapshot.powerfail);
}

void protocol_handle(const char *command, char response[PROTOCOL_RESPONSE_SIZE]) {
    if (strcmp(command, "PING") == 0) {
        strcpy(response, "PONG\n");
    } else if (strcmp(command, "GET") == 0) {
        handle_get(response);
    } else if (strcmp(command, "SET") == 0 || strncmp(command, "SET,", 4) == 0) {
        rtc_datetime_t dt;
        if (!parse_set(command, &dt)) {
            strcpy(response, "ERR,INVALID_DATETIME\n");
            return;
        }
        rtc_result_t result = rtc_set_datetime(&dt);
        strcpy(response, result == RTC_OK ? "OK,SET\n" : rtc_error_response(result));
    } else {
        strcpy(response, "ERR,UNKNOWN_COMMAND\n");
    }
}
