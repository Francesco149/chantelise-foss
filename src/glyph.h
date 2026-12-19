/* glyph.h — the glyph cache: 200 records of 28 bytes at 0x9e6e038, their textures at 0x9e6d824. A record: +0 width, +4 advance,
 * +0xc texture number, +0x10 the letter's bytes, +0x14 in use, +0x18 its age. */
#pragma once
#include <stdint.h>

uint32_t glyph_get(uint32_t letter);                 /* FUN_00466ee0: the record of the letter at that address, 0: none */
uint32_t glyph_tga(uint32_t rec, int32_t h, int32_t ascent, int32_t row, int32_t rows, int32_t top, int32_t w, uint32_t bits, uint32_t i);   /* FUN_00467330 */
