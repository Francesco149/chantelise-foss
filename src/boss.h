/* boss.h — the boss maps' "boss down" ticks (field_kind_tick's per-kind callees): once 0x9dbe5b0 > 0 they count it, fade the
 * light, orbit the camera, announce the new equip / stone slot, start the chapter's end event and leave to the world map.
 * Names: leads (map kinds: audio.c; which boss: docs/game/bosses.md). All return nothing (EAX dead). */
#pragma once
#include <stdint.h>

void boss_end_43f270(void);   /* FUN_0043f270: kind 8 */
void boss_end_43f8d0(void);   /* FUN_0043f8d0: kind 15 */
void boss_end_43fe70(void);   /* FUN_0043fe70: kind 23 */
void boss_end_4401f0(void);   /* FUN_004401f0: kind 31 */
void boss_end_43fc60(void);   /* FUN_0043fc60: kind 38 (on to the next map) */
void boss_end_43f620(void);   /* FUN_0043f620: kind 47 (→ the map of kind 42) */

uint32_t cam_shake_446a90(uint32_t a, uint32_t b, uint32_t c, uint32_t d);   /* FUN_00446a90: lead: a shake request; → d */
uint32_t crossfade_start(void);                          /* FUN_00458e20: 0x9dc100c = 1 unless 0x9b277b8 == 1; → 1 */
uint32_t bubble_set_407750(uint32_t f);               /* FUN_00407750: 0x4df4c0 = f (raw float); → f */
uint32_t bubble_set_407730(uint32_t a, uint32_t b);   /* FUN_00407730: 0x57cde0 / 0x57cde4; → a */
int32_t map_by_kind(int32_t kind);                    /* FUN_00468770: the first map of the kind (0x9b273b0 maps; their count if none) */
