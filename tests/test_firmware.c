/* Behavioral tests of production code. RTOS timing and devices are doubles;
   these tests do not certify the physical frame rate or the ARM context switch. */
#include "app_rtos.h"
#include "clock_app.h"
#include "font.h"
#include "i2c_bus.h"
#include "protocol.h"
#include "ssd1306.h"
#include "uart_link.h"
#include "queue.h"
#include "semphr.h"
#include "task.h"
#include <setjmp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

I2C_HandleTypeDef hi2c1;
UART_HandleTypeDef huart6;
int test_critical_depth;
static uint32_t tick, oscillator_start, oscillator_delay;
static bool oscillator_pending, oscillator_fail, register_fail, oled_fail;
static bool lock_fail, rx_arm_fail, animate_during_set;
static uint8_t rtc_regs[8] = {0x80, 0, 0, 0x2c, 0x03, 0x12, 0x26, 0};
static uint8_t pca_regs[4] = {0, 0xff, 0, 0xff};
static uint8_t last_frame[OLED_BUFFER_SIZE + 1U], *rx_target;
static SemaphoreHandle_t mutex;
static TaskFunction_t display_entry, io_entry;
static TaskHandle_t io_handle;
static QueueHandle_t snapshot_queue;
static unsigned notifications, transmissions, set_frames, display_iterations;
static unsigned display_limit, recorded_count;
static int recorded_frames[128];
static uint32_t next_set_frame;
static bool record_display, fail_next_frame, inject_display_failure;
static jmp_buf task_exit;
static const char *const *script;
static unsigned script_position;
static char replies[8][PROTOCOL_RESPONSE_SIZE];

void Error_Handler(void) { abort(); }
uint32_t HAL_GetTick(void) { return tick; }
TickType_t xTaskGetTickCount(void) { return tick; }

SemaphoreHandle_t xSemaphoreCreateMutexStatic(StaticSemaphore_t *storage)
{
    storage->locked = 0;
    return mutex = storage;
}
BaseType_t xSemaphoreTake(SemaphoreHandle_t handle, TickType_t timeout)
{
    assert(handle && !handle->locked && test_critical_depth == 0);
    if (lock_fail) return pdFALSE;
    handle->locked = 1;
    return pdTRUE;
}
BaseType_t xSemaphoreGive(SemaphoreHandle_t handle)
{
    assert(handle->locked);
    handle->locked = 0;
    return pdTRUE;
}
QueueHandle_t xQueueCreateStatic(UBaseType_t length, UBaseType_t size,
                                 uint8_t *storage, StaticQueue_t *queue)
{
    assert(length == 1);
    *queue = (StaticQueue_t){.size = size, .data = storage};
    return snapshot_queue = queue;
}
BaseType_t xQueueOverwrite(QueueHandle_t queue, const void *value)
{
    memcpy(queue->data, value, queue->size);
    queue->full = 1;
    return pdTRUE;
}
BaseType_t xQueuePeek(QueueHandle_t queue, void *value, TickType_t timeout)
{
    assert(timeout == 0); /* Display must never wait for a snapshot. */
    if (!queue->full) return pdFALSE;
    memcpy(value, queue->data, queue->size);
    return pdTRUE;
}
TaskHandle_t xTaskCreateStatic(TaskFunction_t entry, const char *name,
                              uint32_t depth, void *arg, UBaseType_t priority,
                              StackType_t *stack, StaticTask_t *tcb)
{
    assert(stack && tcb && depth >= 768);
    if (strcmp(name, "display") == 0) {
        assert(priority == 2);
        display_entry = entry;
    } else {
        assert(priority == 1);
        io_entry = entry;
        io_handle = tcb;
    }
    return tcb;
}
void vTaskStartScheduler(void) { longjmp(task_exit, 1); }
TaskHandle_t xTaskGetCurrentTaskHandle(void) { return io_handle; }
void vTaskNotifyGiveFromISR(TaskHandle_t task, BaseType_t *woken)
{
    assert(task == io_handle && test_critical_depth == 0);
    ++notifications;
    *woken = pdTRUE;
}

/* Decode the two digits from the actual framebuffer sent by ssd1306.c. */
static int read_digit(unsigned x)
{
    for (unsigned digit = 0; digit < 10; ++digit) {
        const uint8_t *glyph = font5x7_glyph((char)('0' + digit));
        bool match = true;
        for (unsigned col = 0; col < 5; ++col)
            if (last_frame[1 + 7 * OLED_WIDTH + x + col] !=
                (uint8_t)(glyph[col] << 1)) match = false;
        if (match) return (int)digit;
    }
    return -1;
}

HAL_StatusTypeDef HAL_I2C_Master_Transmit(I2C_HandleTypeDef *bus, uint16_t addr,
                                         uint8_t *data, uint16_t size, uint32_t timeout)
{
    assert(bus == &hi2c1 && mutex->locked && addr == (0x3c << 1));
    if (oled_fail) return HAL_ERROR;
    if (size == sizeof last_frame) {
        if (fail_next_frame && read_digit(116) >= 0) {
            fail_next_frame = false;
            return HAL_ERROR;
        }
        assert(data[0] == 0x40);
        memcpy(last_frame, data, size);
        ++transmissions;
        if (record_display && read_digit(116) >= 0) {
            assert(recorded_count < 128);
            recorded_frames[recorded_count++] = read_digit(116) * 10 + read_digit(122);
        }
    }
    return HAL_OK;
}
HAL_StatusTypeDef HAL_I2C_Mem_Read(I2C_HandleTypeDef *bus, uint16_t addr,
                                  uint16_t reg, uint16_t address_size, uint8_t *data,
                                  uint16_t size, uint32_t timeout)
{
    assert(bus == &hi2c1 && mutex->locked);
    if (register_fail) return HAL_ERROR;
    if (oscillator_pending && !oscillator_fail &&
        (uint32_t)(tick - oscillator_start) >= oscillator_delay) {
        rtc_regs[3] |= 0x20;
        oscillator_pending = false;
    }
    uint8_t *regs = addr == (0x6f << 1) ? rtc_regs : pca_regs;
    assert(reg + size <= (addr == (0x6f << 1) ? 8 : 4));
    memcpy(data, regs + reg, size);
    return HAL_OK;
}
HAL_StatusTypeDef HAL_I2C_Mem_Write(I2C_HandleTypeDef *bus, uint16_t addr,
                                   uint16_t reg, uint16_t address_size, uint8_t *data,
                                   uint16_t size, uint32_t timeout)
{
    assert(bus == &hi2c1 && mutex->locked);
    if (register_fail) return HAL_ERROR;
    uint8_t *regs = addr == (0x6f << 1) ? rtc_regs : pca_regs;
    assert(reg + size <= (addr == (0x6f << 1) ? 8 : 4));
    memcpy(regs + reg, data, size);
    if (addr == (0x6f << 1) && reg == 0) {
        rtc_regs[3] &= ~0x20;
        oscillator_pending = (data[0] & 0x80) != 0;
        oscillator_start = tick;
    }
    return HAL_OK;
}
void vTaskDelay(TickType_t delay)
{
    assert(!mutex->locked && test_critical_depth == 0);
    tick += delay;
    if (animate_during_set && tick >= next_set_frame) {
        rtc_snapshot_t cached = {0};
        assert(clock_app_draw(RTC_NOT_READY, &cached, (uint8_t)(set_frames % 100)));
        assert(read_digit(116) * 10 + read_digit(122) == (int)(set_frames % 100));
        ++set_frames;
        next_set_frame += DISPLAY_PERIOD_MS;
    }
}
void vTaskDelayUntil(TickType_t *wake, TickType_t period)
{
    assert(period == 40 && !mutex->locked);
    *wake += period;
    tick = *wake;
    if (inject_display_failure && display_iterations == 0)
        fail_next_frame = true;
    if (++display_iterations == display_limit) longjmp(task_exit, 1);
}
HAL_StatusTypeDef HAL_UART_Receive_IT(UART_HandleTypeDef *uart, uint8_t *data, uint16_t size)
{
    assert(uart == &huart6 && size == 1);
    rx_target = data;
    huart6.ErrorCode = HAL_UART_ERROR_NONE;
    return rx_arm_fail ? HAL_ERROR : HAL_OK;
}
HAL_StatusTypeDef HAL_UART_AbortReceive(UART_HandleTypeDef *uart) { return HAL_OK; }
HAL_StatusTypeDef HAL_UART_Transmit(UART_HandleTypeDef *uart, uint8_t *data,
                                   uint16_t size, uint32_t timeout)
{
    assert(script_position > 0 && script_position <= 8 && size < PROTOCOL_RESPONSE_SIZE);
    memcpy(replies[script_position - 1], data, size);
    replies[script_position - 1][size] = '\0';
    return HAL_OK;
}
static void feed(const char *bytes)
{
    for (; *bytes; ++bytes) {
        *rx_target = (uint8_t)*bytes;
        HAL_UART_RxCpltCallback(&huart6);
    }
}
uint32_t ulTaskNotifyTake(BaseType_t clear, TickType_t timeout)
{
    assert(timeout == RTC_POLL_PERIOD_MS);
    if (!script[script_position]) longjmp(task_exit, 1);
    feed(script[script_position++]);
    unsigned result = notifications;
    notifications = 0;
    return result;
}

static void test_uart(void)
{
    char line[UART_LINE_SIZE];
    assert(uart_link_init() == HAL_OK);
    feed("PI");
    assert(notifications == 0 && uart_link_read(line) == UART_LINE_NONE);
    feed("NG\r\n");
    assert(notifications == 1 && uart_link_read(line) == UART_LINE_OK);
    assert(strcmp(line, "PING") == 0);
    feed("GEZ\bT\n");
    assert(uart_link_read(line) == UART_LINE_OK && strcmp(line, "GET") == 0);
    feed("BAD\x01\n");
    assert(uart_link_read(line) == UART_LINE_INVALID);
    for (unsigned i = 0; i < UART_LINE_SIZE; ++i) feed("X");
    feed("\n");
    assert(uart_link_read(line) == UART_LINE_TOO_LONG);
    feed("PING\nGET\n");
    assert(uart_link_read(line) == UART_LINE_OK && strcmp(line, "PING") == 0);
    assert(uart_link_read(line) == UART_LINE_NONE);
    feed("PARTIAL");
    HAL_UART_ErrorCallback(&huart6);
    assert(uart_link_read(line) == UART_LINE_RX_ERROR);
    feed("PING\n");
    assert(uart_link_read(line) == UART_LINE_OK && strcmp(line, "PING") == 0);
    rx_arm_fail = true;
    feed("X");
    rx_arm_fail = false;
    assert(uart_link_read(line) == UART_LINE_RX_ERROR && test_critical_depth == 0);
    notifications = 0;
    puts("PASS UART: framing, ISR wakeups, overflow, invalid bytes, RX recovery");
}

static void test_display(void)
{
    record_display = true;
    display_limit = 105;
    if (setjmp(task_exit) == 0) display_entry(NULL);
    record_display = false;
    assert(recorded_count == 105 && display_stats.frames == 105);
    for (unsigned i = 0; i < recorded_count; ++i)
        assert(recorded_frames[i] == (int)(i % 100));
    assert(display_stats.max_frame_gap_ms == 40 && display_stats.late_frames == 0);
    assert(!snapshot_queue->full); /* Even without RTC data, frames continue. */

    rtc_snapshot_t snapshot = {0};
    unsigned before = transmissions;
    assert(clock_app_draw(RTC_I2C_ERROR, &snapshot, 42));
    assert(transmissions == before + 1 && read_digit(116) == 4 && read_digit(122) == 2);
    oled_fail = true;
    assert(!clock_app_draw(RTC_I2C_ERROR, &snapshot, 43));
    oled_fail = false;
    tick += 999;
    assert(!clock_app_draw(RTC_I2C_ERROR, &snapshot, 43));
    tick += 1;
    assert(clock_app_draw(RTC_I2C_ERROR, &snapshot, 43));

    /* A failed transfer must not consume a counter value. Check the actual task. */
    display_stats = (display_stats_t){0};
    display_iterations = recorded_count = 0;
    display_limit = 30;
    record_display = inject_display_failure = true;
    if (setjmp(task_exit) == 0) display_entry(NULL);
    record_display = inject_display_failure = false;
    assert(recorded_count == display_stats.frames && recorded_count >= 3);
    for (unsigned i = 0; i < recorded_count; ++i)
        assert(recorded_frames[i] == (int)i);
    assert(display_stats.display_errors > 0 && display_stats.late_frames == 1);
    puts("PASS display: 00..99 wrap, 40 ms period, errors/retry, failed frames not counted");
}

static void test_slow_set(void)
{
    char response[PROTOCOL_RESPONSE_SIZE];
    oscillator_delay = 1200;
    set_frames = 0;
    next_set_frame = tick + DISPLAY_PERIOD_MS;
    animate_during_set = true;
    protocol_handle("SET,2026-12-03,12:34:56,4", response);
    animate_during_set = false;
    assert(strcmp(response, "OK,SET\n") == 0 && set_frames == 30);
    protocol_handle("GET", response);
    assert(strcmp(response, "TIME,2026-12-03,12:34:56,4,RUNNING,0\n") == 0);

    oscillator_fail = true;
    set_frames = 0;
    next_set_frame = tick + DISPLAY_PERIOD_MS;
    animate_during_set = true;
    protocol_handle("SET,2026-12-03,01:02:03,4", response);
    animate_during_set = false;
    assert(strcmp(response, "ERR,RTC\n") == 0 && set_frames >= 37);
    oscillator_fail = false;
    oscillator_delay = 0;
    register_fail = true;
    protocol_handle("GET", response);
    assert(strcmp(response, "ERR,I2C\n") == 0 && !mutex->locked);
    register_fail = false;
    lock_fail = true;
    protocol_handle("GET", response);
    assert(strcmp(response, "ERR,I2C\n") == 0 && !mutex->locked);
    lock_fail = false;
    puts("PASS SET: 1200/1500 ms waits yield with I2C unlocked; display continues; I2C errors");
}

static void test_io_task(void)
{
    static const char *const commands[] = {"PING\n", "SET,2024-02-29,23:59:58,4\n",
        "GET\n", "SET,2023-02-29,00:00:00,1\n", "WHAT\n", "BAD\x01\n", NULL};
    script = commands;
    if (setjmp(task_exit) == 0) io_entry(NULL);
    assert(strcmp(replies[0], "PONG\n") == 0);
    assert(strcmp(replies[1], "OK,SET\n") == 0);
    assert(strcmp(replies[2], "TIME,2024-02-29,23:59:58,4,RUNNING,0\n") == 0);
    assert(strcmp(replies[3], "ERR,INVALID_DATETIME\n") == 0);
    assert(strcmp(replies[4], "ERR,UNKNOWN_COMMAND\n") == 0);
    assert(strcmp(replies[5], "ERR,INVALID_FRAME\n") == 0);
    assert(snapshot_queue->full);
    puts("PASS UART/RTC task: ISR -> task -> protocol -> RTC -> reply and snapshot queue");
}

int main(void)
{
    if (setjmp(task_exit) == 0) app_rtos_start();
    assert(display_entry && io_entry);
    test_uart();
    test_display();
    test_slow_set();
    test_io_task();
    return 0;
}
