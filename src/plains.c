/* plains.c — src/plains.h. Names: leads. */
#include "plains.h"
#include "gate.h"
#include "pacer.h"
#include "x87.h"

#define I(a) (*(int32_t *)(uintptr_t)(a))
#define W(a) (*(uint32_t *)(uintptr_t)(a))
#define F(a) (*(float *)(uintptr_t)(a))
#define B(a) (*(uint8_t *)(uintptr_t)(a))
#define P(x) ((uint32_t)(uintptr_t)(x))
#define HER_X F(0x9c48d90u)
#define HER_Z F(0x9c48d98u)
#define SLOT (0x9c3c368u + 17068u * W(0x9b272acu))
#define MAP W(0x9b272dcu)
#define OPENING I(0x9b2741cu)                        /* 1: a new game's first visit */
#define PRACTICE I(0x9b272b0u)
#define TICKS I(0x9b27398u)
#define SCRIPT_PAD I(0x9b273a4u)                     /* the buttons a script holds her pad to; -1: the player's */
#define STAGE I(0x9b272a8u)
#define CLEARED I(0x9dbe614u)
#define LEAVING I(0x9dbe638u)
#define MET(s) B((s) + 0x37ed)                       /* the fisherman: what he has told so far */
#define MET2(s) B((s) + 0x37ee)
#define MET3(s) B((s) + 0x37ef)
#define GIFT(s) B((s) + 0x37f0)

static void event(uint32_t site, uint32_t n) { gc3(site, 0x447400u, 7, n, 0); }
static void told(uint32_t s)
{
    const uint8_t met = MET(s);
    if (met == 0) { MET(s) = 1; event(0x4495fb, 6); GIFT(s) = 1; }
    else if (met == 1 && MET2(s) == 0) { MET2(s) = 1; event(0x44962a, 7); }
    else if (MET2(s) == 1 && MET3(s) == 0) { MET3(s) = 1; event(0x44962a, 8); }
    else { gc0(0x449657, 0x40b0a0u); gc1(0x44965d, 0x458bc0u, 0); }
    SCRIPT_PAD = 0;
}
static void fisherman(uint32_t s)
{
    if (TICKS == 1 && B(s + 0x37ec) == 1) gc4(0x449529, 0x41de00u, 0x42ca0000u, 0xc024fdf4u, 0xc2ec0000u, 32);
    if (GIFT(s) == 1) {
        GIFT(s) = 0;
        gc1(0x449542, 0x40b080u, 72);
        gc1(0x449549, 0x46e700u, 72);
    }
    if (I(0x9c48ed0u) != 0) return;
    for (uint32_t e = 0x57fd30u; e != 0x5d8d30u; e += 2848) {
        if (I(e + 0x424) == 0) continue;
        const long double nx = (long double)HER_X - F(e + 0x3ec), nz = (long double)HER_Z - F(e + 0x3f4);
        if (!(x87_fsqrt(nz * nz + nx * nx) < 5.0f)) continue;
        if ((B(W(0x9c48eb0u) + 4) & 0x10) == 0 || I(e + 0x420) != 32) continue;
        const long double dx = (long double)F(e + 0x3ec) - HER_X, dz = (long double)F(e + 0x3f4) - HER_Z;
        SCRIPT_PAD = 0;
        F(e + 0x41c) = (float)x87_fpatan(-dx, -dz);  /* face to face */
        F(0x9c48ee4u) = (float)x87_fpatan(dx, dz);
        told(s);
    }
}

/* a new game's first 15 seconds: the camera comes down to her */
static void opening(void)
{
    SCRIPT_PAD = 0;
    if (TICKS == 1) {
        I(0x9b27284u) = 10;
        gc0(0x4496b3, 0x4678b0u);
        gc0(0x4496b8, 0x458b10u);
        gc2(0x4496c0, 0x458790u, 0, 17);
    }
    if (TICKS < 720) {
        const long double n = 3 * (900 - TICKS), off = n * 0.02f;
        const float z = (float)(off + HER_Z);
        F(0x9b2759cu) = 3.0f; F(0x9b27584u) = 3.0f;
        I(0x9b272e4u) = 1;
        F(0x9b27598u) = (float)(n * 0.03f + HER_X);
        F(0x9b275a0u) = z;
        F(0x9b27580u) = (float)(off + HER_X);
        F(0x9b27588u) = (float)((long double)z + 70.0f);
    } else I(0x9b272e4u) = 0;
    if (TICKS == 600) gc2(0x44975d, 0x458680u, 1, 120);
    if (TICKS == 800) gc2(0x449774, 0x458790u, 1, 120);
    if (TICKS == 900) gc3(0x44978f, 0x447400u, 1, 1, 0);
}

static void shown(uint32_t site, int row, int32_t v)
{
    char b[256];
    gc3(site, 0x4c238fu, P(b), 0x529130u, (uint32_t)v);   /* "SC:%4d" */
    dbg_text_put(40, row, b);
}
/* nobody left: the way is open */
static void counted(void)
{
    int32_t slimes = 0, others = 0;
    if (TICKS < 960) return;
    for (uint32_t e = 0x57fd30u; e != 0x5d8d30u; e += 2848) {
        if (I(e + 0x424) == 0 || I(e + 0x420) == 32) continue;
        if (I(e + 0x420) == 12) slimes++; else others++;
    }
    if (STAGE != -1 && STAGE != 2) return;
    if (others == 0 && CLEARED == 0) { I(0x9b27404u) = 120; I(0x9b27408u) = 0; CLEARED = 1; }
    if (slimes == 0) gc0(0x44986d, 0x446dd0u);
}
static void ways_out(uint32_t s)
{
    if (HER_X > -74.0f && HER_X < -46.0f && HER_Z > 195.0f) {
        if (CLEARED == 0) HER_Z = 195.0f;
        else if (PRACTICE != 0) { if (I(0x9b273ecu) == 0) I(0x9b273ecu) = 1; }
        else if (OPENING == 1) {
            B(s + 0x3a70 + W(0x9c5b01cu + 6968u * MAP)) = 1;
            gc3(0x44995d, 0x458c70u, MAP - 1, 0, 1);
            gc0(0x449965, 0x437690u);
        } else { LEAVING = 1; gc2(0x449975, 0x458680u, 0, 17); }
    }
    if (HER_X > 0.0f && HER_X < 26.0f && HER_Z < -195.0f) {
        if (PRACTICE == 0 && OPENING != 1) { LEAVING = 1; gc2(0x4499cf, 0x458680u, 0, 17); }
        else HER_Z = -195.0f;
    }
}

/* FUN_004494b0 */
void plains_tick(void)
{
    const uint32_t s = SLOT;
    SCRIPT_PAD = -1;
    I(0x9e88798u) = 0;
    TICKS++;
    if (OPENING == 0) fisherman(s);
    if (OPENING == 1 && TICKS <= 900) { opening(); return; }
    gc0(0x4497a2, 0x44b7c0u);
    I(0x9e88798u) = 1;
    shown(0x4497be, 7, TICKS);
    shown(0x4497e2, 8, STAGE);
    counted();
    if (LEAVING != 0) {
        SCRIPT_PAD = 0;
        if (gc0(0x449880, 0x458830u) == 0) return;
        gc0(0x44988d, 0x461640u);
        I(0x9b27284u) = 8;
        gc0(0x44989c, 0x458b10u);
        gc2(0x4498a4, 0x458790u, 0, 17);
        return;
    }
    ways_out(s);
}
