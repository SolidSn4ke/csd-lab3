#include "pca9538.h"
#include "i2c_bus.h"
#include "FreeRTOS.h"
#include "task.h"
#define PCA_ADDR (0x70U << 1)
#define OUTPUT_REG 0x01U
#define CONFIG_REG 0x03U
#define OLED_RESET 0x01U

static HAL_StatusTypeDef read_reg(uint8_t reg, uint8_t *value) {
    return i2c_bus_read(PCA_ADDR, reg, value, 1);
}
static HAL_StatusTypeDef write_reg(uint8_t reg, uint8_t value) {
    return i2c_bus_write(PCA_ADDR, reg, &value, 1);
}
HAL_StatusTypeDef pca9538_reset_oled(void) {
    uint8_t output, config;
    HAL_StatusTypeDef status = read_reg(OUTPUT_REG, &output);
    if (status != HAL_OK) return status;
    status = read_reg(CONFIG_REG, &config);
    if (status != HAL_OK) return status;
    // Preload HIGH before making P0 an output; preserve all other pins.
    output |= OLED_RESET;
    status = write_reg(OUTPUT_REG, output);
    if (status != HAL_OK) return status;
    status = write_reg(CONFIG_REG, (uint8_t)(config & ~OLED_RESET));
    if (status != HAL_OK) return status;
    vTaskDelay(pdMS_TO_TICKS(2));
    status = write_reg(OUTPUT_REG, (uint8_t)(output & ~OLED_RESET));
    if (status != HAL_OK) return status;
    vTaskDelay(pdMS_TO_TICKS(2));
    status = write_reg(OUTPUT_REG, output);
    if (status != HAL_OK) return status;
    vTaskDelay(pdMS_TO_TICKS(2));
    return HAL_OK;
}
