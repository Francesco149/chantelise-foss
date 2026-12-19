/* ruins.c — src/ruins.h. Names: leads. */
#include "ruins.h"
#include "crt.h"
#include "gate.h"

#define I(a) (*(int32_t *)(uintptr_t)(a))
#define W(a) (*(uint32_t *)(uintptr_t)(a))
#define F(a) (*(float *)(uintptr_t)(a))
#define B(a) (*(uint8_t *)(uintptr_t)(a))
#define HER_Z F(0x9c48d98u)
#define SLOT (0x9c3c368u + 17068u * W(0x9b272acu))
#define MAP W(0x9b272dcu)
#define KIND W(0x9c5b01cu + 6968u * MAP)
#define PRACTICE I(0x9b272b0u)
#define ROUND I(0x9b272bcu)                          /* practice: the next room is drawn */
#define TICKS I(0x9b27398u)
#define CLEARED I(0x9dbe614u)
#define LEAVING I(0x9dbe638u)
#define FROM_BACK I(0x9dbe610u)                      /* 1: she comes in by the far door */
#define REACHED(s) B((s) + 0x3a70 + KIND)
#define BEATEN(s) B((s) + 0x3ad4 + KIND)
#define DOOR(at) (0x9ce3728u + 668u * W(at))         /* its x, +0x264: shut 0, open 1 */

static int32_t left(void)
{
    int32_t n = 0;
    for (uint32_t e = 0x580154u; e != 0x5d9154u; e += 2848) n += I(e) != 0;
    return n;
}
static void cleared(void)
{
    if (CLEARED != 0) return;
    CLEARED = 1;
    I(0x9b27404u) = 120; I(0x9b27408u) = 0;
}
/* practice: the next room drawn, or the round over */
static void on_in_practice(uint32_t s1, uint32_t s2, uint32_t s3)
{
    if (I(0x9b272b8u) == 1) {
        ROUND++;
        const uint32_t next = gc0(s1, 0x477510u);
        gc3(s2, 0x458c70u, next, 0, 0);
        gc0(s3, 0x46ea50u);
        FROM_BACK = 0;
    } else if (I(0x9b273ecu) == 0) I(0x9b273ecu) = 1;
}
static void on(uint32_t s1, uint32_t s2, uint32_t s)
{
    gc3(s1, 0x458c70u, MAP + 1, 0, 0);
    gc0(s2, 0x46ea50u);
    FROM_BACK = 0;
    REACHED(s) = 1;
}

/* FUN_00449b80 */
void ruin_hall_tick(void)
{
    const uint32_t s = SLOT;
    if (++TICKS >= 60 && left() == 0) {
        if (I(0x9dbe644u) == 0) {
            I(0x9dbe644u) = 1;
            const uint32_t e = gc0(0x449bef, 0x41b8b0u);
            if (e != 0) {                            /* something to find, in the middle */
                I(e + 0x424) = 1;
                I(e + 0xa14) = crt_rand() & 63;
                I(e + 0x420) = 12;
                for (uint32_t at = e + 0x3ec; at != e + 0x434; at += 0x24) { F(at) = 4.0f; F(at + 4) = 0.0f; F(at + 8) = -55.0f; }
                I(e + 0xaa4) = 0;
                W(e + 0x41c) = 0x40490fdbu;          /* half a turn */
                F(e + 0x42c) = (float)I(0x524eb0u); F(e + 0x428) = (float)I(0x524eb0u);
            }
            cleared();
        } else gc0(0x449c8a, 0x446dd0u);
        if (PRACTICE == 0) BEATEN(s) = 1;
    }
    if (HER_Z > 128.0f) {
        if (CLEARED == 0) HER_Z = 128.0f;
        else if (PRACTICE != 0) on_in_practice(0x449d05, 0x449d0b, 0x449d13);
        else on(0x449d42, 0x449d4a, s);
        return;
    }
    if (LEAVING != 0) {
        I(0x9b273a4u) = 0;
        if (gc0(0x449d89, 0x458830u) == 0) return;
        gc0(0x449d92, 0x461640u);
        I(0x9b27284u) = 8;
        gc0(0x449da1, 0x458b10u);
        gc2(0x449da9, 0x458790u, 0, 17);
    } else if (PRACTICE != 0) { if (HER_Z < -102.0f) HER_Z = -102.0f; }
    else if (HER_Z < -112.0f) {
        LEAVING = 1;
        gc2(0x449df5, 0x458680u, 0, 17);
    }
}

/* FUN_0044a010 */
void ruin_gate_tick(void)
{
    const uint32_t s = SLOT;
    if (TICKS == 1 && left() == 0) {                 /* beaten before: both stand open */
        const uint32_t a = DOOR(0x9dbe63cu), b = DOOR(0x9dbe640u);
        I(a + 0x264) = 1; F(a) = 13.0f;
        I(b + 0x264) = 1; F(b) = -13.0f;
    }
    if (++TICKS < 30) return;
    const uint32_t a = DOOR(0x9dbe63cu), b = DOOR(0x9dbe640u);
    if (HER_Z > 85.0f) {
        if (I(a + 0x264) != 1) HER_Z = 85.0f;
        else if (PRACTICE != 0) on_in_practice(0x44a130, 0x44a136, 0x44a13e);
        else on(0x44a16c, 0x44a174, s);
    }
    if (left() == 0) {
        cleared();
        if (PRACTICE == 0) BEATEN(s) = 1;
    }
    if (CLEARED != 0) {
        if (I(a + 0x264) == 0) {
            I(a + 0x264) = 1;
            gc4(0x44a241, 0x446a90u, 120, 4, 4, 0x3f800000u);
            gc1(0x44a24b, 0x47b710u, 0x171);
        }
        if (I(b + 0x264) == 0) I(b + 0x264) = 1;
    }
    if (!(HER_Z < -140.0f)) return;
    if (PRACTICE != 0) { HER_Z = -140.0f; return; }
    gc3(0x44a29e, 0x458c70u, MAP - 1, 0, 0);
    gc0(0x44a2a6, 0x46ea50u);
    FROM_BACK = 1;
}
