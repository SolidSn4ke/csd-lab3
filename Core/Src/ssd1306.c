#include "ssd1306.h"
#include "i2c.h"
#include "pca9538.h"
#include "font.h"
#include <string.h>
#define OLED_ADDR (0x3CU << 1)
#define OLED_TIMEOUT_MS 150U

// Byte 0 is the SSD1306 data control byte. The rest is the framebuffer.
static uint8_t frame[OLED_BUFFER_SIZE + 1U] = {0x40U};

HAL_StatusTypeDef oled_init(void) {
    HAL_StatusTypeDef status = pca9538_reset_oled();
    if (status != HAL_OK) return status;
    // SDK-1.1M manual, section 1.8; keep panel off until RAM is cleared.
    uint8_t commands[] = {0x00, 0xAE, 0x20,0x00, 0xC8, 0x40,
        0x81,0xFF, 0xA1, 0xA6, 0xA8,0x3F, 0xA4, 0xD3,0x00,
        0xD5,0xF0, 0xD9,0x22, 0xDA,0x12, 0xDB,0x20, 0x8D,0x14};
    status = HAL_I2C_Master_Transmit(&hi2c1, OLED_ADDR, commands,
                                     sizeof commands, OLED_TIMEOUT_MS);
    if (status != HAL_OK) return status;
    oled_clear();
    status = oled_update();
    if (status != HAL_OK) return status;
    uint8_t on[] = {0x00, 0xAF};
    return HAL_I2C_Master_Transmit(&hi2c1, OLED_ADDR, on, sizeof on, OLED_TIMEOUT_MS);
}

HAL_StatusTypeDef oled_update(void) {
    uint8_t window[] = {0x00, 0x21,0x00,0x7F, 0x22,0x00,0x07};
    HAL_StatusTypeDef status = HAL_I2C_Master_Transmit(&hi2c1, OLED_ADDR,
        window, sizeof window, OLED_TIMEOUT_MS);
    if (status != HAL_OK) return status;
    return HAL_I2C_Master_Transmit(&hi2c1, OLED_ADDR, frame,
                                    sizeof frame, OLED_TIMEOUT_MS);
}
void oled_fill(bool on) {
    memset(frame + 1, on ? 0xFF : 0, OLED_BUFFER_SIZE);
}
void oled_clear(void) { oled_fill(false); }
void oled_draw_pixel(int x, int y, bool on) {
    if (x < 0 || y < 0 || x >= (int)OLED_WIDTH || y >= (int)OLED_HEIGHT) return;
    unsigned index = 1U + (unsigned)y / 8U * OLED_WIDTH + (unsigned)x;
    uint8_t mask = (uint8_t)(1U << ((unsigned)y % 8U));
    if (on) frame[index] |= mask;
    else frame[index] &= (uint8_t)~mask;
}
void oled_draw_char(int x, int y, char c, unsigned scale) {
    if (scale == 0U || scale > 4U || x >= (int)OLED_WIDTH || y >= (int)OLED_HEIGHT ||
        x < -24 || y < -32) return;
    const uint8_t *glyph = font5x7_glyph(c);
    // Sixth column is spacing; overwrite background to allow redrawing.
    for (unsigned col = 0; col < 6U; ++col) {
        for (unsigned row = 0; row < 7U; ++row) {
            bool on = col < 5U && (glyph[col] & (1U << row));
            for (unsigned dx = 0; dx < scale; ++dx)
                for (unsigned dy = 0; dy < scale; ++dy)
                    oled_draw_pixel(x + (int)(col * scale + dx),
                                    y + (int)(row * scale + dy), on);
        }
    }
}
void oled_draw_string(int x, int y, const char *text, unsigned scale) {
    if (!text || scale == 0U || scale > 4U || x < -128) return;
    while (*text && x < (int)OLED_WIDTH) {
        oled_draw_char(x, y, *text++, scale);
        x += (int)(6U * scale);
    }
}
