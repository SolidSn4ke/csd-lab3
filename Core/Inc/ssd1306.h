#ifndef SSD1306_H
#define SSD1306_H
#include "stm32f4xx_hal.h"
#include <stdbool.h>
#define OLED_WIDTH 128U
#define OLED_HEIGHT 64U
#define OLED_BUFFER_SIZE (OLED_WIDTH * OLED_HEIGHT / 8U)
HAL_StatusTypeDef oled_init(void);
HAL_StatusTypeDef oled_update(void);
void oled_fill(bool on);
void oled_clear(void);
void oled_draw_pixel(int x, int y, bool on);
void oled_draw_char(int x, int y, char c, unsigned scale);
void oled_draw_string(int x, int y, const char *text, unsigned scale);
#endif
