#ifndef TEST_TASK_H
#define TEST_TASK_H
#include "FreeRTOS.h"
typedef StaticTask_t *TaskHandle_t;
typedef void (*TaskFunction_t)(void *);
TaskHandle_t xTaskCreateStatic(TaskFunction_t, const char *, uint32_t, void *,
                              UBaseType_t, StackType_t *, StaticTask_t *);
TaskHandle_t xTaskGetCurrentTaskHandle(void);
void vTaskStartScheduler(void);
void vTaskDelay(TickType_t);
void vTaskDelayUntil(TickType_t *, TickType_t);
TickType_t xTaskGetTickCount(void);
uint32_t ulTaskNotifyTake(BaseType_t, TickType_t);
void vTaskNotifyGiveFromISR(TaskHandle_t, BaseType_t *);
extern int test_critical_depth;
#define taskENTER_CRITICAL() (++test_critical_depth)
#define taskEXIT_CRITICAL() (--test_critical_depth)
#define portYIELD_FROM_ISR(woken) ((void)(woken))
#endif
