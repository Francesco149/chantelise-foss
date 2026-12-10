/* field.h — small field-scene pieces the scene update reaches every tick (names: leads; gates: src/gate.h) */
#pragma once
#include <stdint.h>

uint32_t field_tick(void);      /* FUN_00440690: 0x46dee0, 0x42d050, 0x43a990, 0x40d2e0 (recet lead: scene1_particles_tick),
                                 * then a tail jmp to 0x4405d0 (its EAX) */
uint32_t bubble_tick(void);     /* FUN_004076a0: speech-bubble timers (closes bubble 1 at 180 ticks), then 0x40b0b0 (its EAX) */
uint32_t evt_447490(void);      /* FUN_00447490: if 0x9dbe61c: 0x447400(620, 624, 628) and 0x46e4a0(600, 604, 5ec) */
uint32_t tex_free8(void);       /* FUN_0045fff0: 0x45e2a0(8) = Release every texture record of group 8 (table 0x9e0cf38..0x9e0d1b8;
                                 * recet lead 0x473c0c) */
uint32_t timer_57ce0c(void);    /* FUN_0040b0b0: 0x57ce0c counts while nonzero, wraps to 0 at 120 (bubble_tick's tail) */
uint32_t field_kind_tick(void); /* FUN_004405d0: per map kind 8 15 23 31 38 47 → 0x43f270 0x43f8d0 0x43fe70 0x4401f0 0x43fc60 0x43f620;
                                 * 0x9b273a8 = 1 if 0x9dbe5b0 > 0 (EAX = 0x9dbe5b0). Reached by field_tick's tail jmp 0x4406a4 */
uint32_t slot_reset_437690(void);   /* FUN_00437690: slot +0x10..+0x1c = 24 13 5 10, 0x46e070, (float) slot +0xc → 0x9c48f44 / f48 */
uint32_t player_set_46e4a0(uint32_t a, uint32_t b, uint32_t c);   /* FUN_0046e4a0: 3 floats (raw) → 0x9c48d90 / d98 / ee4, resets,
                                                                   * then 0x46c7d0(0x9c48b88, 0) (its EAX) */
uint32_t equip_update_46e070(void);   /* FUN_0046e070: the equipped items' flags + stat bonuses → 0x9c48efc..0x9c48f40 */
uint32_t item_bonus_469c90(int32_t id, int32_t *b);   /* FUN_00469c90: item kind 2 / 3 / 4 / 5 → b[0..3] += amount, 100 → b[1] and b[3] */
uint32_t map_warp_458c70(int32_t to, int32_t fade, int32_t nofade);   /* FUN_00458c70 */
uint32_t bubble_close(uint32_t loud);   /* FUN_00407140 */
void stones_back_46ea50(void);          /* FUN_0046ea50 */
uint32_t bubble_open(uint32_t x, uint32_t y, uint32_t unused, const char *text);   /* FUN_00407070: '<' + 3 letters = a new row; SE 372 / 370; → the last row's length */
