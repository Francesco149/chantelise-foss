/* shotspawn.c — src/shotspawn.h. Names: leads. */
#include "shotspawn.h"
#include "crt.h"
#include "gate.h"
#include "rng.h"
#include "x87.h"
#include <string.h>

#define I(a) (*(int32_t *)(uintptr_t)(a))
#define W(a) (*(uint32_t *)(uintptr_t)(a))
#define F(a) (*(float *)(uintptr_t)(a))
#define B(a) (*(uint8_t *)(uintptr_t)(a))
#define P(x) ((uint32_t)(uintptr_t)(x))
#define TURN F(0x9e6dd7cu)
#define PI 3.1415927410125732f
#define TWO_PI 6.2831854820251465f
#define STEP 0.3141592741012573f
/* a shot (276 bytes) */
#define X(p) F((p) + 0x58)
#define Y(p) F((p) + 0x5c)
#define Z(p) F((p) + 0x60)
#define VX(p) F((p) + 0x64)
#define VY(p) F((p) + 0x68)
#define VZ(p) F((p) + 0x6c)
#define PITCH(p) F((p) + 0x88)
#define YAW(p) F((p) + 0x8c)
#define ROLL(p) F((p) + 0x90)
#define RADIUS(p) F((p) + 0xa4)
#define POWER(p) F((p) + 0xb0)
#define SPAN(p) F((p) + 0xb4)
#define PARALYSIS(p) B((p) + 0xb8)
#define POISON(p) B((p) + 0xb9)
#define MORE(p) B((p) + 0xba)
#define SIZE(p) F((p) + 0xfc)
/* who throws it */
#define WAY(o) F((o) + 0x35c)
#define TARGET(o) I((o) + 0x358)

typedef struct gems { int32_t wind, earth, fire, water; } gems;  /* the stones mixed in, by colour; 0 = none */
typedef struct cast { uint32_t who, hand; int32_t from, n; } cast;   /* n: how many are out */

static int32_t some(uint32_t a) { return I(a) >= 1 ? I(a) : 0; }
static uint32_t aimed(const cast *c) { return TARGET(c->who) == -1 ? 0 : 0x57fd30u + 2848u * (uint32_t)TARGET(c->who); }
static void copied(uint32_t to, uint32_t from) { for (uint32_t i = 0; i != 12; i += 4) W(to + i) = W(from + i); }
static void rolled(uint32_t p) { ROLL(p) = (float)((long double)rand01() * TWO_PI); RADIUS(p) = 20.0f; }
static void sized(uint32_t p, float v) { SIZE(p) = v; POWER(p) = v; }

/* ahead of her, d away, from her hand's place (+0x208) */
static void ahead(uint32_t p, uint32_t o, uint32_t at)
{
    const long double a = -(long double)TURN;
    X(p) = (float)(x87_fsin(a) * 15.0f + F(o + at));
    Z(p) = (float)(x87_fcos(a) * 15.0f + F(o + at + 8));
}
/* the second and third beside the first */
static void beside(uint32_t p, int32_t n)
{
    const long double a = -(long double)TURN, x = x87_fcos(a) * 8.0f, z = x87_fsin(a) * 8.0f;
    if (n == 1) { X(p) = (float)(x + X(p)); Z(p) = (float)(z + Z(p)); }
    else if (n == 2) { X(p) = (float)(X(p) - x); Z(p) = (float)(Z(p) - z); }
}
/* the n-th of a fan: 0, +1, -1, +2, -2 … twentieths of a half turn */
static long double fanned(long double way, int32_t n)
{
    const long double off = (long double)((n + 1) / 2) * 0.05f * PI;
    return (n & 1) != 0 ? way + off : way - off;
}

static int32_t meteor(uint32_t p, const cast *c, const gems *g)
{
    const uint32_t o = c->who, e = aimed(c);
    Y(p) = (float)((long double)Y(p) + 2.0f);
    VX(p) = 0.0f; VY(p) = -0.3f; VZ(p) = 0.0f;
    if (e != 0) {
        copied(p + 0x58, e + 0x3ec);
        Y(p) = (float)((long double)F(e + 0x3f0) + 20.0f);
        if (W(0x9c5b01cu + 6968u * W(0x9b272dcu)) == 31) {   /* a low roof */
            const long double low = (long double)F(o + 0x98) + 15.0f;
            if (low < Y(p)) Y(p) = (float)low;
        }
    } else { ahead(p, o, 0x94); Y(p) = (float)((long double)F(o + 0x98) + 30.0f); }
    beside(p, c->n);
    if (c->n == 1) Y(p) = (float)((long double)Y(p) + 10.0f);
    else if (c->n == 2) Y(p) = (float)((long double)Y(p) + 20.0f);
    if (g->fire >= 1) sized(p, 1.5f); else SIZE(p) = 1.2f;
    if (g->water >= 1) PARALYSIS(p) = 2;
    if (g->wind >= 1) sized(p, 0.5f);
    ROLL(p) = (float)((long double)rand01() * TWO_PI);
    gc2(0x4417c9, 0x48115du, p + 0xbc, W(p + 0x90));
    RADIUS(p) = 0.0f;
    return g->wind >= 1 ? 3 : 1;
}
static int32_t pillar(uint32_t p, const cast *c, const gems *g)
{
    const uint32_t o = c->who, e = aimed(c);
    if (e != 0) {
        float hit[24];
        const long double under = (long double)F(e + 0x3f0) - 5.0f;
        copied(p + 0x58, e + 0x3ec);
        Y(p) = (float)under;
        if (gc4(0x4418a3, 0x42ebd0u, W(p + 0x58), W(p + 0x5c), W(p + 0x60), P(hit)) != 0) {
            Y(p) = hit[3];
            if (hit[3] < under) Y(p) = (float)under;
        }
    } else { ahead(p, o, 0x208); Y(p) = F(o + 0x20c); }
    beside(p, c->n);
    if (g->wind >= 1) { SIZE(p) = 0.5f; POWER(p) = 0.8f; }
    if (g->water >= 1) PARALYSIS(p) = 1;
    if (g->earth >= 1) SPAN(p) = 2.0f;
    RADIUS(p) = 0.0f;
    return g->wind >= 1 ? 2 * g->wind + 1 : 1;
}
static int32_t whirl(uint32_t p, const cast *c, const gems *g)
{
    const uint32_t o = c->who, e = aimed(c);
    if (e != 0) {
        float hit[24];
        copied(p + 0x58, e + 0x3ec);
        if (gc4(0x441a19, 0x42ebd0u, W(p + 0x58), W(p + 0x5c), W(p + 0x60), P(hit)) != 0) Y(p) = hit[3];
    } else { ahead(p, o, 0x208); Y(p) = F(o + 0x20c); }
    if (g->fire >= 1) POWER(p) = (float)((long double)g->fire * 1.5f + 1.0f);
    if (g->water >= 1) POISON(p) = 1;
    if (g->earth >= 1) SPAN(p) = 1.2f;
    RADIUS(p) = 0.0f;
    return 1;
}
static int32_t arrow(uint32_t p, const cast *c, const gems *g)
{
    const uint32_t o = c->who, e = aimed(c);
    long double way;
    Y(p) = (float)((long double)Y(p) + 2.0f);
    if (e != 0) {
        const long double dx = (long double)F(e + 0x3e0) - X(p), dz = (long double)F(e + 0x3e8) - Z(p);
        const float dy = (float)((long double)F(e + 0x3e4) - Y(p)), zz = (float)(dz * dz), xx = (float)(dx * dx);
        const long double far = x87_fsqrt((long double)dy * dy + xx + zz), flat = x87_fsqrt((long double)xx + zz);
        if (far > 0.0f) { VX(p) = (float)(dx * 0.5f / far); VY(p) = (float)((long double)dy * 0.5f / far); VZ(p) = (float)(dz * 0.5f / far); }
        way = x87_fpatan(dx, dz);
        if (flat > 0.0f) PITCH(p) = (float)x87_fpatan(dy, flat);
    } else {
        const float a = c->from == -1 ? WAY(o) : F(c->hand + 0x28);
        way = WAY(o);
        VX(p) = (float)(x87_fsin(a) * 0.5f); VY(p) = 0.0f; VZ(p) = (float)(x87_fcos(a) * 0.5f);
    }
    if (c->n > 0) {
        way = fanned(way, c->n);
        VX(p) = (float)(x87_fsin(way) * 0.5f); VZ(p) = (float)(x87_fcos(way) * 0.5f);
    }
    YAW(p) = (float)x87_fpatan(VX(p), VZ(p));
    rolled(p);
    if (g->wind >= 1) sized(p, 0.8f);
    if (g->fire >= 1) sized(p, (float)((long double)g->fire * 0.5f + 1.0f));
    if (g->earth >= 1) MORE(p) = (uint8_t)(g->earth << 1);
    return g->wind >= 1 ? 2 * g->wind + 1 : 1;
}
static int32_t blade(uint32_t p, const cast *c, const gems *g)
{
    const uint32_t o = c->who;
    long double way = WAY(o);
    if (c->from != -1) { way = F(c->hand + 0x28); copied(p + 0x58, c->hand + 4); }
    else {
        X(p) = (float)(x87_fsin(way) * 0.5f + F(o + 0x94));
        Y(p) = (float)((long double)F(o + 0x98) + 1.5f);
        Z(p) = (float)(x87_fcos(way) * 0.5f + F(o + 0x9c));
    }
    if (c->n == 1) way += STEP; else if (c->n == 2) way -= STEP;
    VX(p) = (float)(x87_fsin(way) * 0.4f); VY(p) = 0.0f; VZ(p) = (float)(x87_fcos(way) * 0.4f);
    I(p) = 5;
    if (g->wind >= 1) { SIZE(p) = 0.5f; POWER(p) = 0.8f; }
    if (g->fire >= 1) sized(p, (float)((long double)g->fire * 0.5f + 1.0f));
    if (g->earth >= 1) MORE(p) = (uint8_t)g->earth;
    I(p + 0x98) = c->n;
    return g->wind >= 1 ? 2 * g->wind + 1 : 1;
}
static int32_t dart(uint32_t p, const cast *c)
{
    const uint32_t o = c->who, e = aimed(c);
    const long double a = (long double)STEP - TURN;
    X(p) = (float)(x87_fcos(a) * 1.5f + F(o + 0x94));
    Y(p) = (float)((long double)F(o + 0x98) + 1.5f);
    Z(p) = (float)(F(o + 0x9c) - x87_fsin(a) * 1.5f);
    if (e != 0) {
        const long double dx = (long double)F(e + 0x3e0) - X(p), dzl = (long double)F(e + 0x3e8) - Z(p);
        const float dy = (float)((long double)F(e + 0x3e4) - Y(p)), dz = (float)dzl;
        const long double farl = x87_fsqrt(dzl * dz + (long double)dy * dy + dx * dx);
        const float far = (float)farl;
        if (farl > 0.0f) { VX(p) = (float)(dx * 0.7f / far); VY(p) = (float)((long double)dy * 0.7f / far); VZ(p) = (float)((long double)dz * 0.7f / far); }
    } else { VX(p) = (float)(x87_fsin(WAY(o)) * 0.7f); VY(p) = 0.0f; VZ(p) = (float)(x87_fcos(WAY(o)) * 0.7f); }
    rolled(p);
    return 1;
}
static int32_t circling(uint32_t p, const cast *c, const gems *g)
{
    const uint32_t o = c->who;
    const int32_t n = g->wind >= 1 ? g->wind + 1 : 1;
    X(p) = F(o + 0x208); Y(p) = (float)((long double)F(o + 0x20c) + 2.0f); Z(p) = F(o + 0x210);
    RADIUS(p) = 20.0f;
    if (g->wind >= 1) sized(p, 0.8f);
    if (g->fire >= 1) { SIZE(p) = (float)((long double)g->fire * 0.5f + 1.0f); POWER(p) = (float)((long double)g->fire + g->fire + 1.0f); }
    if (g->water >= 1) PARALYSIS(p) = 1;
    if (g->water >= 2) POISON(p) = 1;
    if (g->water >= 3) POISON(p) = 6;
    ROLL(p) = (float)((long double)TWO_PI / n * (c->n + 1));
    return n;
}
static int32_t thrice(uint32_t p, const cast *c, const gems *g)
{
    const uint32_t o = c->who, e = aimed(c);
    const float way = c->from == -1 ? WAY(o) : F(c->hand + 0x28), speed = g->earth >= 1 ? 3.0f : 1.5f;
    ROLL(p) = (float)((long double)c->n * 2.094395160675049f + 1.5707963705062866f);
    YAW(p) = way;
    PITCH(p) = (float)((long double)rand01() * 300.0f + 10.0f);
    F(p + 0x70) = (float)(((long double)rand01() + 0.5f) * 0.3141592741012573f);
    F(p + 0x74) = (float)((long double)rand01() * TWO_PI);
    if (c->from == -1) {
        X(p) = (float)(x87_fsin(WAY(o)) * 0.5f + F(o + 0x94));
        Y(p) = (float)((long double)F(o + 0x98) + 1.5f);
        Z(p) = (float)(x87_fcos(WAY(o)) * 0.5f + F(o + 0x9c));
    } else copied(p + 0x58, c->hand + 4);
    if (e != 0) {
        const long double dx = (long double)F(e + 0x3e0) - X(p), dzl = (long double)F(e + 0x3e8) - Z(p);
        const float dy = (float)((long double)F(e + 0x3e4) - Y(p)), dz = (float)dzl;
        const long double farl = x87_fsqrt(dzl * dz + (long double)dy * dy + dx * dx);
        const float far = (float)farl;
        if (farl > 0.0f) { VX(p) = (float)(dx * speed / far); VY(p) = (float)((long double)dy * speed / far); VZ(p) = (float)((long double)dz * speed / far); }
    } else { VX(p) = (float)(x87_fsin(way) * speed); VY(p) = 0.0f; VZ(p) = (float)(x87_fcos(way) * speed); }
    if (g->fire >= 1) { POWER(p) = (float)((long double)g->fire * 1.5f + 1.0f); SIZE(p) = (float)((long double)g->fire + 1.0f); }
    if (g->water >= 1) PARALYSIS(p) = 1;
    if (g->water >= 2) POISON(p) = 1;
    if (g->water >= 3) POISON(p) = 6;
    if (g->earth >= 1) SPAN(p) = 1.0f;
    I(p) = 19;
    I(p + 0x98) = c->n;
    return 3;
}
static int32_t straight(uint32_t p, const cast *c)
{
    const uint32_t o = c->who;
    const long double s = x87_fsin(WAY(o)), k = x87_fcos(WAY(o));
    VX(p) = (float)s; VY(p) = 0.0f; VZ(p) = (float)k;
    X(p) = (float)(s + s + F(o + 0x208)); Y(p) = (float)((long double)F(o + 0x20c) + 2.0f); Z(p) = (float)(k + k + F(o + 0x210));
    YAW(p) = WAY(o);
    rolled(p);
    return 1;
}
static int32_t ball(uint32_t p, int32_t kind, const cast *c, const gems *g)
{
    const uint32_t o = c->who, e = aimed(c);
    const float speed = kind == 12 ? 0.5f : kind == 18 ? 0.2f : 1.0f;
    long double way;
    int bent = 1;
    Y(p) = (float)((long double)Y(p) + 2.0f);
    if (e != 0) {
        const long double dx = (long double)F(e + 0x3e0) - X(p), dz = (long double)F(e + 0x3e8) - Z(p);
        const float dy = (float)((long double)F(e + 0x3e4) - Y(p));
        const long double far = x87_fsqrt(dz * dz + (long double)dy * dy + dx * dx);
        if (far > 0.0f) { VX(p) = (float)(dx * speed / far); VY(p) = (float)((long double)dy * speed / far); VZ(p) = (float)(dz * speed / far); }
        way = x87_fpatan(dx, dz);
        bent = c->n > 0;
    } else way = c->from == -1 ? WAY(o) : F(c->hand + 0x28);
    if (bent) {
        way = fanned(way, c->n);
        VX(p) = (float)(x87_fsin(way) * speed);
        VY(p) = (float)((long double)speed * -0.1f);
        VZ(p) = (float)(x87_fcos(way) * speed);
    }
    if (g->wind >= 1) sized(p, 0.8f);
    if (g->fire >= 1) { POWER(p) = (float)((long double)g->fire * 1.5f + 1.0f); SIZE(p) = (float)((long double)g->fire + 1.0f); }
    const uint8_t k = kind == 12 ? 2 : 1;
    if (g->water >= 1) PARALYSIS(p) = k;
    if (g->water >= 2) POISON(p) = k;
    if (g->water >= 3) POISON(p) = (uint8_t)(2 * k);
    if (g->earth >= 1) MORE(p) = (uint8_t)(kind == 18 ? g->earth : g->earth << 1);
    rolled(p);
    return g->wind >= 1 ? 2 * g->wind + 1 : 1;
}

/* how many of this kind there are to be; 0: no such kind (retail then fills every free place) */
static int32_t shaped(uint32_t p, int32_t kind, const cast *c, const gems *g)
{
    switch (kind) {
    case 23: return meteor(p, c, g);
    case 27: case 28: return 1;
    case 62: case 63: case 65: case 66: case 67: case 68: case 69: YAW(p) = WAY(c->who); return 1;
    case 35: return pillar(p, c, g);
    case 24: return whirl(p, c, g);
    case 11: return arrow(p, c, g);
    case 5: return blade(p, c, g);
    case 44: return dart(p, c);
    case 1: case 12: case 18: return ball(p, kind, c, g);
    case 8: return circling(p, c, g);
    case 19: return thrice(p, c, g);
    case 2: case 3: case 4: case 22: case 25: return straight(p, c);
    default: return 0;
    }
}

/* FUN_00441450 */
void shot_spawn(uint32_t o, int32_t kind, int32_t from)
{
    static const uint8_t k_clear[] = { 0x04, 0x94, 0x88, 0x8c, 0x90, 0x64, 0x68, 0x6c };
    cast c = { o, from == -1 ? o + 0x3dc : o + 988u * (uint32_t)(from + 1), from, 0 };
    for (uint32_t i = 0; i != 512; i++) {
        const uint32_t p = 0x9cb0008u + 276u * i;
        if (I(p) != 0) continue;
        for (uint32_t k = 0; k != sizeof k_clear; k++) I(p + k_clear[k]) = 0;
        W(p + 0x10) = o; I(p) = kind;
        if (from == -1) { copied(p + 0x58, o + 0x94); Y(p) = (float)((long double)F(o + 0x98) - 0.5f); }
        else copied(p + 0x58, c.hand + 4);
        memcpy((void *)(uintptr_t)(p + 0xbc), (const void *)(uintptr_t)(o + 0x2e8), 64);
        RADIUS(p) = 0.0f; I(p + 0x104) = 0; I(p + 0x98) = 0;
        SIZE(p) = 1.0f; I(p + 0x9c) = -1; I(p + 12) = from;
        W(p + 0x10c) = gc0(0x441579, 0x441440u);
        POWER(p) = 1.0f; SPAN(p) = 1.0f;
        PARALYSIS(p) = 0; POISON(p) = 0;
        const gems g = { some(o + 0x26c), some(o + 0x270), some(o + 0x274), some(o + 0x278) };
        const int32_t n = shaped(p, kind, &c, &g);
        if (n != 0 && ++c.n == n) return;
    }
}

/* FUN_0046fb50 */
void lasting_start(int32_t kind)
{
    for (int32_t i = 0; i != 10; i++) {
        const uint32_t p = 0x9c48f64u + 988u * (uint32_t)i;
        if (I(p) != -1) continue;
        I(p + 0x44) = i;
        crt_rand();                                  /* drawn and dropped */
        static const uint8_t k_clear[] = { 0x2c, 0x28, 0x4c, 0x50, 0x54, 0x10, 0x14, 0x18 };
        for (uint32_t k = 0; k != sizeof k_clear; k++) I(p + k_clear[k]) = 0;
        I(p) = kind;
        I(0x9e887a0u)++;
        return;
    }
}
