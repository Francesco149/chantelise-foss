/* event.c — src/event.h */
#include "event.h"
#include "gate.h"
#include "scene.h"
#include "pacer.h"
#include "retail_data.h"
#include <string.h>

RETAIL_STATIC(0x9dbe61c, int32_t, s_evt_on, );     /* field.c: evt_447490 runs 0x447400 while set */
RETAIL_STATIC(0x9b2726c, int32_t, s_evt_id, );     /* lead: the event script id (0x45ad60's argument) */
RETAIL_STATIC(0x52a290, int32_t, s_ev_bgm_a, );    /* audio.c: the event's bgm selectors (lead) */
RETAIL_STATIC(0x52a294, int32_t, s_ev_bgm_b, );
RETAIL_STATIC(0x9b2728c, int32_t, s_event, );      /* scene.c: the event flag (2 here) */
RETAIL_STATIC(0x9e0bb48, int32_t, s_9e0bb48, );

/* FUN_00447400 */
uint32_t evt_start_447400(int32_t a, int32_t b, uint32_t c)
{
    s_evt_on = 0; s_evt_id = 0;
    s_ev_bgm_b = b; s_ev_bgm_a = a;
    s_event = 2;
    return gc1(0x44742e, 0x458b40u, c);
}

/* FUN_0045ab70 */
uint32_t evt_45ab70(void)
{
    s_9e0bb48 = 0;
    return gc1(0x45ab80, 0x45ad60u, (uint32_t)s_evt_id);
}

RETAIL_STATIC(0x9e0c334, uint32_t, s_9e0c334, );
RETAIL_STATIC(0x52a184, uint32_t, s_ev_pc, );       /* lead: the script's next command */
RETAIL_STATIC(0x9e0c174, int32_t, s_9e0c174, );
RETAIL_STATIC(0x9e0bb4c, int32_t, s_ev_bad, );      /* 1: the script didn't parse (never: 0x45c6e0 returns 1) */
#define EV_CMDS 0x9dc7478u                          /* the parsed commands, 12 bytes each: handler, a, b */

/* FUN_0045ad60 */
uint32_t evt_open_45ad60(uint32_t id)
{
    s_9e0c334 = id;
    gc0(0x45ad69, 0x406150u);
    gc0(0x45ad6e, 0x45ac00u);
    s_ev_pc = EV_CMDS;
    s_9e0c174 = 0; s_ev_bad = 0;
    uint32_t r = gc0(0x45ad89, 0x45c6e0u);
    if (r == 0) s_ev_bad = 1;
    return r;
}

/* the 10 event characters (112 bytes; floats as their dwords: +0xc 800.0, +0x14 / +0x18 2.0, +0x3c.. 8 × 255.0) */
RETAIL_STATIC(0x9e0bb70, uint32_t, s_ev_chr, [10][28]);
RETAIL_STATIC(0x9dcd238, uint8_t, s_ev_text, [0x3e800]);   /* the message rows, 256 bytes each */
RETAIL_STATIC(0x9e0bfd0, int32_t, s_9e0bfd0, [3]);         /* 0, −1, −1 */
RETAIL_STATIC(0x52a1e4, int32_t, s_52a1e4, );
RETAIL_STATIC(0x9e0c16c, int32_t, s_9e0c16c, [2]);         /* −1, 0 */
RETAIL_STATIC(0x9e0c308, int32_t, s_9e0c308, [11]);        /* 0x9e0c308..0x9e0c330: 0 */
RETAIL_STATIC(0x9e0c33c, int32_t, s_9e0c33c, );
RETAIL_STATIC(0x9e0c344, int32_t, s_9e0c344, );
RETAIL_STATIC(0x9e0bb30, int32_t, s_9e0bb30, );
RETAIL_STATIC(0x9e0bb3c, int32_t, s_9e0bb3c, [3]);
RETAIL_STATIC(0x9e0bb68, int32_t, s_9e0bb68, );
RETAIL_STATIC(0x9c5a958, int32_t, s_msg_speed, );          /* the option (save.c), clamped to 0..2 here */
RETAIL_STATIC(0x52a190, int32_t, s_msg_rate, );
RETAIL_STATIC(0x52a194, const int32_t, s_msg_rates, [3]) = { 16, 32, 1024 };

/* FUN_0045ac00 */
uint32_t evt_reset_45ac00(void)
{
    for (int i = 0; i < 10; i++) {
        uint32_t *c = s_ev_chr[i];
        memset(c, 0, sizeof s_ev_chr[i]);
        c[3] = 0x44480000u;
        c[5] = 0x40000000u; c[6] = 0x40000000u;
        for (int k = 15; k < 23; k++) c[k] = 0x437f0000u;
    }
    memset(s_ev_text, 0, sizeof s_ev_text);
    s_9e0bfd0[0] = 0; s_9e0bfd0[1] = -1; s_9e0bfd0[2] = -1;
    s_52a1e4 = -1;
    s_9e0c16c[0] = -1; s_9e0c16c[1] = 0;
    memset(s_9e0c308, 0, sizeof s_9e0c308);
    s_9e0c33c = 0; s_9e0c344 = 0; s_9e0bb30 = 0; s_9e0bb68 = 0;
    memset(s_9e0bb3c, 0, sizeof s_9e0bb3c);
    int32_t v = s_msg_speed;
    if (v < 0) {
        s_msg_speed = 0;
        return (uint32_t)(s_msg_rate = s_msg_rates[0]);
    }
    if (v > 2) s_msg_speed = v = 2;
    s_msg_rate = s_msg_rates[v];
    return (uint32_t)v;
}

RETAIL_STATIC(0x9dbe62c, int32_t, s_9dbe62c, [4]);
RETAIL_STATIC(0x9dbe610, int32_t, s_9dbe610, );

/* FUN_00447d90 */
uint32_t evt_flags_reset(void)
{
    for (int i = 0; i < 4; i++) s_9dbe62c[i] = 0;
    s_9dbe610 = 0;
    return 0;
}

RETAIL_STATIC(0x9e0bb50, float, s_ev_w, );           /* debug row "W :" */
RETAIL_STATIC(0x9e0bb54, float, s_ev_h, );
RETAIL_STATIC(0x9e0bfd8, int32_t, s_log_at, [102]);  /* [0] the message shown, [1..n] the log (size: up to 0x9e0c170) */
RETAIL_STATIC(0x9e0c170, int32_t, s_log_len, [102]); /* [0] its glyph count, [1] = the script's command index (s_9e0c174), [2..n + 1] the log's */
RETAIL_STATIC(0x9dc3e18, const int32_t, s_ev_adv, [3480]);   /* each glyph's reveal cost (size: up to EV_CMDS) */
RETAIL_STATIC(0x9e0c310, int32_t, s_ev_wait, );      /* ticks until the next command */
RETAIL_STATIC(0x9e0c314, int32_t, s_ev_ticks, );
RETAIL_STATIC(0x9e0c318, int32_t, s_9e0c318, );      /* += s_9e0c328, back to 0 past +-1024000 */
RETAIL_STATIC(0x9e0c31c, int32_t, s_9e0c31c, );
RETAIL_STATIC(0x9e0c320, int32_t, s_9e0c320, );
RETAIL_STATIC(0x9e0c328, int32_t, s_9e0c328, );
RETAIL_STATIC(0x9e0c32c, int32_t, s_9e0c32c, );
RETAIL_STATIC(0x9e0c330, int32_t, s_9e0c330, );
RETAIL_STATIC(0x9e0c30c, int32_t, s_9e0c30c, );
RETAIL_STATIC(0x52a1dc, const char, s_fmt_w, [6]) = "W :%f";
RETAIL_STATIC(0x52a1d4, const char, s_fmt_h, [6]) = "H :%f";
RETAIL_STATIC(0x52a1c8, const char, s_fmt_time, [11]) = "TIME  :%3d";
RETAIL_STATIC(0x52a1bc, const char, s_fmt_script, [10]) = "SCRIPT:%d";
#define A(p) ((uint32_t)(uintptr_t)(p))
#define SPRINTF 0x4c238fu
#define SE 0x47b710u
#define s_back s_9e0c16c[0]                          /* messages back in the log; -1: not reading it */
#define s_reveal s_9e0bb3c[0]                        /* the message's reveal ticks, 2048: all of it */
#define s_revealed s_9e0bb3c[1]                      /* ticks since it is all shown */

static void dbg_float(uint32_t site, const char *fmt, float v, int row)
{
    char *b = g_gate.buf(0x45ada0u);
    double d = v;
    uint32_t w[2]; memcpy(w, &d, 8);
    gc4(site, SPRINTF, A(b), A(fmt), w[0], w[1]);
    dbg_text_put(20, row, b);
}

static void chr_tick(uint8_t *c)
{
#define F(o) (*(float *)(void *)(c + (o)))
#define I(o) (*(int32_t *)(void *)(c + (o)))
    if (I(0x2c) == 0) return;
    for (uint32_t o = 0; o != 8; o += 4) {   /* +4 x, +8 y: step +0x14 / +0x18 towards +0xc / +0x10 */
        if ((long double)F(0x14 + o) - 1.0f + F(0xc + o) < F(4 + o)) F(4 + o) = (float)((long double)F(4 + o) - F(0x14 + o));
        if ((long double)F(0xc + o) - ((long double)F(0x14 + o) - 1.0f) > F(4 + o)) F(4 + o) = (float)((long double)F(4 + o) + F(0x14 + o));
    }
    if (I(0x34) == 1) F(0) = (float)((long double)F(0) + 1.0f);
    if (I(0x28) > 0) {
        I(0x28)--;
        for (uint32_t o = 0x10; o != 0; ) { o -= 4; F(0x3c + o) = (float)((long double)F(0x4c + o) + F(0x3c + o)); }
    }
#undef F
#undef I
}

static void evt_advance(int32_t n)
{
    int32_t pan = s_9e0c318, t40 = s_52a1e4, fx = s_9e0c33c, t = s_reveal;
    for (int32_t k = n; k != 0; k--) {
        pan += s_9e0c328;
        if (pan <= -1024000 || pan >= 1024000) pan = 0;
        if (s_9e0c31c != 0) s_9e0c320++;
        if (t > 0) {
            s_reveal = ++t;
            if (((g_pad[1].edge | g_pad[0].edge) & 0x10) || t > 2048) s_reveal = t = 2048;
        }
        int32_t sum = 0;
        for (int32_t i = 0; i != s_log_len[0]; i++) sum += s_ev_adv[i];
        if ((long double)sum < (long double)s_msg_rate * s_reveal) {
            if (s_revealed == 0) s_revealed = 1;
        }
        if (s_revealed > 0) s_revealed++;
        if (s_9e0c32c > 0) s_9e0c32c--;
        if (s_9e0c330 > 0) s_9e0c330--;
        for (int i = 0; i < 10; i++) chr_tick((uint8_t *)s_ev_chr[i]);
        if (fx != 0 && ++s_9e0bb68 > s_9e0c344) {
            s_9e0bb68 = s_9e0c344;
            if (fx == 2 || fx == 4) fx = 0;
        }
        if (t40 >= 0 && ++t40 > 40) t40 = 40;
    }
    s_9e0c33c = fx; s_52a1e4 = t40; s_9e0c318 = pan;
    s_ev_ticks += n;
    for (int32_t k = n; k != 0; k--) if (s_ev_wait > 0) s_ev_wait--;
}

/* FUN_0045ada0 */
uint32_t evt_tick(void)
{
    if (s_ev_bad != 0) return 1;
    uint16_t h = g_pad[1].held | g_pad[0].held;
    int32_t n = h & 0x20 ? 2 : h & 0x40 ? 8 : 1;
    dbg_float(0x45ae09, s_fmt_w, s_ev_w, 0);
    dbg_float(0x45ae32, s_fmt_h, s_ev_h, 1);
    if (s_log_len[0] != 0) {
        int moved = 0;
        if (g_pad[0].rpt & 4) {
            if (s_back == -1) {
                if (s_log_at[0] >= 0) { s_back = 1; gc1(0x45ae81, SE, 326); }
            } else s_back++;
            if (s_back > s_9e0bfd0[0] - 1) s_back = s_9e0bfd0[0] - 1;
            else moved = 1;
        } else if (g_pad[0].rpt & 8) {
            if (--s_back < 0) s_back = 0;
            else moved = 1;
        }
        if (moved) { gc1(0x45aeca, SE, 326); s_9e0c30c = 2; }
    }
    if (s_back != -1) {
        int32_t c = s_9e0bfd0[0], m = c - s_back;
        s_reveal = 2048;
        int32_t at = s_log_at[m];
        s_log_len[0] = s_log_len[m + 1];
        s_log_at[0] = at;
        if (g_pad[0].edge & 0x10) {
            at = s_log_at[c];
            int32_t len = s_log_len[c + 1];
            s_back = -1; s_9e0c30c = 2;
            s_log_at[0] = at; s_log_len[0] = len;
        }
    } else {
        evt_advance(n);
        if (s_ev_wait > 0) return 0;
        for (;;) {
            const uint32_t *r = (const uint32_t *)(uintptr_t)s_ev_pc + 3 * s_log_len[1];
            if (r[0] == 0) break;
            uint32_t v = gc2(0x45b1d8, r[0], r[1], r[2]);
            if (v == 0) break;
            if (v == 3) return 1;
            s_log_len[1]++;
            if (v == 2) break;
        }
    }
    char *b = g_gate.buf(0x45ada0u);
    gc3(0x45b213, SPRINTF, A(b), A(s_fmt_time), (uint32_t)s_ev_wait);
    dbg_text_put(0, 20, b);
    gc3(0x45b237, SPRINTF, A(b), A(s_fmt_script), (uint32_t)s_log_len[1]);
    dbg_text_put(0, 21, b);
    return 0;
}
