/* screens.h — the fade over the frame, the frame counter, the world map's picture, two pause menu pages, the textures' release. */
#pragma once
#include <stdint.h>

void fade_over_draw(void);                           /* FUN_00459790 */
void counter_draw(void);                             /* FUN_00458320 */
void worldmap_draw(uint32_t scale);                  /* FUN_00478690: float bits */
void menu_page_1(void);                              /* FUN_00468fd0: the items, the fish on the right (lead) */
void menu_page_2(void);                              /* FUN_00468e10 */
void menu_page_3(void);                              /* FUN_00468b30: the options */
void screen_release(void);                           /* FUN_004616f0 */
