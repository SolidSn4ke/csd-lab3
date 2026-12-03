#include "clock_app.h"
#include "mcp79411.h"
#include "ssd1306.h"
#include <stdio.h>
#include <string.h>
#define RETRY_MS 1000U

static uint32_t last_retry;
static bool display_ready;

static void center(int y, const char *text, unsigned scale) {
    int width = (int)(strlen(text) * 6U * scale);
    oled_draw_string(((int)OLED_WIDTH - width) / 2, y, text, scale);
}
static void render(rtc_result_t result, const rtc_snapshot_t *s) {
    static const char *const days[] = {"MONDAY", "TUESDAY", "WEDNESDAY", "THURSDAY",
                                      "FRIDAY", "SATURDAY", "SUNDAY"};
    oled_clear();
    if (result != RTC_OK) {
        center(4, "--:--:--", 2);
        center(24, "--/--/--", 1);
        center(37, "RTC: ERROR", 1);
        center(48, result == RTC_I2C_ERROR ? "I2C ERROR" :
                   result == RTC_NOT_READY ? "WAITING FOR RTC" : "INVALID RTC DATA", 1);
        return;
    }
    char text[32];
    const rtc_datetime_t *d = &s->datetime;
    snprintf(text, sizeof text, "%02u:%02u:%02u", (unsigned)d->hour,
             (unsigned)d->minute, (unsigned)d->second);
    center(3, text, 2);
    snprintf(text, sizeof text, "%02u/%02u/%02u", (unsigned)d->day,
             (unsigned)d->month, (unsigned)(d->year % 100U));
    center(22, text, 1);
    center(33, days[d->weekday - 1U], 1);
    center(44, s->state == RTC_RUNNING ? "RTC: RUNNING" :
               s->state == RTC_STOPPED ? "RTC: STOPPED" : "RTC: ERROR", 1);
    if (s->powerfail) center(55, "POWER FAIL", 1);
}
void clock_app_init(void) {
    display_ready = oled_init() == HAL_OK;
    last_retry = HAL_GetTick();
}
bool clock_app_draw(rtc_result_t result, const rtc_snapshot_t *snapshot,
                    uint8_t frame_counter) {
    uint32_t now = HAL_GetTick();
    if (!display_ready) {
        if ((uint32_t)(now - last_retry) < RETRY_MS) return false;
        display_ready = oled_init() == HAL_OK;
        last_retry = HAL_GetTick();
        if (!display_ready) return false;
    }
    render(result, snapshot);
    char counter[] = {(char)('0' + frame_counter / 10U),
                      (char)('0' + frame_counter % 10U), '\0'};
    oled_draw_string(116, 57, counter, 1);
    if (oled_update() != HAL_OK) {
        display_ready = false;
        last_retry = HAL_GetTick();
        return false;
    }
    return true;
}
