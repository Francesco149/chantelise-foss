/* title.h — title-scene pieces (title-flow.md) */
#pragma once
#include <stdint.h>

int32_t title_bgm_select(void);   /* FUN_0047c610 (recet lead: title_bgm_select): −1 unless 0x9e9f204 == 10 && 0x9e9f208 == 4 */
uint32_t title_menu_init(void);  /* FUN_0047c4f0: clears the title state, 0x479030, 0x4648b0, the menu rows (0 1 2 [3 6] [4] 5 by the
                                  * unlocks 0x9c5a95c / 0x9c5a95e), row offset 22 / 11 / 0 / −30 by count, 0x430740(220, 270 + it) */
uint32_t menu_hand_set(uint32_t x, uint32_t y);   /* FUN_00430740 */
uint32_t menu_reset(void);       /* FUN_00479030 */
void prologue_tick(void);        /* FUN_004678c0: the prologue's clock 0x9e6f6e8 (x10 / x40 with pad 0x20 / 0x40 held). 0x9b2741c == 1, the normal new
                                  * game: voice lines + fades to 8360; else (2, the extra prologue of a cleared game) to 5760. Then the field */
