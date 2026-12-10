/* audio.h — the step's audio update (FUN_0047b790): SE requests, the bgm fade-out, the bgm volume ramp, the per-scene bgm
 * pick. Names are leads unless docs/findings confirm them. */
#pragma once
#include <stdint.h>

extern int32_t g_bgm_cur;   /* 0x531734: the bgm id playing (−1 none; the scene update resets it when a movie is skipped) */

/* unported retail code: every call site at depth 0x110 + its arguments (sub esp,104h; push ebx / esi / edi), but the third
 * sprintf (0x47ba8d: depth 0x138, 3 arguments → 0x12c); site = the call's VA, callee its target, a = the cdecl arguments. */
typedef struct audio_calls {
    uint32_t (*call)(uint32_t site, uint32_t callee, int n, const uint32_t *a);
    char *(*buf)(void);     /* the 256-byte local buffer (retail's frame, entry − 0x100, under rhost) */
} audio_calls;
extern audio_calls g_audio_calls;

uint32_t audio_update(void);   /* FUN_0047b790 (its EAX is dead: the step tail-jumps here, the pacer's loop drops it) */
uint32_t bgm_play(int32_t id);     /* FUN_0047b5e0: DirectMusic bgm id (−2: stop); AL 1 = started (nothing if it is g_bgm_cur) */
uint32_t audio_set_volume(void);   /* FUN_0047b720: SetVolume(cos((9 − MUSIC)·8°)·s_vol·9600 − 9600, or −10000 at MUSIC 0) */
uint32_t se_request(int32_t id);         /* FUN_0047b6e0 */
uint32_t se_request_thunk(int32_t id);   /* FUN_0047b710: the same, by a call */
uint32_t se_play(int32_t row);           /* FUN_0047c1e0: the audio update's per-request start */
