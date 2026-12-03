#ifndef APP_RTOS_H
#define APP_RTOS_H

#include <stdint.h>

#define DISPLAY_PERIOD_MS 40U
#define RTC_POLL_PERIOD_MS 100U

/* Updated by the display task, available in the debugger. */
typedef struct {
    uint32_t frames;
    uint32_t max_frame_gap_ms;
    uint32_t late_frames;       /* Completed frame gap > 50 ms. */
    uint32_t display_errors;
} display_stats_t;
extern volatile display_stats_t display_stats;

/* Create static RTOS objects and start the scheduler. Does not return. */
void app_rtos_start(void);

#endif
