/* smallbits.h — small shared parts: the quad batch's flush, render states, the render target, number popups, the world map's shuffle. */
#pragma once
#include <stdint.h>

void quad_flush(void);                               /* FUN_00405e00 */
uint32_t text_at(uint32_t x, uint32_t y, uint32_t text, uint32_t r, uint32_t g, uint32_t b);   /* FUN_004060d0: x, y = float bits */
void font_size(void);                                /* FUN_004063d0 */
void target_back(void);                              /* FUN_00406880 */
void target_take(void);                              /* FUN_004068d0 */
uint32_t pair_listed(uint32_t a, uint32_t b);        /* FUN_0042a1d0 */
void arrow_draw(void);                               /* FUN_004307f0 */
void priest_setup(void);                             /* FUN_00430df0: sets up the priest's screen */
void coins_drop(uint32_t a, uint32_t b, uint32_t c, uint32_t d, int32_t n);      /* FUN_004467c0: drops coins of 100, 50 and 10 */
void popup_add(uint32_t a, uint32_t b, uint32_t c, uint32_t d, uint32_t kind);   /* FUN_004469b0 */
void partner_hit(uint32_t actor);                    /* FUN_004473a0 */
uint32_t drops_allowed(void);                        /* FUN_0044b770: whether things on this map drop anything */
void table_9e0cf38_clear(void);                      /* FUN_0045e190 */
void pause_wash(void);                               /* FUN_00459960 */
uint32_t screen_textures(void);                      /* FUN_00464ec0 */
uint32_t worldmap_shuffle(void);                     /* FUN_00477430 */
uint32_t floor_next_map(void);                       /* FUN_00477510: the map number of the dungeon's next floor */
void slot_336c_clear(void);                          /* FUN_00479060 */
void ask_draw(void);                                 /* FUN_00479a40: the yes / no box */
uint32_t value_5319d4(uint32_t v);                   /* FUN_0047c640 */
void draw_states(void);                              /* FUN_0047d2e0 */
void leave_menu_draw(void);                          /* FUN_0047e040 */
