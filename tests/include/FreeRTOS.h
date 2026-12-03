#ifndef TEST_FREERTOS_H
#define TEST_FREERTOS_H
#include <assert.h>
#include <stddef.h>
#include <stdint.h>
typedef int BaseType_t;
typedef unsigned UBaseType_t;
typedef uint32_t TickType_t;
typedef uint32_t StackType_t;
typedef struct { int unused; } StaticTask_t;
typedef struct { int locked; } StaticSemaphore_t;
typedef struct { size_t size; int full; uint8_t *data; } StaticQueue_t;
#define pdTRUE 1
#define pdFALSE 0
#define pdMS_TO_TICKS(ms) ((TickType_t)(ms))
#define configMINIMAL_STACK_SIZE 128U
#define configASSERT(x) assert(x)
void Error_Handler(void);
#endif
