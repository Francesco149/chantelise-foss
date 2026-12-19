/* fieldbits.h — one-line setters and glue the bigger ports call. Names: leads. */
#pragma once
#include <stdint.h>

uint32_t loader_busy(void);                        /* FUN_0045b260: 0x9e0bb2c */
uint32_t load_scene_2(void);                       /* FUN_0045f9c0: the loader's scene 2 (leads) */
uint32_t load_scene_7(void);                       /* FUN_0045fef0 */
uint32_t title_draw(void);                         /* FUN_0045abf0: 0x47d2e0, then 0x45b270 */
void pair_9e88928_reset(void);                     /* FUN_00476d50 */
void player_overlay(int32_t v);                    /* FUN_0040adc0: shows the overlay 0x40ade0 once, as kind v */
void item_notice(int32_t item);                    /* FUN_0040b080: the "got an item" box, from tick 1 */
void value_57cde8(uint32_t v);                     /* FUN_00407760 */
void scene_8_draw(void);                           /* FUN_004788e0 */
void camera_set(void);                             /* FUN_004413c0: the view and projection transforms */
void down_notice(void);                            /* FUN_00401290: map kind 23: the first time a boss is down, notice 273 */
