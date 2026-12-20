/* hostbits.h — text through D3DX's font, a movie or a .wma begun, the launcher's about box, the maker of the glyph files (names: leads).
 * Checked by rhost's --probe with stand-ins for the system's calls */
#pragma once
#include <stdint.h>

uint32_t text_drawn(uint32_t self, uint32_t text, uint32_t x, uint32_t y, uint32_t color, uint32_t width);   /* FUN_00405fc0: width 0: as wide as it is; -> its width */
uint32_t movie_begin(uint32_t name);        /* FUN_0040b3b0: -> 1 it plays */
uint32_t wma_begin(uint32_t name);          /* FUN_0040b6d0 */
uint32_t about_box(uint32_t dlg, uint32_t msg, uint32_t w, uint32_t l);   /* FUN_00405650: its window procedure */
void glyph_files(void);                     /* FUN_00466670: fontdata.bin, fontidx.bin: every glyph with a halo */
