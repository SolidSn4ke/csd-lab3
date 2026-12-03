#include "i2c_bus.h"
#include "i2c.h"
#include "FreeRTOS.h"
#include "semphr.h"

#define BUS_WAIT_MS 35U
#define REGISTER_TIMEOUT_MS 5U

static StaticSemaphore_t mutex_storage;
static SemaphoreHandle_t bus_mutex;

void i2c_bus_init(void)
{
    bus_mutex = xSemaphoreCreateMutexStatic(&mutex_storage);
    configASSERT(bus_mutex != NULL);
}

HAL_StatusTypeDef i2c_bus_transmit(uint16_t address, uint8_t *data,
                                 uint16_t size, uint32_t timeout_ms)
{
    if (xSemaphoreTake(bus_mutex, pdMS_TO_TICKS(BUS_WAIT_MS)) != pdTRUE)
        return HAL_TIMEOUT;
    HAL_StatusTypeDef status = HAL_I2C_Master_Transmit(&hi2c1, address, data,
                                                      size, timeout_ms);
    xSemaphoreGive(bus_mutex);
    return status;
}

HAL_StatusTypeDef i2c_bus_read(uint16_t address, uint8_t reg,
                             uint8_t *data, uint16_t size)
{
    if (xSemaphoreTake(bus_mutex, pdMS_TO_TICKS(BUS_WAIT_MS)) != pdTRUE)
        return HAL_TIMEOUT;
    HAL_StatusTypeDef status = HAL_I2C_Mem_Read(&hi2c1, address, reg,
        I2C_MEMADD_SIZE_8BIT, data, size, REGISTER_TIMEOUT_MS);
    xSemaphoreGive(bus_mutex);
    return status;
}

HAL_StatusTypeDef i2c_bus_write(uint16_t address, uint8_t reg,
                              uint8_t *data, uint16_t size)
{
    if (xSemaphoreTake(bus_mutex, pdMS_TO_TICKS(BUS_WAIT_MS)) != pdTRUE)
        return HAL_TIMEOUT;
    HAL_StatusTypeDef status = HAL_I2C_Mem_Write(&hi2c1, address, reg,
        I2C_MEMADD_SIZE_8BIT, data, size, REGISTER_TIMEOUT_MS);
    xSemaphoreGive(bus_mutex);
    return status;
}
