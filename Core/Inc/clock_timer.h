#ifndef CLOCK_TIMER_H
#define CLOCK_TIMER_H
#include "stm32f4xx_hal.h"
#include <stdbool.h>

// Call once after MX_TIM6_Init() and initial device setup.
HAL_StatusTypeDef clock_timer_start(void);
// Main context only: atomically consume a pending refresh event.
bool clock_timer_take_event(void);
#endif
