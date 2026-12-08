/* fade.h — the screen fade: a 10 × 10 grid of cells (A: 0x9dc0470, B: 0x9dc0920, 12 bytes each) and its phase / counter.
 * By use (scene.c): the warp waits on fade_done, changes the map, then calls fade_open; the event end / title return too.
 * Names: by that use (Recettear leads: 0x458790 = recet fade_phase_out_start, 0x458680 = player_ctrl_worldmap_exit_arm). */
#pragma once
#include <stdint.h>

typedef struct fade_cell { float x, y, z; } fade_cell;
extern int32_t g_fade_count;    /* 0x9b27430 */
extern int32_t g_fade_phase;    /* 0x9b27434: 0 idle, 1 closing (holds at len + 1), −1 opening (back to 0 past len) */
extern int32_t g_fade_kind;     /* 0x9b27438: 2 = done at count 31 (else at len) */
extern int32_t g_fade_len;      /* 0x52a148 (retail .data: 170) */

int32_t fade_tick(void);                    /* FUN_00458630 */
int32_t fade_done(void);                    /* FUN_00458830: 1 once a close has reached its end */
int32_t fade_close(int32_t kind, int32_t len);   /* FUN_00458680 (cdecl) → 1200 (EAX: the byte offset past the grid) */
int32_t fade_open(int32_t kind, int32_t len);    /* FUN_00458790 (cdecl) → 1200 */
