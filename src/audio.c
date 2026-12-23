/* audio.c — FUN_0047b790, the step's audio update (src/audio.h) */
#include "audio.h"
#include "scene.h"
#include "pacer.h"
#include "x87.h"
#include "gate.h"
#include "com.h"
#include "retail_data.h"

RETAIL_GLOBAL(0x531734, int32_t, g_bgm_cur, );
RETAIL_STATIC(0x9e9f084, uint8_t, s_se_req, [289]);   /* SE requests: nonzero → played (0x47c1e0(id)) and cleared */
RETAIL_STATIC(0x9e9f1cc, int32_t, s_fade, );           /* bgm fade-out running */
RETAIL_STATIC(0x9e9f1d0, int32_t, s_fade_t, );         /* … its tick, 0..s_fade_len */
RETAIL_STATIC(0x531738, int32_t, s_fade_len, );        /* 15, reset every tick the fade is off */
RETAIL_STATIC(0x9b276a0, int32_t, s_fade_hold, );      /* nonzero: the fade stays on at its end */
RETAIL_STATIC(0x53173c, int32_t, s_bgm_faded, );       /* 1 once a fade-out ended; 0 when a bgm starts */
RETAIL_STATIC(0x9e9f1b4, void *, s_audiopath, );       /* COM object: vtbl +0x14 (volume in 1/100 dB, 0) — lead: IDirectMusicAudioPath8::SetVolume */
RETAIL_STATIC(0x9c5a94c, int32_t, s_music_vol, );      /* options MUSIC 0..9 (title-flow.md) */
RETAIL_STATIC(0x9b275fc, int32_t, s_bgm_wma, );        /* nonzero: bgm = DirectShow .wma files (0x40b6d0), else 0x47b5e0(id, 0) */
RETAIL_STATIC(0x530da0, float, s_vol_target, );
RETAIL_STATIC(0x530da4, float, s_vol, );
RETAIL_STATIC(0x9e9f1c8, int32_t, s_audio_ticks, );
RETAIL_STATIC(0x9b2728c, int32_t, s_event, );          /* scene.c: the event flag */
RETAIL_STATIC(0x52a290, int32_t, s_ev_bgm_a, );        /* the event's bgm selectors (lead) */
RETAIL_STATIC(0x52a294, int32_t, s_ev_bgm_b, );
RETAIL_STATIC(0x9c5b01c, int32_t, s_map_kind, [1742 * 64]);   /* per map, stride 6968 bytes: the map's kind (bgm group); of the 64 only 50 fit before the next block */
RETAIL_STATIC(0x9b27394, int32_t, s_stage_phase, );    /* lead: the stage script's phase (39: the final battle) */
RETAIL_STATIC(0x9b27398, int32_t, s_stage_t, );        /* lead: … its tick */
RETAIL_STATIC(0x9b273e8, int32_t, s_game_over, );
RETAIL_STATIC(0x9b273f4, int32_t, s_treasure, );
RETAIL_STATIC(0x9c48ed0, int32_t, s_player_state, );   /* 15..18: fishing (bgm "turi") */
RETAIL_STATIC(0x9b272b0, int32_t, s_9b272b0, );
RETAIL_STATIC(0x580150, int32_t, s_actor_dw, [128 * 712]);   /* 128 actors, stride 0xb20: +0 kind, +4 state */
RETAIL_STATIC(0x9e9f1fc, int32_t, s_title_idle, );
RETAIL_STATIC(0x5319b0, const char, s_fmt_f, [3]) = "%f";
RETAIL_STATIC(0x4df5c4, const char, s_fmt_d, [3]) = "%d";
RETAIL_STATIC(0x5319a0, const char, s_bgm_title, [14]) = "bgm/title.wma";
RETAIL_STATIC(0x531970, const char, s_bgm_town, [13]) = "bgm/town.wma";
RETAIL_STATIC(0x531940, const char, s_bgm_shop, [13]) = "bgm/shop.wma";
RETAIL_STATIC(0x531930, const char, s_bgm_map01, [14]) = "bgm/map01.wma";
RETAIL_STATIC(0x53191c, const char, s_bgm_treasure, [17]) = "bgm/treasure.wma";
RETAIL_STATIC(0x531960, const char, s_bgm_stage1, [15]) = "bgm/stage1.wma";
RETAIL_STATIC(0x531950, const char, s_bgm_iseki, [14]) = "bgm/iseki.wma";
RETAIL_STATIC(0x531980, const char, s_bgm_boss, [13]) = "bgm/boss.wma";
RETAIL_STATIC(0x5318fc, const char, s_bgm_turi, [13]) = "bgm/turi.wma";
RETAIL_STATIC(0x53190c, const char, s_bgm_over, [13]) = "bgm/over.wma";
RETAIL_STATIC(0x531990, const char, s_bgm_night, [14]) = "bgm/night.wma";

static uint32_t unbound_call(uint32_t site, uint32_t callee, int n, const uint32_t *a) { (void)site; (void)callee; (void)n; (void)a; return 0; }
static char s_host_buf[256];
static char *host_buf(void) { return s_host_buf; }
audio_calls g_audio_calls = { unbound_call, host_buf };   /* host builds: no retail behind it (tools/rhost binds the gates) */

static uint32_t rc(uint32_t site, uint32_t callee) { return g_audio_calls.call(site, callee, 0, 0); }
static void rc1(uint32_t site, uint32_t callee, uint32_t a0) { g_audio_calls.call(site, callee, 1, &a0); }
static void rc2(uint32_t site, uint32_t callee, uint32_t a0, uint32_t a1)
{
    uint32_t a[2] = { a0, a1 };
    g_audio_calls.call(site, callee, 2, a);
}
#define A(p) ((uint32_t)(uintptr_t)(p))
#define BGM_PLAY_ID 0x47b5e0u    /* (id, 0): DirectMusic bgm; −2 = stop */
#define BGM_VOL_APPLY 0x47b720u  /* pushes s_vol to the device */
/* float constants (retail's .rdata bytes) */
#define K_VOLSTEP 0x1.1df46ap-3f   /* 0x4d5b64 0.13962634: 8° in radians */
#define K_HALFPI 0x1.921fb6p+0f    /* 0x4d5334 */
#define K_9600 9600.0f             /* 0x4d5b60 */
#define K_0_8 0x1.99999ap-1f       /* 0x4d5434 */
#define K_0_02 0x1.47ae14p-6f      /* 0x4d5510 */
#define K_0_03 0x1.eb851ep-6f      /* 0x4d54dc */
#define K_IDLE 0x1.b4e81cp-10f     /* 0x4d5b68 1/600 */

static int32_t ftol(long double x) { return (int32_t)(int64_t)x; }   /* __ftol: fistp qword under a chop CW, low dword */

/* the bgm a map plays (0x47bbe9..0x47bd43): −1 = keep; *skip_event = the path that skips the event override */
static int32_t map_bgm(int32_t kind, int *skip_event)
{
    *skip_event = 0;
    switch (kind) {
    case 0:
        if (((const uint8_t *)g_save_slot_dw)[(uint32_t)g_slot * 17068u + 0x37beu] != 0)
            return s_stage_t <= 1 ? -1 : 1;
        if (s_stage_t <= 2) return -1;
        if (s_event != 0) return -1;
        *skip_event = 1;
        return 1;
    case 1: case 2: case 3: case 43: case 44: case 45: return 5;
    case 9: case 16: case 24: case 32: return 7;
    case 10: case 11: return 11;
    case 12: case 13: case 14: case 15: return 12;
    case 18: case 19: case 20: return 13;
    case 21: case 22: case 23: return 14;
    case 26: case 27: case 28: return 15;
    case 29: case 30: case 31: return 16;
    case 33: return s_stage_phase >= 0 ? 24 : -1;
    case 34: case 35: case 36: return 17;
    case 37: case 41: return 18;
    case 38: return 19;
    case 39: {
        int32_t ph = s_stage_phase;
        if (ph < 9 || ph == 27) return 19;
        if (ph == 9) return s_stage_t < 480 ? 19 : -1;
        if (ph == 10) return s_stage_t <= 140 ? 20 : 26;
        return -1;
    }
    case 40: return s_stage_t <= 360 ? 15 : 26;
    case 42: return 1;
    default: return 6;
    }
}

/* an event's bgm override (0x47bd4f..0x47be6f): by the selectors a / b, else v unchanged */
static int32_t event_bgm(int32_t v)
{
    int32_t a = s_ev_bgm_a, b = s_ev_bgm_b;
    switch (a) {
    case 1: if (b == 3 || b == 5) return 2; if (b == 4 || b == 6) return 1; break;
    case 2: if (b == 3) return a; if (b == 1) return 25; if (b == 2) return 1; break;
    case 3: if (b == 4) return 2; if (b == 1) return 24; break;
    case 4: if (b == 5) return 2; if (b == 3) return 1; if (b == 4) return 25; if (b == 1) return 23; if (b == 2) return 24; break;
    case 5: if (b == 3) return 23; break;
    case 8: if (b == 1 || b == 2 || b == 3) return 22; break;
    }
    return v;
}

/* LABEL_171: start bgm v unless it plays already or 0x458870 says no */
static uint32_t bgm_request(int32_t v)
{
    if (g_bgm_cur == v) return 0;
    if (rc(0x47bf69, 0x458870u) != 0) return 0;
    if (v == -1) {
        g_bgm_cur = -1;
        s_bgm_faded = 0;
        return 0;
    }
    if (s_bgm_wma == 0) {
        rc2(0x47c0ea, BGM_PLAY_ID, (uint32_t)v, 0);
        s_bgm_faded = 0;
        return 0;
    }
    g_bgm_cur = v;
    const char *f;
    uint32_t site;
    switch (v) {
    case 0: f = s_bgm_title; site = 0x47bfae; break;
    case 1: f = s_bgm_town; site = 0x47c005; break;
    case 2: f = s_bgm_shop; site = 0x47c05c; break;
    case 3: f = s_bgm_map01; site = 0x47c079; break;
    case 4: f = s_bgm_treasure; site = 0x47c096; break;
    case 5: f = s_bgm_stage1; site = 0x47c022; break;
    case 6: f = s_bgm_iseki; site = 0x47c03f; break;
    case 7: f = s_bgm_boss; site = 0x47bfe8; break;
    case 8: f = s_bgm_turi; site = 0x47c0d0; break;
    case 9: f = s_bgm_over; site = 0x47c0b3; break;
    case 24: f = s_bgm_night; site = 0x47bfcb; break;
    default: s_bgm_faded = 0; return 0;
    }
    rc1(site, 0x40b6d0u, A(f));   /* the .wma bgm (DirectShow) */
    s_bgm_faded = 0;
    return 0;
}

uint32_t audio_update(void)
{
    for (int i = 0; i != 289; i++)
        if (s_se_req[i] != 0) { s_se_req[i] = 0; rc1(0x47b7ac, 0x47c1e0u, (uint32_t)i); }
    if (s_fade != 0) {   /* bgm fade-out: volume = cos(t·π/2 / len)·cos((9 − MUSIC)·8°)·9600 − 9600 */
        int32_t len = s_fade_len, t = ++s_fade_t;
        if (t >= len) s_fade_t = t = len;
        long double m = x87_fcos((long double)(9 - s_music_vol) * K_VOLSTEP);
        long double c = x87_fcos((long double)s_fade_t * K_HALFPI / (long double)len);
        int32_t db = ftol(c * m * K_9600 - K_9600);
        if (s_bgm_wma != 0) db = ftol((m * K_9600 - K_9600) * K_0_8);
        if (t >= len) {
            if (s_fade_hold == 0) s_fade = 0;
            s_bgm_faded = 1;
        }
        void *o = s_audiopath;
#ifdef __i386__
        typedef int32_t (__attribute__((stdcall)) *set_volume_fn)(void *, int32_t, uint32_t);
#else
        typedef int32_t (*set_volume_fn)(void *, int32_t, uint32_t);   /* host builds: never reached (no device) */
#endif
        uint32_t r = (uint32_t)(*(set_volume_fn *)(*(uintptr_t *)o + 0x14))(o, db, 0);
        if (s_fade == 0) s_fade_t = 0;
        return r;
    }
    int32_t scene = g_scene;
    int32_t v = -1;
    s_fade_len = 15;
    s_vol_target = 1.0f;
    int ramp = 1;
    if (scene == 1) {
        if (s_event != 0 && s_ev_bgm_b == 0) s_vol_target = 0.0f;
        if (s_map_kind[(uint32_t)g_map * 1742u] == 39 && s_stage_phase == 9 && s_stage_t > 480) {
            long double x = 1.0f - (long double)(s_stage_t - 480) * K_0_02;
            s_vol_target = (float)x;
            if (!(x >= 0.0f)) s_vol_target = 0.0f;
        }
    } else if (scene == 0) ramp = 0;
    else if (scene == 10) s_vol_target = 0.75f;
    if (ramp) {   /* the volume ramps to the target: −0.03 a tick down (below 0.5: bgm stopped), +1 up */
        int down = 0;
        if (s_vol > s_vol_target) {
            long double x = (long double)s_vol - K_0_03;
            down = 1;
            s_vol = (float)x;
            if (!(x >= s_vol_target)) s_vol = s_vol_target;
            if (!(s_vol >= 0.5f)) {
                if (s_bgm_wma != 0) return rc(0x47b9b6, 0x40b550u);   /* movie / wma release (recet lead) */
                rc2(0x47b9c8, BGM_PLAY_ID, (uint32_t)-2, 0);
                return 0;
            }
        }
        if (!(s_vol >= s_vol_target)) {
            long double x = (long double)s_vol + 1.0f;
            s_vol = (float)x;
            if (x > s_vol_target) s_vol = s_vol_target;
            rc(0x47ba1c, BGM_VOL_APPLY);
        } else if (down) rc(0x47ba1c, BGM_VOL_APPLY);
    }
    /* the debug rows 14..16 */
    char *b = g_audio_calls.buf();
    double d = s_vol_target;
    uint32_t a[4];
    s_audio_ticks++;
    a[0] = A(b); a[1] = A(s_fmt_f); __builtin_memcpy(&a[2], &d, 8);
    g_audio_calls.call(0x47ba42, 0x4c238fu, 4, a);
    dbg_text_put(0, 14, b);
    d = s_vol;
    a[0] = A(b); a[1] = A(s_fmt_f); __builtin_memcpy(&a[2], &d, 8);
    g_audio_calls.call(0x47ba6a, 0x4c238fu, 4, a);
    dbg_text_put(0, 15, b);
    a[0] = A(b); a[1] = A(s_fmt_d); a[2] = (uint32_t)s_audio_ticks;
    g_audio_calls.call(0x47ba8d, 0x4c238fu, 3, a);
    dbg_text_put(0, 16, b);
    if (g_scene == 9) return 0;
    if (scene == 0) {   /* title: full volume + the title bgm until the idle movie; fade out from 3900 */
        int32_t idle = s_title_idle;
        if (idle <= 3958) {
            if (idle <= 3900) {
                s_vol = 1.0f;
                rc(0x47bb2a, BGM_VOL_APPLY);
                int32_t r = (int32_t)rc(0x47bb2f, 0x47c610u);   /* title bgm select (recet lead) */
                v = r != -1 ? r : 0;
            } else {
                long double x = 1.0f - (long double)(idle - 3900) * K_IDLE;
                s_vol = (float)x;
                if (!(x >= 0.0f)) s_vol = 0.0f;
                rc(0x47bb16, BGM_VOL_APPLY);
            }
            return bgm_request(v);
        }
        if (idle == 3959) return bgm_request(-2);
        return 0;
    }
    switch (scene) {
    case 10: return bgm_request(24);
    case 11: return bgm_request(22);
    case 8: return bgm_request(3);
    case 6: return bgm_request(2);
    case 3: return bgm_request(rc(0x47bb83, 0x41b0a0u) != 0 ? 20 : 21);
    }
    if (s_game_over > 0) return bgm_request(9);
    if (s_treasure > 0) return bgm_request(4);
    int32_t ps = s_player_state;
    int32_t kind = s_map_kind[(uint32_t)g_map * 1742u];
    if (ps == 15 || ps == 16 || ps == 17 || ps == 18) v = 8;
    else {
        int skip_event;
        v = map_bgm(kind, &skip_event);
        if (!skip_event && s_event != 0) v = event_bgm(v);
    }
    kind = s_map_kind[(uint32_t)g_map * 1742u];
    if (kind == 8 || kind == 15 || kind == 23 || kind == 31 || kind == 47) {   /* boss maps: a boss alive → boss bgm */
        int st = s_9b272b0 != 0;
        for (int i = 0; i < 128; i++) {
            int32_t k = s_actor_dw[712 * i], s = s_actor_dw[712 * i + 1];
            if ((k == 29 || k == 4 || k == 34 || k == 35 || k == 47) && s != 0) st = s == 2 ? 2 : 1;
        }
        if (st == 1) v = 7;
        else if (st == 2) v = -1;
    }
    return bgm_request(v);
}

/* FUN_0047b720: the bgm volume from options MUSIC (0 → −10000 = silence), × the ramp s_vol; EAX = SetVolume's HRESULT */
uint32_t audio_set_volume(void)
{
#ifdef __i386__
    typedef int32_t (__attribute__((stdcall)) *set_volume_fn)(void *, int32_t, uint32_t);
#else
    typedef int32_t (*set_volume_fn)(void *, int32_t, uint32_t);
#endif
    int32_t v = s_music_vol, db = -10000;
    if (v != 0) db = ftol(x87_fcos((long double)(9 - v) * K_VOLSTEP) * (long double)s_vol * K_9600 - K_9600);
    void *o = s_audiopath;
    return (uint32_t)(*(set_volume_fn *)(*(uintptr_t *)o + 0x14))(o, db, 0);
}

RETAIL_STATIC(0x9e9f1a8, int32_t, s_dm_on, );          /* DirectMusic is up */
RETAIL_STATIC(0x9e9f1ac, void *, s_dm_perf, );         /* lead IDirectMusicPerformance8: +0x14 Stop, +0xb4 PlaySegmentEx */
RETAIL_STATIC(0x9e9f018, uint32_t, s_bgm_seg, [27]);   /* per id: the segment */
RETAIL_STATIC(0x9e9eb28, void *, s_bgm_state, [27]);   /* per id: the playing state (released before a restart) */
#define IID_SEGSTATE 0x4d5b84u

/* FUN_0047b5e0: the new state's QueryInterface gets the slot's VALUE as its out pointer (retail pushes [slot], not slot: 0 after the
 * release above), so the slot never holds the state. EAX above AL is dead. */
uint32_t bgm_play(int32_t id)
{
    if (s_dm_on == 0) return 0;
    char *b = g_gate.buf(0x47b5e0u);   /* [0] the new state, +4 the 256-byte string */
    if (id == -2) {
        gc3(0x47b60d, 0x4c238fu, (uint32_t)(uintptr_t)(b + 4), (uint32_t)(uintptr_t)s_fmt_d, (uint32_t)g_bgm_cur);
        COM_FN(com_fn5, s_dm_perf, 0x14)(s_dm_perf, 0, 0, 0, 0);
        return 0;
    }
    if (g_bgm_cur == id) return 0;
    uint32_t seg = s_bgm_seg[id];
    uint32_t *st = (uint32_t *)(void *)b;
    g_bgm_cur = id;
    *st = 0;
    if (seg == 0) return 0;
    if (s_bgm_state[id] != 0) {
        com_release(s_bgm_state[id]);
        s_bgm_state[id] = 0;
    }
    gc0(0x47b678, 0x47b720u);
    if ((int32_t)COM_FN(com_fn10, s_dm_perf, 0xb4)(s_dm_perf, s_bgm_seg[id], 0, 0, 0, 0, 0, (uint32_t)(uintptr_t)st, 0,
                                                   (uint32_t)(uintptr_t)s_audiopath) < 0) return 0;
    void *o = (void *)(uintptr_t)*st;
    COM_FN(com_fn3, o, 0)(o, IID_SEGSTATE, (uint32_t)(uintptr_t)s_bgm_state[id]);
    o = (void *)(uintptr_t)*st;
    if (o != 0) com_release(o);
    return 1;
}

/* 289 SEs, the index = the segment / state tables' row */
typedef struct se_def { int32_t id, voice; } se_def;       /* voice != 0: the voice path / volume; a voice also stops every other of its group */
RETAIL_STATIC(0x530da8, const se_def, s_se_def, [289]);
RETAIL_STATIC(0x9e9eb94, uint32_t, s_se_seg, [289]);
RETAIL_STATIC(0x9e9e6a4, void *, s_se_state, [289]);
RETAIL_STATIC(0x9e9f1b8, void *, s_path_se, );             /* audio paths, as s_audiopath */
RETAIL_STATIC(0x9e9f1bc, void *, s_path_voice, );
RETAIL_STATIC(0x9c5a948, int32_t, s_se_vol, );             /* options 0..9 */
RETAIL_STATIC(0x9c5a950, int32_t, s_voice_vol, );

/* FUN_0047b6e0: request the SE with this id for the next audio update; AL 1 (EAX above is dead) */
uint32_t se_request(int32_t id)
{
    for (int i = 0; i < 289; i++)
        if (s_se_def[i].id == id) { s_se_req[i] = 1; break; }
    return 1;
}

/* FUN_0047b710 */
uint32_t se_request_thunk(int32_t id) { return gc1(0x47b715, 0x47b6e0u, (uint32_t)id); }

/* FUN_0047c1e0(row): AL 1 = started. The new state's QueryInterface gets the slot's value, as in bgm_play */
uint32_t se_play(int32_t i)
{
    if (s_se_seg[i] == 0) return 0;
    int32_t voice = s_se_def[i].voice;
    if (voice != 0)
        for (int k = 0; k < 289; k++)
            if (s_se_def[k].voice == voice) COM_FN(com_fn5, s_dm_perf, 0x14)(s_dm_perf, s_se_seg[k], 0, 0, 0);
    uint32_t *st = (uint32_t *)(void *)g_gate.buf(0x47c1e0u);   /* retail reuses its argument slot for the new state */
    *st = 0;
    void *path = voice != 0 ? s_path_voice : s_path_se;
    int32_t v = voice != 0 ? s_voice_vol : s_se_vol;
    int32_t db = -10000;
    if (v != 0) db = ftol(x87_fcos((long double)(9 - v) * K_VOLSTEP) * K_9600 - K_9600);
    COM_FN(com_fn3, path, 0x14)(path, (uint32_t)db, 0);
    COM_FN(com_fn5, s_dm_perf, 0x14)(s_dm_perf, s_se_seg[i], 0, 0, 0);
    if (s_se_state[i] != 0) {
        com_release(s_se_state[i]);
        s_se_state[i] = 0;
    }
    path = voice != 0 ? s_path_voice : s_path_se;
    if ((int32_t)COM_FN(com_fn10, s_dm_perf, 0xb4)(s_dm_perf, s_se_seg[i], 0, 0, 0x80, 0, 0, (uint32_t)(uintptr_t)st, 0,
                                                   (uint32_t)(uintptr_t)path) < 0) return 0;
    void *o = (void *)(uintptr_t)*st;
    COM_FN(com_fn3, o, 0)(o, IID_SEGSTATE, (uint32_t)(uintptr_t)s_se_state[i]);
    o = (void *)(uintptr_t)*st;
    if (o != 0) com_release(o);
    return 1;
}
