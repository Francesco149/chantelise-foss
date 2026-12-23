/* scene.h — the per-step scene update (FUN_00459170: input edges, the debug cell editor, map / title / pause requests, the
 * scene dispatcher). Findings: docs/findings/title-flow.md (scene values, input edges), field-state.md (field sub-flags),
 * map-exits.md (warp), dialogue.md (event flag). Names on the globals are leads unless those docs confirm them. */
#pragma once
#include <stdint.h>

/* one pad record, 10-byte stride from 0x9e6d7f8 (2 records): game code tests the dword at +4 = edge | autorepeat << 16 */
typedef struct pad_rec {
    uint16_t held, prev, edge, rpt, timer;
} pad_rec;
extern pad_rec g_pad[2];             /* 0x9e6d7f8 */

extern int32_t g_scene;              /* 0x9b27284: 0 title, 1 field, 10 prologue … (title-flow.md) */
extern int32_t g_slot;               /* 0x9b272ac: save slot in use */
extern int32_t g_map;                /* 0x9b272dc */
extern uint32_t g_save_slot_dw[];    /* 0x9c3c368: the save-slot structs, 17068 bytes (4267 dwords) each; +8 = play ticks */

/* unported retail code: every call site of FUN_00459170 runs at depth 0xc (push ebx / esi / edi; arguments pushed below
 * that), so one gate serves them all: site = the call's VA, callee = its target, a[0..n) = the cdecl arguments. */
typedef struct scene_calls {
    uint32_t (*call)(uint32_t site, uint32_t callee, int n, const uint32_t *a);
} scene_calls;
extern scene_calls g_scene_calls;

int scene_update(void);
int32_t scene_busy(void);            /* FUN_00458870: the loader busy flag 0x9dc0fdc */
int32_t scene_timers(void);          /* FUN_00458e80: EAX = s_pause after its +1 (before the clamp / wrap), or s_pause if ≤ 0 */              /* FUN_00459170: → 1 */
void pause_request(void);            /* FUN_00458f20: the status button */
int32_t pause_begin(void);           /* FUN_00458f00: the pause counter = hold = 1; → 1 */
void pause_release(void);            /* FUN_00458f10: hold off (the counter runs out) */
int32_t after_image(int32_t n);      /* FUN_00458e40: starts the after-image, the counter 0x9dc1010, for n ticks (not while 0x9b277b8 is 1 or paused); -> n, or 1 if refused */
