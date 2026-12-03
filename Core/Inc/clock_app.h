#ifndef CLOCK_APP_H
#define CLOCK_APP_H
#include "mcp79411.h"

// Display task only; this module never reads the RTC directly.
void clock_app_init(void);
bool clock_app_draw(rtc_result_t result, const rtc_snapshot_t *snapshot,
                    uint8_t frame_counter);
#endif
