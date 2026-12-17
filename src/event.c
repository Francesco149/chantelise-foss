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
RETAIL_STATIC(0x9dc3e18, const int32_t, s_ev_adv, [3480]);   /* each glyph's reveal cost (126 before the picture names; declared big: gcc bounds loops by it) */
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

/* ---- the script's commands: reached only through the parsed table (EV_CMDS), called by evt_tick as handler(a, b).
 * -> 0 wait here, 1 go on, 2 go on from the next tick, 3 the event is over ---- */
#define CHR(i, o) ((uint8_t *)s_ev_chr + 112 * (i) + (o))
#define CI(i, o) (*(int32_t *)(void *)CHR(i, o))
#define CF(i, o) (*(float *)(void *)CHR(i, o))

RETAIL_STATIC(0x52a1ec, const int32_t, s_ev_se, [40]);   /* the script's se: numbers -> SE ids */
RETAIL_STATIC(0x52a1e8, int32_t, s_win_y, );         /* the message window's y */
RETAIL_STATIC(0x52a28c, int32_t, s_next_row, );      /* the row after the last message */
RETAIL_STATIC(0x9e0c324, int32_t, s_pic, );          /* the background picture */
RETAIL_STATIC(0x9e0c338, int32_t, s_9e0c338, );
RETAIL_STATIC(0x9e0bb44, int32_t, s_9e0bb44, );
RETAIL_STATIC(0x9e0c340, int32_t, s_fade_col, );     /* ARGB */
RETAIL_STATIC(0x52a188, float, s_light_a, );
RETAIL_STATIC(0x52a18c, float, s_light_b, );

static float milli(int32_t v) { return (float)((long double)v * 0.001f); }

/* FUN_0045c140 */
static uint32_t cmd_se(int32_t a, int32_t b) { gc1(0x45c14c, SE, (uint32_t)s_ev_se[a]); return 1; }
/* FUN_0045c160 */
static uint32_t cmd_bgscroll(int32_t a, int32_t b) { s_9e0c328 = a; return 1; }
/* FUN_0045c170 */
static uint32_t cmd_windowset(int32_t a, int32_t b) { s_52a1e4 = a; return 1; }
/* FUN_0045c180 */
static uint32_t cmd_windowpos(int32_t a, int32_t b) { s_win_y = a; return 1; }
/* FUN_0045c190 */
static uint32_t cmd_bgset(int32_t a, int32_t b) { s_9e0c318 = 0; s_pic = a; return 1; }
/* FUN_0045c1b0 */
static uint32_t cmd_rmb(int32_t a, int32_t b) { s_9e0c32c = a; s_9e0c330 = b; return 1; }
/* FUN_0045c1d0: wait for confirm (skip held: at once), 15 ticks after the message is all shown */
static uint32_t cmd_key(int32_t a, int32_t b)
{
    if (s_revealed < 15) return 0;
    if ((g_pad[1].held | g_pad[0].held) & 0x60) return 2;
    if ((g_pad[1].edge | g_pad[0].edge) & 0x10) { gc1(0x45c208, SE, 324); return 2; }
    return 0;
}
/* FUN_0045c220: n rows from row (-1: go on after the last message), into the log too */
static uint32_t cmd_msg(int32_t row, int32_t n)
{
    if (row == -1) row = s_next_row;
    s_reveal = 0; s_revealed = 0;
    s_log_at[0] = row;
    s_log_len[0] = n;
    s_next_row = row + n;
    int32_t c = s_9e0bfd0[0];
    s_9e0c30c = 1;
    s_log_at[c + 1] = row;
    s_log_len[c + 2] = n;
    s_9e0bfd0[0] = c + 1;
    return 2;
}
/* FUN_0045c280 */
static uint32_t cmd_clear(int32_t a, int32_t b) { s_log_at[0] = -1; s_9e0bfd0[1] = -1; return 1; }
/* FUN_0045c2a0 */
static uint32_t cmd_speaker(int32_t a, int32_t b) { s_9e0c338 = a; s_9e0bb44 = b; return 1; }
/* FUN_0045c2c0 */
static uint32_t cmd_disp(int32_t i, int32_t v) { CI(i, 0x2c) = v; return 1; }
/* FUN_0045c2e0 */
static uint32_t cmd_dir(int32_t i, int32_t v) { CI(i, 0x30) = v; return 1; }
/* FUN_0045c300: x now (and its target) */
static uint32_t cmd_move_x(int32_t i, int32_t v) { CF(i, 0xc) = (float)v; CF(i, 4) = (float)v; return 1; }
/* FUN_0045c510 */
static uint32_t cmd_move_y(int32_t i, int32_t v) { CF(i, 0x10) = (float)v; CF(i, 8) = (float)v; return 1; }
/* FUN_0045c350: the target x */
static uint32_t cmd_moveto_x(int32_t i, int32_t v) { CF(i, 0xc) = (float)v; return 1; }
/* FUN_0045c540 */
static uint32_t cmd_moveto_y(int32_t i, int32_t v) { CF(i, 0x10) = (float)v; return 1; }
/* FUN_0045c330 */
static uint32_t cmd_center(int32_t i, int32_t v) { CF(i, 0x1c) = (float)v; return 1; }
/* FUN_0045c560 */
static uint32_t cmd_speed(int32_t i, int32_t v) { CF(i, 0x14) = CF(i, 0x18) = milli(v & 0xffff); return 1; }
/* FUN_0045c370: the colour now: +0x3c.. the 4 bytes from the lowest; +0x4c.. (the per-tick step) gets the same */
static uint32_t cmd_col(int32_t i, int32_t v)
{
    for (int k = 0; k < 4; k++) CF(i, 0x4c + 4 * k) = CF(i, 0x3c + 4 * k) = (float)((v >> (8 * k)) & 0xff);
    return 1;
}
/* FUN_0045c420: fade to the colour in fadeframe (+0x24) ticks */
static uint32_t cmd_colto(int32_t i, int32_t v)
{
    long double d3 = (long double)((v >> 24) & 0xff) - CF(i, 0x48);      /* stays in st0 */
    float d2 = (float)((long double)((v >> 16) & 0xff) - CF(i, 0x44));
    float d1 = (float)((long double)((v >> 8) & 0xff) - CF(i, 0x40));
    float d0 = (float)((long double)(v & 0xff) - CF(i, 0x3c));
    int32_t n = CI(i, 0x28) = CI(i, 0x24);
    if (n > 0) {
        CF(i, 0x58) = (float)(d3 / n);
        CF(i, 0x54) = (float)((long double)d2 / n);
        CF(i, 0x50) = (float)((long double)d1 / n);
        CF(i, 0x4c) = (float)((long double)d0 / n);
    }
    return 1;
}
/* FUN_0045c5a0 */
static uint32_t cmd_fadeframe(int32_t i, int32_t v) { CI(i, 0x24) = v; return 1; }
/* FUN_0045c5c0 */
static uint32_t cmd_grp(int32_t i, int32_t v) { CI(i, 0x38) = v; return 1; }
/* FUN_0045c5e0: 0 normal_shade, 1 normal_add, 2 add_shade, 3 add_add */
static uint32_t cmd_blend(int32_t i, int32_t v) { CI(i, 0x6c) = v; return 1; }
/* FUN_0045c600 */
static uint32_t cmd_wait(int32_t a, int32_t b) { s_ev_wait = a; return 2; }
static uint32_t fade(int32_t kind, int32_t col, int32_t n)
{
    s_fade_col = col; s_9e0c33c = kind; s_9e0c344 = n; s_9e0bb68 = 0;
    return 1;
}
/* FUN_0045c610 */
static uint32_t cmd_fadein(int32_t col, int32_t n) { return fade(2, col, n); }
/* FUN_0045c640 */
static uint32_t cmd_fadeout(int32_t col, int32_t n) { return fade(1, col, n); }
/* FUN_0045c670 */
static uint32_t cmd_end(int32_t a, int32_t b) { return 3; }
/* FUN_0045c680 */
static uint32_t cmd_lighton(int32_t a, int32_t b) { s_9e0bb30 = 1; s_light_a = milli(a); s_light_b = milli(b); return 1; }
/* FUN_0045c6b0 */
static uint32_t cmd_lightoff(int32_t a, int32_t b) { s_9e0bb30 = 0; s_light_a = milli(a); s_light_b = milli(b); return 1; }

/* the table holds retail's handler VAs (it lives in .data) */
static const struct { uint32_t va; evt_cmd_fn fn; } s_cmds[] = {
    { 0x45c140, cmd_se }, { 0x45c160, cmd_bgscroll }, { 0x45c170, cmd_windowset }, { 0x45c180, cmd_windowpos }, { 0x45c190, cmd_bgset },
    { 0x45c1b0, cmd_rmb }, { 0x45c1d0, cmd_key }, { 0x45c220, cmd_msg }, { 0x45c280, cmd_clear }, { 0x45c2a0, cmd_speaker },
    { 0x45c2c0, cmd_disp }, { 0x45c2e0, cmd_dir }, { 0x45c300, cmd_move_x }, { 0x45c330, cmd_center }, { 0x45c350, cmd_moveto_x },
    { 0x45c370, cmd_col }, { 0x45c420, cmd_colto }, { 0x45c510, cmd_move_y }, { 0x45c540, cmd_moveto_y }, { 0x45c560, cmd_speed },
    { 0x45c5a0, cmd_fadeframe }, { 0x45c5c0, cmd_grp }, { 0x45c5e0, cmd_blend }, { 0x45c600, cmd_wait }, { 0x45c610, cmd_fadein },
    { 0x45c640, cmd_fadeout }, { 0x45c670, cmd_end }, { 0x45c680, cmd_lighton }, { 0x45c6b0, cmd_lightoff },
};
evt_cmd_fn evt_cmd(uint32_t va)
{
    for (size_t i = 0; i < sizeof s_cmds / sizeof *s_cmds; i++) if (s_cmds[i].va == va) return s_cmds[i].fn;
    return 0;
}

/* ---- the script parser ---- */
RETAIL_STATIC(0x9dc7478, uint32_t, s_cmd, [2000][3]);        /* EV_CMDS (size: up to the message rows) */
RETAIL_STATIC(0x9dc2018, char, s_bg_name, [30][256]);        /* (sizes: not RE'd, up to the next table) */
RETAIL_STATIC(0x9dc1218, char, s_polybg_name, [14][256]);
RETAIL_STATIC(0x9dc4010, char, s_grp_name, [52][256]);
RETAIL_STATIC(0x9e0ba38, int32_t, s_grp_size, [30][2]);      /* the two numbers after the name (lead: w, h) */
RETAIL_STATIC(0x9e0bb2c, int32_t, s_bg_n, );
RETAIL_STATIC(0x9e0bb34, int32_t, s_grp_n, );
RETAIL_STATIC(0x9e0bb38, int32_t, s_polybg_n, );             /* not reset here */

/* FUN_00463ef0 */
uint32_t str_prefix(const char *a, const char *b, int32_t n)
{
    for (int32_t i = 0; i != n; i++) if (a[i] != b[i]) return 0;
    return 1;
}

#define ATOI(site, p) ((int32_t)gc1(site, 0x4c28ebu, A(p)))
static int32_t atof_milli(uint32_t site, const char *p) { return (int32_t)(int64_t)((long double)gcf1(site, 0x4c2813u, A(p)) * 1000.0); }
static const char *after(const char *p, char c) { while (*p != c) p++; return p + 1; }
/* r,g,b,a -> a << 24 | r << 16 | g << 8 | b; site[0]: r */
static uint32_t parse_col(const uint32_t site[4], const char *p)
{
    int32_t v[4];
    for (int k = 0; k < 4; k++) {
        if (k) p = after(p, ',');
        v[k] = ATOI(site[k], p);
    }
    return (((((uint32_t)v[3] << 8) | (uint32_t)v[0]) << 8 | (uint32_t)v[1]) << 8) | (uint32_t)v[2];
}
static int32_t put(int32_t n, uint32_t fn, uint32_t a, uint32_t b)
{
    s_cmd[n][0] = fn; s_cmd[n][1] = a; s_cmd[n][2] = b;
    return n + 1;
}
static int eol(char c) { return c == 13 || c == 10; }
static void copy_line(char *d, const char *s)
{
    while (!eol(*s)) *d++ = *s++;
    *d = 0;
}

/* chr:I <sub>: I = one digit */
static int32_t parse_chr(char *line, int32_t n)
{
    static const uint32_t COL[4] = { 0x45d05b, 0x45d072, 0x45d089, 0x45d09e }, COLTO[4] = { 0x45d103, 0x45d11a, 0x45d131, 0x45d146 };
    uint32_t i = (uint32_t)ATOI(0x45ccf2, line + 4);
    const char *s = line + 6;
#define IS(w) str_prefix(w, s, (int32_t)sizeof w - 1)
    if (IS("dir:")) return put(n, 0x45c2e0, i, str_prefix("left", line + 10, 4) ? 0 : 1);
    if (IS("move:")) {
        n = put(n, 0x45c300, i, (uint32_t)ATOI(0x45cd90, line + 11));
        return put(n, 0x45c510, i, (uint32_t)ATOI(0x45cdbf, after(line + 11, ',')));
    }
    if (IS("moveto:")) {
        n = put(n, 0x45c350, i, (uint32_t)ATOI(0x45ce09, line + 13));
        return put(n, 0x45c540, i, (uint32_t)ATOI(0x45cdbf, after(line + 13, ',')));
    }
    if (IS("center:")) return put(n, 0x45c330, i, (uint32_t)ATOI(0x45ce66, line + 13));
    if (IS("speed:")) return put(n, 0x45c560, i, (uint32_t)atof_milli(0x45ceac, line + 12));
    if (IS("anim:")) return put(n, 0x45c5c0, i, (uint32_t)ATOI(0x45cefd, line + 11));
    if (IS("fadeframe:")) return put(n, 0x45c5a0, i, (uint32_t)ATOI(0x45cf43, line + 16));
    if (IS("normal_shade")) return put(n, 0x45c5e0, i, 0);
    if (IS("normal_add")) return put(n, 0x45c5e0, i, 1);
    if (IS("add_shade")) return put(n, 0x45c5e0, i, 2);
    if (IS("add_add")) return put(n, 0x45c5e0, i, 3);
    if (IS("col:")) return put(n, 0x45c370, i, parse_col(COL, line + 10));
    if (IS("colto:")) return put(n, 0x45c420, i, parse_col(COLTO, line + 12));
    if (IS("grp:")) {                                /* grp:NAME w,h -> the name's index (a known name: the prefix is enough) */
        char *tmp = line + 0x300;
        int32_t len = 0;
        while (line[10 + len] != ' ') { tmp[len] = line[10 + len]; len++; }
        tmp[len] = 0;
        for (int32_t k = 0; k != s_grp_n; k++) if (str_prefix(tmp, s_grp_name[k], len)) return put(n, 0x45c5c0, i, (uint32_t)k);
        n = put(n, 0x45c5c0, i, (uint32_t)s_grp_n);
        int32_t k = 0;
        for (; line[10 + k] != ' '; k++) s_grp_name[s_grp_n][k] = line[10 + k];
        s_grp_name[s_grp_n][k] = 0;
        s_grp_size[s_grp_n][0] = ATOI(0x45d25f, line + 10 + k + 1);
        s_grp_size[s_grp_n][1] = ATOI(0x45d27e, after(line + 10 + k + 1, ','));
        s_grp_n++;
        return n;
    }
    if (IS("disp")) return put(n, 0x45c2c0, i, 1);
#undef IS
    return n;
}

/* msg:S:F:text with <BR> (a new row), <KEY> (wait for confirm), <W> (10 ticks), <C> (hide the window after) */
static int32_t parse_msg(const char *line, int32_t n, int32_t *rows)
{
    int32_t a = ATOI(0x45d2fc, line + 4), b = ATOI(0x45d30a, line + 6), first = *rows, more = 0, col = 0;
    int key = 0, clear = 0, wait = 0;
    const char *p = line + 8;
    if (*p != 13) do {
        if (*p == '<') {
            if (p[1] == 'B' && p[2] == 'R') { p += 4; ++*rows; more++; col = 0; }   /* then the next byte, whatever it is */
            else if (p[1] == 'K' && p[2] == 'E' && p[3] == 'Y') { p += 5; key = 1; continue; }
            else if (p[1] == 'W') { p += 3; wait = 10; continue; }
            else if (p[1] == 'C') { p += 3; clear = 1; continue; }
        }
        s_ev_text[256 * *rows + col++] = (uint8_t)*p++;
    } while (*p != 13);
    ++*rows;
    n = put(n, 0x45c2a0, (uint32_t)a, (uint32_t)b);
    n = put(n, 0x45c220, (uint32_t)first, (uint32_t)more + 1);
    if (key) n = put(n, 0x45c1d0, 0, 0);
    if (clear) n = put(n, 0x45c280, 0, 0);
    if (wait) n = put(n, 0x45c600, (uint32_t)wait, 0);
    return n;
}

/* FUN_0045c6e0 */
uint32_t evt_parse_45c6e0(void)
{
    static const uint32_t FIN[4] = { 0x45ca6d, 0x45ca83, 0x45ca99, 0x45caad }, FOUT[4] = { 0x45cbb0, 0x45cbc6, 0x45cbdc, 0x45cbf0 };
    char *line = g_gate.buf(0x45c6e0u), *path = line + 0x200;   /* retail's frame: the line at entry - 0x400, the path - 0x200, a name - 0x100 */
    gc4(0x45c704, SPRINTF, A(path), A("iv/iv%d_%d.ivt"), (uint32_t)s_ev_bgm_a, (uint32_t)s_ev_bgm_b);
    uint32_t f = gc2(0x45c716, 0x4c2341u, A(path), A("rb"));
    uint32_t size, data;
    if (f != 0) {
        size = gc1(0x45c727, 0x42fd40u, f);
        data = gc1(0x45c733, 0x4c22adu, size);
        gc4(0x45c741, 0x4c21c5u, data, 1, size, f);
        gc1(0x45c747, 0x4c216fu, f);
    } else {
        data = gc1(0x45c756, 0x4c22adu, 0x10000);
        size = gc2(0x45c768, 0x430070u, A(path), data);
    }
    const char *d = (const char *)(uintptr_t)data;
    uint32_t pos = 0;
    int32_t n = 0, rows = 0, bg = 0;
    s_bg_n = 0; s_grp_n = 0;
    for (int last = 0; !last; ) {
        int32_t i = 0;
        for (;;) {                                   /* skips empty lines; the test is != (quirk: a step past the end reads on) */
            if (pos == size) { last = 1; break; }
            char c = d[pos];
            if (eol(c)) { if (i > 0) break; }
            else line[i++] = c;
            pos++;
        }
        pos++;
        if (eol(d[pos])) pos++;
        if (eol(d[pos])) pos++;
        line[i] = 13; line[i + 1] = 0;
#define IS(w) str_prefix(w, line, (int32_t)sizeof w - 1)
        if (IS("bgset:")) { n = put(n, 0x45c190, (uint32_t)bg++, 0); copy_line(s_bg_name[s_bg_n++], line + 6); }
        if (IS("polybg:")) { put(n, 0x45c190, 0, 0); copy_line(s_polybg_name[s_polybg_n++], line + 7); }   /* the command is overwritten by the next */
        if (IS("rmb:")) {
            uint32_t a = (uint32_t)ATOI(0x45c92f, line + 4) + 1;
            n = put(n, 0x45c1b0, a, (uint32_t)ATOI(0x45c94c, after(line + 4, ',')) + 1);
        }
        if (IS("bgscroll:")) n = put(n, 0x45c160, (uint32_t)atof_milli(0x45c989, line + 9), 0);
        if (IS("windowset:")) n = put(n, 0x45c170, 0, 0);
        if (IS("windowpos:")) n = put(n, 0x45c180, (uint32_t)ATOI(0x45ca0b, line + 10), 0);
        if (IS("fadein:")) {
            uint32_t t = (uint32_t)ATOI(0x45ca51, line + 7);
            n = put(n, 0x45c610, parse_col(FIN, after(line + 7, ':')), t);
        }
        if (IS("lightoff:")) n = put(n, 0x45c6b0, 0, 0);
        if (IS("lighton:")) {
            uint32_t a = (uint32_t)ATOI(0x45cb3b, line + 8);
            n = put(n, 0x45c680, a, (uint32_t)ATOI(0x45cb54, after(line + 8, ':')));
        }
        if (IS("fadeout:")) {
            uint32_t t = (uint32_t)ATOI(0x45cb94, line + 8);
            n = put(n, 0x45c640, parse_col(FOUT, after(line + 8, ':')), t);
        }
        if (IS("end:")) n = put(n, 0x45c670, 0, 0);
        if (IS("wait:")) n = put(n, 0x45c600, (uint32_t)ATOI(0x45cc7a, line + 5), 0);
        if (IS("se:")) n = put(n, 0x45c140, (uint32_t)ATOI(0x45ccbc, line + 3), 0);
        if (IS("chr:")) n = parse_chr(line, n);
        if (IS("msg:")) n = parse_msg(line, n, &rows);
#undef IS
    }
    gc1(0x45d497, 0x4c2140u, data);
    return 1;
}
