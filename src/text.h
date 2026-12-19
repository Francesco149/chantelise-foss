/* text.h — the two text drawers over the glyph cache (0x466ee0). Both return the width drawn, in st0 (call them through callf). */
#pragma once
#include <stdint.h>

double text_draw(uint32_t x, uint32_t y, uint32_t text, uint32_t colour, uint32_t scale);   /* FUN_00466d00: float bits */
double text_shown(uint32_t x, uint32_t y, uint32_t text, uint32_t colour, uint32_t scale, int32_t left);   /* FUN_004676e0: the last letters fade in */
