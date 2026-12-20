/* caverns.c — src/caverns.h. Names: leads. */
#include "caverns.h"
#include "crt.h"
#include "gate.h"
#include "pacer.h"
#include "rng.h"
#include "x87.h"

#define I(a) (*(int32_t *)(uintptr_t)(a))
#define W(a) (*(uint32_t *)(uintptr_t)(a))
#define F(a) (*(float *)(uintptr_t)(a))
#define B(a) (*(uint8_t *)(uintptr_t)(a))
#define HER_X F(0x9c48d90u)
#define HER_Y F(0x9c48d94u)
#define HER_Z F(0x9c48d98u)
#define SLOT (0x9c3c368u + 17068u * W(0x9b272acu))
#define MAP W(0x9b272dcu)
#define KIND W(0x9c5b01cu + 6968u * MAP)
#define PRACTICE I(0x9b272b0u)
#define TICKS I(0x9b27398u)
#define CLEARED I(0x9dbe614u)
#define FROM_BACK I(0x9dbe610u)
#define MARK(i) I(0x9dbe6bcu + 4 * (uint32_t)(i))
#define REACHED(s) B((s) + 0x3a70 + KIND)
#define BEATEN(s) B((s) + 0x3ad4 + KIND)

typedef struct way { uint32_t drawn, warp, back, warp_on, back_on; } way;               /* the call sites of one way on */
typedef struct out { uint32_t done, unload, load, open, close; } out;                   /* … of one way out */

static uint32_t bits(long double v) { float f = (float)v; uint32_t u; __builtin_memcpy(&u, &f, 4); return u; }

static void beaten(uint32_t s)
{
    for (uint32_t e = 0x580154u; e != 0x5d9154u; e += 2848) if (I(e) != 0) return;
    if (CLEARED == 0) { CLEARED = 1; I(0x9b27404u) = 120; I(0x9b27408u) = 0; }
    if (PRACTICE == 0) BEATEN(s) = 1;
}
static int32_t marks(int32_t n)
{
    int32_t set = 0;
    for (int32_t i = 0; i != n; i++) set += MARK(i) != 0;
    return set;
}
static void named(uint32_t site) { if (PRACTICE == 0 && FROM_BACK == 0 && TICKS == 30) gc2(site, 0x407670u, 150, 0); }
static void on(const way *w, uint32_t s)
{
    if (PRACTICE != 0) {
        if (I(0x9b272b8u) == 1) {
            I(0x9b272bcu)++;
            const uint32_t next = gc0(w->drawn, 0x477510u);
            gc3(w->warp, 0x458c70u, next, 0, 0);
            gc0(w->back, 0x46ea50u);
            FROM_BACK = 0;
        } else if (I(0x9b273ecu) == 0) I(0x9b273ecu) = 1;
        return;
    }
    gc3(w->warp_on, 0x458c70u, MAP + 1, 0, 0);
    gc0(w->back_on, 0x46ea50u);
    FROM_BACK = 0;
    REACHED(s) = 1;
}
/* the way out at z = edge */
static void outside_by(uint32_t flag, const out *o, float edge)
{
    if (!(HER_Z < edge)) return;
    if (I(flag) != 0) {
        I(0x9b273a4u) = 0;
        if (gc0(o->done, 0x458830u) == 0) return;
        gc0(o->unload, 0x461640u);
        I(0x9b27284u) = 8;
        gc0(o->load, 0x458b10u);
        gc2(o->open, 0x458790u, 0, 17);
    } else if (PRACTICE != 0) HER_Z = edge;
    else { I(flag) = 1; gc2(o->close, 0x458680u, 0, 17); }
}
static void outside(const out *o, float edge) { outside_by(0x9dbe714u, o, edge); }
/* while the nest lives, up to `most` hatched ones about */
static void hatching(uint32_t site, int32_t most, float x, float home_x, float z)
{
    int32_t nests = 0, young = 0;
    for (uint32_t e = 0x580150u; e != 0x5d9150u; e += 2848) {
        if (I(e + 4) == 0) continue;
        if (I(e) == 30) nests++;
        if (I(e) == 18 && I(e + 0x670) == 1) young++;
    }
    if (nests <= 0 || young >= most) return;
    const uint32_t at = bits(((long double)rand01() - 0.5f) * 30.0f + x);
    const uint32_t e = gc4(site, 0x41de00u, at, 0, bits(z), 18);
    if (e == 0) return;
    F(e + 0x410) = home_x; F(e + 0x414) = 0.0f; F(e + 0x418) = z;
    I(e + 0xa90) = 1;
}

/* FUN_0044ed30 */
void nest_hall_tick(void)
{
    static const way k_way = { 0x44ef2a, 0x44ef30, 0x44ef38, 0x44ef67, 0x44ef6f };
    static const out k_out = { 0x44efc3, 0x44efcc, 0x44efdb, 0x44efe3, 0x44f00e };
    const uint32_t s = SLOT;
    TICKS++;
    named(0x44ed7e);
    if (TICKS >= 60) {
        hatching(0x44edf6, 3, 26.0f, 20.0f, 34.0f);
        beaten(s);
        if (marks(5) == 5) gc0(0x44eeb0, 0x446dd0u);
    }
    if (HER_Y > 20.0f) {
        const long double edge = ((long double)HER_X + 2.0f) * 0.43f + 100.0f;
        if (HER_Z > edge) {
            if (CLEARED == 0) HER_Z = (float)edge; else on(&k_way, s);
            return;
        }
    }
    outside(&k_out, -91.0f);
}

/* FUN_004501a0 */
void nine_marks_tick(void)
{
    static const way k_way = { 0x45037b, 0x450381, 0x450389, 0x4503c3, 0x4503cb };
    const uint32_t s = SLOT;
    TICKS++;
    for (uint32_t i = 0; i != 9; i++) {
        const uint32_t p = 0x529fc4u + 12 * i;
        const float dx = (float)((long double)F(p) - HER_X), dz = (float)((long double)F(p + 8) - HER_Z);
        const long double up = (long double)F(p + 4) - HER_Y;
        long double d = (long double)dz * dz + (long double)dx * dx;
        if (d > 0.0f) d = x87_fsqrt(d);
        if (d < 10.0f && (up < 0.0f ? -up : up) < 10.0f) MARK(i) = 1;
    }
    if (*(uint16_t *)(uintptr_t)0x9e6d7f8u == 0 || HER_Y < 20.0f) for (int32_t i = 0; i != 9; i++) MARK(i) = 0;   /* she let go, or fell */
    if (marks(9) == 9) gc0(0x4502b4, 0x446dd0u);
    if (TICKS >= 60) beaten(s);
    if (HER_Z > 248.0f) {
        if (CLEARED == 0) HER_Z = 248.0f; else on(&k_way, s);
        return;
    }
    if (!(HER_Z < -15.0f)) return;
    if (PRACTICE != 0) { HER_Z = -15.0f; return; }
    FROM_BACK = 1;
    gc3(0x45043f, 0x458c70u, MAP - 1, 0, 0);
    gc0(0x450447, 0x46ea50u);
}

/* FUN_004522d0 */
void nest_bridge_tick(void)
{
    static const way k_way = { 0x4524b1, 0x4524b7, 0x4524bf, 0x4524f0, 0x4524f8 };
    static const out k_out = { 0x45254b, 0x452554, 0x452563, 0x45256b, 0x452598 };
    const uint32_t s = SLOT;
    TICKS++;
    named(0x45231f);
    if (TICKS >= 60) {
        beaten(s);
        if (I(0x9c48ed0u) == 16 && I(0x9c48ed4u) >= 120) gc0(0x4523b4, 0x446dd0u);
        hatching(0x452421, 4, 48.0f, 48.0f, 66.0f);
    }
    if (HER_X < -73.0f && HER_Z > 0.0f) {
        if (CLEARED == 0) HER_X = -73.0f; else on(&k_way, s);
        return;
    }
    outside(&k_out, -73.0f);
}

static void back(uint32_t s1, uint32_t s2, float edge)
{
    if (!(HER_Z < edge)) return;
    if (PRACTICE != 0) { HER_Z = edge; return; }
    gc3(s1, 0x458c70u, MAP - 1, 0, 0);
    gc0(s2, 0x46ea50u);
    FROM_BACK = 1;
}

/* FUN_004505f0 */
void far_shore_tick(void)
{
    static const way k_way = { 0x450753, 0x450759, 0x450761, 0x450790, 0x450798 };
    static const out k_out = { 0x450814, 0x45081d, 0x45082c, 0x450834, 0x45085f };
    const uint32_t s = SLOT;
    TICKS++;
    named(0x45063e);
    if (TICKS >= 60) {
        beaten(s);
        if (FROM_BACK == 0 && I(0x9c48ec4u) == 0) {
            const long double dx = 48.0f - (long double)HER_X, dz = 287.0f - (long double)HER_Z;
            if (x87_fsqrt(dz * dz + dx * dx) < 15.0f) gc0(0x450702, 0x446dd0u);
        }
    }
    if (HER_Z > 310.0f) {
        if (CLEARED == 0) HER_Z = 310.0f; else on(&k_way, s);
        return;
    }
    if (HER_X > 47.0f && HER_X < 70.0f) outside(&k_out, -108.0f);
}

/* FUN_00453180 */
void garden_tick(void)
{
    static const way k_way = { 0x453282, 0x453288, 0x453290, 0x4532c6, 0x4532ce };
    const uint32_t s = SLOT;
    if (++TICKS >= 60) {
        int32_t plants = 0, others = 0;
        for (uint32_t e = 0x580150u; e != 0x5d9150u; e += 2848) {
            if (I(e + 4) == 0) continue;
            if (I(e) == 25) plants++; else others++;
        }
        if (plants == 0) gc0(0x4531df, 0x446dd0u);
        if (others == 0) {
            if (CLEARED == 0) { CLEARED = 1; I(0x9b27404u) = 120; I(0x9b27408u) = 0; }
            if (PRACTICE == 0) BEATEN(s) = 1;
        }
    }
    if (HER_X > 72.0f) {
        if (CLEARED == 0) HER_X = 72.0f; else on(&k_way, s);
        return;
    }
    back(0x453338, 0x453340, -125.0f);
}

/* FUN_00454980 */
void crates_tick(void)
{
    static const way k_way = { 0x454ac4, 0x454aca, 0x454ad2, 0x454b08, 0x454b10 };
    const uint32_t s = SLOT;
    if (++TICKS >= 60) {
        int32_t crates = 0, one = 0;
        beaten(s);
        for (uint32_t o = 0x9ce37b0u; o != 0x9cf3ca0u; o += 668) {
            if (I(o + 0x1dc) != 0) continue;
            if (I(o) == 21) crates++;
            if (I(o) == 4) one++;
        }
        if (MARK(0) == 0) { if (crates == 0 && one == 1) MARK(0) = 1; }
        else if (one == 0) gc0(0x454a6f, 0x446dd0u);
    }
    if (HER_Z > 161.0f) {
        if (CLEARED == 0) HER_Z = 161.0f; else on(&k_way, s);
        return;
    }
    back(0x454b7a, 0x454b82, -132.0f);
}

/* near place p (x y z): within r on the ground, `up` in height */
static int passed(uint32_t p, float r, float up)
{
    const float dx = (float)((long double)F(p) - HER_X), dz = (float)((long double)F(p + 8) - HER_Z);
    const long double dy = (long double)F(p + 4) - HER_Y;
    long double d = (long double)dz * dz + (long double)dx * dx;
    if (d > 0.0f) d = x87_fsqrt(d);
    return d < r && (dy < 0.0f ? -dy : dy) < up;
}
static long double from_her(float x, float z)
{
    const long double dx = (long double)HER_X - x, dz = (long double)HER_Z - z;
    return x87_fsqrt(dz * dz + dx * dx);
}
/* how many are about, but those of kind `not` (counted in *they) */
static int32_t but(int32_t not, int32_t *they)
{
    int32_t n = 0;
    *they = 0;
    for (uint32_t e = 0x580150u; e != 0x5d9150u; e += 2848) {
        if (I(e + 4) == 0) continue;
        if (I(e) == not) ++*they; else n++;
    }
    return n;
}
static void opened(uint32_t s, int32_t shown, int32_t how)
{
    if (CLEARED == 0) { CLEARED = how; I(0x9b27404u) = shown; I(0x9b27408u) = 0; }
    if (PRACTICE == 0) BEATEN(s) = 1;
}

/* one comes up at the nearest of nine holes that has not had two */
static void worm_up(void)
{
    float best = 50.0f;
    int32_t pick = -1;
    for (int32_t i = 0; i != 9; i++) {
        const uint32_t p = 0x529f58u + 12u * (uint32_t)i;
        const long double dx = (long double)F(p) - HER_X, dz = (long double)F(p + 8) - HER_Z;
        const float d = (float)x87_fsqrt(dz * dz + dx * dx);
        if (best > d && I(0x9dbe698u + 4 * (uint32_t)i) < 2) { best = d; pick = i; }
    }
    if (pick == -1) return;
    const uint32_t p = 0x529f58u + 12u * (uint32_t)pick;
    const uint32_t v[7] = { 0, W(p), W(p + 4), W(p + 8), 85, 0x3fc00000u, 1 };
    I(0x9dbe698u + 4 * (uint32_t)pick)++;
    gcn(0x44f818, 0x443b50u, 7, v);
    gc1(0x44f822, 0x47b710u, 0x221);
    gc4(0x44f832, 0x446a90u, 30, 4, 4, 0x3f800000u);
    const uint32_t e = gc4(0x44f84e, 0x41de00u, W(p), W(p + 4), W(p + 8), 40);
    I(e + 0xa18) = 10;
    W(e + 0x410) = W(0x9c48d90u); W(e + 0x414) = W(0x9c48d94u); W(e + 0x418) = W(0x9c48d98u);
    F(e + 0x3fc) = 2.5f;
}
/* FUN_0044f600 */
void worm_hall_tick(void)
{
    static const way k_way = { 0x44f8e4, 0x44f8ea, 0x44f8f2, 0x44f925, 0x44f92d };
    const uint32_t s = SLOT;
    if (++TICKS >= 60) {
        int32_t worms, stones = 0;
        const int32_t left = but(40, &worms);
        if (left == 0) opened(s, 120, 1);
        for (uint32_t o = 0x9ce37b0u; o != 0x9cf3ca0u; o += 668) stones += I(o) == 4 && I(o + 0x1dc) == 0;
        if (left == 0 && stones == 4) MARK(0) = 1;
        else if (MARK(0) == 1 && stones < 4) gc0(0x44f6f1, 0x446dd0u);
        worms = 0;
        for (uint32_t e = 0x57fd30u; e != 0x5d8d30u; e += 2848) {
            if (I(e + 0x424) == 0 || I(e + 0x420) != 40) continue;
            if (from_her(F(e + 0x3ec), F(e + 0x3f4)) > 60.0f) I(e + 0x424) = 0; else worms++;
        }
        if (TICKS % 180 == 179 && worms < 6) worm_up();
    }
    if (HER_Z > 106.0f) {
        if (CLEARED == 0) HER_Z = 103.0f; else on(&k_way, s);
        return;
    }
    if (!(HER_Z < -112.0f)) return;
    if (PRACTICE != 0) { HER_Z = -112.0f; return; }
    FROM_BACK = 1;
    gc3(0x44f9a5, 0x458c70u, MAP - 1, 0, 0);
    gc0(0x44f9ad, 0x46ea50u);
}

#define AMBUSH I(0x9dbe720u)                         /* 1: it drops in, 2: it is there */
#define AMBUSH_AT I(0x9dbe724u)
#define DOOR(at) (0x9ce3728u + 668u * W(at))
static void dropping_in(void)
{
    if (TICKS == AMBUSH_AT) {
        const uint32_t e = gc4(0x44ff12, 0x41de00u, 0, 0x41200000u, 0, 46);
        I(e + 0xa18) = 10; I(e + 0xacc) = 88;
    }
    const int32_t t = TICKS, at = AMBUSH_AT;
    I(0x9b273a4u) = -1; I(0x9b273a8u) = 1;
    if (t == at + 120) AMBUSH = 2;
    if (t < at) return;
    I(0x9b272e4u) = 0;
    if (t >= at + 120) return;
    I(0x9b273a4u) = 0;                               /* the camera goes to it */
    I(0x9b272e4u) = 1;
    W(0x9e6dd7cu) = 0x4016cbe4u;
    if (t == at + 21) gc1(0x44ff92, 0x458e40u, 80);
    const long double z = (long double)(TICKS - AMBUSH_AT) * 0.5f - 35.0f;
    F(0x9e6dd7cu) = 0.0f;
    F(0x9b27598u) = 0.0f; F(0x9b2759cu) = 5.0f; F(0x9b275a0u) = 0.0f;
    F(0x9b27580u) = 0.0f; F(0x9b27584u) = 5.0f; F(0x9b27588u) = z > -15.0f ? -15.0f : (float)z;
}
/* FUN_0044fbe0 */
void ambush_tick(void)
{
    static const way k_way = { 0x44fd01, 0x44fd07, 0x44fd0f, 0x44fd36, 0x44fd3e };
    const uint32_t s = SLOT;
    int32_t mages;
    if (TICKS == 1 && but(-1, &mages) + mages == 0) {
        const uint32_t a = DOOR(0x9dbe718u), b = DOOR(0x9dbe71cu);
        I(a + 0x264) = 1; F(a) = 13.0f;
        I(b + 0x264) = 1; F(b) = -13.0f;
    }
    if (++TICKS >= 30) {
        const uint32_t a = DOOR(0x9dbe718u), b = DOOR(0x9dbe71cu);
        if (I(a + 0x264) == 1) { if (HER_Z > 140.0f) on(&k_way, s); }
        else if (HER_Z > 125.0f) HER_Z = 125.0f;
        const int32_t left = but(24, &mages);
        if (mages == 0) gc0(0x44fdad, 0x446dd0u);
        if (AMBUSH == 2) {
            if (left == 0) opened(s, 240, 2);
            if (CLEARED != 0) {
                if (I(a + 0x264) == 0) {
                    I(a + 0x264) = 1;
                    gc4(0x44fe37, 0x446a90u, 120, 4, 4, 0x3f800000u);
                    gc1(0x44fe41, 0x47b710u, 0x171);
                }
                if (I(b + 0x264) == 0) I(b + 0x264) = 1;
            }
        }
        if (AMBUSH == 0 && left == 0 && from_her(0.0f, 0.0f) < 30.0f) { AMBUSH = 1; AMBUSH_AT = TICKS; }
        back(0x44fed9, 0x44fee1, -100.0f);
    }
    if (AMBUSH == 1) dropping_in();
}

/* FUN_00454480 */
void cloister_tick(void)
{
    static const way k_way = { 0x4546d9, 0x4546df, 0x4546e7, 0x45471e, 0x454726 };
    static const out k_out = { 0x454782, 0x45478b, 0x45479a, 0x4547a2, 0x4547db };
    const uint32_t s = SLOT;
    if (++TICKS > 60) {
        for (uint32_t i = 0; i != 7; i++) if (passed(0x52a0acu + 12 * i, 5.0f, 2.0f)) MARK(i) = 1;
        const int32_t n = marks(7);
        for (int32_t i = 0; i != 8; i++) {
            char b[256];
            gc3(0x45457e, 0x4c238fu, (uint32_t)(uintptr_t)b, 0x529eecu, (uint32_t)MARK(i));   /* "KAIROU:%d " */
            dbg_text_put(40, i + 10, b);
        }
        if (n == 7 && ++MARK(7) > 30) gc0(0x4545b9, 0x446dd0u);
    }
    if (I(0x9b27394u) == 0) {
        named(0x4545e9);
        int32_t none;
        if (TICKS >= 60 && but(-1, &none) + none == 0) {
            const int first = CLEARED == 0;
            opened(s, 240, 4);
            if (first) { I(0x9b27418u) = 0; I(0x9b27394u) = 1; TICKS = 0; }
        }
    }
    if (HER_Z > 73.0f) {
        if (CLEARED == 0) HER_Z = 73.0f; else on(&k_way, s);
        return;
    }
    outside_by(0x9dbe75cu, &k_out, -422.0f);
}

/* FUN_00451970 */
void spirit_room_tick(void)
{
    static const way k_way = { 0x451b67, 0x451b6d, 0x451b75, 0x451bc1, 0x451bc9 };
    const uint32_t s = SLOT;
    if (++TICKS >= 60) {
        int32_t spirits, chests = 0;
        if (but(54, &spirits) == 0) {
            opened(s, 120, 1);
            const uint32_t a = DOOR(0x9dbe718u);
            if (CLEARED != 0 && I(a + 0x264) == 0) {
                I(a + 0x264) = 1;
                gc4(0x451a65, 0x446a90u, 60, 4, 4, 0x3f800000u);
                gc1(0x451a6f, 0x47b710u, 0x171);
                I(0x9b27418u) = 1;
            }
        }
        for (uint32_t o = 0x9ce37b0u; o != 0x9cf3ca0u; o += 668) chests += I(o) == 14 && I(o + 0x1dc) == 0;
        if (chests == 0) {
            if (MARK(0) == 0) { MARK(0) = 1; gc4(0x451ac2, 0x41de00u, 0, 0, 0, 54); }
            else if (spirits == 0) gc0(0x451ad0, 0x446dd0u);
        }
    }
    if (HER_X > -4.0f && HER_X < 4.0f && HER_Z > 58.0f && HER_Z < 68.0f) {
        if (CLEARED == 0) return;
        if (PRACTICE != 0) { on(&k_way, s); return; }
        gc3(0x451bc1, 0x458c70u, MAP + 1, 0, B(s + 0x37ca) == 0);   /* the first time with the event */
        gc0(0x451bc9, 0x46ea50u);
        FROM_BACK = 0;
        REACHED(s) = 1;
        return;
    }
    if (!(HER_Z < -68.0f)) return;
    if (PRACTICE != 0) { HER_Z = -68.0f; return; }
    FROM_BACK = 1;
    gc3(0x451c3b, 0x458c70u, MAP - 1, 0, 0);
    gc0(0x451c43, 0x46ea50u);
}

/* FUN_00452bb0 */
void terraces_tick(void)
{
    static const way k_way = { 0x452d9b, 0x452da1, 0x452da9, 0x452dd7, 0x452ddf };
    const uint32_t s = SLOT;
    if (++TICKS >= 60) {
        int32_t none;
        if (but(-1, &none) + none == 0) {
            opened(s, 380, 2);
            if (CLEARED != 0 && I(0x9dbe718u) != -1) {
                const uint32_t a = DOOR(0x9dbe718u), b = DOOR(0x9dbe71cu);
                if (I(a + 0x264) == 0) {
                    I(a + 0x264) = 1; I(b + 0x264) = 1;
                    gc4(0x452cb4, 0x446a90u, 30, 4, 4, 0x3f800000u);
                    gc1(0x452cbe, 0x47b710u, 0x171);
                    I(0x9b27418u) = 0;
                }
            }
        }
        if (FROM_BACK == 0) {
            if (HER_Y < 25.0f) MARK(0) = 1;
            const long double dx = -(long double)HER_X, dz = 84.0f - (long double)HER_Z;
            long double d = dz * dz + dx * dx;
            if (d > 0.0f) d = x87_fsqrt(d);
            if (d < 12.0f && MARK(0) == 0) gc0(0x452d33, 0x446dd0u);
        }
    }
    if (HER_Z > 139.0f && HER_Y > 28.0f) {
        if (CLEARED == 0) HER_Z = 139.0f; else on(&k_way, s);
        return;
    }
    back(0x452e43, 0x452e4b, -170.0f);
}

static void talk(uint32_t site, uint32_t n) { gc3(site, 0x447400u, 5, n, 0); }
/* FUN_00457990 */
void ascent_tick(void)
{
    const uint32_t s = SLOT;
    I(0x9b273a4u) = 0;
    if (++TICKS < 0) return;
    I(0x9b272e4u) = 1;
    if (TICKS > 360) {                               /* half a turn round the place she stands on, and down */
        long double a = 0.0f;
        float drop = 0.0f;
        if (TICKS > 480) {
            a = (long double)(480 - TICKS) * 0.1f;
            if (a < -3.1415927410125732f) a = -3.1415927410125732f;
            drop = (float)(a * 4.0f);
        }
        const long double sl = x87_fsin(a), c = x87_fcos(a);
        const float sf = (float)sl;
        F(0x9b27584u) = 7.0f;
        HER_X = 12.0f;
        F(0x9b27598u) = (float)(sl * 10.0f);
        F(0x9b2759cu) = (float)(2.0f - (long double)drop * 0.3f);
        F(0x9b275a0u) = (float)(c * 10.0f + drop);
        F(0x9b27580u) = (float)((long double)sf * -15.0f);
        F(0x9b27588u) = (float)(drop - c * 15.0f);
    } else {
        F(0x9b27598u) = 100.0f; F(0x9b2759cu) = 2.0f; F(0x9b275a0u) = 10.0f;
        F(0x9b27580u) = 100.0f; F(0x9b27584u) = 7.0f; F(0x9b27588u) = -15.0f;
    }
    if (TICKS == 240) talk(0x457af1, 6);
    if (TICKS == 480) talk(0x457b0d, 7);
    if (TICKS == 540) talk(0x457b29, 8);
    if (TICKS == 570) {
        FROM_BACK = 0;
        const uint32_t map = gc1(0x457b4f, 0x468770u, 37);
        gc3(0x457b58, 0x458c70u, map, 0, 0);
        gc0(0x457b60, 0x46ea50u);
        B(s + 0x37de) = 1;
    }
    if (TICKS == 241) gc2(0x457b7e, 0x458680u, 1, 120);
    if (TICKS == 361) gc1(0x457b99, 0x47b710u, 0x16d);
    if (TICKS > 241 && gc0(0x457baf, 0x458830u) != 0) gc2(0x457bbc, 0x458790u, 1, 120);
}

static void held_x(long double lo, long double hi)
{
    if (HER_X > hi) HER_X = (float)hi;
    if (HER_X < lo) HER_X = (float)lo;
}
/* FUN_004512f0 */
void ledge_path_tick(void)
{
    static const way k_way = { 0x4516a2, 0x4516a8, 0x4516b0, 0x4516e6, 0x4516ee };
    const uint32_t s = SLOT;
    if (++TICKS >= 60) {
        for (uint32_t i = 0; i != 8; i++) {
            const uint32_t p = 0x52a048u + 12 * i;   /* x z */
            const long double dx = (long double)F(p) - HER_X, dz = (long double)F(p + 4) - HER_Z;
            long double d = dz * dz + dx * dx;
            if (d > 0.0f) d = x87_fsqrt(d);
            if (d < 4.0f && HER_Y > 2.799999952316284f && HER_Y < 4.199999809265137f) MARK(i) = 1;
        }
        const int32_t n = marks(8);
        if (n == 8 && MARK(9) == 0) { MARK(9) = 1; gc4(0x4513e9, 0x41de00u, 0xc2800000u, 0x402ccccdu, 0x43160000u, 81); }
        int32_t called;
        if (but(81, &called) + called == 0) opened(s, 120, 1);
        if (n == 8 && called == 0) gc0(0x451471, 0x446dd0u);
    }
    if (HER_X < 0.0f) {                              /* between the edges, by how far along she is */
        const float z = HER_Z;
        if (z < 121.0f && z > 93.0f) {
            const long double t = ((long double)z - 93.0f) * 0.0357142873108387f * 3.3000030517578125f;
            held_x(-63.599998474121094f - t, -56.099998474121094f - t);
        } else if (z <= 93.0f && z > 63.0f) {
            const long double t = ((long double)z - 63.0f) * 0.03333333507180214f;
            held_x(-55.0f - t * 8.599998474121094f, -48.599998474121094f - t * 7.5f);
        } else if (z <= 63.0f && z > 35.0f) held_x(-55.0f, ((long double)z - 35.0f) * 0.0357142873108387f * 1.4000015258789062f - 50.0f);
    }
    if (HER_Z > 174.0f) { if (HER_X > -59.0f) HER_X = -59.0f; else if (HER_X < -66.0f) HER_X = -66.0f; }
    if (HER_Z > 201.0f) {
        if (CLEARED == 0) HER_Z = 201.0f; else on(&k_way, s);
        return;
    }
    back(0x451759, 0x451761, -108.0f);
}

#define ENDED I(0x9b27394u)
#define ROUND I(0x9b272b8u)                          /* 1: practice against lords */
static void entrance(void)
{
    const int32_t t = TICKS;
    I(0x9b272e4u) = 0;
    if (t < 290) I(0x9b273a4u) = 0;
    if (t >= 276) return;
    I(0x9b272e4u) = 1;
    W(0x9e6dd7cu) = 0x4016cbe4u;
    if (t == 2) { gc2(0x44e8ed, 0x407670u, 300, 1); gc1(0x44e8f4, 0x458e40u, 32); }
    if (TICKS <= 0) return;
    const long double z = (long double)TICKS * 0.1f - 50.0f;
    const int32_t down = TICKS > 200 ? 200 : TICKS;
    F(0x9e6dd7cu) = 0.0f;
    F(0x9b27598u) = 0.0f; F(0x9b275a0u) = 0.0f;
    F(0x9b27580u) = 0.0f; F(0x9b27584u) = 5.0f; F(0x9b27588u) = z > -30.0f ? -30.0f : (float)z;
    F(0x9b2759cu) = (float)(45.0f - (long double)down * 0.20000000298023224f);
}
/* it falls: to the middle, the rest goes with it */
static void falling(void)
{
    I(0x9c48f4cu) = 10;
    if (ROUND == 0) I(0x9b273a4u) = 0;
    else if (ROUND == 1) gc1(0x44e9f1, 0x44d7d0u, W(0x5807d0u));
    if (I(0x5807d0u) != 60) return;
    gc0(0x44ea08, 0x43f260u);
    F(0x58011cu) = 0.0f; I(0x580120u) = 0; F(0x580124u) = 0.0f;
    W(0x58014cu) = 0xc0490fdbu;
    I(0x9c48ee0u) = -1;
    gc0(0x44ea3b, 0x40d250u);
    for (uint32_t e = 0x57fd30u; e != 0x5d8d30u; e += 2848) if (I(e + 0x424) == 1) { I(e + 0x424) = 2; I(e + 0xaa0) = 0; }
}
/* FUN_0044e7c0 */
void stone_lord_tick(void)
{
    const uint32_t s = SLOT;
    I(0x9b273a4u) = -1;
    TICKS++;
    if (ENDED == 1) {
        if (ROUND != 1 || TICKS <= 240) return;
        I(0x9b272bcu)++;
        const uint32_t next = gc0(0x44e835, 0x477510u);
        gc3(0x44e83b, 0x458c70u, next, 0, 0);
        gc0(0x44e843, 0x46ea50u);
        FROM_BACK = 0;
    } else {
        if (TICKS > 260) gc0(0x44e85b, 0x44de20u);
        if (PRACTICE == 0) {
            if (TICKS == 1 && B(s + 0x37ca) == 0) { B(s + 0x37ca) = 1; gc3(0x44e889, 0x447400u, 3, 6, 1); }
            if (TICKS == 160) gc1(0x44e8a4, 0x47b710u, 0x23c);
        }
        entrance();
        if (TICKS == 2) I(gc4(0x44e9a5, 0x41de00u, 0, 0, 0, 35) + 0xa18) = 10;
        if (TICKS > 2 && I(0x580154u) == 2) falling();
    }
    if (ENDED != 0) return;
    if (ROUND == 1) {
        if (TICKS <= 60) return;
        gc0(0x44ea84, 0x44d540u);
        int32_t done = 0;
        for (uint32_t o = 0x9ce37b0u; o != 0x9cf3ca0u; o += 668) done += I(o) == 8 && I(o + 0x1dc) == 2;
        if (done == 1) { ENDED = 1; TICKS = 0; }
        return;
    }
    for (int32_t i = 2; i != 4; i++)                 /* three times the same turn of things */
        if (MARK(i + 2) == 1 && MARK(i) == 1 && MARK(i - 2) == 0) { MARK(i + 2) = 0; MARK(i) = 0; MARK(i - 2) = 0; MARK(6)++; }
    if (MARK(6) >= 3) gc0(0x44eb09, 0x446dd0u);
    for (int32_t i = 0; i != 7; i++) {
        char b[256];
        gc3(0x44eb22, 0x4c238fu, (uint32_t)(uintptr_t)b, 0x529eecu, (uint32_t)MARK(i));   /* "KAIROU:%d " */
        dbg_text_put(30, i + 10, b);
    }
}

/* FUN_00446dd0 */
void lord_beaten(void)
{
    const uint32_t kind = KIND;
    if (B(0x9b272e8u + kind) != 0) return;
    B(0x9b272e8u + kind) = 1;
    const uint32_t o = 668u * W(0x9dbe608u);
    if (I(0x9ce398cu + o) != 3) return;
    I(0x9ce3728u + o + 0x264) = 0;
    I(0x9b273f8u) = 120;
    I(0x9b27400u) = 0;
}
/* FUN_0043f260 */
void lord_room_set(void) { I(0x9dbe5b0u) = 1; }

/* FUN_0044de20 */
void lord_brood(void)
{
    int32_t others = 0, lords = 0, big = 0;
    for (uint32_t e = 0x580150u; e != 0x5d9150u; e += 2848) {
        const int32_t state = I(e + 4);
        if (state == 1 && I(e) == 29) { lords++; continue; }
        if (state == 0) continue;
        if (I(e) == 22) big++;
        others++;
    }
    if (lords <= 0) return;
    int32_t want = 5 - others;
    if (want < 0) want = 0;
    for (; want != 0; want--) {
        if (I(0x9dbe68cu) >= 50) continue;
        const uint32_t row = I(0x9b272b8u) == 1;
        const float way = (float)((long double)rand01() * 6.2831854820251465f);
        uint32_t pick = (uint32_t)crt_rand() % 5;
        if (big > 0 && I(0x529ec4u + 4 * (pick + 5 * row)) == 22) pick = 0;
        const uint32_t z = bits(x87_fcos(way) * 20.0f), kind = W(0x529ec4u + 4 * (pick + 5 * row));
        const uint32_t x = bits(x87_fsin(way) * -20.0f);
        const uint32_t e = gc4(0x44def8, 0x41de00u, x, 0, z, kind);
        if (e == 0) continue;
        I(e + 0xa90) = crt_rand() & 1;
        I(0x9dbe68cu)++;
        if (I(e + 0x420) == 22) big++;
    }
}

#define ACTOR(i) (0x57fd30u + 2848u * (uint32_t)(i))
static void puff(uint32_t site, uint32_t x, uint32_t y, uint32_t z, uint32_t kind, uint32_t size)
{
    const uint32_t a[7] = { 0, x, y, z, kind, size, 1 };
    gcn(site, 0x443b50u, 7, a);
}
static void rumble(uint32_t site)                    /* dust somewhere over the room */
{
    const uint32_t z = bits(((long double)rand01() - 0.5f) * 20.0f);
    const uint32_t x = bits(((long double)rand01() - 0.5f) * 20.0f);
    puff(site, x, 0x3f000000u, z, 43, 0x3f000000u);
}
/* a falling lord bursts, every 16 frames */
static void bursts(uint32_t sound, uint32_t big, uint32_t small)
{
    gc1(sound, 0x47b710u, 0x148);
    const uint32_t x = bits(((long double)rand01() - 0.5f) * 15.0f);
    const uint32_t y = bits((long double)rand01() * 20.0f);
    const uint32_t z = bits(((long double)rand01() - 0.5f) * 15.0f);
    puff(big, x, y, z, 15, 0x3ecccccdu);
    puff(small, x, y, z, 3, 0x3e4ccccdu);
}
static int32_t lords_down(void)                      /* practice: the lords that lie */
{
    int32_t done = 0;
    for (uint32_t o = 0x9ce37b0u; o != 0x9cf3ca0u; o += 668) done += I(o) == 8 && I(o + 0x1dc) == 2;
    return done;
}

static void golem_wakes(uint32_t s)
{
    if (PRACTICE == 0 && B(s + 0x37c0) == 0) {       /* the first time: a prayer */
        if (TICKS == 236) gc3(0x4476b2, 0x447400u, 1, 7, 0);
        if (TICKS == 420) gc1(0x4476cb, 0x47b710u, 0x214);
        if (TICKS == 920) gc1(0x4476e4, 0x47b710u, 0x216);
        if (TICKS == 1120) gc1(0x4476fd, 0x47b710u, 0x215);
        if (TICKS == 1180) gc1(0x447716, 0x47b710u, 0x213);
        if (TICKS == 420) {
            gc1(0x44772f, 0x407750u, 0x3ecccccdu);
            gc4(0x447744, 0x407070u, 0x43b90000u, 0x42b80000u, 0, 0x529138u);
            gc1(0x44774e, 0x407760u, 0x40f00000u);
        }
        if (TICKS == 970) gc1(0x447763, 0x407140u, 1);
        if (TICKS < 230) I(0x9b273a4u) = 4;
        else if (TICKS < 1270) I(0x9b273a4u) = 0;
        else { B(s + 0x37c0) = 1; I(0x9b273a4u) = -1; }
    } else I(0x9b273a4u) = TICKS < 660 ? 4 : TICKS < 1270 ? 0 : -1;
    if (TICKS == 1030) { gc1(0x4477da, 0x47b710u, 0x212); gc2(0x4477e5, 0x407670u, 300, 1); }
    if (TICKS == 980) { gc1(0x4477fe, 0x47b710u, 0x171); gc4(0x44780e, 0x446a90u, 90, 4, 4, 0x3f800000u); }
    if (TICKS >= 980 && TICKS < 1030) rumble(0x447861);
    if (TICKS >= 970 && TICKS < 1270) {
        I(0x9b272e4u) = 1;
        if (TICKS < 1030) F(0x9b2759cu) = (float)((long double)F(0x9b2759cu) + 0.05000000074505806f);
    } else I(0x9b272e4u) = 0;
    if (TICKS != 970) return;
    for (uint32_t i = 0; i != 3; i++) {              /* the body and its two arms */
        const uint32_t e = gc4(0x4478b7, 0x41de00u, 0, 0xc1400000u, 0, i + 4);
        if (i != 0) W(e + 0x9cc) = W(0x9dbe618u);
        I(e + 0xa18) = 10;
    }
}
static void golem_falls(uint32_t e)
{
    I(0x9c48f4cu) = 10;
    if (ROUND == 0) I(0x9b273a4u) = 0;
    for (int32_t t = 360; t != 485; t += 25) if (I(e + 0xaa0) == t) gc1(0x44794a, 0x47b710u, 0x171);
    if (I(e + 0xaa0) == 1) { gc1(0x44796b, 0x47b710u, 0x171); gc1(0x447975, 0x47b710u, 0x148); }
    if (I(e + 0xaa0) >= 360 && I(e + 0xaa0) < 560) rumble(0x4479ca);
    if (I(e + 0xaa0) >= 60 && I(e + 0xaa0) < 460 && (I(e + 0xaa0) & 15) == 0) bursts(0x4479f5, 0x447a4d, 0x447a60);
    if (ROUND == 1) gc1(0x447a85, 0x44d7d0u, W(e + 0xaa0) - 160);
    if (I(e + 0xaa0) != 60) return;
    gc0(0x447a96, 0x43f260u);
    F(e + 0x3ec) = 0.0f; F(e + 0x3f0) = 0.0f; F(e + 0x3f4) = 0.0f;
    I(0x9c48ee0u) = -1;
    for (uint32_t o = 0x580150u; o != 0x5d9150u; o += 2848) {
        if (I(o) == 6 || I(o) == 5 || I(o) == 4) continue;
        if (I(o + 4) == 1) { I(o + 4) = 2; I(o + 0x680) = 0; }
    }
}
/* FUN_00447600 */
void golem_tick(void)
{
    const uint32_t s = SLOT;
    TICKS++;
    if (ENDED == 1) {
        if (ROUND == 1 && TICKS > 240) {
            I(0x9b272bcu)++;
            const uint32_t next = gc0(0x44766f, 0x477510u);
            gc3(0x447675, 0x458c70u, next, 0, 0);
            gc0(0x44767d, 0x46ea50u);
            FROM_BACK = 0;
        }
    } else golem_wakes(s);
    char b[256];
    gc3(0x4478eb, 0x4c238fu, (uint32_t)(uintptr_t)b, 0x529130u, W(0x9b27398u));            /* "SC:%4d" */
    dbg_text_put(0, 7, b);
    const uint32_t e = ACTOR(W(0x9dbe618u));
    if (I(e + 0x424) == 2) golem_falls(e);
    if (HER_Z < -85.0f) HER_Z = -85.0f;
    if (ENDED != 0) return;
    if (ROUND == 1) {
        if (TICKS <= 60) return;
        gc0(0x447b33, 0x44d540u);
        if (lords_down() == 1) { ENDED = 1; TICKS = 0; }
        return;
    }
    if (TICKS < 970) return;
    int32_t arms = 0;
    for (uint32_t o = 0x580150u; o != 0x5d9150u; o += 2848) arms += (I(o) == 5 || I(o) == 6) && I(o + 0x5fc) >= 160;
    if (arms == 2) gc0(0x447bb8, 0x446dd0u);
}

#define PI_F 3.1415927410125732f
static void warp_next(uint32_t drawn, uint32_t warp, uint32_t back_)   /* practice: the next lord */
{
    I(0x9b272bcu)++;
    const uint32_t next = gc0(drawn, 0x477510u);
    gc3(warp, 0x458c70u, next, 0, 0);
    gc0(back_, 0x46ea50u);
    FROM_BACK = 0;
}
static void lies_still(uint32_t e)
{
    F(e + 0x3ec) = 0.0f; F(e + 0x3f0) = 0.0f; F(e + 0x3f4) = 0.0f;
    W(e + 0x41c) = 0xc0490fdbu;
    I(0x9c48ee0u) = -1;
}
/* looked from → looked at */
static void look(float fx, float fy, float fz, float x, float y, float z)
{
    F(0x9b27598u) = fx; F(0x9b2759cu) = fy; F(0x9b275a0u) = fz;
    F(0x9b27580u) = x; F(0x9b27584u) = y; F(0x9b27588u) = z;
}

static void crab_comes(uint32_t s)
{
    I(0x9b272e4u) = 0;
    if (TICKS == 519) B(s + 0x37c6) = 1;
    if (TICKS >= 520) return;
    I(0x9b273a4u) = 0;
    I(0x9b272e4u) = 1;
    float turn = 0.0f;
    F(0x9e6dd7cu) = 0.0f;
    if (TICKS > 300) {
        const long double t = (long double)(TICKS - 300) * 0.10000000149011612f;
        turn = t > PI_F ? PI_F : (float)t;
        F(0x9e6dd7cu) = turn;
    }
    if (TICKS == 383) {
        gc1(0x44e19e, 0x458e40u, 80);
        if (TICKS == 383) gc2(0x44e1ba, 0x407670u, 300, 1);
    }
    if (TICKS <= 210) {
        uint32_t pose = 0;
        I(0x9c48c18u) = 2;
        if (TICKS <= 180) {                          /* the fairy beside her */
            W(0x9c48c1cu) = W(0x9c48d90u);
            F(0x9c48c20u) = (float)(x87_fsin((long double)I(0x9c48edcu) * 0.03999999910593033f) * 0.20000000298023224f + HER_Y + 2.0f);
            F(0x9c48c24u) = (float)((long double)HER_Z + 6.0f);
            pose = 2;
        }
        gc2(0x44e230, 0x46c7d0u, 0x9c48bb0u, pose);
        I(0x9b273a4u) = 4;
    }
    if (TICKS > 380) {
        const long double z = 20.0f - (long double)(TICKS - 380) * 0.5f;
        look(0.0f, 5.0f, -20.0f, 0.0f, 5.0f, z < 0.0f ? 0.0f : (float)z);
    } else {
        long double away = 0.0f;
        if (TICKS > 180) away = TICKS - 180;
        if (TICKS > 210) away = (long double)(210 - TICKS) * 0.5f;
        if (TICKS > 300) away = 0.0f;
        else if (away < -15.0f) away = -15.0f;
        else if (away > 30.0f) away = 30.0f;
        F(0x9b2759cu) = 5.0f;
        W(0x9b27598u) = W(0x9c48d90u);
        F(0x9b27584u) = 5.0f;
        F(0x9b275a0u) = (float)((long double)HER_Z + away);
        F(0x9b27580u) = (float)(x87_fsin(turn) * 15.0f + HER_X);
        F(0x9b27588u) = (float)((long double)F(0x9b275a0u) - x87_fcos(turn) * 15.0f);
    }
    if (TICKS == 210) gc3(0x44e3a8, 0x447400u, 2, 4, 0);
    if (TICKS == 220) I(gc4(0x44e3c3, 0x41de00u, 0, 0, 0, 56) + 0xa90) = 1;
    if (TICKS > 220) {
        const long double t = (long double)(TICKS - 220) * 0.20000000298023224f;
        F(0x9c48ee4u) = t > PI_F ? PI_F : (float)t;
    }
    if (TICKS == 299) gc3(0x44e41d, 0x447400u, 2, 5, 0);
    if (TICKS == (PRACTICE == 0 && B(s + 0x37c6) == 0 ? 349 : 430)) {
        gc4(0x44e45a, 0x446a90u, 30, 4, 4, 0x3f800000u);
        gc1(0x44e464, 0x47b710u, 0x16d);
    }
    if (TICKS == 380) { gc3(0x44e47f, 0x447400u, 2, 6, 0); W(0x9c48ee8u) = W(0x9e6dd7cu); }
}
static void crab_falls(uint32_t e)
{
    I(0x9c48f4cu) = 10;
    if (ROUND == 0) I(0x9b273a4u) = 0;
    if (I(e + 0xaa0) >= 60 && I(e + 0xaa0) < 360 && (I(e + 0xaa0) & 15) == 0) bursts(0x44e571, 0x44e5c9, 0x44e5dc);
    if (ROUND == 1) gc1(0x44e600, 0x44d7d0u, W(e + 0xaa0));
    if (I(e + 0xaa0) != 60) return;
    gc0(0x44e617, 0x43f260u);
    lies_still(e);
    gc0(0x44e642, 0x40d250u);
    for (uint32_t o = 0x580154u; o != 0x5d9154u; o += 2848) if (I(o) == 1) { I(o) = 2; I(o + 0x67c) = 0; }
}
/* FUN_0044e070 */
void crab_tick(void)
{
    const uint32_t s = SLOT;
    if (++TICKS > 490) gc0(0x44e0a9, 0x44de20u);
    I(0x9b273a4u) = -1;
    if (ENDED == 1) { if (ROUND == 1 && TICKS > 240) warp_next(0x44e0f3, 0x44e0f9, 0x44e101); }
    else crab_comes(s);
    const int32_t seen = PRACTICE != 0 || B(s + 0x37c6) != 0;
    if (TICKS == (seen ? 381 : 300)) {
        const uint32_t e = gc4(0x44e4cc, 0x41de00u, 0, 0x41f00000u, 0xc1b00000u, 34);
        F(e + 0x41c) = 0.0f; F(e + 0x410) = 0.0f; F(e + 0x414) = 0.0f; F(e + 0x418) = 0.0f;
        I(e + 0xa18) = 10;
        if (PRACTICE != 0 || B(s + 0x37c6) != 0) I(e + 0xa1c) = 80;
    }
    const uint32_t e = ACTOR(W(0x9dbe694u));
    if (I(e + 0x424) == 2) crab_falls(e);
    if (ENDED != 0 || TICKS <= 60) return;
    if (ROUND == 1) {
        gc0(0x44e685, 0x44d540u);
        if (lords_down() == 1) { ENDED = 1; TICKS = 0; }
    } else if (marks(4) == 4) gc0(0x44e6e7, 0x446dd0u);
}

/* FUN_00453e30 */
void storm_brood(void)
{
    int32_t others = -3, big = 0;
    for (uint32_t e = 0x580150u; e != 0x5d9150u; e += 2848) {
        if (I(e + 4) == 0) continue;
        if (I(e) == 44) big++;
        others++;
    }
    if (big == 0) I(0x52a0a8u)++; else I(0x52a0a8u) = 0;
    int32_t want = 7 - others;
    if (want < 0) want = 0;
    for (; want != 0; want--) {
        const float way = (float)((long double)rand01() * 6.2831854820251465f);
        const int32_t r = crt_rand();
        const uint32_t z = bits(x87_fcos(way) * 20.0f), x = bits(x87_fsin(way) * -20.0f);
        if ((r & 7) == 0 && big < 1 && I(0x52a0a8u) > 120) { gc4(0x453ece, 0x41de00u, x, 0, z, 44); big++; }
        else gc4(0x453efd, 0x41de00u, x, 0, z, 11);
    }
}

static int32_t part(int32_t kind) { return kind == 48 || kind == 49 || kind == 91 || kind == 92 || kind == 94 || kind == 95; }
static void three_lords(uint32_t site, int32_t of)   /* by who she is; the first leads */
{
    for (uint32_t i = 0; i != 3; i++) {
        const int32_t who = I(0x9e6d7f0u);
        const uint32_t e = gc4(site, 0x41de00u, 0, 0, 0, i + (who == 0 ? 47 : who == 1 ? 90 : 93));
        if (i != 0) I(e + 0x9cc) = of; else I(e + 0xa18) = 10;
    }
    I(0x9dbe730u) = TICKS;
}
static void rises(void) { F(0x9b2759cu) = (float)((long double)F(0x9b2759cu) + 0.07999999821186066f); }
static void tempest_first(uint32_t s)
{
    if (ENDED == 0) {
        if (TICKS == 10) {
            const uint32_t a = gc4(0x453911, 0x41de00u, 0, 0x3f266666u, 0, 7);
            I(a + 0xab4) = 1; I(a + 0xa90) = 2;
            const uint32_t b = gc4(0x45392f, 0x41de00u, 0, 0x3f266666u, 0, 8);
            I(b + 0xab4) = 1; I(b + 0xa90) = 2;
        }
        if (F(0x9c48c10u) > -1.0f && F(0x9c48c10u) == HER_Y) ENDED = 1;
    } else if (ENDED == 1) {                         /* she walks to the middle */
        const long double way = x87_fpatan(HER_X, HER_Z) + PI_F;
        I(0x9b273a4u) = 4;
        F(0x9c48ee4u) = (float)way;
        F(0x9e6dd7cu) = (float)-way; F(0x9c48ee8u) = (float)-way;
        const long double x = HER_X, z = HER_Z;
        if (!(x87_fsqrt(z * z + x * x) < 24.0f)) return;
        TICKS = 0;
        ENDED = 2;
        gc3(0x453a03, 0x447400u, 4, 6, 0);
        F(0x9c48d9cu) = 0.0f; F(0x9c48da0u) = 0.0f; F(0x9c48da4u) = 0.0f;
    } else if (ENDED == 2) {
        I(0x9b273a4u) = 0;
        if (TICKS == 622) three_lords(0x453a6d, 2);
        if (TICKS == 652) gc2(0x453aac, 0x407670u, 300, 1);
        I(0x9b272e4u) = 1;
        if (TICKS > 652 && TICKS < 772) rises();
        if (TICKS == 892) { ENDED = 3; B(s + 0x37d3) = 1; }
    }
}
static void tempest_again(void)
{
    if (TICKS >= 240) return;
    I(0x9b273a4u) = 0;
    if (TICKS == 1) three_lords(0x453b48, 0);
    if (TICKS == 20) gc2(0x453b80, 0x407670u, 300, 1);
    if (TICKS <= 20) return;
    if (TICKS < 200) rises();
    I(0x9b272e4u) = 1;
}
static void tempest_falls(uint32_t e)
{
    I(0x9c48f4cu) = 10;
    if (ROUND == 0) I(0x9b273a4u) = 0;
    if (I(e + 0xaa0) >= 60 && I(e + 0xaa0) < 460 && (I(e + 0xaa0) & 15) == 0) bursts(0x453c12, 0x453c6a, 0x453c7d);
    if (ROUND == 1) gc1(0x453ca0, 0x44d7d0u, W(e + 0xaa0) - 60);
    if (I(e + 0xaa0) != 60) return;
    gc0(0x453cbb, 0x43f260u);
    lies_still(e);
    gc0(0x453ce6, 0x40d250u);
    for (uint32_t o = 0x580150u; o != 0x5d9150u; o += 2848) if (I(o + 4) == 1 && !part(I(o))) { I(o + 4) = 2; I(o + 0x680) = 0; }
}
/* FUN_00453840 */
void tempest_tick(void)
{
    const uint32_t s = SLOT;
    I(0x9b273a4u) = -1;
    I(0x9b272e4u) = 0;
    TICKS++;
    if (ENDED == 4) { if (ROUND == 1 && TICKS > 240) warp_next(0x4538be, 0x4538c4, 0x4538cc); }
    else if (PRACTICE == 0 && B(s + 0x37d3) == 0) tempest_first(s);
    else tempest_again();
    const uint32_t e = ACTOR(W(0x9dbe72cu));
    if (I(e + 0x424) == 2) tempest_falls(e);
    else if (PRACTICE == 0 ? B(s + 0x37d3) == 1 : TICKS >= 240) gc0(0x453d53, 0x453e30u);
    if (I(0x9dbe730u) <= 0) return;
    if (ROUND == 1) {
        if (ENDED == 4 || TICKS <= 60) return;
        gc0(0x453d8a, 0x44d540u);
        if (lords_down() == 1) { TICKS = 0; ENDED = 4; }
        return;
    }
    if (TICKS <= I(0x9dbe730u) + 60) return;
    int32_t left = 0;
    for (uint32_t o = 0x580150u; o != 0x5d9150u; o += 2848) left += I(o + 4) == 1 && part(I(o));
    if (left == 0) gc0(0x453e1d, 0x446dd0u);
}

static void step(int32_t n) { TICKS = 0; ENDED = n; }
/* FUN_00453f50 */
void wyvern_tick(void)
{
    const uint32_t s = SLOT;
    I(0x9b273a4u) = 0;
    TICKS++;
    switch (ENDED) {
    case -1:
        if (TICKS == 1) gc3(0x453f9a, 0x447400u, 5, 0, 4);
        if (TICKS == 10) step(0);
        break;
    case 0:
        if (TICKS == 1) gc3(0x453fd2, 0x447400u, 5, 1, 1);
        if (TICKS < 60) { F(0x9c48da8u) = 0.0f; F(0x9c48dacu) = 2.0f; F(0x9c48db0u) = 0.0f; F(0x9c48db4u) = 2.0f; }
        if (TICKS == 250) gc1(0x45401a, 0x47b710u, 0x17b);
        if (TICKS >= 250) {                          /* she comes out of a thin line */
            long double t = (long double)(TICKS - 250) * 0.05000000074505806f;
            if (t > 1.0f) t = 1.0f;
            F(0x9c48da8u) = (float)t;
            const float u = (float)(2.0f - t);
            F(0x9c48dacu) = u;
            F(0x9c48db0u) = (float)t;
            F(0x9c48db4u) = u;
        }
        if (TICKS < 240) F(0x9b27380u) = (float)((long double)F(0x9b27380u) - 0.0416666679084301f);
        if (TICKS == 280) step(1);
        break;
    case 1:
        if (TICKS < 20) I(0x9b273a4u) = 4;
        if (TICKS == 120) gc3(0x4540d8, 0x447400u, 5, 2, 0);
        if (TICKS == 200) step(2);
        break;
    case 2:
        I(0x9b272e4u) = 1;
        if (TICKS < 70) {
            F(0x9b27588u) = (float)((long double)F(0x9b27588u) - 0.10000000149011612f);
            F(0x9b275a0u) = (float)((long double)F(0x9b275a0u) - 0.10000000149011612f);
        }
        if (TICKS == 90) {
            gc1(0x45414c, 0x47b710u, 0x17b);
            if (TICKS == 90) {
                const uint32_t e = gc4(0x454164, 0x41de00u, 0, 0, 0, 73);
                F(e + 0xaa8) = 1.0f; I(e + 0xa7c) = 0;
            }
        }
        if (TICKS >= 110) {
            const long double t = (long double)F(0x9c48ee4u) + 0.15707963705062866f;
            F(0x9c48ee4u) = t > PI_F ? PI_F : (float)t;
        }
        if (TICKS == 140) gc3(0x4541bd, 0x447400u, 9, 2, 0);
        if (TICKS == 200) step(3);
        break;
    case 3:
        if (TICKS == 10) puff(0x45421d, W(0x9c48c1cu), bits((long double)F(0x9c48c20u) + 1.5f), W(0x9c48c24u), 108, 0x40000000u);
        if (TICKS == 200) step(4);
        break;
    case 4:
        if (TICKS == 121) gc2(0x45425c, 0x458680u, 1, 180);
        if (B(s + 0x37d8) != 0) {
            gc0(0x454274, 0x461640u);
            gc0(0x454279, 0x437690u);
            I(0x9b27284u) = 1; MAP = 0; PRACTICE = 0;
            gc0(0x454294, 0x458b10u);
        }
        if (TICKS > 121 && gc0(0x4542a4, 0x458830u) != 0) { gc3(0x4542b3, 0x447400u, 5, 3, 4); B(s + 0x37d8) = 1; }
        break;
    }
}

#define DOORWAY(i) (0x9ce3728u + 668u * W(i))
static void door_opens(uint32_t door, uint32_t shake, uint32_t sound)
{
    I(door + 0x264) = 1;
    gc4(shake, 0x446a90u, 120, 4, 4, 0x3f800000u);
    gc1(sound, 0x47b710u, 0x171);
}
static void palace_scene(uint32_t s)
{
    const uint32_t one = DOORWAY(0x9dbe760u), two = DOORWAY(0x9dbe764u);
    I(0x9b273a4u) = 0;
    if (TICKS == 1) ENDED = 1;
    if (TICKS < 190) {
        I(0x9b272e4u) = 1;
        look(0.0f, 5.0f, -32.0f, 2.0f, 8.0f, 10.0f);
    } else if (TICKS < 230) {
        I(0x9b272e4u) = 1;
        look(10.0f, 5.0f, 0.0f, -30.0f, 8.0f, 0.0f);
    }
    if (TICKS == 220) gc3(0x454f8e, 0x447400u, 9, 1, 0);
    if (TICKS == 160) gc2(0x454fa7, 0x458680u, 0, 30);
    if (TICKS == 190) {
        gc3(0x454fcc, 0x46e4a0u, 0xc10ccccdu, 0xbf19999au, 0x3fc90fdbu);
        W(0x9c48d94u) = 0xbfb5a1cbu;
        I(W(0x9dbe740u) + 0x9c0) = 1;
        F(W(0x9dbe740u) + 0x3ec) = 0.0f; F(W(0x9dbe740u) + 0x3f0) = 0.0f; F(W(0x9dbe740u) + 0x3f4) = -5.0f;
        W(W(0x9dbe740u) + 0x41c) = 0xbfc90fdbu;
        gc2(0x455020, 0x458790u, 0, 30);
    }
    if (TICKS == 230) {
        F(W(0x9dbe740u) + 0x3ec) = 0.0f; W(W(0x9dbe740u) + 0x3f0) = 0xbfa51eb8u; F(W(0x9dbe740u) + 0x3f4) = 7.5f;
        W(W(0x9dbe740u) + 0x41c) = 0xbf71463bu;
        F(0x9c48ee4u) = 0.0f;
    }
    if (TICKS == 289) gc0(0x455089, 0x458e20u);
    if (TICKS == 240) gc1(0x45509e, 0x458e40u, 50);
    if (TICKS >= 230 && TICKS < 290) {               /* past both of them, drawing back */
        const int32_t t = TICKS - 230;
        I(0x9b272e4u) = 1;
        look(0.0f, 3.0f, -(float)t, 0.0f, 3.0f, (float)(80.0f - (long double)t));
    }
    if (TICKS >= 290) {
        I(0x9b272e4u) = 1;
        look(10.0f, 12.0f, 80.0f, -10.0f, 5.0f, -10.0f);
    }
    if (TICKS == 240) { gc1(0x455169, 0x47b710u, 0x17d); puff(0x455182, 0, 0xbfa51eb8u, 0x40f00000u, 97, 0x3f800000u); }
    if (TICKS == 320) { gc1(0x45519d, 0x47b710u, 0x156); puff(0x4551ae, 0, 0, 0, 96, 0x3f800000u); }
    if (TICKS >= 510) {
        if (I(one + 0x264) == 0) door_opens(one, 0x4551dd, 0x4551e7);
        if (I(two + 0x264) == 0) I(two + 0x264) = 1;
    }
    if (TICKS == 690) B(s + 0x37dd) = 1;
    F(0x9e6dd7cu) = (float)-x87_fpatan((long double)F(0x9b27598u) - F(0x9b27580u), (long double)F(0x9b275a0u) - F(0x9b27588u));
}
static void palace_on(uint32_t s)
{
    if (PRACTICE != 0) {
        if (ROUND == 1) warp_next(0x4552be, 0x4552c4, 0x4552cc);
        else if (I(0x9b273ecu) == 0) I(0x9b273ecu) = 1;
        return;
    }
    gc3(0x45530d, 0x458c70u, B(s + 0x37de) == 1 ? MAP + 1 : MAP + 4, 0, 0);
    gc0(0x455315, 0x46ea50u);
    FROM_BACK = 0;
    REACHED(s) = 1;
}
/* FUN_00454db0 */
void palace_gate_tick(void)
{
    const uint32_t s = SLOT;
    if (++TICKS > 60) {
        if (MARK(0) == 1) { if (HER_Z < -67.0f) gc0(0x454e0a, 0x446dd0u); }
        else if (CLEARED != 0 && HER_Z > 68.0f) MARK(0) = 1;
    }
    if (HER_Z < -72.0f) {                            /* no higher than this above the floor */
        const long double top = (long double)F(0x9c48c10u) + 5.0f;
        if (HER_Y > top) HER_Y = (float)top;
    }
    I(0x9b273a4u) = -1;
    I(0x9b272e4u) = 0;
    if (PRACTICE == 0 && B(s + 0x37dc) == 1 && B(s + 0x37dd) == 0) palace_scene(s);
    if (TICKS < 30) return;
    const uint32_t one = DOORWAY(0x9dbe760u), two = DOORWAY(0x9dbe764u);
    if (I(one + 0x264) == 1) { if (HER_Z > 85.0f) palace_on(s); }
    else if (HER_Z > 84.0f) HER_Z = 84.0f;
    int32_t left = 0;
    for (uint32_t e = 0x580154u; e != 0x5d9154u; e += 2848) left += I(e) != 0;
    if (left == 0) {
        if (CLEARED == 0) {
            if (PRACTICE != 0) { I(0x9b27404u) = 240; I(0x9b27408u) = 0; CLEARED = 2; }
            else if (B(s + 0x37dc) == 0 && HER_Z > 80.0f) {
                gc3(0x4553bd, 0x447400u, 5, 5, 0);
                B(s + 0x37dc) = 1;
                const uint32_t e = gc4(0x4553d5, 0x41de00u, 0, 0, 0xc2000000u, 60);
                W(0x9dbe740u) = e;
                W(e + 0x41c) = 0xbdcccccdu;
                I(W(0x9dbe740u) + 0xaa4) = -1;
                TICKS = 0;
                ENDED = 0;
            }
        }
        if (PRACTICE == 0) BEATEN(s) = 1;
    }
    if (CLEARED != 0) {
        if (I(one + 0x264) == 0) door_opens(one, 0x455473, 0x45547d);
        if (I(two + 0x264) == 0) I(two + 0x264) = 1;
    }
    if (!(HER_Z < -133.0f)) return;
    if (PRACTICE != 0) { HER_Z = -133.0f; return; }
    gc3(0x4554ca, 0x458c70u, MAP - 1, 0, 0);
    gc0(0x4554d2, 0x46ea50u);
    FROM_BACK = 1;
}

/* the fight opens: the view comes down the room */
static void drop_in(uint32_t freeze, uint32_t name)
{
    I(0x9b273a4u) = 0;
    I(0x9b272e4u) = 1;
    if (TICKS > 0) {
        const long double z = (long double)TICKS * 0.5f - 50.0f;
        F(0x9e6dd7cu) = 0.0f;
        look(0.0f, 8.0f, 0.0f, 0.0f, 5.0f, z > -30.0f ? -30.0f : (float)z);
    }
    if (TICKS == 1) { gc2(name, 0x407670u, 300, 1); gc1(freeze, 0x458e40u, 32); }
}
static void shades_fight(void)
{
    int32_t least = 1000000;
    for (uint32_t p = 0x9dbe744u; p != 0x9dbe754u; p += 4) {
        const uint32_t e = W(p);
        if (e != 0 && (long double)least > F(e + 0x428)) least = (int32_t)F(e + 0x428);
    }
    for (uint32_t p = 0x9dbe744u; p != 0x9dbe754u; p += 4) if (W(p) != 0) F(W(p) + 0x428) = (float)least;
    if (I(0x9dbe768u) == 0) {
        const uint32_t e = W(0x9dbe744u);
        if ((long double)F(e + 0x42c) * 0.5f > F(e + 0x428)) { I(0x9b273fcu) = 120; I(0x9b27400u) = 0; }
    }
    if (TICKS <= 60) return;
    int32_t lying = 0;                               /* things of the first four kinds */
    for (uint32_t i = 0; i != W(0x57fd08u); i++) lying += W(0x9cd2830u + 128 * i) <= 3;
    if (lying < 30) {
        const int32_t every = TICKS < 1800 ? 240 : TICKS < 2400 ? 180 : TICKS < 3000 ? 120 : 60;
        if (TICKS % every == every - 1) {
            puff(0x455bc4, W(0x9c48c1cu), bits((long double)F(0x9c48c20u) + 1.5f), W(0x9c48c24u), 110, 0x3f800000u);
            puff(0x455bf3, W(0x9c48c1cu), bits((long double)F(0x9c48c20u) + 1.5f), W(0x9c48c24u), 110, 0x3f800000u);
        }
    }
    if (TICKS <= 60) return;
    int32_t left = 0;
    for (uint32_t e = 0x580154u; e != 0x5d9154u; e += 2848) left += I(e) != 0;
    if (left == 0) step(4);
}
static void shades_end(uint32_t s)
{
    I(0x9b273a4u) = 0;
    if (PRACTICE == 0) {
        if (TICKS == 60) gc3(0x455c58, 0x447400u, 5, 11, 0);
        if (TICKS == 80 && I(0x9b277c8u) == 0) gc3(0x455c7c, 0x447400u, 5, 12, 0);
    }
    if (TICKS != 100) return;
    if (PRACTICE != 0) {
        if (ROUND == 1) warp_next(0x455cb2, 0x455cb8, 0x455cc0);
        else if (I(0x9b273ecu) == 0) I(0x9b273ecu) = 1;
        return;
    }
    gc3(0x455ce6, 0x458c70u, MAP + 1, 0, 0);
    gc0(0x455cee, 0x46ea50u);
    FROM_BACK = 0;
    REACHED(s) = 1;
}
/* FUN_004558b0 */
void shades_tick(void)
{
    const uint32_t s = SLOT;
    TICKS++;
    I(0x9b273a4u) = -1;
    I(0x9b273ccu) = 1;
    I(0x9b272e4u) = 0;
    switch (ENDED) {
    case 0:
        if (HER_Z > -42.0f) {
            I(0x9b273a4u) = 0;
            if (TICKS <= 30) break;
            if (PRACTICE == 0 && B(s + 0x37df) == 0) { B(s + 0x37df) = 1; gc3(0x455944, 0x447400u, 5, 9, 0); }
            ENDED = 1;
        }
        TICKS = 0;
        break;
    case 1:
        if (TICKS == 10) { const uint32_t e = gc4(0x45596b, 0x41de00u, 0, 0, 0, 66); W(0x9dbe744u) = e; I(e + 0xa18) = 10; }
        if (PRACTICE == 0 && TICKS == 20) gc3(0x455996, 0x447400u, 5, 10, 0);
        if (TICKS <= 20) I(0x9b273a4u) = 0;
        if (TICKS == 21) step(3);
        break;
    case 2:
        drop_in(0x455a62, 0x455a5b);
        if (TICKS == 300) step(3);
        break;
    case 3: shades_fight(); break;
    default: shades_end(s); break;
    }
    if (MARK(0) == 1 && MARK(1) == 1 && MARK(2) == 1) gc0(0x455d34, 0x446dd0u);
}

#define HIM W(0x9dbe740u)
#define FAIRY(i) F(0x9c48c34u + 4 * (i))
static void stair_shown(void)
{
    if (TICKS == 1) {
        const uint32_t e = gc4(0x4560bd, 0x41de00u, 0x41100000u, 0, 0xc2480000u, 60);
        HIM = e;
        I(e + 0xa90) = 2;
        W(HIM + 0x41c) = 0x40aae714u;
    }
    if (TICKS < 80) {
        F(HIM + 0x3ec) = (float)((long double)F(HIM + 0x3ec) - 0.0430000014603138f);
        F(HIM + 0x3f4) = (float)((long double)F(HIM + 0x3f4) + 0.0430000014603138f);
    }
    if (TICKS == 60) gc1(0x45612c, 0x47b710u, 0x232);
    if (TICKS == 80) { gc1(0x456144, 0x47b710u, 0x17d); puff(0x45616c, W(HIM + 0x3ec), W(HIM + 0x3f0), W(HIM + 0x3f4), 97, 0x3f800000u); }
    if (TICKS == 420) {
        gc1(0x456187, 0x407750u, 0x3f800000u);
        gc4(0x45619c, 0x407070u, 0x43b90000u, 0x42b80000u, 0, 0x52a124u);
        gc2(0x4561a3, 0x407730u, 1, 1);
        gc1(0x4561ad, 0x47b710u, 0x26a);
    }
    if (TICKS != 480) return;
    gc1(0x4561c8, 0x407140u, 1);
    for (uint32_t p = 0x9d2e5c8u; p != 0x9dbe5c8u; p += 0x90) if (I(p) == 97) I(p) = 0;
    step(3);
}
static void stair_fairy_runs(void)
{
    I(0x9b273a4u) = 0;
    if (TICKS >= 30) {
        const int32_t t = TICKS - 1 > 100 ? 100 : TICKS - 1;
        I(0x9b272e4u) = 1;
        W(0x9b2759cu) = W(0x9c48c38u);
        W(0x9b275a0u) = W(0x9c48c3cu);
        F(0x9b27584u) = 6.0f;
        F(0x9b27598u) = (float)((long double)FAIRY(0) + 2.0f);
        F(0x9b27588u) = -60.0f;
        F(0x9b27580u) = (float)((long double)t * 0.25f - 22.0f);
    }
    if (TICKS >= 0 && TICKS < 30) W(0x9c48ee8u) = W(0x9e6dd7cu);
    if (TICKS == 1) { gc1(0x456296, 0x458e40u, 30); FAIRY(0) = -48.5f; FAIRY(2) = -26.25f; }
    if (TICKS >= 1) {
        const int32_t t = TICKS - 1;
        F(0x9c48c40u) = 1.0f;
        FAIRY(1) = 3.0f;
        if (t < 100) {                               /* she slows down over the last ten */
            long double v = 1.0f;
            if (t > 90) v = 1.0f - (long double)(t - 90) * 0.10000000149011612f;
            FAIRY(0) = (float)(v * 0.5f + FAIRY(0));
            FAIRY(2) = (float)((long double)FAIRY(2) - v * 0.25f);
        }
        I(0x9c48bf0u) = 3;
        if (t < 100) gc2(0x456338, 0x46c7d0u, 0x9c48bd8u, 2);
        else { gc2(0x456348, 0x46c7d0u, 0x9c48bd8u, 0); I(0x9c48bf0u) = 3; W(HIM + 0x41c) = 0x4071463bu; }
    }
    if (TICKS == 130) {
        if (I(0x9b277c8u) == 0) gc3(0x456381, 0x447400u, 5, 15, 0);
        step(4);
        W(0x9dbe734u) = W(0x9c48c1cu); W(0x9dbe738u) = W(0x9c48c20u); W(0x9dbe73cu) = W(0x9c48c24u);
    }                                                /* the rest on every tick */
    FAIRY(1) = (float)(x87_fsin((long double)I(0x9c48edcu) * 0.03999999910593033f) * 0.20000000298023224f + 3.0999999046325684f);
    F(0x9e6dd7cu) = (float)-x87_fpatan((long double)F(0x9b27598u) - F(0x9b27580u), (long double)F(0x9b275a0u) - F(0x9b27588u));
}
static void stair_together(void)
{
    I(0x9b273a4u) = 0;
    for (uint32_t i = 0; i != 3; i++) FAIRY(i) = (float)(((long double)F(0x9dbe734u + 4 * i) - FAIRY(i)) * 0.10000000149011612f + FAIRY(i));
    if (TICKS < 30) {
        I(0x9c48c18u) = 2;
        F(0x9c48c24u) = (float)((long double)F(0x9c48c24u) - 0.5f);
        F(HIM + 0x3f4) = (float)((long double)F(HIM + 0x3f4) - 0.5f);
    }
    if (TICKS != 30) return;
    step(5);
    I(0x9b27350u) = 1;
    F(0x9c48c40u) = 0.0f;
    I(HIM + 0x424) = 0;
    for (uint32_t i = 0; i != 3; i++) W(0x9c48c1cu + 4 * i) = W(0x9c48c34u + 4 * i);
}
/* FUN_00455f70 */
void last_stair_tick(void)
{
    const uint32_t s = SLOT;
    I(0x9b273a4u) = -1;
    I(0x9b272e4u) = 0;
    TICKS++;
    switch (ENDED) {
    case 0:
        I(0x9b273a4u) = 0;
        if (TICKS == 1) gc1(0x455fd0, 0x458e40u, 120);
        if (TICKS > 0) {
            const long double z = (long double)(TICKS - 1) - 80.0f;
            I(0x9b272e4u) = 1;
            look(0.0f, 7.0f, -5.0f, 0.0f, 5.0f, z > -40.0f ? -40.0f : (float)z);
        }
        if (TICKS == 120) { gc3(0x456056, 0x447400u, 5, 13, 0); step(1); }
        break;
    case 1:
        I(0x9b273a4u) = 0;
        if (TICKS == 60) { gc3(0x456086, 0x447400u, 5, 14, 0); step(2); }
        break;
    case 2: I(0x9b273a4u) = 0; stair_shown(); break;
    case 3: stair_fairy_runs(); break;
    case 4: stair_together(); break;
    case 5:
        drop_in(0x456599, 0x456592);
        if (TICKS == 300) step(6);
        break;
    }
    I(DOORWAY(0x9dbe760u) + 0x264) = 7;
    I(DOORWAY(0x9dbe764u) + 0x264) = 7;
    if (I(0x580154u) != 2) return;
    I(0x9c48f4cu) = 10;
    I(0x9b273a4u) = 0;
    if (I(0x5807d0u) == 60) {
        gc0(0x45661f, 0x43f260u);
        lies_still(0x57fd30u);
        gc0(0x456656, 0x40d250u);
        ENDED = 7;
        if (PRACTICE == 0) REACHED(s) = 1;
    }
    if (I(0x5807d0u) != 1) return;
    for (uint32_t o = 0x580154u; o != 0x5d9154u; o += 2848) if (I(o) == 1) { I(o) = 2; I(o + 0x67c) = 0; }
}

#define VIEW I(0x9b27358u)                           /* how the room behind is drawn */
static void to_f(uint32_t a, long double to, float part_) { F(a) = (float)((to - F(a)) * part_ + F(a)); }
static void puff_n(uint32_t site, uint32_t x, uint32_t y, uint32_t z, uint32_t kind, uint32_t size, uint32_t n)
{
    const uint32_t a[7] = { 0, x, y, z, kind, size, n };
    gcn(site, 0x443b50u, 7, a);
}
static void algo(uint32_t site, uint32_t a, int32_t row)
{
    char b[256];
    const double d = F(a);
    uint32_t v[4] = { (uint32_t)(uintptr_t)b, 0x52a130u };                                 /* "ALGO:%f " */
    __builtin_memcpy(v + 2, &d, 8);
    gcn(site, 0x4c238fu, 4, v);
    dbg_text_put(30, row, b);
}
static void fairy_goes(void)
{
    const long double turn = -(long double)F(0x9e6dd7cu);
    long double z;
    if (TICKS == 1) {
        z = F(0x9c48c24u);
        W(0x9c48c34u) = W(0x9c48c1cu); W(0x9c48c38u) = W(0x9c48c20u);
        I(0x9b27350u) = 0;
        F(0x9c48c40u) = 1.0f;
        F(0x9c48c1cu) = (float)((long double)HER_X - x87_fcos(turn) * 10.0f);
        F(0x9c48c20u) = (float)((long double)HER_Y + 3.0f);
        F(0x9c48c24u) = (float)(x87_fsin(turn) * 10.0f + HER_Z);
    } else z = F(0x9c48c3cu);
    I(0x9c48bf0u) = 6;
    FAIRY(0) = (float)((long double)FAIRY(0) - x87_fcos(turn) * 0.25f);
    FAIRY(2) = (float)(x87_fsin(turn) * 0.25f + z);
    gc2(0x456a2c, 0x46c7d0u, 0x9c48bd8u, 2);
    if (TICKS == 61) { F(0x9c48c40u) = 0.0f; step(3); VIEW = 1; }
}
static void opening(void)
{
    if (ENDED == 0) {
        if (TICKS == 30) gc3(0x4568c3, 0x447400u, 5, 16, 0);
        if (TICKS == 60) gc3(0x4568e1, 0x447400u, 5, 17, 0);
        if (TICKS == 61) VIEW = 1;
        if (I(0x9dbe76cu) >= 3) { VIEW = 2; step(1); }
    } else if (ENDED == 1) {
        if (TICKS == 60) gc3(0x456936, 0x447400u, 5, 18, 0);
        if (TICKS == 61) step(2);
    } else if (ENDED == 2) fairy_goes();
}
static void he_falls(void)
{
    I(0x9b273a4u) = 0;
    I(0x9c48f4cu) = 10;
    if (I(0x5807d0u) == 1) {
        VIEW = 2; I(0x9b27364u) = 0; I(0x9b27360u) = 0;
        for (uint32_t o = 0x580154u; o != 0x5d9154u; o += 2848) if (I(o) == 1) { I(o) = 2; I(o + 0x67c) = 0; }
    }
    if (PRACTICE == 0) { if (I(0x5807d0u) == 60) { ENDED = 5; TICKS = 1; } return; }
    if (I(0x5807d0u) >= 60) F(0x580120u) = (float)((long double)(60 - I(0x5807d0u)) * 0.20000000298023224f);
    if (I(0x5807d0u) != 300) return;
    if (ROUND == 1) warp_next(0x456b29, 0x456b2f, 0x456b37);
    else if (I(0x9b273ecu) == 0) I(0x9b273ecu) = 1;
}
#define HE(i) F(0x58011cu + 4 * (i))
static void burning(void)
{
    const long double t = TICKS;
    I(0x9b272e4u) = 1;
    look(0.0f, (float)(t * 0.05000000074505806f), 0.0f, 0.0f, (float)(t * 0.10000000149011612f - 10.0f), -15.0f);
    if (TICKS == 240) {
        const long double turn = -(long double)F(0x9e6dd7cu);
        step(6);
        HER_X = 0.0f; W(0x9c48d94u) = 0xbfaaa993u; HER_Z = -70.0f;
        F(0x9c48ee4u) = 0.0f;
        F(0x9c48c1cu) = (float)-x87_fcos(turn);
        F(0x9c48c20u) = (float)(x87_fsin((long double)I(0x9c48edcu) * 0.03999999910593033f) * 0.20000000298023224f + 1.666700005531311f);
        F(0x9c48c24u) = (float)(x87_fsin(turn) - 70.0f);
    }
    if ((TICKS & 15) == 0) bursts(0x456c6a, 0x456cc1, 0x456cd3);
}
static void now(void)
{
    VIEW = TICKS >= 110 ? 2 : 1;
    F(0x9e6dd7cu) = 0.0f; F(0x9c48ee8u) = 0.0f;
    I(0x9c48ee0u) = -1;
    I(0x9b27354u) = 0;
    if (TICKS == 80) {
        I(0x9b27364u) = 30;
        F(0x9c48ee4u) = 0.0f;
        I(0x9c48ed0u) = 4; I(0x9b273c8u) = 1; I(0x9c48ed4u) = 0;
        return;
    }
    if (TICKS == 170) {
        puff(0x456e37, 0, 0x41200000u, 0, 15, 0x40333333u);
        puff(0x456e4d, 0, 0x41200000u, 0, 82, 0x402ccccdu);
        gc1(0x456e57, 0x47b710u, 0x148);
        for (uint32_t p = 0x9cb0008u; p != 0x9cd2808u; p += 276) I(p) = 0;
    }
    if (TICKS >= 180) HE(2) = (float)((long double)(TICKS - 180) * 0.20000000298023224f);
    if (TICKS == 200) { gc1(0x456ea7, 0x407750u, 0x3f800000u); gc4(0x456ebc, 0x407070u, 0x43c40000u, 0x430c0000u, 0, 0x52a13cu); }
    if (TICKS == 260) gc1(0x456ed4, 0x407140u, 1);
    if (TICKS == 280) step(7);
}
static void fairy_flies(void)
{
    if (TICKS == 5) { I(0x9c48ed0u) = 4; I(0x9c48ed4u) = 0; I(0x9b273c8u) = 1; }
    I(0x9c48c18u) = 2;
    if (TICKS >= 0) F(0x9c48c1cu) = (float)(-(long double)F(0x9c48c1cu) * 0.10000000149011612f);
    if (TICKS == 8) puff_n(0x456f6c, W(0x9c48d90u), W(0x9c48d94u), W(0x9c48d98u), 32, 0x3f800000u, 0xffffffffu);
    if (TICKS >= 8) {
        VIEW = 3;
        F(0x9c48c1cu) = 0.0f;
        F(0x9c48c20u) = (float)((long double)F(0x9c48c20u) + 0.009999999776482582f);
        F(0x9c48c24u) = (float)((long double)F(0x9c48c24u) + 0.4000000059604645f);
        gc2(0x456fc1, 0x46c7d0u, 0x9c48bb0u, 2);
        if (TICKS >= 8) {
            const uint32_t x = bits(((long double)rand01() - 0.5f) * 10.0f + F(0x9c48c1cu));
            const uint32_t y = bits(((long double)rand01() - 0.5f) * 10.0f + F(0x9c48c20u));
            const uint32_t z = bits((long double)rand01() * 20.0f + F(0x9c48c24u) + 10.0f);
            puff(0x45703e, x, y, z, 102, 0x3ecccccdu);
        }
    }
    if (TICKS < 800) {                               /* the view runs after it */
        to_f(0x9b27598u, F(0x9c48c1cu), 0.20000000298023224f);
        to_f(0x9b2759cu, (long double)F(0x9c48c20u) + 1.5f, 0.20000000298023224f);
        to_f(0x9b275a0u, F(0x9c48c24u), 0.20000000298023224f);
    } else {
        W(0x9b27598u) = W(0x9c48c1cu); W(0x9b275a0u) = W(0x9c48c24u);
        F(0x9b2759cu) = (float)((long double)F(0x9c48c20u) + 1.5f);
    }
    I(0x9b273ccu) = 1;
    I(0x9b272e4u) = 1;
    if (TICKS < 8) {
        to_f(0x9b27580u, F(0x9b27598u), 0.20000000298023224f);
        to_f(0x9b27584u, F(0x9b2759cu), 0.20000000298023224f);
        to_f(0x9b27588u, (long double)F(0x9b275a0u) - 20.0f, 0.20000000298023224f);
    } else {
        W(0x9b27580u) = W(0x9b27598u);
        W(0x9b27584u) = W(0x9b2759cu);
        F(0x9b27588u) = (float)((long double)F(0x9b27588u) + 0.47999998927116394f);
    }
    if (TICKS == 140) gc2(0x457183, 0x458680u, 1, 30);
    if (TICKS == 30) step(9);
}
static void chase(void)
{
    const long double t = TICKS;
    I(0x9b272e4u) = 1;
    float rise = (float)x87_fsin(t * 0.010471975430846214f);
    if (t > 150.0f) rise = 1.0f;
    long double fast = t + 1.0f;
    if (fast > 2.0f) fast = 2.0f;
    if (TICKS > 200) fast += (long double)(TICKS - 200) * 0.20000000298023224f;
    const long double w = (long double)rise * 15.0f;
    HE(0) = (float)(w - 15.0f + 3.1409997940063477f);
    HE(1) = (float)(5.0f - w);
    HE(2) = (float)(fast * 0.20000000298023224f + HE(2));
    if (TICKS >= 0 && TICKS < 380) {
        VIEW = 3;
        I(0x9c48c18u) = 2;
        I(0x9b273ccu) = 2;
        if (TICKS > 160) F(0x9c48c20u) = (float)(((long double)HE(1) + 2.0f - F(0x9c48c20u)) * 0.004999999888241291f + F(0x9c48c20u));
        long double wide = 20.0f - t * 0.10000000149011612f;
        if (wide < 0.0f) wide = 0.0f;
        F(0x9c48c1cu) = (float)(-(x87_fsin(t * 0.05000000074505806f) * wide) + 3.1409997940063477f);
        long double v = 2.0f;
        if (TICKS > 200) v = (long double)(TICKS - 200) * 0.20000000298023224f + 2.0f;
        F(0x9c48c24u) = (float)(v * 0.20000000298023224f + F(0x9c48c24u));
        gc2(0x457364, 0x46c7d0u, 0x9c48bb0u, 2);
    }
    algo(0x457382, 0x9c48c1cu, 10);
    algo(0x4573aa, 0x9c48c20u, 11);
    algo(0x4573d3, 0x9c48c24u, 12);
    F(0x9b27598u) = 0.0f; F(0x9b2759cu) = 0.0f; F(0x9b275a0u) = 30.0f;
    F(0x9b27580u) = 0.0f; W(0x9b27584u) = 0x404d70a4u; W(0x9b27588u) = 0x4029b353u;
    if (TICKS == 350) gc2(0x457434, 0x458790u, 1, 10);
    if (TICKS == 355) {                              /* far off it ends */
#define FAR 0x40490625u, 0xc057d220u, 0x43970000u
        puff(0x457465, FAR, 121, 0x40200000u);
        puff(0x457483, FAR, 105, 0x40200000u);
        puff_n(0x4574a1, FAR, 106, 0x40000000u, 64);
        puff(0x4574c2, FAR, 107, 0x40000000u);
        puff(0x4574e0, FAR, 107, 0x40200000u);
        puff(0x4574fe, FAR, 107, 0x40400000u);
        gc1(0x45750b, 0x47b710u, 0x148);
        gc1(0x457515, 0x47b710u, 0x222);
    }
    if (TICKS >= 350) {
        F(0x9c48c1cu) = 100.0f; F(0x9c48c20u) = 0.0f; F(0x9c48c24u) = -100.0f;
        HE(0) = 0.0f; HE(1) = -40.0f; HE(2) = -50.0f;
    }
    if (TICKS >= 380 && TICKS < 508) for (int32_t i = 0; i != 4; i++) {
        const uint32_t x = bits(((long double)rand01() - 0.5f) * 160.0f);
        const uint32_t y = bits(((long double)rand01() - 0.5f) * 140.0f);
        const uint32_t z = bits(((long double)rand01() - 0.5f) * 10.0f + 200.0f);
        puff(0x4575e8, x, y, z, 31, bits(((long double)rand01() + 0.4000000059604645f) * 0.5f));
    }
    if (TICKS == 660) step(10);
}
static void parting(void)
{
    if (TICKS == 1) {
        const uint32_t e = gc4(0x45763f, 0x41de00u, 0xc0a00000u, 0xbfa66666u, 0xc2680000u, 60);
        HIM = e;
        I(e + 0xa90) = 2;
        W(HIM + 0x41c) = 0x400cbe4cu;
        I(0x9c48c18u) = 4;
        F(0x9c48c1cu) = 0.0f; F(0x9c48c20u) = -5.0f; F(0x9c48c24u) = -52.0f;
        gc2(0x45768e, 0x46c7d0u, 0x9c48bb0u, 0);
        HER_X = 1.5f; HER_Z = -60.0f;
    }
    I(0x9c48bc8u) = 4;
    F(0x9c48c40u) = 1.0f;
    FAIRY(0) = -3.0f; W(0x9c48c38u) = 0x3fd9999au; FAIRY(2) = -58.0f;
    I(0x9c48bf0u) = 4;
    gc2(0x4576eb, 0x46c7d0u, 0x9c48bd8u, 0);
    W(0x9c48ee4u) = 0x40aae714u;
    I(0x9b273ccu) = 0;
    if (TICKS > 10) { I(0x9b272e4u) = 1; look(-5.0f, 3.0f, 0.0f, 0.0f, 4.0f, -75.0f); }
    if (TICKS == 120) gc3(0x45775d, 0x447400u, 6, 1, 0);
    if (TICKS > 120) {
        const long double y = (long double)F(0x9c48c20u) + 0.05000000074505806f;
        F(0x9c48c20u) = y > 0.30000001192092896f ? 0.30000001192092896f : (float)y;
    }
    if (TICKS > 180) { I(0x9c48bf0u) = 2; W(HIM + 0x41c) = 0x3f20d97cu; F(0x9c48ee4u) = 0.0f; }
    if (TICKS == 230) gc3(0x4577d2, 0x447400u, 6, 2, 0);
    if (TICKS == 240) gc2(0x4577eb, 0x458680u, 0, 60);
    if (TICKS == 300) gc3(0x457806, 0x447400u, 6, 3, 4);
    if (TICKS != 310) return;
    gc0(0x45781c, 0x461640u);
    I(0x9b27284u) = 3;
    I(0x9e9f234u) = 0;
    gc0(0x457831, 0x458b10u);
    gc2(0x457839, 0x458790u, 0, 17);
}
/* FUN_004567e0 */
void showdown_tick(void)
{
    const uint32_t s = SLOT;
    I(0x9b27354u) = 1;
    I(0x9b2735cu) = 1;
    TICKS++;
    for (uint32_t i = 0; i != 3; i++) {              /* three places to stand on */
        const uint32_t p = 0x52a100u + 12 * i;
        const long double dx = (long double)F(p) - HER_X, dz = (long double)F(p + 8) - HER_Z;
        if (x87_fsqrt(dz * dz + dx * dx) < 2.0f && HER_Y > 0.0f) MARK(i) = 1;
        if (MARK(0) == 1 && MARK(1) == 1 && MARK(2) == 1) gc0(0x45688f, 0x446dd0u);
    }
    opening();
    if (I(0x580154u) == 2) he_falls();
    const int32_t at = ENDED;
    if (at >= 5) {
        I(0x9b272e4u) = 0;
        if (at < 9) { HE(0) = 0.0f; HE(1) = 0.0f; HE(2) = 0.0f; }
    }
    switch (at) {
    case 5: burning(); break;
    case 6:
        I(0x9b272e4u) = 1;
        look(0.0f, 3.0f, 0.0f, 0.0f, 5.0f, -85.0f);
        if (TICKS == 170) gc3(0x456d7b, 0x447400u, 5, 19, 0);
        if (TICKS == 171) step(27);
        break;
    case 27: now(); break;
    case 7: fairy_flies(); break;
    case 8:
        if (TICKS == 1) gc2(0x4571b8, 0x458790u, 1, 60);
        if (TICKS == 110) step(9);
        break;
    case 9: chase(); break;
    case 10: parting(); break;
    }
    if (I(0x9b272e4u) != 0) F(0x9e6dd7cu) = (float)-x87_fpatan((long double)F(0x9b27598u) - F(0x9b27580u), (long double)F(0x9b275a0u) - F(0x9b27588u));
    if (I(0x5807d0u) == 40000) {
        if (PRACTICE == 0) {
            gc3(0x4578ce, 0x458c70u, 0, 0, 0);
            gc0(0x4578d6, 0x46ea50u);
            FROM_BACK = 0;
            REACHED(s) = 1;
        } else if (ROUND == 1) warp_next(0x4578a1, 0x4578a7, 0x4578af);
        else if (I(0x9b273ecu) == 0) I(0x9b273ecu) = 1;
    }
    for (uint32_t i = 0; i != 3; i++) W(0x580c3cu + 4 * i) = W(0x58011cu + 4 * i);
}
