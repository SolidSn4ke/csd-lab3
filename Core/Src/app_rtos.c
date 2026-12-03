#include "app_rtos.h"
#include "clock_app.h"
#include "i2c_bus.h"
#include "protocol.h"
#include "uart_link.h"
#include "FreeRTOS.h"
#include "queue.h"
#include "task.h"

typedef struct {
    rtc_result_t result;
    rtc_snapshot_t snapshot;
} display_message_t;

static StaticQueue_t snapshot_queue_storage;
static uint8_t snapshot_storage[sizeof(display_message_t)];
static QueueHandle_t snapshot_queue;
static StaticTask_t display_tcb, io_tcb, idle_tcb;
static StackType_t display_stack[768], io_stack[1024];
static StackType_t idle_stack[configMINIMAL_STACK_SIZE];
volatile display_stats_t display_stats;

static void publish_snapshot(void)
{
    display_message_t message = {0};
    message.result = rtc_get_snapshot(&message.snapshot);
    xQueueOverwrite(snapshot_queue, &message);
}

static void io_task(void *argument)
{
    (void)argument;
    char command[UART_LINE_SIZE];
    char response[PROTOCOL_RESPONSE_SIZE];
    if (uart_link_init() != HAL_OK)
        Error_Handler();

    publish_snapshot();
    for (;;) {
        /* The UART ISR wakes us on a complete line or an RX error.
           The timeout also polls the RTC when the PC is disconnected. */
        ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(RTC_POLL_PERIOD_MS));
        switch (uart_link_read(command)) {
        case UART_LINE_OK:
            protocol_handle(command, response);
            uart_link_send(response);
            break;
        case UART_LINE_TOO_LONG:
            uart_link_send("ERR,COMMAND_TOO_LONG\n");
            break;
        case UART_LINE_INVALID:
            uart_link_send("ERR,INVALID_FRAME\n");
            break;
        case UART_LINE_RX_ERROR:
            uart_link_send("ERR,UART_RX\n");
            break;
        case UART_LINE_NONE:
            break;
        }
        /* Only this task accesses the RTC, including the whole SET sequence. */
        publish_snapshot();
    }
}

static void display_task(void *argument)
{
    (void)argument;
    display_message_t message = {.result = RTC_NOT_READY};
    uint8_t frame_counter = 0;
    uint32_t last_frame_ms = 0;
    clock_app_init();
    TickType_t wake = xTaskGetTickCount();

    for (;;) {
        /* Peek a coherent copy without waiting for RTC/SET to complete. */
        xQueuePeek(snapshot_queue, &message, 0);
        if (clock_app_draw(message.result, &message.snapshot, frame_counter)) {
            uint32_t now = HAL_GetTick();
            if (display_stats.frames != 0U) {
                uint32_t gap = now - last_frame_ms;
                if (gap > display_stats.max_frame_gap_ms)
                    display_stats.max_frame_gap_ms = gap;
                if (gap > 50U)
                    ++display_stats.late_frames;
            }
            last_frame_ms = now;
            ++display_stats.frames;
            frame_counter = (uint8_t)((frame_counter + 1U) % 100U);
        } else {
            ++display_stats.display_errors;
        }

        /* Rebase after a hardware failure instead of sending catch-up bursts. */
        TickType_t now = xTaskGetTickCount();
        if ((TickType_t)(now - wake) >= pdMS_TO_TICKS(DISPLAY_PERIOD_MS))
            wake = now;
        vTaskDelayUntil(&wake, pdMS_TO_TICKS(DISPLAY_PERIOD_MS));
    }
}

void app_rtos_start(void)
{
    i2c_bus_init();
    snapshot_queue = xQueueCreateStatic(1, sizeof(display_message_t),
                                        snapshot_storage, &snapshot_queue_storage);
    configASSERT(snapshot_queue != NULL);
    TaskHandle_t display = xTaskCreateStatic(display_task, "display", 768, NULL,
                                             2, display_stack, &display_tcb);
    TaskHandle_t io = xTaskCreateStatic(io_task, "uart_rtc", 1024, NULL,
                                        1, io_stack, &io_tcb);
    configASSERT(display != NULL && io != NULL);
    vTaskStartScheduler();
    Error_Handler();
}

void vApplicationGetIdleTaskMemory(StaticTask_t **tcb, StackType_t **stack,
                                  uint32_t *stack_size)
{
    *tcb = &idle_tcb;
    *stack = idle_stack;
    *stack_size = configMINIMAL_STACK_SIZE;
}

void vApplicationIdleHook(void)
{
    __WFI();
}

void vApplicationStackOverflowHook(TaskHandle_t task, char *name)
{
    (void)task;
    (void)name;
    Error_Handler();
}
