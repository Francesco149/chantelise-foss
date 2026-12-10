/* title.c — src/title.h */
#include "title.h"
#include "gate.h"
#include "scene.h"
#include "pacer.h"
#include "retail_data.h"

RETAIL_STATIC(0x9e9f204, int32_t, s_9e9f204, );
RETAIL_STATIC(0x9e9f208, int32_t, s_9e9f208, );
RETAIL_STATIC(0x5319d4, int32_t, s_bgm_pick, );                /* retail .data: −1 */
RETAIL_STATIC(0x5319dc, const int32_t, s_bgm_tab, [16]);        /* 8-byte records, the id first (size: not RE'd) */

/* FUN_0047c610 */
int32_t title_bgm_select(void)
{
    if (s_9e9f204 == 10 && s_9e9f208 == 4) return s_bgm_tab[2 * s_bgm_pick];
    return -1;
}

RETAIL_STATIC(0x9e9f1fc, int32_t, s_title_idle, );     /* scene.c / audio.c: title idle counter */
RETAIL_STATIC(0x9e9f22c, int32_t, s_9e9f22c, );
RETAIL_STATIC(0x9e9f200, int32_t, s_9e9f200, [11]);    /* 0x9e9f200..0x9e9f228 (holds s_9e9f204 / s_9e9f208) */
RETAIL_STATIC(0x9e9f1d8, int32_t, s_menu_item, [7]);   /* the title menu's rows (item ids) */
RETAIL_STATIC(0x9e9f1f4, int32_t, s_menu_n, );
RETAIL_STATIC(0x9e9f1d4, float, s_menu_dy, );
RETAIL_STATIC(0x9c5a95c, uint16_t, s_unlock_a, );      /* lead: cleared-game unlocks (leg 19: Event Player / Jukebox) */
RETAIL_STATIC(0x9c5a95e, uint8_t, s_unlock_b, );
RETAIL_STATIC(0x5319b8, const uint32_t, s_menu_x, ) = 0x435c0000u;   /* 220.0f, passed raw */
#define K_270 270.0f   /* 0x4d5b6c */

/* FUN_0047c4f0 */
uint32_t title_menu_init(void)
{
    s_title_idle = 0; s_9e9f22c = 0;
    for (int i = 0; i < 11; i++) s_9e9f200[i] = 0;
    gc0(0x47c541, 0x479030u);
    gc0(0x47c546, 0x4648b0u);
    s_menu_item[0] = 0; s_menu_item[1] = 1; s_menu_item[2] = 2;
    int32_t n = 3;
    if (s_unlock_a != 0) { s_menu_item[3] = 3; s_menu_item[4] = 6; n = 5; }
    if (s_unlock_b != 0) s_menu_item[n++] = 4;
    s_menu_item[n++] = 5;
    s_menu_n = n;
    s_menu_dy = n == 4 ? 22.0f : n == 5 ? 11.0f : n == 7 ? -30.0f : 0.0f;
    float y = (float)((long double)s_menu_dy + K_270);
    uint32_t yb; __builtin_memcpy(&yb, &y, 4);
    return gc2(0x47c600, 0x430740u, s_menu_x, yb);
}

/* FUN_00430740(x, y): the menu hand's position (lead): (x, y) twice, raw dwords; → y */
RETAIL_STATIC(0x9ab1f0c, uint32_t, s_hand, [7]);   /* [0] x [1] y; [3] x [4] y; [6] 0 */
uint32_t menu_hand_set(uint32_t x, uint32_t y)
{
    s_hand[3] = x; s_hand[4] = y; s_hand[0] = x; s_hand[1] = y;
    s_hand[6] = 0;
    return y;
}

/* FUN_00479030: the 512 20-byte records at 0x9e89318 off, 4 counters 0, then the glyph font (tail jmp) */
RETAIL_STATIC(0x9e89318, uint32_t, s_9e89318, [512][5]);
RETAIL_STATIC(0x9e9e694, uint32_t, s_9e9e694, [4]);
uint32_t menu_reset(void)
{
    for (int i = 0; i < 512; i++) s_9e89318[i][0] = 0;
    for (int i = 0; i < 4; i++) s_9e9e694[i] = 0;
    return gc0(0x47905b, 0x406310u);
}

RETAIL_STATIC(0x9b2741c, int32_t, s_op_kind, );        /* assets.c */
RETAIL_STATIC(0x9e6f6e8, int32_t, s_op_t, );
RETAIL_STATIC(0x52c1a0, const char, s_fmt_op, [14]) = "OPENCOUNT:%4d";
#define A(p) ((uint32_t)(uintptr_t)(p))

/* 0x4678e0 (the first jmp's target): the normal new game */
static void prologue_voiced(int n)
{
    static const struct { int32_t t; uint32_t se, site; } k_se[13] = {
        { 100, 516, 0x4679a1 }, { 900, 517, 0x4679ba }, { 1360, 544, 0x4679d3 }, { 1700, 543, 0x4679ec }, { 2500, 518, 0x467a05 },
        { 3300, 519, 0x467a1e }, { 4100, 520, 0x467a37 }, { 5150, 521, 0x467a50 }, { 5805, 481, 0x467a69 }, { 5950, 522, 0x467a82 },
        { 6430, 523, 0x467a9b }, { 7070, 524, 0x467ab4 }, { 7710, 525, 0x467acd },
    };
    char *b = g_gate.buf(0x4678c0u);
    gc3(0x467913, 0x4c238fu, A(b), A(s_fmt_op), (uint32_t)s_op_t);
    dbg_text_put(10, 20, b);
    do {
        if (++s_op_t <= 0) continue;
        s_9e9f22c = 0;
        if (s_op_t == 4680) gc2(0x46795f, 0x458680u, 1, 120);
        if (s_op_t == 4800) gc2(0x467977, 0x458790u, 1, 120);
        if (s_op_t == 8360) gc2(0x46798b, 0x458680u, 0, 16);
        for (int i = 0; i < 13; i++) if (s_op_t == k_se[i].t) gc1(k_se[i].site, 0x47b710u, k_se[i].se);
        if (s_op_t > 8360 && gc0(0x467add, 0x458830u) != 0) {
            g_scene = 1;
            gc0(0x467af0, 0x45fae0u);
            gc2(0x467af9, 0x458790u, 0, 120);
        }
    } while (--n != 0);
}

/* FUN_004678c0 (its second half, the extra prologue: no scenario reaches it, unverified) */
void prologue_tick(void)
{
    uint16_t h = g_pad[0].held;
    int32_t n = h & 0x40 ? 40 : h & 0x20 ? 10 : 1;
    if (s_op_kind == 1) { prologue_voiced(n); return; }
    if (s_op_t + n > 5759) {
        n = 5759 - s_op_t;
        if (n < 1) n = 1;
    }
    do {
        if (++s_op_t <= 0) continue;
        if (s_op_t == 5759) gc0(0x467b81, 0x458e20u);
        if (s_op_t == 5760) {
            g_scene = 1;
            gc0(0x467b9e, 0x45fae0u);
        }
    } while (--n != 0);
    char *b = g_gate.buf(0x4678c0u);
    gc3(0x467bb8, 0x4c238fu, A(b), A(s_fmt_op), (uint32_t)s_op_t);
    dbg_text_put(10, 20, b);
}
