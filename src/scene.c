/* scene.c — FUN_00459170, the step's scene update (src/scene.h) */
#include "scene.h"
#include "pacer.h"
#include "audio.h"
#include "gate.h"
#include "retail_data.h"

RETAIL_GLOBAL(0x9e6d7f8, pad_rec, g_pad, [2]);
RETAIL_GLOBAL(0x9b27284, int32_t, g_scene, );
RETAIL_GLOBAL(0x9b272ac, int32_t, g_slot, );
RETAIL_GLOBAL(0x9b272dc, int32_t, g_map, );
RETAIL_GLOBAL(0x9c3c368, uint32_t, g_save_slot_dw, [3 * 4267]);
/* the field's sub-flags (field-state.md): 1 = running, the handler returns 1 when done */
RETAIL_STATIC(0x9b2728c, int32_t, s_event, );        /* event script / dialogue (dialogue.md) */
RETAIL_STATIC(0x9b27290, int32_t, s_shop, );         /* shop / save menu */
RETAIL_STATIC(0x9b27294, int32_t, s_menu_b, );       /* a small menu */
RETAIL_STATIC(0x9b27298, int32_t, s_priest_menu, );  /* the priest's screen over the field; it costs maximum HP */
RETAIL_STATIC(0x9b2729c, int32_t, s_menu_d, );       /* unknown */
RETAIL_STATIC(0x9b273ac, int32_t, s_scene_ticks, );  /* +1 per dispatched tick */
RETAIL_STATIC(0x9dc0fdc, int32_t, s_hold, );         /* nonzero: only 0x458e80 runs (map-exits.md: no map change then) */
RETAIL_STATIC(0x9dc0fe0, int32_t, s_loaded, );       /* a scene or map loader ran since the last full tick; cleared every tick */
RETAIL_STATIC(0x9dc0fcc, int32_t, s_dbg_edit, );     /* debug cell editor on: pad bits move a 16 × 128 cursor */
RETAIL_STATIC(0x9dc0fd4, int32_t, s_dbg_x, );
RETAIL_STATIC(0x9dc0fd8, int32_t, s_dbg_y, );
RETAIL_STATIC(0x9dc102c, int32_t, s_restart, );      /* > 0: counts; at 2 the map restarts (0x458c70(map, 0, 0)) */
RETAIL_STATIC(0x9dc1014, int32_t, s_pause, );        /* 3: leave to scene 2 / 9; nonzero: only the pause nav (scene 9) */
RETAIL_STATIC(0x9dc101c, int32_t, s_pause_to2, );
RETAIL_STATIC(0x9dc1028, int32_t, s_to_title, );     /* back to the title once the fade is done */
RETAIL_STATIC(0x9dc0fec, int32_t, s_warp, );         /* map-exits.md: warp request */
RETAIL_STATIC(0x9dc0ff0, int32_t, s_warp_to, );
RETAIL_STATIC(0x9dc0ff4, int32_t, s_warp_fade, );
RETAIL_STATIC(0x9dc0ff8, int32_t, s_warp_nofade, );
RETAIL_STATIC(0x9dc1000, int32_t, s_event_fade, );   /* 1: the event's end fades (by s_event_end ∈ {1, 4}) */
RETAIL_STATIC(0x9dc0ffc, int32_t, s_event_end, );    /* how an event ends: 1 / 2 fade, 3 / 4 world-map exit arm */
RETAIL_STATIC(0x9dc100c, int32_t, s_9dc100c, );     /* > 0: counts 1..31, then 0 */
RETAIL_STATIC(0x9dc1010, int32_t, s_9dc1010, );     /* > 0: counts to s_9dc1010_len, then 0 */
RETAIL_STATIC(0x52a14c, int32_t, s_9dc1010_len, ) = 32;
RETAIL_STATIC(0x9dc1018, int32_t, s_pause_hold, );  /* nonzero: s_pause counts up and holds at 12; else counts to 20 then 0 */
RETAIL_STATIC(0x9e9f1fc, int32_t, s_title_idle, );   /* title idle counter (title-flow.md: movie at 3960) */

static uint32_t unbound_call(uint32_t site, uint32_t callee, int n, const uint32_t *a) { (void)site; (void)callee; (void)n; (void)a; return 0; }
scene_calls g_scene_calls = { unbound_call };   /* host builds: no retail behind it (tools/rhost binds the gate) */

static uint32_t rc(uint32_t site, uint32_t callee) { return g_scene_calls.call(site, callee, 0, 0); }
static void rc2(uint32_t site, uint32_t callee, uint32_t a0, uint32_t a1)
{
    uint32_t a[2] = { a0, a1 };
    g_scene_calls.call(site, callee, 2, a);
}
#define FADE_OPEN 0x458790u  /* (phase, 17): fade_open() */

/* the event's end, by s_event_end (every path joins retail's shared tail: fade 0x459716, exit arm 0x459505) */
static void event_end(void)
{
    int32_t m = s_event_end;
    if (m == 1 || m == 2) {
        rc2(0x459716, FADE_OPEN, 0, 17);
    } else if (m == 3 || m == 4) {
        rc2(0x459505, 0x458680u, 0, 3);   /* world-map exit arm (recet lead) */
        rc(0x45950d, 0x447490u);
        return;
    }
    rc(0x45971e, 0x447490u);
}

/* the event fade and the event's tick (scenes 0 / 1 / 3 while s_event): sites by path */
static void event_tick(uint32_t s_fade, uint32_t s_440690, uint32_t s_ada0, uint32_t s_fff0)
{
    if (s_event_fade == 1) {
        if (s_event_end == 1 || s_event_end == 4) rc2(s_fade, FADE_OPEN, 0, 17);
        s_event_fade = 0;
    }
    if (s_440690) rc(s_440690, 0x440690u);
    if (s_event != 1) return;
    if (!rc(s_ada0, 0x45ada0u)) return;
    s_event = 0;
    rc(s_fff0, 0x45fff0u);
    event_end();
}

/* a field menu: tick the field (0x440690) and the menu; done (== 1) → clear the flag, run its closer */
static void field_menu(int32_t *flag, uint32_t s_field, uint32_t s_menu, uint32_t menu, uint32_t s_close, uint32_t close)
{
    rc(s_field, 0x440690u);
    if (*flag != 1) return;
    if (rc(s_menu, menu) != 1) return;
    *flag = 0;
    rc(s_close, close);
}

int scene_update(void)
{
    if (g_scene != 0) g_save_slot_dw[(uint32_t)g_slot * 4267u + 2u]++;   /* play ticks */
    rc(0x45919c, 0x4664c0u);
    if (s_hold != 0) {
        rc(0x4591a9, 0x458e80u);
        return 1;
    }
    s_loaded = 0;
    /* input edges: edge = held & ~prev; autorepeat = held on a change, then 13 ticks later and every 5 after (timer 12 → 0 fires, reloads 4) */
    for (int i = 0; i < 2; i++) {
        pad_rec *r = &g_pad[i];
        uint16_t prev = r->prev, held = r->held;
        r->rpt = held;
        r->edge = held & (uint16_t)~prev;
        int32_t t = r->timer;
        if (held == prev) {
            if (t > 12) t = 12;
            if (t > 0) { t--; r->rpt = 0; }
            else t = 4;
        } else t = 12;
        r->timer = (uint16_t)t;
        r->prev = held;
    }
    if (s_dbg_edit != 0) {
        uint8_t b = (uint8_t)g_pad[0].rpt;
        int32_t x = s_dbg_x, y;
        if (b & 2) s_dbg_x = x = (x + 15) % 16;
        if (b & 1) s_dbg_x = x = (x + 17) % 16;
        y = s_dbg_y;
        if (b & 4) s_dbg_y = y = (y + 127) % 128;
        if (b & 8) s_dbg_y = y = (y + 129) % 128;
        if (b & 0x10)
            ((uint8_t *)g_save_slot_dw)[(uint32_t)g_slot * 17068u + 0x379cu + (uint32_t)(y * 16 + x)] ^= 1;
        g_pad[0].held = 0;
        g_pad[0].rpt = 0;
        g_pad[0].edge = 0;
    }
    if ((uint8_t)rc(0x4592ef, 0x40b5f0u) != 0) {   /* a movie plays (AL) */
        if (g_pad[0].edge & 0x10) {
            rc(0x459305, 0x40b550u);   /* movie release (recet lead) */
            s_title_idle = 0;
            g_bgm_cur = -1;
        }
        return 1;
    }
    if ((g_pad[0].edge & 0x100) && rc(0x45932a, 0x458870u) == 0 && g_scene != 0)
        rc(0x45933b, 0x458f20u);
    if (s_restart > 0 && ++s_restart == 2) {
        s_pause = 0;
        s_restart = 0;
        rc(0x459360, 0x429d90u);
        rc(0x459365, 0x437690u);
        uint32_t a[3] = { (uint32_t)g_map, 0, 0 };
        g_scene_calls.call(0x459373, 0x458c70u, 3, a);   /* map change request (map-exits.md) */
    }
    if (s_pause == 3) {
        if (s_pause_to2 != 0) { g_scene = 2; rc(0x45939c, 0x47de90u); }
        else { g_scene = 9; rc(0x4593a9, 0x468540u); }
        rc(0x4593ae, 0x458b10u);
    }
    rc(0x4593b3, 0x4064a0u);
    if (s_to_title != 0) {
        if (rc(0x4593c0, 0x458830u) != 0) {   /* fade done */
            g_scene = 0;
            rc(0x4593cf, 0x47c4f0u);
            rc2(0x4593d7, FADE_OPEN, 0, 17);
            rc(0x4593df, 0x461640u);
            rc(0x4593e4, 0x458b10u);
            s_to_title = 0;
        }
        rc(0x4593ef, 0x458630u);
        return 1;
    }
    if (s_warp != 0) {
        if (rc(0x459402, 0x458830u) != 0) {
            g_map = s_warp_to;
            rc(0x459417, 0x458c40u);
            if (s_warp_nofade == 0) rc2(0x45942c, FADE_OPEN, (uint32_t)s_warp_fade, 17);
            s_warp = 0;
            return 1;
        }
        if (g_app_flag != 0) return 1;
        rc(0x45944c, 0x458630u);
        return 1;
    }
    if (s_pause != 0) {
        if (g_scene == 9) rc(0x45946d, 0x4687a0u);   /* pause menu nav (recet lead) */
    } else switch (g_scene) {
    case 0:
        if (s_event != 0) event_tick(0x4594ac, 0, 0x4594c6, 0x4594d9);
        else rc(0x459517, 0x47c650u);   /* title */
        break;
    case 1:
        if (s_shop != 0) field_menu(&s_shop, 0x459529, 0x45953a, 0x479b50u, 0x45954d, 0x45fef0u);
        else if (s_menu_b != 0) field_menu(&s_menu_b, 0x45955f, 0x459570, 0x430900u, 0x459583, 0x45ffe0u);
        else if (s_priest_menu != 0) field_menu(&s_priest_menu, 0x459595, 0x4595a6, 0x430e20u, 0x4595b9, 0x45fef0u);
        else if (s_menu_d != 0) field_menu(&s_menu_d, 0x4595cb, 0x4595dc, 0x477180u, 0x4595ef, 0x45fbc0u);
        else if (s_event != 0) event_tick(0x45961a, 0x459628, 0x459639, 0x45964c);
        else { rc(0x459675, 0x440890u); rc(0x45967a, 0x4076a0u); }   /* the field */
        break;
    case 2: rc(0x459684, 0x47dec0u); break;
    case 3:
        if (s_event != 0) event_tick(0x4596cd, 0, 0x4596e3, 0x4596f2);
        else rc(0x459725, 0x41b0c0u);   /* staff roll (recet lead) */
        break;
    case 4: case 7: break;   /* nullsub_1 0x4303e0 */
    case 5: rc(0x459733, 0x45ab90u); break;
    case 6: rc(0x45973a, 0x479b50u); break;
    case 8: rc(0x45968e, 0x477530u); break;
    case 10: rc(0x4596a2, 0x4678c0u); break;   /* prologue */
    case 11: rc(0x459741, 0x430e20u); break;
    default: break;
    }
    rc(0x459746, 0x458630u);
    rc(0x45974b, 0x458e80u);
    s_scene_ticks++;
    return 1;
}

/* FUN_00458870 */
int32_t scene_busy(void) { return s_hold; }

/* FUN_00458e80: the scene's timers (also the only thing that runs while a loader is busy) */
int32_t scene_timers(void)
{
    if (s_9dc100c > 0 && ++s_9dc100c == 32) s_9dc100c = 0;
    if (s_9dc1010 > 0 && ++s_9dc1010 >= s_9dc1010_len) s_9dc1010 = 0;
    int32_t p = s_pause;
    if (p <= 0) return p;
    p++;
    if (s_pause_hold != 0) s_pause = p > 12 ? 12 : p;
    else s_pause = p == 20 ? 0 : p;
    return p;
}

RETAIL_STATIC(0x52a178, const char, s_fmt_fcount, [11]) = "FCOUNT %d ";
RETAIL_STATIC(0x9b27434, int32_t, s_9b27434, );
RETAIL_STATIC(0x9b27430, int32_t, s_9b27430, );
RETAIL_STATIC(0x9dc1024, int32_t, s_pause_from, );     /* the scene the status window opened over */
RETAIL_STATIC(0x9b2741c, int32_t, s_op_kind, );
RETAIL_STATIC(0x9b27398, int32_t, s_stage_t, );
RETAIL_STATIC(0x9c48ed0, int32_t, s_player_state, );
RETAIL_STATIC(0x9b273e8, int32_t, s_game_over, );
#define A(p) ((uint32_t)(uintptr_t)(p))

/* FUN_00458f00 / FUN_00458f10 */
int32_t pause_begin(void) { s_pause = 1; s_pause_hold = 1; return 1; }
void pause_release(void) { s_pause_hold = 0; }

/* FUN_00458f20: the status button: open the status window (scene 9, by the pause counter), or inside it go back. Debug rows
 * 20..24 at col 40. EAX dead. */
void pause_request(void)
{
    char *b = g_gate.buf(0x458f20u);
    const uint32_t site[5] = { 0x458f36u, 0x458f59u, 0x458f7cu, 0x458fa2u, 0x458fc5u };
    const int32_t *val[5] = { &s_9b27434, &s_9b27430, &s_9dc100c, &g_scene, &s_pause_from };
    for (int i = 0; i < 5; i++) {
        gc3(site[i], 0x4c238fu, A(b), A(s_fmt_fcount), (uint32_t)*val[i]);
        dbg_text_put(40, 20 + i, b);
    }
    int32_t sc = g_scene, ps = s_player_state;
    if (sc == 10 || sc == 3) return;
    if (s_op_kind == 1 && s_stage_t < 800) return;
    if (s_event != 0) return;
    if (sc == 1 && ps >= 12 && ps <= 18) return;
    if (s_9b27434 != 0 || s_9dc100c != 0 || s_game_over != 0 || s_pause_to2 != 0) return;
    s_9dc100c = 0;
    if (sc != 9) {
        if (s_pause != 0) return;
        s_9dc1010 = 0;
        gc1(0x4590bd, 0x47b710u, 363);
        s_pause_from = g_scene;
        gc0(0x4590cf, 0x458f00u);
        return;
    }
    if (s_pause < 12) return;
    g_scene = s_pause_from;
    if (s_pause_from == 6 || s_shop != 0) gc0(0x4590f8, 0x479480u);
    if (g_scene == 11 || s_priest_menu != 0) gc0(0x45910f, 0x430df0u);
    gc0(0x459114, 0x46e070u);
    gc0(0x459119, 0x45ffe0u);
    gc0(0x45911e, 0x458f10u);
}

RETAIL_STATIC(0x9b277b8, int32_t, s_9b277b8, );

/* FUN_00458e40 */
int32_t after_image(int32_t n)
{
    if (s_9b277b8 == 1 || s_pause_to2 != 0 || s_pause != 0) return 1;
    s_9dc1010 = 1;
    return s_9dc1010_len = n;
}
