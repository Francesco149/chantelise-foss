/* screens.h — the fade over the frame, the frame counter, the world map's picture, the pause menu pages' ticks, the textures' release. */
#pragma once
#include <stdint.h>

void fade_over_draw(void);                           /* FUN_00459790 */
void counter_draw(void);                             /* FUN_00458320 */
void worldmap_draw(uint32_t scale);                  /* FUN_00478690: float bits */
void item_page_tick(void);                           /* FUN_00468fd0: the items, the fish on the right */
void magic_page_tick(void);                          /* FUN_00468e10: the spells */
void options_page_tick(void);                        /* FUN_00468b30: the options */
void screen_release(void);                           /* FUN_004616f0 */
