#ifndef UART_LINK_H
#define UART_LINK_H

#include "stm32f4xx_hal.h"

#define UART_LINE_SIZE 128U

typedef enum {
    UART_LINE_NONE,
    UART_LINE_OK,
    UART_LINE_TOO_LONG,
    UART_LINE_INVALID,
    UART_LINE_RX_ERROR
} uart_line_result_t;

// Initialize from the task which will read lines; ISR notifications target it.
HAL_StatusTypeDef uart_link_init(void);
uart_line_result_t uart_link_read(char out[UART_LINE_SIZE]);
HAL_StatusTypeDef uart_link_send(const char *line);

#endif
