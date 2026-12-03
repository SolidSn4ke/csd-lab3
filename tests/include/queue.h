#ifndef TEST_QUEUE_H
#define TEST_QUEUE_H
#include "FreeRTOS.h"
typedef StaticQueue_t *QueueHandle_t;
QueueHandle_t xQueueCreateStatic(UBaseType_t, UBaseType_t, uint8_t *, StaticQueue_t *);
BaseType_t xQueueOverwrite(QueueHandle_t, const void *);
BaseType_t xQueuePeek(QueueHandle_t, void *, TickType_t);
#endif
