#ifndef PCA9538_H
#define PCA9538_H
#include "stm32f4xx_hal.h"

// Reset OLED via P0 of the SDK-1.1M GPIO expander.
HAL_StatusTypeDef pca9538_reset_oled(void);
#endif
