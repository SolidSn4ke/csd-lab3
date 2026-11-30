#ifndef FONT_H
#define FONT_H
#include <stdint.h>
// Five vertical columns, bits 0..6 = rows. Unsupported characters -> '?'.
const uint8_t *font5x7_glyph(char c);
#endif
