/* boss.c — src/boss.h. The six ticks are one shape with per-boss numbers; retail has them as six bodies, so every call keeps its
 * own site. After each call the tick re-reads 0x9dbe5b0 and the slot where retail does. */
#include "boss.h"
#include "gate.h"
#include "scene.h"
#include "x87.h"
#include "retail_data.h"

RETAIL_STATIC(0x9dbe5b0, int32_t, s_t, );           /* > 0: the boss is down; its tick */
RETAIL_STATIC(0x9dbe5b4, int32_t, s_leave, );       /* 0 → 119 → 120 (exit armed) → 121 (waits for the fade) */
RETAIL_STATIC(0x9dbe610, int32_t, s_9dbe610, );
RETAIL_STATIC(0x9b2740c, float, s_light, );         /* lead: scene light / fog levels, faded out */
RETAIL_STATIC(0x9b27410, float, s_light2, );
RETAIL_STATIC(0x9b272e4, int32_t, s_cam_on, );      /* 1: the camera below overrides the player's */
RETAIL_STATIC(0x9b27580, float, s_cam_pos, [3]);
RETAIL_STATIC(0x9b27598, uint32_t, s_cam_at, [3]);  /* raw floats (0, y, 0) */
RETAIL_STATIC(0x9b272b0, int32_t, s_practice, );    /* lead: nonzero outside the story (no slot writes, no leave) */
RETAIL_STATIC(0x9b272b8, int32_t, s_9b272b8, );
RETAIL_STATIC(0x9b273ec, int32_t, s_9b273ec, );
RETAIL_STATIC(0x9b2728c, int32_t, s_event, );

#define SLOT ((uint8_t *)&g_save_slot_dw[(uint32_t)g_slot * 4267u])
#define U16(p) (*(uint16_t *)(void *)(p))
#define F_220 0x435c0000u
#define F_64 0x42800000u
#define F_96 0x42c00000u
#define F_368 0x43b80000u
#define F_0_4 0x3ecccccdu
#define EQUIP_N 0x24   /* slot u16: how many items can be equipped */
#define STONE_N 0x26   /* slot u16: how many magic stones */

static void fade(float *l, float step, float lo)
{
    long double v = (long double)*l - step;
    *l = (float)v;
    if (v < lo) *l = lo;
}
static void cam_at(uint32_t y) { s_cam_on = 1; s_cam_at[0] = 0; s_cam_at[1] = y; s_cam_at[2] = 0; }

/* the orbit at t (k = t + 60): angle k · 0.002 + π (the cosine takes it rounded to float, the sine not), radius r − k / 100, height
 * h − k / 100 */
static void orbit_in(int32_t t, float r, float h)
{
    long double k = (long double)(t + 60), a = k * 0.002f + 3.14159274f;
    float af = (float)a;
    long double d = k * 0.01f;
    s_cam_pos[0] = (float)(x87_fsin(a) * r);
    s_cam_pos[1] = (float)(h - d);
    s_cam_pos[2] = (float)(x87_fcos(af) * (r - d));
}
/* … and its second half (t > 300): angle (200 − t) · 0.002, a fixed height */
static void orbit_out(int32_t t, float r, float h)
{
    long double a = (long double)(200 - t) * 0.002f;
    s_cam_pos[1] = h;
    s_cam_pos[0] = (float)(x87_fsin(a) * r);
    s_cam_pos[2] = (float)(x87_fcos(a) * (r - (long double)(t + 60) * 0.01f));
}
/* the camera's 600-tick loop, a flash at 299 / 599 */
static void orbit(int32_t t, uint32_t flash_site, float r, float h_in, float h_out)
{
    int32_t p = t % 600;
    if (p == 299 || p == 599) gc0(flash_site, 0x458e20u);
    if (p > 300) orbit_out(p, r, h_out);
    else orbit_in(p, r, h_in);
}
static void practice(int32_t t, int32_t end, uint32_t site)
{
    if (s_9b272b8 == 1) {
        if (t == end) s_t = 0;
    } else if (t == 290) {
        if (s_9b273ec == 0) s_9b273ec = 1;
    } else if (t > 290) gc0(site, 0x42d220u);
}
/* s_leave 1..120; nonzero: just armed the exit */
static int leave_count(uint32_t site)
{
    if (++s_leave != 120) return 0;
    gc2(site, 0x458680u, 0, 90);
    return 1;
}

/* FUN_0043f270 */
void boss_end_43f270(void)
{
    uint8_t *s = SLOT;
    if (s_t <= 0) return;
    int32_t t = ++s_t;
    if (t < 550) { gc4(0x43f2bb, 0x446a90u, 8, 4, 4, 0x3f800000u); t = s_t; }
    if (t > 450) fade(&s_light, 0.01f, 0.0f);
    cam_at(0x40400000u);
    orbit(t, 0x43f345, 20.0f, 20.0f, 15.0f);
    t = s_t;
    if (s_practice != 0) { practice(t, 560, 0x43f451); return; }
    if (s[0x37be] != 0) {   /* the ending event was seen: straight out */
        if (s_leave == 0) { s_leave = 1; return; }
        if (s_leave < 121) { leave_count(0x43f493); return; }
        if (gc0(0x43f4a1, 0x458830u) == 0) return;
        gc0(0x43f4ae, 0x461640u);
        gc0(0x43f4b3, 0x437690u);
        g_scene = 1; g_map = 0; s_practice = 0;
        gc0(0x43f4cc, 0x458b10u);
        gc2(0x43f4d4, 0x458790u, 0, 17);
        return;
    }
    if (t == 200) {
        if (U16(s + EQUIP_N) != 2) return;
        gc1(0x43f4fe, 0x407750u, F_0_4);
        gc4(0x43f514, 0x407070u, F_220, F_64, 0, 0x527540u);
        gc2(0x43f51b, 0x407730u, 1, 1);
        t = s_t;
    }
    if (t == 359) {
        if (U16(s + EQUIP_N) != 2) return;
        U16(s + EQUIP_N) = 3;
        gc1(0x43f549, 0x407140u, 0);
        t = s_t;
    }
    if (t == 520) {
        gc3(0x43f56a, 0x447400u, 1, 8, 0);
        t = s_t;
    }
    if (t <= 520 || s_event != 0) return;
    if (s_leave == 0) {
        if (U16(SLOT + EQUIP_N) != 2) s_leave = 119;
        return;
    }
    if (s_leave < 121) { leave_count(0x43f493); return; }
    if (gc0(0x43f5d0, 0x458830u) == 0) return;
    gc0(0x43f5d9, 0x461640u);
    gc0(0x43f5de, 0x437690u);
    g_scene = 1; g_map = 0; s_practice = 0;
    gc0(0x43f5f7, 0x458b10u);
    gc2(0x43f5ff, 0x458790u, 0, 17);
    s[0x37be] = 1;
}

/* FUN_0043f620 */
void boss_end_43f620(void)
{
    if (s_t <= 0) return;
    int32_t t = ++s_t;
    if (t > 230) fade(&s_light, 0.01f, 0.5f);
    cam_at(0x40c00000u);
    if (t <= 400) orbit_in(t, 16.0f, 12.0f);
    if (s_practice != 0) { practice(t, 360, 0x43f741); return; }
    uint8_t *s = SLOT;
    if (t == 200) {
        if (U16(s + EQUIP_N) != 4) return;
        gc1(0x43f780, 0x407750u, F_0_4);
        gc4(0x43f796, 0x407070u, F_220, F_64, 0, 0x527570u);
        gc2(0x43f79d, 0x407730u, 1, 1);
        gc1(0x43f7a7, 0x47b710u, 323);
        t = s_t;
    }
    if (t == 359) {
        if (U16(s + EQUIP_N) != 4) return;
        U16(s + EQUIP_N) = 5;
        gc1(0x43f7d6, 0x407140u, 0);
        t = s_t;
    }
    if (t == 400) {
        if (s[0x37f2] != 0) return;
        gc3(0x43f806, 0x447400u, 7, 4, 0);
        s[0x37f2] = 1;
        t = s_t;
    }
    if (t <= 400 || s_event != 0) return;
    if (s_leave == 0) {
        if (U16(SLOT + EQUIP_N) != 2) s_leave = 119;
        return;
    }
    if (s_leave < 121) { leave_count(0x43f880); return; }
    if (gc0(0x43f88c, 0x458830u) == 0) return;
    gc0(0x43f895, 0x461640u);
    gc0(0x43f89a, 0x437690u);
    g_scene = 1;
    g_map = (int32_t)gc1(0x43f8a7, 0x468770u, 42);
    s_practice = 0;
    gc0(0x43f8bb, 0x458b10u);
    gc2(0x43f8c4, 0x458790u, 0, 17);
}

/* FUN_0043f8d0 */
void boss_end_43f8d0(void)
{
    uint8_t *s = SLOT;
    if (s_t <= 0) return;
    int32_t t = ++s_t;
    if (t < 350) { gc4(0x43f91a, 0x446a90u, 8, 4, 4, 0x3f800000u); t = s_t; }
    if (t > 350) fade(&s_light, 0.01f, 0.0f);
    cam_at(0x40400000u);
    orbit(t, 0x43f9a3, 20.0f, 20.0f, 15.0f);
    t = s_t;
    if (s_practice != 0) { practice(t, 360, 0x43fab4); return; }
    if (t == 200) {
        if (U16(s + STONE_N) != 2) return;
        gc1(0x43fada, 0x407750u, F_0_4);
        gc4(0x43faf0, 0x407070u, F_96, F_368, 0, 0x5275a0u);
        gc1(0x43fafa, 0x47b710u, 323);
        t = s_t;
    }
    if (t == 359) {
        if (U16(s + STONE_N) != 2) return;
        U16(s + STONE_N) = 3;
        gc1(0x43fb28, 0x407140u, 0);
        t = s_t;
    }
    if (t == 400) {
        if (s[0x37c5] != 0) return;
        gc3(0x43fb57, 0x447400u, 2, 7, 0);
        t = s_t;
    }
    if (t <= 400 || s_event != 0) return;
    if (s_leave == 0) {
        if (U16(s + STONE_N) != 2) s_leave = 119;
        return;
    }
    if (s_leave < 121) {
        uint8_t *n = SLOT;
        if (!leave_count(0x43fbd6) || n[0x37c4] != 0) return;
        n[0x37c4] = 1; n[0x37af] = 1; n[0x37b6] = 1;
        return;
    }
    if (gc0(0x43fc02, 0x458830u) == 0) return;
    gc0(0x43fc0b, 0x461640u);
    gc0(0x43fc10, 0x437690u);
    g_scene = 1; g_map = 0; s_practice = 0;
    gc0(0x43fc33, 0x458b10u);
    if (s[0x37c5] == 1) gc2(0x43fc45, 0x458790u, 0, 17);
}

/* FUN_0043fc60 */
void boss_end_43fc60(void)
{
    if (s_t <= 0) return;
    int32_t t = ++s_t;
    if (t < 350) { gc4(0x43fc8a, 0x446a90u, 8, 4, 4, 0x3f800000u); t = s_t; }
    if (t > 350) fade(&s_light, 0.01f, 0.0f);
    cam_at(0x40400000u);
    orbit(t, 0x43fd0f, 20.0f, 20.0f, 15.0f);
    t = s_t;
    if (s_practice != 0) { practice(t, 360, 0x43fe08); return; }
    if (t <= 400 || s_event != 0) return;
    if (s_leave == 0) { s_leave = 119; return; }
    if (s_leave >= 121 || ++s_leave != 120) return;
    gc3(0x43fe53, 0x458c70u, (uint32_t)g_map + 1u, 0, 0);
    gc0(0x43fe5b, 0x46ea50u);
    s_9dbe610 = 1;
}

/* FUN_0043fe70 */
void boss_end_43fe70(void)
{
    uint8_t *s = SLOT;
    if (s_t <= 0) return;
    int32_t t = ++s_t;
    if (t < 350) { gc4(0x43febb, 0x446a90u, 8, 4, 4, 0x3f800000u); t = s_t; }
    if (t > 350) fade(&s_light, 0.01f, 0.0f);
    cam_at(0x41700000u);
    orbit(t, 0x43ff45, 30.0f, 10.0f, 5.0f);
    t = s_t;
    if (s_practice != 0) { practice(t, 360, 0x44005b); return; }
    if (t == 200) {
        if (U16(s + EQUIP_N) != 3) return;
        gc1(0x440082, 0x407750u, F_0_4);
        gc4(0x440098, 0x407070u, F_220, F_64, 0, 0x5275dcu);
        gc2(0x44009f, 0x407730u, 1, 1);
        gc1(0x4400a9, 0x47b710u, 323);
        t = s_t;
    }
    if (t == 359) {
        if (U16(s + EQUIP_N) != 3) return;
        U16(s + EQUIP_N) = 4;
        gc1(0x4400d7, 0x407140u, 0);
        t = s_t;
    }
    if (t == 400) {
        if (s[0x37cb] != 0) return;
        gc3(0x440106, 0x447400u, 3, 7, 0);
        s[0x37cb] = 1;
        t = s_t;
    }
    if (t <= 400 || s_event != 0) return;
    if (s_leave == 0) {
        if (U16(s + EQUIP_N) != 3) s_leave = 119;
        return;
    }
    if (s_leave < 121) {
        uint8_t *n = SLOT;
        if (leave_count(0x440188) && n[0x37cd] == 0 && n[0x37cf] == 0) n[0x37cc] = 1;
        return;
    }
    if (gc0(0x4401b0, 0x458830u) == 0) return;
    gc0(0x4401b9, 0x461640u);
    gc0(0x4401be, 0x437690u);
    g_scene = 1; g_map = 0; s_practice = 0;
    gc0(0x4401d7, 0x458b10u);
    gc2(0x4401df, 0x458790u, 0, 17);
}

/* FUN_004401f0 */
void boss_end_4401f0(void)
{
    uint8_t *s = SLOT;
    if (s_t <= 0) return;
    int32_t t = ++s_t;
    if (t < 350) { gc4(0x44023b, 0x446a90u, 8, 4, 4, 0x3f800000u); t = s_t; }
    if (t > 350) fade(&s_light, 0.01f, 0.0f);
    if (t > 100) fade(&s_light2, 0.005f, 0.0f);
    cam_at(0x40400000u);
    orbit(t, 0x4402f3, 20.0f, 20.0f, 15.0f);
    t = s_t;
    if (s_practice != 0) { practice(t, 460, 0x4403ff); return; }
    if (t == 200) {
        if (U16(s + STONE_N) != 3) return;
        gc4(0x440432, 0x407070u, F_96, F_368, 0, 0x5275f4u);
        t = s_t;
    }
    if (t == 359) {
        if (U16(s + STONE_N) != 3) return;
        U16(s + STONE_N) = 4;
        gc1(0x440460, 0x407140u, 0);
        t = s_t;
    }
    if (t == 400) {
        if (s[0x37d4] != 0 || s[0x37d5] != 0) return;
        gc3(0x44049e, 0x447400u, 4, 7, 2);
        t = s_t;
    }
    if (t <= 400 || s_event != 0) return;
    if (s_leave == 0) {
        if (U16(s + STONE_N) != 3) s_leave = 119;
        return;
    }
    if (s_leave < 121) {
        uint8_t *n = SLOT;
        if (!leave_count(0x44051e)) return;
        if (n[0x37d4] == 0 && n[0x37d5] == 0) { n[0x37d4] = 1; n[0x37d5] = 1; }
        n[0x37b8] = 1; n[0x37ba] = 1;
        return;
    }
    if (gc0(0x440558, 0x458830u) == 0) return;
    gc0(0x440561, 0x461640u);
    gc0(0x440566, 0x437690u);
    g_scene = 1; s_practice = 0;
    if (s[0x37d4] == 1 && s[0x37d5] == 1) {
        g_map = (int32_t)gc1(0x44058d, 0x468770u, 33);
        gc0(0x44059a, 0x458b10u);
        return;
    }
    g_map = 0;
    gc0(0x4405ab, 0x458b10u);
    gc2(0x4405b3, 0x458790u, 0, 17);
}

/* the small callees */
RETAIL_STATIC(0x9b2755c, uint32_t, s_shake, [7]);
uint32_t cam_shake_446a90(uint32_t a, uint32_t b, uint32_t c, uint32_t d)
{
    s_shake[0] = a; s_shake[4] = b;
    s_shake[1] = 0; s_shake[2] = 0; s_shake[3] = 0;
    s_shake[5] = c; s_shake[6] = d;
    return d;
}

RETAIL_STATIC(0x9b277b8, int32_t, s_9b277b8, );
RETAIL_STATIC(0x9dc100c, int32_t, s_9dc100c, );   /* scene.c: > 0: counts 1..31, then 0 */
uint32_t crossfade_start(void)
{
    if (s_9b277b8 != 1) s_9dc100c = 1;
    return 1;
}

RETAIL_STATIC(0x4df4c0, uint32_t, s_4df4c0, );
RETAIL_STATIC(0x57cde0, uint32_t, s_57cde0, [2]);
uint32_t bubble_set_407750(uint32_t f) { return s_4df4c0 = f; }
uint32_t bubble_set_407730(uint32_t a, uint32_t b) { s_57cde0[0] = a; s_57cde0[1] = b; return a; }

RETAIL_STATIC(0x9b273b0, int32_t, s_map_n, );
RETAIL_STATIC(0x9c5b01c, int32_t, s_map_kind, [1742 * 64]);
int32_t map_by_kind(int32_t kind)
{
    int32_t i = 0;
    if (s_map_n != 0) do { if (s_map_kind[(uint32_t)i * 1742u] == kind) break; } while (++i != s_map_n);
    return i;
}
