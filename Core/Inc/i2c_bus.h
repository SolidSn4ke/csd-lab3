#ifndef I2C_BUS_H
#define I2C_BUS_H

#include "stm32f4xx_hal.h"

void i2c_bus_init(void);
/* Task context only. The mutex covers one transaction, never a device delay. */
HAL_StatusTypeDef i2c_bus_transmit(uint16_t address, uint8_t *data,
                                 uint16_t size, uint32_t timeout_ms);
HAL_StatusTypeDef i2c_bus_read(uint16_t address, uint8_t reg,
                             uint8_t *data, uint16_t size);
HAL_StatusTypeDef i2c_bus_write(uint16_t address, uint8_t reg,
                              uint8_t *data, uint16_t size);

#endif
