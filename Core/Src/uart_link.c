#include "uart_link.h"
#include "usart.h"
#include "main.h"
#include "FreeRTOS.h"
#include "task.h"
#include <stdbool.h>
#include <string.h>

static uint8_t rx_byte;
static char rx_line[UART_LINE_SIZE];
static size_t rx_length;
static uart_line_result_t discard_reason;
static volatile uart_line_result_t ready;
static volatile uint8_t rx_fault;
static TaskHandle_t reader_task;

static void wake_reader_from_isr(void)
{
    BaseType_t higher_priority_woken = pdFALSE;
    vTaskNotifyGiveFromISR(reader_task, &higher_priority_woken);
    portYIELD_FROM_ISR(higher_priority_woken);
}

static void reset_line(void)
{
    rx_length = 0;
    discard_reason = UART_LINE_NONE;
}

HAL_StatusTypeDef uart_link_init(void)
{
    reader_task = xTaskGetCurrentTaskHandle();
    configASSERT(reader_task != NULL);
    reset_line();
    ready = UART_LINE_NONE;
    rx_fault = 0;
    return HAL_UART_Receive_IT(&huart6, &rx_byte, 1);
}

// Called only from the USART6 interrupt via HAL.
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    if (huart != &huart6)
        return;

    if (huart->ErrorCode != HAL_UART_ERROR_NONE)
    {
        rx_fault = 1;
        wake_reader_from_isr();
        return;
    }

    bool wake_reader = false;
    // Stop-and-wait protocol: only one pending line is supported.
    if (!rx_fault && ready == UART_LINE_NONE)
    {
        if (rx_byte == '\r' || rx_byte == '\n')
        {
            if (discard_reason != UART_LINE_NONE)
            {
                ready = discard_reason;
            }
            else if (rx_length != 0)
            {
                rx_line[rx_length] = '\0';
                ready = UART_LINE_OK;
            }
            wake_reader = ready != UART_LINE_NONE;
            reset_line();
        }
        else if (discard_reason == UART_LINE_NONE)
        {
            if (rx_byte == 0x08U || rx_byte == 0x7FU)
            {
                if (rx_length > 0)
                {
                    --rx_length;
                }
            }
            else if (rx_byte < 0x20U || rx_byte > 0x7EU)
            {
                discard_reason = UART_LINE_INVALID;
            }
            else if (rx_length >= UART_LINE_SIZE - 1U)
            {
                discard_reason = UART_LINE_TOO_LONG;
            }
            else
            {
                rx_line[rx_length++] = (char)rx_byte;
            }
        }
    }

    if (HAL_UART_Receive_IT(huart, &rx_byte, 1) != HAL_OK)
    {
        rx_fault = 1;
        wake_reader = true;
    }
    if (wake_reader)
        wake_reader_from_isr();
}

void HAL_UART_ErrorCallback(UART_HandleTypeDef *huart)
{
    if (huart == &huart6)
    {
        rx_fault = 1;
        wake_reader_from_isr();
    }
}

// UART/RTC task only; masks the UART IRQ without stopping the HAL timebase.
uart_line_result_t uart_link_read(char out[UART_LINE_SIZE])
{
    taskENTER_CRITICAL();

    uart_line_result_t result = ready;
    if (rx_fault)
    {
        // No RX DMA is configured; the abort is local and synchronous.
        HAL_StatusTypeDef status = HAL_UART_AbortReceive(&huart6);
        __HAL_UART_CLEAR_OREFLAG(&huart6);
        reset_line();
        ready = UART_LINE_NONE;
        rx_fault = 0;
        if (status != HAL_OK ||
            HAL_UART_Receive_IT(&huart6, &rx_byte, 1) != HAL_OK)
        {
            taskEXIT_CRITICAL();
            Error_Handler();
            return UART_LINE_RX_ERROR;
        }
        result = UART_LINE_RX_ERROR;
    }
    else
    {
        if (result == UART_LINE_OK)
        {
            memcpy(out, rx_line, UART_LINE_SIZE);
        }
        ready = UART_LINE_NONE;
    }

    taskEXIT_CRITICAL();
    return result;
}

HAL_StatusTypeDef uart_link_send(const char *line)
{
    return HAL_UART_Transmit(&huart6, (uint8_t *)line,
                             (uint16_t)strlen(line), 100);
}
