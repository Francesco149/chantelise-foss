/* fieldparts.c — src/fieldparts.h. Names: leads. */
#include "fieldparts.h"
#include "gate.h"
#include "x87.h"

#define B(a) (*(uint8_t *)(uintptr_t)(a))
#define I(a) (*(int32_t *)(uintptr_t)(a))
#define W(a) (*(uint32_t *)(uintptr_t)(a))
#define F(a) (*(float *)(uintptr_t)(a))
#define HER_X F(0x9c48d90u)
#define HER_Z F(0x9c48d98u)
#define SLOT (0x9c3c368u + 17068u * W(0x9b272acu))
#define MAP W(0x9b272dcu)
#define KIND I(0x9c5b01cu + 6968u * MAP)             /* the map's kind */
#define ROUND I(0x9b272b8u)                          /* 1: practice against lords */
#define MARK(i) I(0x9dbe6bcu + 4 * (uint32_t)(i))
#define LESSON I(0x9dbe64cu)
#define LESSON_SAID (I(0x9dbe650u) == I(0x5293fcu + 4 * LESSON))   /* its text has been read out */
#define LESSON_WAIT I(0x9dbe664u)
#define NOTICE(site, id) gc2(site, 0x46ec70u, id, 180)

static uint32_t bits(long double v) { float f = (float)v; uint32_t u; __builtin_memcpy(&u, &f, 4); return u; }
static int32_t near_(uint32_t xz, float r)
{
    const long double dx = (long double)F(xz) - HER_X, dz = (long double)F(xz + 4) - HER_Z;
    return x87_fsqrt(dz * dz + dx * dx) < r;
}

/* FUN_0044b520 */
void lesson_next(void)
{
    I(0x9dbe654u) = 0;
    LESSON++;
    I(0x9dbe660u) = 1;
    gc1(0x44b546, 0x47b710u, 0x16b);
}
/* FUN_0044b550 */
void lesson_talked(void)
{
    if ((LESSON != 9 && LESSON != 11) || !LESSON_SAID) return;
    if (LESSON == 9) {
        if (I(0x9c48e04u) != 1) return;
        gc0(0x44b57e, 0x44b520u);
        LESSON_WAIT = 10;
    }
    if (LESSON == 11 && I(0x9c48e04u) == 2) {
        gc0(0x44b5a0, 0x44b520u);
        LESSON_WAIT = 60;
    }
}
/* FUN_0044b5b0 */
void lesson_cleared(void)
{
    if ((LESSON != 8 && LESSON != 10) || !LESSON_SAID) return;
    uint32_t lying = 0;
    for (uint32_t i = 0; i != W(0x57fd08u); i++) lying += I(0x9cd2830u + 128 * i) != -1;
    if (lying != 0) return;
    gc0(0x44b5f3, 0x44b520u);
    LESSON_WAIT = 10;
}
#define LESSON_FN(name, n, site) void name(void) { if (LESSON == (n) && LESSON_SAID) { gc0(site, 0x44b520u); LESSON_WAIT = 10; } }
/* FUN_0044b610 */
LESSON_FN(lesson_0, 0, 0x44b628)
/* FUN_0044b640 */
LESSON_FN(lesson_1, 1, 0x44b658)
/* FUN_0044b670 */
LESSON_FN(lesson_2, 2, 0x44b688)
/* FUN_0044b6a0 */
void lesson_3(void)
{
    if (LESSON != 3 || !LESSON_SAID || ++I(0x9dbe670u) != 60) return;
    gc0(0x44b6c8, 0x44b520u);
    LESSON_WAIT = 10;
}
/* FUN_0044b6e0 */
LESSON_FN(lesson_4, 4, 0x44b6f8)
/* FUN_0044b710 */
LESSON_FN(lesson_5, 5, 0x44b728)
/* FUN_0044b740 */
LESSON_FN(lesson_6, 6, 0x44b758)

/* FUN_0046e9d0 */
void lying_taken(void)
{
    const uint32_t it = 0x9cd2808u + 128 * W(0x9c48dc0u);
    const uint32_t kind = W(it + 0x28);
    if (kind > 3) {
        gc1(0x46e9f7, 0x46e770u, kind);
        I(it + 0x28) = -1;
        gc0(0x46ea06, 0x44b5b0u);
        return;
    }
    for (uint32_t p = 0x9c48dd8u; p != 0x9c48dc4u; p -= 4) W(p) = W(p - 4);
    W(0x9c48dc4u) = W(it + 0x28);
    gc1(0x46ea2f, 0x47b710u, 0x15f);
    I(it + 0x28) = -1;
    gc0(0x46ea3e, 0x44b5b0u);
}

/* FUN_0046fb00 */
void pair_clip(uint32_t rec, uint32_t clip)
{
    if (W(rec + 0x60 + 4 * W(rec + 0x5c)) == clip) return;
    const uint32_t side = W(rec + 0x5c) ^= 1;
    F(rec + 0x58) = side == 0 ? 1.0f : 0.0f;
    W(rec + 0x60 + 4 * side) = clip;
    W(rec + 0x68 + 4 * side) = 0;
}

static void light_puff(uint32_t site, uint32_t kind, uint32_t size, uint32_t n)
{
    const uint32_t a[7] = { 0, 0, 0x40a00000u, 0, kind, size, n };
    gcn(site, 0x443b50u, 7, a);
}
/* FUN_00471060 */
void light_hit(int32_t from)
{
    uint32_t p = 0x580150u;
    while (W(p + 4) == 0 || I(p) != 62) { p += 2848; if (p == 0x5d9150u) return; }
    I(p + 0x608) = 1;
    I(p + 0x600) = 0;
    if (from == 0) I(p + 0x668) = 2;
    else if (from == 1) I(p + 0x668) = 3;
    else if (from == 2) I(p + 0x668) = 0;
    else if (from == 3) I(p + 0x668) = 1;
    light_puff(0x4710eb, 105, 0x3eb33333u, 1);
    light_puff(0x471101, 106, 0, 64);
    light_puff(0x47111a, 107, 0x3eb33333u, 1);
    light_puff(0x471136, 107, 0x3eb33333u, 1);
    light_puff(0x47114f, 107, 0x3eb33333u, 1);
    gc1(0x471159, 0x47b710u, 0x293);
    gc1(0x471163, 0x47b710u, 0x227);
}

/* FUN_00471170 */
void thrown_tick(uint32_t r)
{
    if (I(r + 0x54) != 1) return;
    I(r + 0x50)++;
    gc2(0x471189, 0x46fb00u, r, 0);
    if (I(r + 0x50) == 1) {
        F(r + 0x30) = (float)x87_fpatan(F(r + 4), F(r + 12));
        W(r + 0x14) = 0x3e99999au;
        F(r + 0x10) = (float)((long double)F(r + 4) * -0.008333333767950535f);
        F(r + 0x18) = (float)((long double)F(r + 12) * -0.008333333767950535f);
    }
    const uint32_t a[3] = { W(r + 0x2c), W(r + 0x30), 0x3d1a6a63u };
    F(r + 0x2c) = (float)g_gate.callf(0x4711d0, 0x46c890u, 3, a);
    F(r + 4) = (float)((long double)F(r + 0x10) + F(r + 4));
    F(r + 8) = (float)((long double)F(r + 8) + F(r + 0x14));
    F(r + 12) = (float)((long double)F(r + 0x18) + F(r + 12));
    F(r + 0x14) = (float)((long double)F(r + 0x14) * 0.9800000190734863f - 0.004999999888241291f);
}

/* FUN_00446ad0 */
void marks_stood(void)
{
    const int32_t kind = KIND;
    if (kind == 3) {
        if (HER_X > -30.0f && HER_X < 30.0f && HER_Z > 3.0f && HER_Z < 34.0f) gc0(0x446b40, 0x446dd0u);
    } else if (kind == 10)
        for (uint32_t i = 0; i != 5; i++) if (near_(0x527678u + 8 * i, 8.0f)) MARK(i) = 1;
}

/* FUN_00407670 */
void name_show(uint32_t ticks, uint32_t kind)
{
    if (ROUND != 0) return;
    I(0x57cdf0u) = 1;
    W(0x57cdf4u) = ticks;
    W(0x57cdf8u) = kind;
}
/* FUN_00407770 */
void bubble_at(uint32_t x, uint32_t y) { W(0x57cda4u) = x; W(0x57cda8u) = y; }
/* FUN_00407790 */
int32_t bubble_read(void)
{
    if (I(0x57cdd8u) == 0) return 1;
    const int32_t t = I(0x57cdd8u) - 10;
    int32_t letters = 0;
    for (uint32_t i = 0; i != W(0x57cdc4u); i++) letters += I(0x57cdacu + 4 * i);
    if (I(0x9c5a958u) < 0) I(0x9c5a958u) = 0;
    else if (I(0x9c5a958u) > 2) I(0x9c5a958u) = 2;
    const float own = F(0x57cde8u), pace = own != 0.0f ? own : F(0x4df4c4u + 4 * W(0x9c5a958u));   /* the text speed */
    return (long double)letters < (long double)t * pace;
}
/* FUN_00447d80 */
uint32_t field_9dbe614(void) { return W(0x9dbe614u); }
/* FUN_004566c0 */
void summon_count(void) { I(0x9dbe76cu)++; }
/* FUN_004678b0 */
void clear_9e6f6e8(void) { I(0x9e6f6e8u) = 0; }

/* FUN_004011f0 */
void hidden_4(void)
{
    if (KIND != 4 || ++I(0x539c08u) != 2) return;
    I(0x539c08u) = 0;
    NOTICE(0x401232, 0xcc);
}
/* FUN_00401240 */
void hidden_23(void)
{
    if (KIND != 23 || ++I(0x539c1cu) != 1) return;
    I(0x539c1cu) = -3;
    NOTICE(0x401282, 0xdf);
}
/* FUN_004012e0 */
void hidden_14_15(void)
{
    if (KIND == 14 && ++I(0x539c1cu) == 5) { I(0x539c1cu) = -3; NOTICE(0x401323, 0xd6); }
    if (KIND == 15 && ++I(0x539c1cu) == 3) { I(0x539c1cu) = -10; NOTICE(0x40136c, 0xd7); }
}
/* FUN_00401380 */
void hidden_12(void)
{
    if (KIND != 12 || ++I(0x539c24u) != 1) return;
    I(0x539c24u) = -3;
    NOTICE(0x4013c2, 0xd4);
}
/* FUN_004015a0 */
void hidden_44(void) { if (KIND == 44 && ++I(0x539c14u) == 5) NOTICE(0x4015d8, 0xf4); }

/* FUN_0041bb30 */
void clip_to(uint32_t e, uint32_t clip)
{
    const uint32_t side = W(e + 0x2c) ^= 1;
    F(e + 0x28) = side == 0 ? 1.0f : 0.0f;
    W(e + 0x30 + 4 * side) = clip;
    W(e + 0x50 + 4 * side) = 0;
}
static void four_clips(uint32_t site, uint32_t e) { gc5(site, 0x420dd0u, e, W(e + 0xa34), W(e + 0xa38), W(e + 0xa3c), W(e + 0xa40)); }
static void all_clips(uint32_t e, int32_t clip) { for (uint32_t i = 0; i != 16; i += 4) I(e + 0xa34 + i) = clip; }
static void clock_0(uint32_t e) { I(e + 0x50 + 4 * W(e + 0x2c)) = 0; }
/* FUN_00420f00 */
void jelly_arm(uint32_t e, int32_t side)
{
    const uint32_t i = side == 1 ? 0 : 4;
    I(e + 0xa3c + i) = side == 1 ? 4 : 5;
    I(e + 0xa54 + i) = 0;
    I(e + 0xa4c + i) = 1;
    four_clips(0x420f64, e);
}
/* FUN_00420f70 */
void jelly_struck(uint32_t e)
{
    const int32_t clip = I(e + 0xa34);
    I(e + 0x430) = 0;
    if (I(e + 0xa18) != 1) { I(e + 0xa2c) = 0; I(e + 0xa34) = 11; clock_0(e); }
    else if (clip == 8) { I(e + 0xa20) = 0; all_clips(e, 12); }
    else if (clip == 12) clock_0(e);
    else if (clip != 9 && clip != 7) { I(e + 0xa1c) = 0; all_clips(e, 7); }
    four_clips(0x421028, e);
}
/* FUN_00421740 */
void wyvern_struck(uint32_t e)
{
    switch (I(e + 0x420)) {
    case 0x30: case 0x31: case 0x5b: case 0x5c: case 0x5e: case 0x5f: I(e + 0xa1c) = 1; return;
    }
    if (I(e + 0xa28) != 0) return;
    I(e + 0x438) += 40;
    if (I(e + 0x438) <= 30) return;
    I(e + 0x438) = 0;
    gc2(0x421795, 0x41bae0u, e, 1);
    I(e + 0x430) = 0; I(e + 0xa20) = 0; I(e + 0xa24) = 0;
    I(e + 0xa28) = 1; I(e + 0xab8) = 1;
}
/* FUN_00424b70 */
void crab_struck(uint32_t e)
{
    if (I(e + 0xa18) == 6) {
        if (I(e + 0xa20) == 1) { gc2(0x424b8a, 0x41bb30u, e, 10); I(e + 0xa24) = 0; }
        return;
    }
    I(e + 0x438) += 40;
    if (I(e + 0x438) <= 70) return;
    I(e + 0x438) = 0;
    gc2(0x424bc1, 0x41bb30u, e, 7);
    I(e + 0x430) = 60;
    if (I(e + 0xa18) != 0) { I(e + 0xa1c) = 0; I(e + 0xa18) = 9; }
}
/* FUN_00429dc0 */
int32_t held_by(uint32_t e)
{
    int32_t n = 0;
    for (uint32_t p = 0x5dbc24u; p != 0x5ddc24u; p += 8) {
        n += W(p) == e;
        if (W(p) == ~0u) return n;
    }
    return 0;
}
/* FUN_004237f0 */
void still_struck(uint32_t e) { I(e + 0x430) = 0; }

/* FUN_00438360 */
int32_t barrel_holds(int32_t barrel)
{
    for (uint32_t p = 0x5274a4u; I(p) != -1; p += 12) if (I(p) == KIND && I(p + 4) == barrel) return I(p + 8);
    return -1;
}
/* FUN_00446760 */
int32_t lying_put(uint32_t unused, uint32_t x, uint32_t y, uint32_t z, uint32_t kind)
{
    (void)unused;
    for (int32_t i = 0; i != 512; i++) {
        const uint32_t p = 0x9cd2808u + 128 * (uint32_t)i;
        if (I(p + 0x28) != -1) continue;
        W(p) = x; W(p + 4) = y; W(p + 8) = z;
        W(p + 0x0c) = 0; W(p + 0x10) = 0; W(p + 0x14) = 0; W(p + 0x2c) = 0;
        W(p + 0x28) = kind;
        F(p + 0x30) = 1.0f;
        W(p + 0x38) = 2;
        return i;
    }
    return -1;
}
/* FUN_00446d70 */
uint32_t found_before(int32_t kind) { return B(SLOT + 0x3738 + (uint32_t)kind); }
/* FUN_00446da0 */
void built_chest_opened(void) { B(SLOT + 0x36d4 + MAP) = 2; }
/* FUN_00447440 */
void warp_arm(uint32_t a, uint32_t b, uint32_t c, uint32_t d, uint32_t e, uint32_t f)
{
    W(0x9dbe620u) = a; W(0x9dbe624u) = b; W(0x9dbe628u) = c;
    I(0x9dbe61cu) = 1;
    W(0x9dbe600u) = d; W(0x9dbe604u) = e; W(0x9dbe5ecu) = f;
}
/* FUN_004554f0 */
void shade_fell(const int32_t *e)
{
    if (KIND != 37) return;
    if (*e == 61) MARK(0) = 1;
    if (*e == 58) MARK(1) = 1;
    if (*e == 60) MARK(2) = 1;
}
/* FUN_00479510 */
void shop_open(uint32_t kind)
{
    gc0(0x479511, 0x479030u);
    W(0x9e9e678u) = kind;
    I(0x9e9e674u) = 0;
    gc1(0x479528, 0x479570u, kind);
    gc0(0x479530, 0x479480u);
    I(0x9e9e680u) = 0;
    I(0x9e8bb10u) = 0; I(0x9e8bb14u) = 0; I(0x9e8bb08u) = 0; I(0x9e8bb0cu) = 0;
    I(0x9e9e684u) = 0; I(0x9e9e688u) = 0;
}

static int32_t jumps_out(uint32_t site, uint32_t e, uint32_t kind)
{
    const uint32_t a[5] = { 0x9c48b88u, W(e), bits((long double)F(e + 4) + 0.5f), W(e + 8), kind };
    return (int32_t)gcn(site, 0x446760u, 5, a);
}
static uint32_t first_time(uint32_t flag, uint32_t kind)   /* 103 (item 96, a Thankful Statue) when it was had before */
{
    const uint8_t had = B(flag);
    B(flag) = 1;
    return had ? 103 : kind;
}
/* FUN_00437ef0 */
void chest_opened(uint32_t e)
{
    static const uint8_t in_map[48] = {
        103, 105, 95, 23, 7, 47, 15, 39, 95, 55, 24, 8, 95, 32, 40, 47, 58, 47, 41, 73, 17, 51, 9, 96,
        68, 47, 33, 97, 76, 34, 42, 57, 18, 47, 35, 78, 11, 98, 27, 19, 57, 57, 47, 131, 80, 47, 65, 100 };
    const uint32_t s = SLOT;
    I(0x9b273f4u) = 150;
    if (ROUND == 1) {                                /* the prizes of the practice rounds */
        uint32_t kind = 103;
        switch (I(0x9b272bcu)) {
        case 9: kind = first_time(s + 0x37fc, 66); break;
        case 19: kind = first_time(s + 0x381d, 101); B(s + 0x37fd) = 1; break;
        case 29: kind = first_time(s + 0x381e, 67); B(s + 0x37fe) = 1; break;
        case 39: kind = first_time(s + 0x37ff, 28); break;
        case 49: kind = first_time(s + 0x3800, 12); break;
        case 59: kind = first_time(s + 0x3801, 82); break;
        }
        jumps_out(0x438010, e, kind);
        return;
    }
    const uint32_t map = (uint32_t)KIND;
    if (I(e + 0x88) == 7) {                          /* the chest built into the map */
        uint32_t kind = 0;
        if (map == 3) kind = 31;
        else if (map == 8) kind = 90;
        else if (map >= 10 && map <= 16) kind = 15;
        else if (map >= 18 && map <= 24) kind = 60;
        else if (map >= 26 && map <= 32) kind = 26;
        jumps_out(0x438097, e, kind);
        gc0(0x43809f, 0x446da0u);
        return;
    }
    uint32_t kind = map < 48 ? in_map[map] : 47;
    if (gc1(0x438219, 0x446d70u, map) != 0) kind = 103;
    const int32_t at = jumps_out(0x438244, e, kind);
    if (at >= 0) I(0x9cd2840u + 128 * (uint32_t)at) = 3;
}
