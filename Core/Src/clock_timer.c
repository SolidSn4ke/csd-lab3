#include "clock_timer.h"
#include "tim.h"

static volatile bool refresh_pending;

HAL_StatusTypeDef clock_timer_start(void) {
    refresh_pending = false;
    __HAL_TIM_SET_COUNTER(&htim6, 0U);
    // HAL initialization generates an update event to load the prescaler.
    // Discard its flag so the first refresh is after a full timer period.
    __HAL_TIM_CLEAR_FLAG(&htim6, TIM_FLAG_UPDATE);
    return HAL_TIM_Base_Start_IT(&htim6);
}

void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim) {
    if (htim->Instance == TIM6) {
        refresh_pending = true;
    }
}

bool clock_timer_take_event(void) {
    uint32_t primask = __get_PRIMASK();
    __disable_irq();
    bool pending = refresh_pending;
    refresh_pending = false;
    __set_PRIMASK(primask);
    return pending;
}
