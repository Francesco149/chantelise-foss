/* caverns.c — src/caverns.h. Names: leads. */
#include "caverns.h"
#include "gate.h"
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
#define LEAVING I(0x9dbe714u)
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
static void outside(const out *o, float edge)
{
    if (!(HER_Z < edge)) return;
    if (LEAVING != 0) {
        I(0x9b273a4u) = 0;
        if (gc0(o->done, 0x458830u) == 0) return;
        gc0(o->unload, 0x461640u);
        I(0x9b27284u) = 8;
        gc0(o->load, 0x458b10u);
        gc2(o->open, 0x458790u, 0, 17);
    } else if (PRACTICE != 0) HER_Z = edge;
    else { LEAVING = 1; gc2(o->close, 0x458680u, 0, 17); }
}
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
