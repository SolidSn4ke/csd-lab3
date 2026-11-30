#include "clock_app.h"
#include "clock_timer.h"
#include "mcp79411.h"
#include "ssd1306.h"
#include <stdio.h>
#include <string.h>
#define RETRY_MS 1000U

static uint32_t last_retry;
static bool display_ready, drawn;
static rtc_result_t last_result;
static rtc_snapshot_t last_snapshot;

static void center(int y, const char *text, unsigned scale) {
    int width = (int)(strlen(text) * 6U * scale);
    oled_draw_string(((int)OLED_WIDTH - width) / 2, y, text, scale);
}
static bool same_snapshot(const rtc_snapshot_t *a, const rtc_snapshot_t *b) {
    const rtc_datetime_t *x = &a->datetime, *y = &b->datetime;
    return x->year == y->year && x->month == y->month && x->day == y->day &&
           x->hour == y->hour && x->minute == y->minute && x->second == y->second &&
           x->weekday == y->weekday && a->state == b->state && a->powerfail == b->powerfail;
}
static void render(rtc_result_t result, const rtc_snapshot_t *s) {
    static const char *const days[] = {"MONDAY", "TUESDAY", "WEDNESDAY", "THURSDAY",
                                      "FRIDAY", "SATURDAY", "SUNDAY"};
    oled_clear();
    if (result != RTC_OK) {
        center(4, "--:--:--", 2);
        center(24, "--/--/--", 1);
        center(37, "RTC: ERROR", 1);
        center(51, result == RTC_I2C_ERROR ? "I2C ERROR" : "INVALID RTC DATA", 1);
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
static void refresh(void) {
    rtc_snapshot_t snapshot = {0};
    rtc_result_t result = rtc_get_snapshot(&snapshot);
    if (drawn && result == last_result &&
        (result != RTC_OK || same_snapshot(&snapshot, &last_snapshot))) return;
    render(result, &snapshot);
    if (oled_update() != HAL_OK) {
        display_ready = false;
        drawn = false;
        last_retry = HAL_GetTick();
        return;
    }
    drawn = true;
    last_result = result;
    last_snapshot = snapshot;
}
void clock_app_init(void) {
    display_ready = oled_init() == HAL_OK;
    drawn = false;
    last_retry = HAL_GetTick();
    if (display_ready) refresh();
}
void clock_app_process(void) {
    if (!clock_timer_take_event()) return;
    uint32_t now = HAL_GetTick();
    if (!display_ready) {
        if ((uint32_t)(now - last_retry) < RETRY_MS) return;
        display_ready = oled_init() == HAL_OK;
        last_retry = HAL_GetTick();
        drawn = false;
        if (!display_ready) return;
    }
    refresh();
}
