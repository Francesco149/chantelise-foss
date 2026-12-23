/* boot.h — what WinMain calls once before the first frame (names: leads) */
#pragma once
#include <stdint.h>

void rng_seed(uint32_t seed);                 /* FUN_0045d530 */
uint32_t dbg_text_clear(void);                /* FUN_00457d00: clears the debug text grid (4800 bytes at 0x9dbf1b0); -> 0 */
void title_bits_reset(void);                  /* FUN_004584f0: a hundred bits, each somewhere and turning */
void quads_reset(void);                       /* FUN_004058b0: the queued quads' corners: z 0, rhw 1, colour 0 */
void world_reset(void);                       /* FUN_00457c40: the first globals, the two above, the title's camera */
void settings_load(void);                     /* FUN_004643f0: chante.ini */
void glyphs_reset(void);                      /* FUN_00466470: the glyph cache */
uint32_t storage_size(const char *name);      /* FUN_0042ff30 (recet lead storage_get_size): a packed file's size; 0 = not there */
void storage_open(void);                      /* FUN_0042fd70: the archive's indices */
void font_files_load(void);                   /* FUN_00466590 (recet lead slurp_file): fontdata.bin, fontidx.bin */
