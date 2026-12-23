/* meadow.c — src/meadow.h. Names: leads. */
#include "meadow.h"
#include "crt.h"
#include "gate.h"
#include "pacer.h"
#include "rng.h"
#include "x87.h"

#define I(a) (*(int32_t *)(uintptr_t)(a))
#define W(a) (*(uint32_t *)(uintptr_t)(a))
#define F(a) (*(float *)(uintptr_t)(a))
#define B(a) (*(uint8_t *)(uintptr_t)(a))
#define P(x) ((uint32_t)(uintptr_t)(x))
#define HER_X F(0x9c48d90u)
#define HER_Y F(0x9c48d94u)
#define HER_Z F(0x9c48d98u)
#define TURN F(0x9e6dd7cu)
#define PART I(0x9dbe64cu)
#define LINE I(0x9dbe650u)
#define TICKS I(0x9dbe654u)
#define ENDING I(0x9dbe658u)                         /* > 0: Aira turns up, then the event */
#define LEAVING I(0x9dbe65cu)
#define WAITS I(0x9dbe660u)
#define WAITS_FOR I(0x9dbe664u)
#define ACTORS I(0x9dbe668u)                         /* how many there are to be */
#define GEMS I(0x9dbe66cu)
#define AIRA W(0x9dbe674u)
#define STAGE I(0x9b272a8u)
#define HELD I(0x9b272a4u)                           /* she may not act yet */
#define SCRIPT_PAD I(0x9b273a4u)                     /* the buttons a script holds her pad to; -1: the player's */
#define UNTIL(n) I(0x5291c8u + 12 * (uint32_t)(n))   /* what a line waits for: ticks, 100: half a second, -1: the player */
#define SOUND(n) I(0x5291ccu + 12 * (uint32_t)(n))
#define TEXT(n) W(0x5291d0u + 12 * (uint32_t)(n))
#define LAST(part) I(0x5293fcu + 4 * (uint32_t)(part))

static uint32_t bits(long double v) { float f = (float)v; uint32_t u; __builtin_memcpy(&u, &f, 4); return u; }

static int32_t about(void)
{
    int32_t n = 0;
    for (uint32_t e = 0x580150u; e != 0x5d9150u; e += 2848) if (I(e + 4) != 0 && I(e) != 32 && I(e) != 60) n++;
    return n;
}
/* no farther than 28 from (40, -95) */
static void fenced(float *x, float *z)
{
    const long double dx = 40.0f - (long double)*x, dzl = -95.0f - (long double)*z;
    const float dz = (float)dzl;
    const long double farl = x87_fsqrt(dzl * dz + dx * dx);
    const float far = (float)farl;
    if (!(farl > 28.0f)) return;
    *x = (float)(40.0f - dx * 28.0f / far);
    *z = (float)(-95.0f - (long double)dz * 28.0f / far);
}

/* FUN_0044bd90 */
void meadow_stock(void)
{
    for (int32_t n = ACTORS - about(); n > 0; n--) {
        const long double a = ((long double)rand01() - 0.5f) * 1.5707963705062866f + TURN;
        const uint32_t z = bits(x87_fcos(a) * 10.0f + HER_Z), x = bits(HER_X - x87_fsin(a) * 10.0f);
        const uint32_t e = gc4(0x44be12, 0x41de00u, x, W(0x9c48d94u), z, 11);
        if (e == 0) continue;
        rand01();                                    /* drawn and dropped */
        I(e + 0xa14) = crt_rand() & 63;
    }
    int32_t gems = 0;
    for (uint32_t p = 0x9c48dc4u; p != 0x9c48ddcu; p += 4) gems += I(p) != -1;
    for (int32_t i = 0; i != I(0x57fd08u); i++) gems += I(0x9cd2830u + 128u * (uint32_t)i) != -1;
    if (I(0x9c48e0cu) != 0 || GEMS - gems <= 0) return;
    const long double a = ((long double)rand01() - 0.5f) * 1.5707963705062866f + TURN;
    const uint32_t y = W(0x9c48d94u);
    float x = (float)(HER_X - x87_fsin(a) * 10.0f), z = (float)(x87_fcos(a) * 10.0f + HER_Z);
    fenced(&x, &z);
    const uint32_t v[7] = { 0x9c48b88u, bits(x), y, bits(z), 2, 1, 0 };
    gcn(0x44bf51, 0x446880u, 7, v);
}

static void shown(uint32_t site, int row, int32_t v)
{
    char b[256];
    gc3(site, 0x4c238fu, P(b), 0x529130u, (uint32_t)v);   /* "SC:%4d" */
    dbg_text_put(20, row, b);
}
/* the last of them beaten: Aira walks up, and the event starts */
static void ending(void)
{
    if (++ENDING == 10) {
        const long double a = -(long double)TURN;
        const uint32_t x = bits(x87_fsin(a) * 4.0f + HER_X), y = bits((long double)HER_Y + 1.0f), z = bits(x87_fcos(a) * 4.0f + HER_Z);
        AIRA = gc4(0x44b93e, 0x41de00u, x, y, z, 60);
        const uint32_t e = AIRA;
        I(e + 0xa90) = 2;
        F(e + 0x41c) = (float)(3.1415927410125732f - (long double)TURN);
        const long double dx = (long double)F(e + 0x3ec) - HER_X, dz = (long double)F(e + 0x3f4) - HER_Z;
        F(e + 0x41c) = (float)x87_fpatan(-dx, -dz);  /* face to face */
        F(0x9c48ee4u) = (float)x87_fpatan(dx, dz);
    }
    if (ENDING == 60) gc3(0x44b9b5, 0x447400u, 1, 2, 0);
    if (ENDING == 61) {
        ENDING = 0; LEAVING = 1;
        gc2(0x44b9da, 0x458680u, 0, 60);
    }
}
static void leaving(int32_t left)
{
    if (LEAVING == 1) {
        if (left != 0) return;
        LEAVING = 2;
        gc2(0x44ba12, 0x458680u, 0, 60);
    }
    if (LEAVING != 2 || gc0(0x44ba28, 0x458830u) == 0) return;
    const uint32_t e = AIRA;
    LEAVING = 0;
    if (e != 0) { I(e + 0x424) = 0; AIRA = 0; }
    if (I(0x9b272b0u) != 0) {                        /* only practising: to the world map */
        gc0(0x44ba58, 0x461640u);
        I(0x9b27284u) = 8;
        gc0(0x44ba67, 0x458b10u);
        gc2(0x44ba6f, 0x458790u, 0, 17);
        return;
    }
    if (++STAGE == 2) {
        const uint32_t v[7] = { 0, 0x41800000u, 0xc0733333u, 0xc3450000u, 48, 0x3de147aeu, 1 };   /* the light at the way out */
        I(0x9b27398u) = 900;
        gcn(0x44baae, 0x443b50u, 7, v);
    }
    TICKS = 0;
    PART++;
    gc2(0x44bacc, 0x458790u, 0, 60);
}
/* may the next line come? (and may she act meanwhile) */
static int due(void)
{
    const int32_t t = TICKS;
    HELD = 0;
    if (WAITS != 0) {
        if (t >= WAITS_FOR) { WAITS = 0; SCRIPT_PAD = 0; HELD = 1; return 1; }
        if (SCRIPT_PAD == 0) HELD = 1;
        return 0;
    }
    const int32_t until = UNTIL(LINE);
    if (until == -1) {
        if (t >= 30) SCRIPT_PAD = -1; else { SCRIPT_PAD = 0; HELD = 1; }
        return 0;
    }
    SCRIPT_PAD = 0;
    HELD = 1;
    return until == 100 ? t == 50 : t >= 30 && (B(0x9e6d7fcu) & 0xf0) != 0;
}
static void next_line(void)
{
    if (LINE < LAST(PART)) {
        gc4(0x44bbbf, 0x407070u, 0x43ce0000u, 0x42e00000u, 0, TEXT(LINE));   /* (412, 112) */
        if (SOUND(LINE) != -1) gc1(0x44bbdc, 0x47b710u, (uint32_t)SOUND(LINE));
        TICKS = 0;
        switch (++LINE) {
        case 9: case 12: ACTORS = 2; break;
        case 21: case 46: ACTORS = 5; break;
        case 22: case 47: ACTORS = 0; break;
        case 27: GEMS = 1; break;
        case 34: GEMS = 2; break;
        }
    } else if (STAGE == 0 && LINE == 23 && I(0x9b272b0u) == 0 && I(0x9b2741cu) == 1) {
        gc1(0x44bc80, 0x407140u, 1);
        ENDING = 1;
    } else if (LINE == (STAGE == 0 ? 23 : 47)) {
        gc1(0x44bc96, 0x407140u, 1);
        LEAVING = 1;
    }
}

/* FUN_0044b7c0 */
void meadow_tick(void)
{
    struct { float x, y; int32_t depth, pad; } at;
    shown(0x44b7da, 10, PART);
    shown(0x44b7fd, 11, LINE);
    shown(0x44b827, 12, LAST(PART));
    shown(0x44b857, 13, UNTIL(LINE));
    shown(0x44b87b, 14, TICKS);
    const int32_t left = about();
    TICKS++;
    HELD = 0;
    if (ENDING > 0) { if (left == 0) ending(); }
    else if (LEAVING > 0) leaving(left);
    else if (STAGE < 2) {
        if (due()) next_line();
        gc0(0x44bca4, 0x44bd90u);
    }
    gc4(0x44bccb, 0x478c80u, W(0x9c48c1cu), bits((long double)F(0x9c48c20u) + 1.5f), W(0x9c48c24u), P(&at));   /* the bubble at Aira */
    gc2(0x44bcee, 0x407770u, bits((long double)at.x + 48.0f), bits((long double)at.y - 64.0f));
    gc1(0x44bcf8, 0x407750u, 0x3ecccccdu);
    if (STAGE < 2) fenced(&HER_X, &HER_Z);
}
