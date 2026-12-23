/* ailord.c — src/ailord.h. Names: leads. */
#include "ailord.h"
#include "ai.h"
#include "crt.h"
#include "gate.h"
#include "rng.h"
#include "x87.h"

#define P(x) ((uint32_t)(uintptr_t)(x))
#define G(a) (*(float *)(uintptr_t)(a))
#define GI(a) (*(int32_t *)(uintptr_t)(a))
#define GW(a) (*(uint32_t *)(uintptr_t)(a))
#define E(o) (*(float *)(void *)(e + (o)))
#define I(o) (*(int32_t *)(void *)(e + (o)))
#define W(o) (*(uint32_t *)(void *)(e + (o)))
#define HER_X G(0x9c48d90u)
#define HER_Z G(0x9c48d98u)
#define HER_HELD GI(0x9c48f58u)                      /* > 0: she is held fast */
#define KIND GW(0x9c5b01cu + 6968u * GW(0x9b272dcu))
#define YAW E(0x41c)
#define STATE I(0xa18)
#define T I(0xa1c)
#define N I(0xa20)
#define HELD I(0xa34)                                /* the stone it holds: 1 green 2 yellow 3 red 4 blue */
#define RAGE I(0xa90)                                /* 0 .. 2 by the life left */
typedef long double ld;

static uint32_t bits(ld v) { float f = (float)v; uint32_t u; __builtin_memcpy(&u, &f, 4); return u; }
static void shoot(uint32_t site, uint8_t *e, uint32_t pattern) { gc3(site, 0x4426c0u, P(e), pattern, 1); }
static void sound(uint32_t site, uint32_t id) { gc1(site, 0x47b710u, id); }
static void puff(uint32_t site, uint32_t x, uint32_t y, uint32_t z, uint32_t kind, uint32_t size)
{
    const uint32_t a[7] = { 0, x, y, z, kind, size, 1 };
    gcn(site, 0x443b50u, 7, a);
}
static ld turned(uint32_t site, uint8_t *e, float want, uint32_t step)
{
    const uint32_t a[3] = { W(0x41c), bits(want), step };
    return g_gate.callf(site, 0x46c890u, 3, a);
}
static void push(uint8_t *e, ld yaw, float k)
{
    E(0x3f8) = (float)(x87_fsin(yaw) * k + E(0x3f8));
    E(0x400) = (float)(x87_fcos(yaw) * k + E(0x400));
}
static void still(uint8_t *e) { E(0x3f8) = 0.0f; E(0x400) = 0.0f; }
static void rest(uint8_t *e) { T = 0; N = 0; STATE = 0; }
/* the place it makes for: so far before her */
static void make_for(uint8_t *e, float to_her, float off)
{
    E(0xa60) = (float)(HER_X - x87_fsin(to_her) * off);
    E(0xa68) = (float)(HER_Z - x87_fcos(to_her) * off);
}

/* ab8: struck down, up again with a burst */
static void falls(uint8_t *e)
{
    model_clip(e, 15);
    if (++T == 10) {
        shoot(0x41fba5, e, 28);
        puff(0x41fbc8, W(0x3ec), W(0x3f0), W(0x3f4), 66, 0x3fb33333u);
        puff(0x41fbeb, W(0x3ec), W(0x3f0), W(0x3f4), 67, 0x3f800000u);
        gc4(0x41fbfe, 0x446a90u, 30, 4, 4, 0x3f800000u);
        sound(0x41fc08, 0x16d);
        gc1(0x41fc0f, 0x458e40u, 32);
    }
    if (T >= 39) { T = 0; I(0xab8) = 0; I(0xa60) = 0; I(0xa68) = 0; }
}
/* 10: it wakes */
static void wakes(uint8_t *e)
{
    model_clip(e, T >= 200 ? 0 : 13);
    if (++T == 45) {
        sound(0x41fc83, 0x212);
        gc1(0x41fc8a, 0x458e40u, 32);
        puff(0x41fcc2, W(0x3ec), bits((ld)E(0x3f0) + 8.0f), bits((ld)E(0x3f4) - 4.0f), 68, 0x3e4ccccdu);
    }
    if (T == 295) { T = 0; N = 0; I(0xa24) = 30; STATE = 0; }
}
/* 0: strolls; then what next */
static void strolls(uint8_t *e, float to_her)
{
    model_clip(e, 1);
    if (++I(0xa24) > 30) { I(0xad0) = 1; shoot(0x420975, e, 34); }
    if (T == 0) {
        const float a = (float)((ld)rand01() * 6.2831854820251465f);
        const ld r = (ld)rand01() * 10.0f + 20.0f;
        E(0xa60) = (float)(x87_fsin(a) * r);
        E(0xa68) = (float)(x87_fcos(a) * r);
    }
    T++;
    if (HER_HELD > 100) { rest(e); STATE = 1; make_for(e, to_her, 6.0f); return; }
    ld dx = (ld)E(0xa60) - E(0x3ec), dz = (ld)E(0xa68) - E(0x3f4);
    const ld square = dz * dz + dx * dx;
    float off = 0.01f;
    if (square > 0.0f) off = (float)x87_fsqrt(square);
    else dz = 0.01f;
    const float speed = (float)((ld)RAGE * 0.025f + 0.07f);
    const ld yaw = turned(0x420a92, e, (float)x87_fpatan(dx, dz), 0x3d80adfdu);
    YAW = (float)yaw;
    push(e, yaw, speed);
    if (off < 16.0f || T > 180) N |= 1;
    if (T > 60) N |= 2;
    if (N != 3) return;

    T = 0;
    crt_rand();
    I(0xa14) = -1;                                   /* the nearest stone that lies about, not closer than 4 */
    float best = 1000.0f;
    for (int32_t i = 0; i != GI(0x57fd08u); i++) {
        const uint32_t q = 0x9cd2830u + 128u * (uint32_t)i;
        if (GW(q) >= 4) continue;
        const ld x = (ld)G(q - 0x28) - E(0x3ec), z = (ld)G(q - 0x20) - E(0x3f4);
        ld d = z * z + x * x;
        if (d > 0.0f) d = x87_fsqrt(d);
        if (d > 4.0f && d < best) { best = (float)d; I(0xa14) = i; }
    }
    if (I(0xa14) != -1 && HELD == 0 && (uint32_t)crt_rand() % 3u != 0) { STATE = 3; N = 0; return; }
    if (HELD != 0 && (crt_rand() & 1) == 0) { STATE = 4; return; }
    if ((crt_rand() & 3) != 0) { T = 0; N = 0; STATE = 1; I(0xa24) = 0; make_for(e, to_her, 3.0f); }
    else if ((crt_rand() & 3) != 0) { STATE = 2; I(0xa14) = (int32_t)((uint32_t)crt_rand() % 7u); }
}
/* 1: goes up to her and strikes: once, twice, or (she casts) thrice with a burst */
static void strikes(uint8_t *e, float to_her)
{
    I(0xad0) = 1;
    if (T == 0) {
        const ld dx = (ld)E(0xa60) - E(0x3ec), dz = (ld)E(0xa68) - E(0x3f4);
        N++;
        ld d = dz * dz + dx * dx;
        if (d != 0.0f) d = x87_fsqrt(d);
        const float off = (float)d;
        if (d > 10.0f) make_for(e, to_her, HER_HELD > 0 ? 6.0f : 3.0f);
        const ld yaw = turned(0x42019f, e, (float)x87_fpatan(dx, dz), 0x3d80adfdu);
        YAW = (float)yaw;
        push(e, yaw, 0.1f);
        if (!(off < 4.0f) && N <= 120) return;
        T++;
        if (HER_HELD > 0) { still(e); N = 2; model_clip(e, 17); return; }
        const int twice = RAGE != 0 && (RAGE == 1 || (crt_rand() & 1) == 0);
        N = twice;
        model_clip(e, twice ? 3 : 2);
        return;
    }
    if (T < 20) YAW = (float)turned(0x4202a5, e, to_her, 0x3e20d97cu);
    T++;
    if (N == 0) {
        if (T == 20) sound(0x4202d6, 0x217);
        if (T == 25) shoot(0x4202eb, e, 17);
        if (T == 60) rest(e);
    } else if (N == 1) {
        if (T == 20) sound(0x420313, 0x217);
        if (T == 51) sound(0x420329, 0x217);
        if (T == 25) shoot(0x42033e, e, 17);
        if (T == 56) shoot(0x420353, e, 17);
        if (T == 99) rest(e);
    } else {
        if (T == 20) sound(0x420377, 0x217);
        if (T == 51) sound(0x42038d, 0x217);
        if (T == 95) sound(0x4203a3, 0x217);
        if (T == 25) shoot(0x4203b8, e, 17);
        if (T == 56) shoot(0x4203cd, e, 17);
        if (T == 100) {
            shoot(0x4203e6, e, 17);
            sound(0x4203f0, 0x16d);
            puff(0x420438, bits(x87_fsin(YAW) * 8.0f + E(0x3ec)), W(0x3f0), bits(x87_fcos(YAW) * 8.0f + E(0x3f4)), 66, 0x3fb33333u);
            puff(0x420480, bits(x87_fsin(YAW) * 8.0f + E(0x3ec)), W(0x3f0), bits(x87_fcos(YAW) * 8.0f + E(0x3f4)), 67, 0x3f800000u);
            gc4(0x420490, 0x446a90u, 10, 4, 4, 0x3f800000u);
            gc1(0x420497, 0x458e40u, 30);
        }
        if (T == 149) rest(e);
    }
}
/* 2: walks out of the room at one of seven places, comes in at another */
static void goes_out(uint8_t *e)
{
    const uint32_t places = 0x4df88cu, p = places + 8 * W(0xa14);   /* x, z */
    I(0xad0) = 1;
    I(0x9c4) = 1;
    const float dx = (float)((ld)G(p) - E(0x3ec));
    const ld z = (ld)G(p + 4) - E(0x3f4);
    const float dz = (float)z;
    ld d = z * dz + (ld)dx * dx;
    if (d > 0.0f) {
        d = x87_fsqrt(d);
        if (d > 0.0f) {
            const float off = (float)d;
            if (d < 65.0f) {
                if (++T == 20) sound(0x420553, 0x15a);
                model_clip(e, T > 29 ? 9 : 8);
            } else model_clip(e, 1);
            d = off;
        }
    }
    if (d < 2.0f) {
        rest(e);
        const uint32_t to = places + 8 * (((uint32_t)crt_rand() % 6u + W(0xa14) + 1) % 7u);
        W(0x3ec) = GW(to); W(0x3f4) = GW(to + 4);
        still(e);
        YAW = (float)x87_fpatan(-(ld)E(0x3ec), -(ld)E(0x3f4));
        return;
    }
    push(e, YAW, 0.2f);
    YAW = (float)turned(0x42064f, e, (float)x87_fpatan(dx, dz), 0x3e20d97cu);
}
/* a stone in hand: what it will look for next, and a cast now or a leap first */
static void has_stone(uint8_t *e, float far)
{
    if (HELD == 0) { rest(e); return; }
    const int32_t had = I(0xa38);
    I(0xa88) = had == 1 ? 2 : had == 2 ? 3 : had == 3 ? 0 : had == 4 ? 1 : -1;
    if (!(far < 20.0f) && far < 35.0f) STATE = 4;
    else { STATE = 5; model_clip(e, 4); }
    T = 0;
    N = 0;
}
/* 3: goes for the stone and picks it up; -> 1: on its way */
static int picks_up(uint8_t *e, float far)
{
    const uint32_t q = 0x9cd2808u + (W(0xa14) << 7);
    I(0xad0) = 1;
    if (T == 0) {
        if (++N >= 180 || GW(q + 0x28) >= 4) { has_stone(e, far); return 0; }
        const ld dx = (ld)G(q) - (x87_fsin(YAW) * 2.8f + E(0x3ec));
        ld dz = (ld)G(q + 8) - (x87_fcos(YAW) * 2.8f + E(0x3f4));
        const ld square = dz * dz + dx * dx;
        float off = 0.01f;
        if (square > 0.0f) off = (float)x87_fsqrt(square);
        else dz = 0.01f;
        const ld yaw = turned(0x420736, e, (float)x87_fpatan(dx, dz), 0x3dc104fbu);
        YAW = (float)yaw;
        if (++I(0xa84) > 10) I(0xa84) = 10;
        push(e, yaw, 0.1f);
        if (!(off > 2.8f)) { T++; model_clip(e, 14); }
        return 1;
    }
    if (++T == 48) { sound(0x4207d7, 0x21a); HELD = I(0xa38); }
    if (T == 38) {
        const uint32_t kind = GW(q + 0x28);
        I(0xa38) = kind < 4 ? (int32_t)kind + 1 : 0;
        if (I(0xa38) != 0 && GI(0x9c48ee0u) >= 0 && 0x57fd30u + 2848u * GW(0x9c48ee0u) == P(e)) gc0(0x420863, 0x4015f0u);
        GW(q + 0x28) = ~0u;
    }
    if (T == 120) has_stone(e, far);
    return 0;
}
/* 4: the spell of the stone it holds */
static void casts(uint8_t *e, float to_her)
{
    I(0xad0) = 1;
    if (T == 0) model_clip(e, HELD == 2 || HELD == 3 ? 12 : 13);
    if (++T < 15) YAW = (float)turned(0x41fe95, e, to_her, 0x3e20d97cu);
    if (HELD == 2 && T == 49) {
        if (RAGE == 2) for (int32_t i = -1; i != 2; i++) {
            const float was = YAW;
            YAW = (float)((ld)i * 1.5707963705062866f + was);
            shoot(0x41fef9, e, 31);
            sound(0x41ff03, 0x151);
            YAW = was;
        } else { shoot(0x41ff2a, e, 31); sound(0x41ff34, 0x151); }
    }
    if (HELD == 3) {
        if (RAGE == 0 ? T == 39 : RAGE == 1 && (T == 29 || T == 49)) { shoot(0x41ff5d, e, 1); sound(0x41ff67, 0x219); }
        else if (RAGE != 0 && RAGE != 1 && (T == 19 || T == 29 || T == 39)) { shoot(0x41ff97, e, 1); sound(0x41ffa1, 0x219); }
    }
    if (HELD == 1 && T == 40) sound(0x41ffc7, 0x218);
    const int32_t n = RAGE == 0 ? 50 : 100, i = T - 40;
    if (i >= 0 && i < n) {                           /* a stream, swung from side to side */
        const float was = YAW;
        YAW = (float)(x87_fsin((ld)i * 7.853981971740723f / n) * 1.256637096405029f + was);
        if (HELD == 1) shoot(0x420041, e, 29);
        else if (HELD == 4) { shoot(0x420055, e, 30); if ((i & 3) == 0) sound(0x420067, 0x14a); }
        YAW = was;
    }
    if (T != (HELD == 2 || HELD == 3 ? 60 : 209)) return;
    HELD = 0;
    rest(e);
}
/* 5: a leap to 20 .. 34 from her */
static void leaps(uint8_t *e, float to_her, float far)
{
    I(0xad0) = 1;
    I(0x9bc) = 1;
    if (++T == 1) still(e);
    else if (T == 8) {
        E(0xa70) = to_her;
        const ld r = (ld)((uint32_t)crt_rand() % 15u) + 20.0f;
        const float dz = (float)(HER_Z - x87_fcos(E(0xa70)) * r - E(0x3f4));
        E(0x3f8) = (float)((HER_X - x87_fsin(E(0xa70)) * r - E(0x3ec)) * 0.0416666679084301f);
        E(0x400) = (float)((ld)dz * 0.0416666679084301f);
    }
    YAW = (float)turned(0x41fdd3, e, E(0xa70), 0x3e20d97cu);
    if (T != 32) return;
    T = 0;
    STATE = far < 10.0f ? 1 : 4;
    still(e);
}

/* FUN_0041faa0 */
void ai_41faa0(uint8_t *e)
{
    const ld dx = (ld)HER_X - E(0x3ec);
    ld dz = (ld)HER_Z - E(0x3f4);
    const ld square = dz * dz + dx * dx;
    float far = 0.01f;
    if (square != 0.0f) far = (float)x87_fsqrt(square);
    else dz = 0.01f;
    const float to_her = (float)x87_fpatan(dx, dz);
    int going = 0;
    I(0x9c0) = 1;
    I(0x9c4) = 0;
    if (I(0x438) > 0) I(0x438)--;
    RAGE = (ld)E(0x42c) * 0.33f > E(0x428) ? 2 : (ld)E(0x42c) * 0.66f > E(0x428) ? 1 : 0;
    I(0xad0) = 0;
    if (I(0xab8) != 0) falls(e);
    else if (STATE == 10) wakes(e);
    else {
        I(0x9bc) = 0;
        switch (STATE) {
        case 0: strolls(e, to_her); break;
        case 1: strikes(e, to_her); break;
        case 2: goes_out(e); break;
        case 3: going = picks_up(e, far); break;
        case 4: casts(e, to_her); break;
        case 5: leaps(e, to_her, far); break;
        default: break;
        }
    }
    if (E(0x3f0) < 0.0f) E(0x3f0) = 0.0f;
    const uint32_t s = W(0x2c);
    if (I(0x30 + 4 * s) == 1 && (W(0x50 + 4 * s) == 0x41200000u || W(0x50 + 4 * s) == 0x41f00000u)) {   /* walking: a foot comes down */
        sound(0x420cd0, 0x168);
        const ld side = E(0x50 + 4 * W(0x2c)) == 30.0f ? (ld)YAW - 1.5707963705062866f : (ld)YAW + 1.5707963705062866f;
        const float fx = (float)(x87_fsin(side) * 3.0f), fz = (float)(x87_fcos(side) * 3.0f);
        for (int n = 0; n != 5; n++) {
            const uint32_t z = bits(((ld)rand01() - 0.5f) * 3.0f + fz + E(0x3f4));
            puff(0x420d8a, bits(((ld)rand01() - 0.5f) * 3.0f + fx + E(0x3ec)), 0x3f000000u, z, 43, 0x3ecccccdu);
        }
    }
    if (!going && --I(0xa84) < 0) I(0xa84) = 0;
}
/* FUN_0041fa20 */
void drisby_struck(uint8_t *e)
{
    if (I(0xad0) != 0) return;
    I(0x438) += 30;
    if (I(0x438) > 70) {
        I(0xab8) = 1;
        I(0x438) = 0;
        model_clip(e, 16);
        I(0x430) = 120;
        return;
    }
    model_clip(e, I(0x30 + 4 * I(0x2c)) == 10 ? 11 : 10);
    I(0x430) = 29;
}
/* FUN_004015f0 */
void stone_taken(void)
{
    if (KIND == 47 && ++GI(0x539c18u) == 1) gc2(0x401628, 0x46ec70u, 247, 180);
}
/* FUN_00429e10 */
int32_t found_note(uint32_t map, uint32_t n)
{
    const int32_t i = GI(0x5dfc98u);
    GW(0x5ddc98u + 8 * (uint32_t)i) = map;
    GW(0x5ddc9cu + 8 * (uint32_t)i) = n;
    return GI(0x5dfc98u) = i + 1;
}
/* FUN_00429e40 */
int32_t found_is(uint32_t map, uint32_t n)
{
    for (uint32_t p = 0x5ddc98u; p != 0x5dfc98u; p += 8) {
        if (GW(p) == map && GW(p + 4) == n) return 1;
        if (GW(p) == ~0u) return 0;
    }
    return 0;
}
/* FUN_00446ba0 */
void kind_38_float_hit(void)
{
    if (KIND == 38) gc0(0x446bbe, 0x446dd0u);        /* a tail jump */
}
