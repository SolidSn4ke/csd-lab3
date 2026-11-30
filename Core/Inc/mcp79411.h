#ifndef MCP79411_H
#define MCP79411_H

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    uint16_t year;
    uint8_t month, day;
    uint8_t hour, minute, second;
    uint8_t weekday;
} rtc_datetime_t;

typedef enum {
    RTC_STOPPED,
    RTC_RUNNING,
    RTC_ERROR
} rtc_state_t;

typedef struct {
    rtc_datetime_t datetime;
    rtc_state_t state;
    bool powerfail;
} rtc_snapshot_t;

typedef enum {
    RTC_OK,
    RTC_I2C_ERROR,
    RTC_DEVICE_ERROR,
    RTC_NOT_READY
} rtc_result_t;

bool rtc_datetime_valid(const rtc_datetime_t *dt);
rtc_result_t rtc_get_snapshot(rtc_snapshot_t *snapshot);
rtc_result_t rtc_set_datetime(const rtc_datetime_t *datetime);

#endif
