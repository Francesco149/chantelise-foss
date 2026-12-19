/* shops.h — the window frame and the two screens drawn with it or beside it (names: leads). */
#pragma once
#include <stdint.h>

void window_frame(uint32_t x, uint32_t y, uint32_t w, uint32_t h);   /* FUN_0046b690: float bits; the middle and the inner size */
void exchange_draw(void);                            /* FUN_00430af0: what she can have made, and from what */
void map_teller_draw(void);                          /* FUN_00430e30 */
