/* shottick.c — src/shottick.h. Names: leads. */
#include "shottick.h"
#include "crt.h"
#include "gate.h"
#include "rng.h"
#include "x87.h"

#define B(a) (*(uint8_t *)(uintptr_t)(a))
#define I(a) (*(int32_t *)(uintptr_t)(a))
#define W(a) (*(uint32_t *)(uintptr_t)(a))
#define F(a) (*(float *)(uintptr_t)(a))
#define P(x) ((uint32_t)(uintptr_t)(x))
#define HER_X F(0x9c48d90u)
#define HER_Y F(0x9c48d94u)
#define HER_Z F(0x9c48d98u)
/* a shot's record, 276 bytes */
#define KIND I(p)
#define SIDE I(p + 4)
#define ITEM W(p + 0x10)
#define OWNER W(p + 0x14)
#define X F(p + 0x58)
#define Y F(p + 0x5c)
#define Z F(p + 0x60)
#define VX F(p + 0x64)
#define VY F(p + 0x68)
#define VZ F(p + 0x6c)
#define TX F(p + 0x70)
#define TY F(p + 0x74)
#define TZ F(p + 0x78)
#define TURN F(p + 0x8c)
#define SPIN F(p + 0x90)
#define T I(p + 0x94)
#define STEP I(p + 0x98)
#define RADIUS F(p + 0xa4)
#define ARM W(p + 0xac)
#define SPAN F(p + 0xb4)
#define MORE (*(int8_t *)(uintptr_t)(p + 0xba))      /* how many it can still pass through */
#define SIZE F(p + 0xfc)
#define ID W(p + 0x10c)
#define ACTOR(i) (0x57fd30u + 2848u * (uint32_t)(i))

typedef long double ld;
enum { FREE, WALLS, GONE };                          /* after its step: past walls; stopped by them; over at once */

static uint32_t bits(ld v) { float f = (float)v; uint32_t u; __builtin_memcpy(&u, &f, 4); return u; }
static int32_t ftol(ld v) { return (int32_t)(int64_t)v; }
static void se(uint32_t site, uint32_t id) { gc1(site, 0x47b710u, id); }
static void puff_at(uint32_t site, uint32_t of, uint32_t x, uint32_t y, uint32_t z, uint32_t kind, uint32_t size, uint32_t n)
{
    const uint32_t a[7] = { of, x, y, z, kind, size, n };
    gcn(site, 0x443b50u, 7, a);
}
#define PUFF(site, kind, size, n) puff_at(site, 0, W(p + 0x58), W(p + 0x5c), W(p + 0x60), kind, size, n)
#define PUFF_Y(site, y, kind, size, n) puff_at(site, 0, W(p + 0x58), y, W(p + 0x60), kind, size, n)
#define SIZED(k) bits((ld)SIZE * (k))
static void shake(uint32_t site, uint32_t a, uint32_t b, uint32_t c, uint32_t d) { gc4(site, 0x446a90u, a, b, c, d); }
static void thud(uint32_t sound, uint32_t image, uint32_t shaken, uint32_t id) { se(sound, id); gc1(image, 0x458e40u, 32); shake(shaken, 40, 16, 16, 0x3f800000u); }
static int32_t hit(uint32_t site, uint32_t p) { return gc1(site, 0x438480u, p) != 0; }
static void hits(uint32_t site, uint32_t p, int32_t n) { while (n-- != 0 && hit(site, p)) {} }   /* as long as there is something to meet */
static void new_id(uint32_t site, uint32_t p) { ID = gc0(site, 0x441440u); }
static int32_t ground(uint32_t site, uint32_t p, float *y)   /* 1: there is ground; its height */
{
    float g[32];
    if (gc4(site, 0x42ebd0u, W(p + 0x58), W(p + 0x5c), W(p + 0x60), P(g)) != 1) return 0;
    *y = g[3];
    return 1;
}
static void ends(uint32_t p, int32_t at) { if (T == at) KIND = 0; }
static void stopped(uint32_t p) { VX = 0.0f; VY = 0.0f; VZ = 0.0f; }
static void moved(uint32_t p) { X = (float)((ld)X + VX); Y = (float)((ld)Y + VY); Z = (float)((ld)Z + VZ); }
static void from_owner(uint32_t p, float far_, float high)   /* before whoever throws it */
{
    const uint32_t o = OWNER;
    X = (float)(x87_fsin(F(o + 0x41c)) * far_ + F(o + 0x3ec));
    Y = (float)((ld)F(o + 0x3f0) + high);
    Z = (float)(x87_fcos(F(o + 0x41c)) * far_ + F(o + 0x3f4));
}
static void from_her(uint32_t p, float a, float far_, float high)
{
    const uint32_t h = ITEM;
    X = (float)(x87_fsin(a) * far_ + F(h + 0x208));
    Y = (float)((ld)F(h + 0x20c) + high);
    Z = (float)(x87_fcos(a) * far_ + F(h + 0x210));
}
static void at_owner(uint32_t p) { __builtin_memcpy((void *)(uintptr_t)(p + 0x58), (const void *)(uintptr_t)(OWNER + 0x3ec), 12); }
static ld speed2(uint32_t p) { return (ld)VZ * VZ + (ld)VY * VY + (ld)VX * VX; }
static void scaled(uint32_t p, float to, ld by) { VX = (float)((ld)VX * to / by); VY = (float)((ld)VY * to / by); VZ = (float)((ld)VZ * to / by); }
static void scaled_flat(uint32_t p, float to, ld by) { VX = (float)((ld)VX * to / by); VZ = (float)((ld)VZ * to / by); }
static void flash_rings(uint32_t p, uint32_t s2, uint32_t s3, uint32_t y)   /* two rings above the first */
{
    PUFF_Y(s2, y, 81, W(p + 0xfc), 2);
    PUFF_Y(s3, y, 81, W(p + 0xfc), 2);
}

/* 0xa, 0x13, 0x2b: a beam: tried at twenty places along its way */
static int32_t beam(uint32_t p)
{
    const int32_t k = KIND;
    const uint32_t o = OWNER;
    int32_t from = 45, to = 60;
    if (k == 0x13) {
        const int32_t who = I(p + 12);
        const uint32_t h = ITEM, q = who == -1 ? h + 0x90 : h + 988u * (uint32_t)(who + 1);
        const float face = who == -1 ? F(h + 0x35c) : F(q + 0x28);
        X = (float)(x87_fsin(face) * 0.5f + F(q + 4));
        Y = (float)((ld)F(q + 8) + 1.5f);
        Z = (float)(x87_fcos(face) * 0.5f + F(q + 12));
        if (T == 1) PUFF(0x43b148, 74, 0x3dcccccdu, (uint32_t)who);
    } else if (k == 0x2b) {
        const uint32_t j = o + 12 * ARM;
        W(p + 0x58) = W(j + 0x6c4); Y = (float)((ld)F(j + 0x6c8) - 1.0f); W(p + 0x60) = W(j + 0x6cc);
        if (I(o + 0xa4c + 4 * ARM) != 0) return GONE;
        const ld a = (ld)(ARM == 1 ? 1.5707963705062866f : -1.5707963705062866f) + F(o + 0x41c);
        W(p + 0x68) = 0xbe99999au;
        VX = (float)(x87_fsin(a) * 2.5f); VZ = (float)(x87_fcos(a) * 2.5f);
    } else if (I(o + 0x420) == 0x56) {
        const ld s = x87_fsin(F(o + 0x41c)), c = x87_fcos(F(o + 0x41c));
        W(p + 0x68) = 0xbdcccccdu;
        VX = (float)(s + s); VZ = (float)(c + c);
        X = (float)((ld)VX + VX + F(o + 0x3ec)); Y = (float)((ld)F(o + 0x3f0) + 0.6000000238418579f); Z = (float)((ld)VZ + VZ + F(o + 0x3f4));
        PUFF(0x43b272, 4, 0x3f000000u, 1);
    } else {
        const ld s = x87_fsin(F(o + 0x41c)), c = x87_fcos(F(o + 0x41c));
        __builtin_memcpy((void *)(uintptr_t)(p + 0x58), (const void *)(uintptr_t)(o + 0x6f4), 12);
        W(p + 0x68) = 0xbe99999au;
        VX = (float)(s + s); VZ = (float)(c + c);
    }
    RADIUS = 1.0f;
    if (k == 0x13) { from = 5; to = ftol((ld)SPAN * 15.0f); }
    else if (k == 0x2b) { from = 5; to = 180; }
    if (STEP == 0 && T >= from && T < to) {
        ld x = 0.0f;
        for (int32_t i = 0; i != 20; i++) {
            if (k == 0x2b) {
                const ld dx = (ld)HER_X - X;
                ld dz = (ld)HER_Z - Z;
                const float dy = (float)((ld)HER_Y - Y);
                if (dx == 0.0f && dz == 0.0f) dz = 0.009999999776482582f;
                if (x87_fsqrt(dz * dz + dx * dx) - RADIUS < 2.0f && dy > 0.0f) I(0x9dbe6c4u + 4 * ARM) = 1;
                if (hit(0x43b3bc, p)) I(0x9dbe6bcu + 4 * ARM) = 1;
            } else hit(0x43b3d8, p);
            x = (ld)X + VX;
            X = (float)x; Y = (float)((ld)Y + VY); Z = (float)((ld)Z + VZ);
        }
        X = (float)(x - (ld)VX * 20.0f); Y = (float)((ld)Y - (ld)VY * 20.0f); Z = (float)((ld)Z - (ld)VZ * 20.0f);
    }
    if (k == 0x13) { if ((ld)SPAN * 48.0f == (ld)T) KIND = 0; }
    else if (k == 0x2b) { if (T == 205) { I(0x9dbe6ccu + 4 * ARM) = 1; KIND = 0; } }
    else ends(p, 75);
    return WALLS;
}
static int32_t thread(uint32_t p)                    /* 0x32: from a bone to a point */
{
    const uint32_t j = OWNER + 12 * W(p + 0x9c);
    __builtin_memcpy((void *)(uintptr_t)(p + 0x58), (const void *)(uintptr_t)(j + 0x6d0), 12);
    VX = (float)(((ld)F(p + 0x7c) - X) * 0.06666667014360428f);
    VY = (float)(((ld)F(p + 0x80) - Y) * 0.06666667014360428f);
    VZ = (float)(((ld)F(p + 0x84) - Z) * 0.06666667014360428f);
    W(p + 0xa4) = 0xbf000000u;
    if (STEP == 0 && T >= 90 && T < 120) {
        ld x = 0.0f;
        for (int32_t i = 0; i != 20; i++) {
            hit(0x43b526, p);
            x = (ld)X + VX;
            X = (float)x; Y = (float)((ld)Y + VY); Z = (float)((ld)Z + VZ);
        }
        X = (float)(x - (ld)VX * 20.0f); Y = (float)((ld)Y - (ld)VY * 20.0f); Z = (float)((ld)Z - (ld)VZ * 20.0f);
    }
    ends(p, 150);
    return FREE;
}
static int32_t circling(uint32_t p)                  /* 8 */
{
    ld c = (ld)SPIN + 0.10000000149011612f;
    RADIUS = 3.0f;
    SPIN = (float)c;
    while (c < -3.1415927410125732f) { c = (ld)SPIN + 6.2831854820251465f; SPIN = (float)c; }
    c = SPIN;
    while (c > 3.1415927410125732f) { c = (ld)SPIN - 6.2831854820251465f; SPIN = (float)c; }
    from_her(p, SPIN, 4.0f, 2.0f);
    if (SIDE == 0) for (int32_t i = 0; i != 5 && hit(0x43b6d2, p); i++) if (++STEP == 5) KIND = 0;
    if (T % 15 == 0) new_id(0x43b711, p);
    ends(p, 6000);
    return WALLS;
}
static int32_t whirl(uint32_t p, uint32_t i)         /* 0x18: the great whirlwind: draws the small ones in */
{
    (void)i;
    if (T == 1) {
        PUFF(0x43ba74, 61, 0x3f800000u, (uint32_t)ftol((ld)SPAN * 100.0f));
        if (T == 1) se(0x43ba8b, 0x22e);
    }
    if (T == 260) se(0x43baa4, 0x22d);
    if (T < 300) PUFF(0x43baca, 89, 0x3e4ccccdu, 1);
    if (T > 60 && T < 250)
        for (uint32_t j = 0; j != 128; j++) {
            const uint32_t e = ACTOR(j);
            if (I(e + 0x424) == 0 || I(e + 0xaa4) > 0 || I(0x5249f8u + 100u * W(e + 0x420)) != 0) continue;
            const float dx = (float)((ld)X - F(e + 0x3ec));
            ld dz = (ld)Z - F(e + 0x3f4);
            if (dx == 0.0f && dz == 0.0f) dz = 0.009999999776482582f;
            const ld d = x87_fsqrt(dz * dz + (ld)dx * dx);
            if (!(d < 30.0f)) continue;
            F(e + 0x404) = (float)((ld)dx * 0.019999999552965164f / d + F(e + 0x404));
            F(e + 0x40c) = (float)(dz * 0.019999999552965164f / d + F(e + 0x40c));
        }
    if ((ld)SPAN * 300.0f > (ld)T) {
        if ((T & 7) == 1) PUFF_Y(0x43bc0c, bits((ld)rand01() * 3.0f + Y), 62, 0x3f19999au, 1);
        if (T > 60 && (T & 7) == 1) shake(0x43bc31, 2, 4, 4, 0x3f000000u);
    }
    RADIUS = 10.0f;
    if (T > 60 && (ld)SPAN * 300.0f > (ld)T) {
        if (T % 5 == 4) hit(0x43bc7b, p);
        if (T % 30 == 29) new_id(0x43bc96, p);
    }
    if ((ld)SPAN * 1200.0f == (ld)T) KIND = 0;
    return FREE;
}
static int32_t pillar(uint32_t p)                    /* 0x23: grows upwards */
{
    RADIUS = (float)((ld)SIZE * 4.0f);
    if (T == 1) shake(0x43bcfb, 10, 16, 16, 0x3f800000u);
    if (T > 10 && (ld)SPAN * 90.0f > (ld)T) {
        if (T % 3 == 1) {
            const int32_t n = T / 8 + 1 > 5 ? 5 : T / 8 + 1;
            for (int32_t i = 0; i != n; i++) {
                const float up = (float)((ld)i * 3.0f);
                Y = (float)((ld)i * 3.0f + Y);
                hit(0x43bd75, p);
                Y = (float)((ld)Y - up);
            }
        }
        if (T % 10 == 0) new_id(0x43bda2, p);
    }
    if (T < ftol((ld)SPAN * 136.0f - 32.0f)) PUFF(0x43bdee, 78, SIZED(0.5f), 1);
    if (!((ld)SPAN * 136.0f > (ld)T)) KIND = 0;
    return FREE;
}

typedef struct wall { float nx, ny, nz, w; uint32_t mesh, part, pad[26]; } wall;        /* what the wall ray gives */
static int32_t ray(uint32_t site, float x, float y, float z, float vx, float vy, float vz, float *at, wall *w)
{
    const uint32_t a[8] = { bits(x), bits(y), bits(z), bits(vx), bits(vy), bits(vz), P(at), P(w) };
    return gcn(site, 0x42f110u, 8, a) != 0;
}
static int32_t boulder(uint32_t p)                   /* 0x26: it rolls down the hall */
{
    float g[16], at;
    for (int32_t i = 0; i != 9; i++) {               /* round it, then ahead */
        const ld a = (ld)i * 0.7853981852531433f;
        const float x = X, z = Z, low = (float)((ld)Y - 2.200000047683716f);
        float wx = (float)(x87_fsin(a) * SIZE * 3.5f), wz = (float)(x87_fcos(a) * SIZE * 3.5f);
        wall w;
        w.mesh = 0; w.part = 0;
        if (i == 8) {
            const ld l2 = (ld)VZ * VZ + (ld)VX * VX;
            if (l2 != 0.0f) {
                const ld l = x87_fsqrt(l2), far_ = (ld)SIZE * 3.5f;
                wx = (float)(far_ * VX / l); wz = (float)(far_ * VZ / l);
            }
        }
        at = 0.0f;
        if (!ray(0x43beff, x, low, z, wx, 0.0f, wz, &at, &w)) continue;
        const ld in = 1.0f - (ld)at;
        X = (float)((ld)X - (ld)wx * in);
        Z = (float)((ld)Z - (ld)wz * in);
        const ld n2 = (ld)w.nz * w.nz + (ld)w.nx * w.nx;
        if (n2 == 0.0f) continue;
        const ld l = x87_fsqrt(n2);
        w.nx = (float)((ld)w.nx / l); w.nz = (float)((ld)w.nz / l);
        VX = (float)((ld)w.nx * 0.053999997675418854f + VX);
        VZ = (float)((ld)VZ - (ld)w.nz * 0.053999997675418854f);                        /* retail: away in x, towards in z */
    }
    VY = (float)((ld)VY - 0.019999999552965164f);
    if (gc4(0x43bfb4, 0x42ebd0u, W(p + 0x58), W(p + 0x5c), W(p + 0x60), p + 0x18) == 1) {
        const ld on = (ld)SIZE * 2.5f + F(p + 0x24);
        if (on < Y) STEP++;
        else {
            Y = (float)on;
            if (STEP > 16) {
                const ld dx = (ld)X - HER_X;
                ld dz = (ld)Z - HER_Z;
                if (dx == 0.0f && dz == 0.0f) dz = 0.009999999776482582f;
                if (x87_fsqrt(dz * dz + dx * dx) < 50.0f) se(0x43c048, 0x168);
            }
            STEP = 0;
            if (T % 4 == 0) {
                const uint32_t z = bits(((ld)rand01() - 0.5f) * 5.0f + Z), y = bits((ld)F(p + 0x24) + 0.5f);
                puff_at(0x43c0b1, 0, bits(((ld)rand01() - 0.5f) * 5.0f + X), y, z, 43, 0x3e99999au, 1);
            }
            W(p + 0x68) = (uint32_t)crt_rand() % 17u == 0 ? 0x3e8f5c29u : 0;
        }
    }
    const float l2 = (float)((ld)VZ * VZ + (ld)VX * VX);
    if (l2 != 0.0f) scaled_flat(p, 0.35999998450279236f, x87_fsqrt(l2));
    RADIUS = (float)((ld)SIZE * 1.5f);
    hit(0x43c148, p);
    if (l2 > 0.0f) {
        const ld l = x87_fsqrt(l2);
        float axis[3], m[16], r[16];
        axis[1] = 0.0f;
        W(p + 0x88) = 0;
        TURN = (float)x87_fpatan(-(ld)VX, VZ);
        axis[0] = (float)((ld)VZ / l); axis[2] = (float)((ld)VX / l);
        gc3(0x43c1b8, 0x48129cu, P(m), P(axis), bits(l * 0.800000011920929f / SIZE));   /* D3DXMatrixRotationAxis */
        gc3(0x43c1d4, 0x4806e0u, P(r), p + 0xbc, P(m));
        __builtin_memcpy((void *)(uintptr_t)(p + 0xbc), r, 64);
    }
    (void)g;
    const ld dx = (ld)X - 0.7300000190734863f, dz = (ld)Z - -19.31999969482422f;
    if (dz * dz + dx * dx < 64.0f) KIND = 0;
    if ((ld)HER_Y - 10.0f > Y) KIND = 0;
    return FREE;
}
static int32_t meteor(uint32_t p)                    /* 0x17 */
{
    float g;
    RADIUS = (float)((ld)SIZE * 3.0f);
    hit(0x43c251, p);
    F(p + 0x88) = (float)((ld)F(p + 0x88) + 0.03999999910593033f);
    TURN = (float)((ld)TURN + 0.03999999910593033f);
    if (STEP == 0) {
        if (T & 1) PUFF(0x43c2b7, 83, SIZED(0.10000000149011612f), 1);
        if (T == 1) se(0x43c2d3, 0x22c);
        if (ground(0x43c2ef, p, &g) && (ld)g + 1.0f > Y) {
            Y = g; STEP = 1; VY = 0.0f;
            thud(0x43c332, 0x43c339, 0x43c349, 0x227);
            PUFF(0x43c365, 15, W(p + 0xfc), 1);
            PUFF(0x43c38e, 54, SIZED(0.800000011920929f), 64);
            PUFF(0x43c3b6, 42, SIZED(0.4000000059604645f), 1);
            PUFF(0x43c3de, 82, SIZED(0.699999988079071f), 1);
            PUFF_Y(0x43c3ff, bits(g), 81, W(p + 0xfc), 2);
            flash_rings(p, 0x43c42c, 0x43c459, bits((ld)g + 2.0f));
            RADIUS = (float)((ld)SIZE * 8.0f);
            hits(0x43c476, p, 30);
        }
    } else {
        if (++STEP > 20) Y = (float)((ld)Y - 0.10000000149011612f);
        if (STEP == 10) KIND = 0;
    }
    ends(p, 200);
    return FREE;
}
static int32_t small_meteor(uint32_t p)              /* 0x3a */
{
    if (STEP == 0) {
        int32_t down = 0;
        float g;
        if (T & 1) PUFF(0x43c504, 83, SIZED(0.10000000149011612f), 1);
        if (T == 1) se(0x43c520, 0x22c);
        if (ground(0x43c53c, p, &g) && (ld)g + 1.0f > Y) {
            Y = g; STEP = 1; VY = 0.0f;
            down = 1;
            RADIUS = 3.0f;
            hit(0x43c57f, p);
        }
        RADIUS = 0.5f;
        if (hit(0x43c592, p) || down) {
            thud(0x43c5ab, 0x43c5b2, 0x43c5c2, 0x293);
            PUFF(0x43c5ea, 82, SIZED(0.699999988079071f), 1);
            PUFF(0x43c607, 81, W(p + 0xfc), 2);
            flash_rings(p, 0x43c630, 0x43c659, bits((ld)Y + 2.0f));
            KIND = 0;
        }
    }
    ends(p, 120);
    return FREE;
}
static int32_t sweep(uint32_t p)                     /* 0x49, 0x4a: a long turning beam, tried along its length */
{
    if (T > 100) TURN = (float)(KIND == 0x49 ? (ld)TURN - 0.009999999776482582f : (ld)TURN + 0.019999999552965164f);
    RADIUS = 0.10000000149011612f;
    for (int32_t i = 0; i != 40; i++) {
        const float x = (float)(x87_fsin(TURN) * i * 1.5f + X);
        const ld z = (ld)Z - x87_fcos(TURN) * i * 1.5f;
        const int32_t t = T - 2 * i;
        if (t <= 0) continue;
        int32_t bright = t * 32 > 155 ? 155 : t * 32;
        if (t > 200) bright += (100 - t) * 8;
        if (bright < 120) continue;
        const uint32_t x0 = W(p + 0x58), y0 = W(p + 0x5c), z0 = W(p + 0x60);
        Z = (float)z; X = x;
        hit(0x43c746, p);
        W(p + 0x58) = x0; W(p + 0x5c) = y0; W(p + 0x60) = z0;
    }
    ends(p, 440);
    return WALLS;
}
static void after_her(uint32_t p, float high)        /* it bends towards her */
{
    VZ = (float)(((ld)HER_Z + TZ - Z) * 0.004999999888241291f + VZ);
    VX = (float)(((ld)HER_X + TX - X) * 0.004749999847263098f + (ld)VX * 0.949999988079071f);
    if (KIND == 0x36) VY = (float)(((ld)TY - Y) * 0.004749999847263098f + (ld)VY * 0.949999988079071f);
    else if (KIND == 0x28) VY = (float)(((ld)high + TY - Y) * 0.004749999847263098f + (ld)VY * 0.949999988079071f);
    VZ = (float)((ld)VZ * 0.949999988079071f);
}
static int32_t mine_layer(uint32_t p)                /* 0x3b: what its owner throws comes from here */
{
    const uint32_t o = OWNER, x = W(o + 0x3ec), y = W(o + 0x3f0), z = W(o + 0x3f4);
    RADIUS = 0.10000000149011612f;
    __builtin_memcpy((void *)(uintptr_t)(o + 0x3ec), (const void *)(uintptr_t)(p + 0x58), 12);
    gc3(0x43c863, 0x4426c0u, o, 60, 1);
    W(OWNER + 0x3ec) = x; W(OWNER + 0x3f0) = y; W(OWNER + 0x3f4) = z;
    if (T > 30 && T < 120) after_her(p, 0.0f);
    const ld l2 = (ld)VZ * VZ + (ld)VX * VX;
    if (l2 > 0.0f) { const ld l = x87_fsqrt(l2); if (l > 0.6000000238418579f) scaled_flat(p, 0.6000000238418579f, l); }
    ends(p, 256);
    return FREE;
}
static int32_t lobbed(uint32_t p, uint32_t i)        /* 0x25: lies where it lands */
{
    float g;
    RADIUS = (float)((ld)SIZE * 0.20000000298023224f);
    if (T < 152) hit(0x43ca04, p);
    if (STEP != 1) {
        SPIN = (float)((ld)SPIN + 0.029999999329447746f);
        VY = (float)((ld)VY - 0.019999999552965164f);
        if (ground(0x43ca4a, p, &g) && VY < 0.0f) {
            const ld on = (ld)SIZE * 0.5f + g;
            if (on > Y) {
                Y = (float)on; STEP = 1;
                stopped(p);
                T = 40;
                const uint32_t r = (uint32_t)crt_rand();
                PUFF(0x43cabc, 84, 0x3dcccccdu, r);
                if (i & 1) se(0x43cad1, 0x223);
            }
        }
    }
    ends(p, 160);
    return WALLS;
}
static int32_t bouncing(uint32_t p)                  /* 0x1e, 0x24 */
{
    float g;
    const ld size = (ld)SIZE + 0.0020000000949949026f;
    SIZE = (float)size;
    RADIUS = (float)(size * 0.20000000298023224f);
    SPIN = (float)((ld)SPIN + 0.029999999329447746f);
    if (T < 152) hit(0x43cb42, p);
    if (ground(0x43cb5e, p, &g) && VY < 0.0f) {
        const ld on = (ld)SIZE * 0.5f + g;
        if (on > Y) { Y = (float)on; VY = -VY; }
    }
    ends(p, 160);
    return WALLS;
}
static int32_t glue(uint32_t p)                      /* 0x1f: the lord's yellow glue: falls, spreads, then shrinks */
{
    float g;
    if (STEP == 2) {
        const ld size = (ld)SIZE - 0.10000000149011612f;
        SIZE = (float)size;
        if (size < 0.0f) KIND = 0;
    } else if (STEP == 1) {
        const ld size = (ld)SIZE + 0.30000001192092896f;
        SIZE = size > 10.0f ? 10.0f : (float)size;
        RADIUS = (float)((ld)SIZE * 0.5f);
        hit(0x43cc41, p);
    } else {
        SPIN = (float)((ld)SPIN + 0.029999999329447746f);
        VY = (float)((ld)VY - 0.009999999776482582f);
        SIZE = (float)((ld)SIZE + 0.10000000149011612f);
        if (ground(0x43cc92, p, &g)) {
            const ld on = (ld)g + 0.30000001192092896f;
            if (on > Y) { Y = (float)on; SIZE = (float)((ld)SIZE + 0.5f); STEP = 1; stopped(p); }
        }
    }
    return FREE;
}
static int32_t blow(uint32_t p)                      /* an actor's blow, before it */
{
    const int32_t k = KIND, wide = k == 0x10 || k == 0x20;
    if (wide) {
        RADIUS = (float)((ld)F(0x524a1cu + 100u * W(OWNER + 0x420)) * 0.6000000238418579f);
        if (I(OWNER + 0x420) == 0x34) RADIUS = 0.0f;
    } else RADIUS = k == 0x1a ? -1.5f : 0.5f;
    from_owner(p, 2.0f, 2.0f);
    if (T >= (wide || k == 0x1a ? 0 : 5) && T < (wide ? 20 : k == 0x1a ? 30 : 9)) hits(0x43cde4, p, 5);
    ends(p, 30);
    return FREE;
}
static int32_t lords_blow(uint32_t p)                /* 0x11 */
{
    const uint32_t o = OWNER;
    switch (I(o + 0x420)) {
    case 0x40: case 0x3f: RADIUS = 4.0f; at_owner(p); hits(0x43d14c, p, 5); ends(p, 30); break;
    case 0x13: RADIUS = 3.0f; hits(0x43cff7, p, 5); ends(p, 5); break;
    case 0x1d:
        RADIUS = I(o + 0xa1c) >= 100 ? 8.0f : I(o + 0xa1c) >= 56 ? 6.0f : 5.0f;
        from_owner(p, 4.0f, 1.0f);
        hit(0x43d094, p);
        ends(p, 10); break;
    case 0x22: PUFF(0x43d0cc, 4, 0x3f99999au, 1); RADIUS = 2.0f; hits(0x43d0dd, p, 5); ends(p, 1); break;
    default: RADIUS = 7.0f; hits(0x43d107, p, 5); ends(p, 20);
    }
    return FREE;
}
static int32_t seeker(uint32_t p)                    /* 5: her sister's, after the nearest */
{
    ld l2 = speed2(p);
    if (l2 > 0.0f) {                                 /* its tail */
        int32_t n = ftol(x87_fsqrt(l2) * 5.0f);
        if (n < 1) n = 1;
        const float of = (float)n;
        for (int32_t i = 0; i != n; i++) {
            const ld back = (ld)i / of;
            puff_at(0x43d2aa, 0, bits((ld)X - back * VX), bits((ld)Y - back * VY), bits((ld)Z - back * VZ), 28, SIZED(0.20000000298023224f), 1);
        }
    }
    if (T == 1) PUFF_Y(0x43d2e8, bits((ld)Y - 0.5f), 16, 0x3e99999au, 8);
    const int32_t t = T;
    if (t <= 8 * STEP + 16) VY = (float)((ld)VY + 0.029999999329447746f);
    else if (t < 8 * STEP + 100) {
        float least = 10000.0f;
        int32_t who = -1;
        for (int32_t j = 0; j != 128; j++) {
            const uint32_t e = ACTOR(j);
            if (I(e + 0xaa4) > 0 || I(e + 0x424) != 1) continue;
            const ld dx = (ld)X - F(e + 0x3e0), dy = (ld)Y - F(e + 0x3e4), dz = (ld)Z - F(e + 0x3e8), d2 = dz * dz + dy * dy + dx * dx;
            if (!(d2 > 0.0f)) continue;
            const ld d = x87_fsqrt(d2);
            if (least > d) { least = (float)d; who = j; }
        }
        if (I(0x9c48ee0u) >= 0) who = I(0x9c48ee0u);   /* the one she aims at */
        if (who != -1) {
            const uint32_t e = ACTOR(who);
            VX = (float)(((ld)F(e + 0x3e0) - X) * 0.009999999776482582f + VX);
            VY = (float)(((ld)F(e + 0x3e4) - Y) * 0.009999999776482582f + VY);
            VZ = (float)(((ld)F(e + 0x3e8) - Z) * 0.009999999776482582f + VZ);
            VX = (float)((ld)VX * 0.9200000166893005f); VY = (float)((ld)VY * 0.9200000166893005f); VZ = (float)((ld)VZ * 0.9200000166893005f);
        }
    }
    l2 = speed2(p);
    if (l2 > 0.0f) { const ld l = x87_fsqrt(l2); if (l > 0.30000001192092896f) scaled(p, 0.30000001192092896f, l); }
    RADIUS = 0.5f;
    if (t > 16 && SIDE == 0 && hit(0x43d49d, p)) {
        PUFF(0x43d4cb, 16, SIZED(0.30000001192092896f), 12);
        if (MORE <= 0) return GONE;
        VY = 0.5f; T = 0; MORE--;
    }
    if (T % 30 == 29) new_id(0x43d509, p);
    ends(p, 150);
    return WALLS;
}
static int32_t bomb(uint32_t p)                      /* 0x12 */
{
    int32_t how = 0;
    RADIUS = 1.0f;
    STEP = 0;
    if (hit(0x43d5dc, p)) how = 1;
    if (T >= (MORE + 3) * 20) how = 2;
    if (T % 8 == 0) new_id(0x43d61b, p);
    if (how == 0) return FREE;
    PUFF(0x43d645, 15, 0x3f19999au, 1);
    PUFF(0x43d661, 54, 0x3ecccccdu, 64);
    PUFF(0x43d67d, 42, 0x3e4ccccdu, 1);
    shake(0x43d690, 12, 4, 4, 0x3f800000u);
    se(0x43d69a, 0x177);
    STEP = 1;
    RADIUS = 8.0f;
    for (int32_t i = 0; i != 5; i++) hit(0x43d6bc, p);
    if (how == 1 && MORE > 0) MORE--;
    if (MORE <= 0 || how == 2) KIND = 0;
    return FREE;
}
static int32_t bottle(uint32_t p)                    /* 0x37: bursts in the tick it lands */
{
    float g;
    RADIUS = 1.0f;
    if (STEP == 0) {
        VX = (float)((ld)VX * 0.9980000257492065f);
        VY = (float)(((ld)VY - 0.0020000000949949026f) * 0.9980000257492065f);
        VZ = (float)((ld)VZ * 0.9980000257492065f);
        if (ground(0x43d759, p, &g)) { const ld on = (ld)g + 0.30000001192092896f; if (on > Y) { Y = (float)on; STEP = 1; VY = 0.0f; } }
    } else STEP++;
    if (STEP % 16 == 1) {
        PUFF(0x43d7cb, 113, 0x3ecccccdu, 16);
        PUFF(0x43d7e6, 42, 0x3ecccccdu, 1);
        PUFF(0x43d80f, 82, SIZED(0.30000001192092896f), 1);
        PUFF_Y(0x43d832, bits((ld)Y - 3.0f), 75, 0x40400000u, 1);
        PUFF_Y(0x43d865, bits((ld)Y - 0.30000001192092896f), 81, SIZED(0.30000001192092896f), 2);
        PUFF_Y(0x43d898, bits((ld)Y + 0.699999988079071f), 81, SIZED(0.4000000059604645f), 2);
        PUFF_Y(0x43d8cb, bits((ld)Y + 1.7000000476837158f), 81, SIZED(0.5f), 2);
        se(0x43d8d5, 0x290);
        RADIUS = 16.0f;
        hit(0x43d8e5, p);
        KIND = 0;
    }
    if (STEP >= 256) KIND = 0;
    return FREE;
}
static int32_t wheel(uint32_t p)                     /* 0x47 */
{
    const int32_t t = T;
    const ld size = (ld)t * 0.05000000074505806f;
    SPIN = (float)((ld)SPIN + 0.07999999821186066f);
    RADIUS = 0.5f;
    SIZE = size > 1.0f ? 1.0f : (float)size;
    const float faster = t > 30 ? 0.05000000074505806f : 0.0f;
    VY = 0.0f;
    VX = (float)(x87_fsin(TURN) * faster + VX);
    VZ = (float)(x87_fcos(TURN) * faster + VZ);
    if (t > 32) hit(0x43d99d, p);
    ends(p, 200);
    return WALLS;
}
static int32_t spin_blow(uint32_t p)                 /* 0x3f: round her, twice a tick */
{
    const ld size = (ld)T * 0.10000000149011612f + 0.5f;
    SIZE = size > 1.0f ? 1.0f : (float)size;
    if (T > 15) SIZE = (float)((ld)SIZE - (ld)(T - 15) * 0.10000000149011612f);
    RADIUS = SIZE;
    if (T < 20) {
        for (int32_t i = 0; i != 2; i++) {
            const uint32_t h = ITEM;
            const ld a = (ld)TURN + 0.20943951606750488f;
            TURN = (float)a;
            X = (float)(x87_fsin(a) * 4.0f + F(h + 0x208));
            Y = (float)((ld)F(h + 0x20c) + 2.0f);
            Z = (float)(x87_fcos(a) * 4.0f + F(h + 0x210));
            if (i == 0) PUFF(0x43dd75, 111, SIZED(0.20000000298023224f), 1); else PUFF(0x43ddeb, 111, SIZED(0.20000000298023224f), 1);
        }
        hit(0x43ddf1, p);
    }
    if (I(ITEM + 0x348) != 21) KIND = 0;
    if (T >= 20) KIND = 0;
    return WALLS;
}
static int32_t slam(uint32_t p)                      /* 0x41 */
{
    RADIUS = 4.0f;
    if (T < 10) {
        const uint32_t h = ITEM;
        X = (float)(x87_fsin(TURN) * 3.0f + F(h + 0x208));
        Z = (float)(x87_fcos(TURN) * 3.0f + F(h + 0x210));
        PUFF_Y(0x43dc08, bits((ld)Y - 1.0f), 64, 0x3e4ccccdu, 1);
        PUFF_Y(0x43dc30, bits((ld)Y - 1.0f), 116, 0x3ecccccdu, 16);
        for (int32_t i = 0; i != 5; i++) hit(0x43dc3e, p);
        if (T & 1) new_id(0x43dc52, p);
        shake(0x43dc68, 8, 4, 4, 0x3f000000u);
    }
    if (I(ITEM + 0x2a0) != 0) KIND = 0;
    ends(p, 10);
    return WALLS;
}
static int32_t ball(uint32_t p, uint32_t i)          /* 1, 0xb, 0x2d, 0x2e, 0x48 */
{
    float g;
    const int32_t k = KIND;
    SPIN = (float)((ld)SPIN + 0.05000000074505806f);
    if (SIDE == 0) {
        RADIUS = k == 11 ? 1.0f : 3.0f;
        if (hit(0x43e23c, p)) { if (MORE <= 0) return GONE; MORE--; }
    } else if (k != 0x48 && hit(0x43e266, p)) KIND = 0;
    if (KIND == 0x48 && ground(0x43e297, p, &g) && (ld)g + 1.0f > Y) {
        Y = g; STEP = 1; VY = 0.0f;
        thud(0x43e2e2, 0x43e2e9, 0x43e2f9, 0x227);
        PUFF(0x43e317, 15, W(p + 0xfc), 1);
        PUFF(0x43e341, 54, SIZED(0.800000011920929f), 64);
        PUFF(0x43e36b, 82, SIZED(0.699999988079071f), 1);
        PUFF_Y(0x43e38d, bits(g), 81, W(p + 0xfc), 2);
        flash_rings(p, 0x43e3bb, 0x43e3e9, bits((ld)g + 2.0f));
        RADIUS = (float)((ld)SIZE * 4.0f);
        hits(0x43e406, p, 30);
        KIND = 0;
    }
    if (KIND == 0x2d || KIND == 0x2e || KIND == 0x48) PUFF(0x43d59d, 29, SIZED(0.20000000298023224f), i);
    else if (KIND == 1) PUFF(0x43d59d, 5, SIZED(0.20000000298023224f), 1);
    ends(p, 256);
    return WALLS;
}
static int32_t homing(uint32_t p)                    /* 0x28, 0x2a, 0x36: an actor's, after her */
{
    const int32_t k = KIND;
    SPIN = (float)((ld)SPIN + 0.05000000074505806f);
    RADIUS = 0.0f;
    if (k == 0x2a) {
        if (T > 30 && T < 200) {
            const ld s = T - 30, more = s * 0.00004999999873689376f;
            const float pull = more > 0.004999999888241291f ? 0.004999999888241291f : (float)more;
            ld keep = 1.0f - s * 0.009999999776482582f;
            if (keep < 0.9800000190734863f) keep = 0.9800000190734863f;
            VZ = (float)(((ld)HER_Z + TZ - Z) * pull + VZ);
            VX = (float)((((ld)HER_X + TX - X) * pull + VX) * keep);
            VY = (float)((((ld)HER_Y + TY - Y) * pull + VY) * keep);
            VZ = (float)(keep * VZ);
        }
    } else if (T > 30 && T < (k == 0x36 ? 70 : 120)) after_her(p, HER_Y);
    const ld l2 = speed2(p);
    if (l2 > 0.0f) {
        const float l = (float)x87_fsqrt(l2);
        if (k != 0x36) { if (l > 0.25f) scaled(p, 0.25f, l); }
        else if (l > 0.0f) {
            if (l < 0.30000001192092896f) scaled(p, 0.30000001192092896f, l);
            else if (l > 0.6000000238418579f) scaled(p, 0.6000000238418579f, l);
        }
    }
    if (k == 0x36 && Y < 0.15000000596046448f) { KIND = 0; PUFF(0x43e157, 82, 0x3d4ccccdu, 1); }
    if (KIND != 0 && hit(0x43e166, p)) KIND = 0;
    if (KIND == 0x28) PUFF(0x43e1a0, 5, SIZED(0.20000000298023224f), 1);
    if (KIND == 0x36) {
        PUFF(0x43e1c8, 112, 0x3e4ccccdu, 1);
        puff_at(0x43d59d, 0, bits((ld)VX * 0.5f + X), bits((ld)VY * 0.5f + Y), bits((ld)VZ * 0.5f + Z), 112, 0x3e4ccccdu, 1);
    }
    ends(p, 256);
    return WALLS;
}
static int32_t her_blade(uint32_t p)                 /* 0x42, 0x43, 0x44: the charged blows */
{
    const int32_t k = KIND;
    from_her(p, TURN, 2.5f, 2.0f);
    RADIUS = 3.0f;
    if (T >= 7 && T < 9) {
        if (k != 0x44) PUFF(0x43e500, k == 0x42 ? 118 : 59, 0x3e800000u, 8);
        hits(0x43e50b, p, 5);
    }
    if (I(ITEM + 0x348) != (k == 0x42 ? 25 : k == 0x44 ? 26 : 24)) KIND = 0;
    ends(p, 20);
    return WALLS;
}

static int32_t step(uint32_t p, uint32_t i)
{
    const int32_t k = KIND;
    switch (k) {
    case 0x0a: case 0x13: case 0x2b: return beam(p);
    case 0x32: return thread(p);
    case 0x1b:                                       /* the fishing float while the line is thrown (her state 12) */
        RADIUS = 2.0f;
        W(p + 0x58) = W(ITEM + 0x94); Y = (float)((ld)F(ITEM + 0x98) + 1.0f); W(p + 0x60) = W(ITEM + 0x9c);
        if (SIDE == 0 && hit(0x43b5db, p)) KIND = 0;
        if (I(ITEM + 0x348) != 12) KIND = 0;
        return WALLS;
    case 0x08: return circling(p);
    case 0x09: {                                     /* an actor itself */
        const uint32_t o = OWNER, t = 0x5249f8u + 100u * W(o + 0x420);
        if (I(o + 0x424) != 1) { KIND = 0; return FREE; }
        RADIUS = (float)((ld)F(t + 0x24) * 0.10000000149011612f - 0.30000001192092896f);
        W(p + 0x58) = W(o + 0x3ec); Y = (float)((ld)F(t + 0x2c) * F(t + 0x24) * 0.5f + F(o + 0x3f0)); W(p + 0x60) = W(o + 0x3f4);
        hit(0x43b79b, p);
        return FREE;
    }
    case 0x19:
        RADIUS = 3.0f;
        from_her(p, TURN, 2.0f, 2.0f);
        if (T < 5) hits(0x43b7ff, p, 5);
        if (I(ITEM + 0x2a0) != 0) KIND = 0;
        ends(p, 6);
        return WALLS;
    case 0x02: case 0x03: case 0x04: case 0x16: {    /* her sword */
        const int32_t heavy = k == 4 || k == 0x16;
        W(p + 0xa4) = I(ITEM + 0x364) != 0 ? 0x40900000u : heavy ? 0x40333333u : 0x40400000u;
        from_her(p, TURN, 2.0f, 2.0f);
        if (T >= (heavy ? 7 : 4) && T < 9) hits(0x43b8df, p, 5);
        if (I(ITEM + 0x2a0) != 0) KIND = 0;
        ends(p, 20);
        return WALLS;
    }
    case 0x0e: {
        const ld size = (ld)SIZE + 0.05000000074505806f;
        SIZE = (float)size;
        RADIUS = (float)(size * 0.10000000149011612f);
        hit(0x43b93a, p);
        ends(p, 120);
        return WALLS;
    }
    case 0x21:
        RADIUS = (float)((ld)SIZE * 0.10000000149011612f);
        VY = (float)((ld)VY - 0.003000000026077032f);
        hit(0x43b97d, p);
        ends(p, 300);
        return WALLS;
    case 0x38: RADIUS = 2.0f; hit(0x43b9b9, p); ends(p, 300); return WALLS;
    case 0x39: case 0x3d:
        SPIN = (float)((ld)SPIN + 0.05000000074505806f);
        hit(0x43b9f5, p);
        PUFF(0x43ba22, 29, SIZED(0.20000000298023224f), i);
        ends(p, 300);
        return WALLS;
    case 0x18: return whirl(p, i);
    case 0x23: return pillar(p);
    case 0x26: return boulder(p);
    case 0x17: return meteor(p);
    case 0x3a: return small_meteor(p);
    case 0x49: case 0x4a: return sweep(p);
    case 0x3c:
        RADIUS = 0.10000000149011612f;
        if (T >= 8 && T < 100) hit(0x43c7b5, p);
        if (T == 1) { const uint32_t r = (uint32_t)crt_rand(); PUFF_Y(0x43c7ec, bits((ld)Y + 1.0f), 84, 0x3dcccccdu, r); }
        ends(p, 120);
        return WALLS;
    case 0x3b: return mine_layer(p);
    case 0x14: case 0x1d: case 0x2f: case 0x30: {
        const ld size = (ld)SIZE + 0.0020000000949949026f;
        SIZE = (float)size;
        RADIUS = (float)(size * 0.10000000149011612f);
        SPIN = (float)((ld)SPIN + 0.029999999329447746f);
        if (k == 0x14) { if (T < 72) hit(0x43c9a1, p); ends(p, 80); }
        else { if (T < 248) hit(0x43c9bc, p); ends(p, 256); }
        return WALLS;
    }
    case 0x25: return lobbed(p, i);
    case 0x1e: case 0x24: return bouncing(p);
    case 0x1f: return glue(p);
    case 0x0d: case 0x33: case 0x34: case 0x35: case 0x0f: case 0x10: case 0x20: case 0x1a: return blow(p);
    case 0x27: case 0x29:
        RADIUS = 0.5f;
        if (T >= 5 && T < (k == 0x29 ? 300 : 16)) hits(0x43ce4b, p, 5);
        ends(p, k == 0x27 ? 30 : 300);
        return FREE;
    case 0x15: {
        int32_t n = 0;
        RADIUS = 5.0f;
        from_owner(p, 2.0f, 2.0f);
        while (n != 5 && hit(0x43ced8, p)) n++;
        if (n != 5) KIND = 0;
        ends(p, 60);
        return FREE;
    }
    case 0x1c: RADIUS = 10.0f; hit(0x43cf20, p); ends(p, 10); return FREE;
    case 0x46:                                       /* at a place, a second later */
        __builtin_memcpy((void *)(uintptr_t)(p + 0x58), (const void *)(uintptr_t)(p + 0x70), 12);
        RADIUS = 2.0f;
        if (T == 60) se(0x43cf76, 0x178);
        if (T >= 60 && T < 65) hit(0x43cf8e, p);
        W(p + 0x58) = W(p + 0x70); Y = (float)((ld)TY - 5.0f); W(p + 0x60) = W(p + 0x78);
        ends(p, 110);
        return WALLS;
    case 0x11: return lords_blow(p);
    case 0x22:
        if (I(OWNER + 0x420) == 0x1d) {
            RADIUS = 3.0f;
            from_owner(p, 1.0f, 1.0f);
            hit(0x43d1ca, p);
            if (T >= 1) KIND = 0;
        }
        return FREE;
    case 0x05: return seeker(p);
    case 0x0c:
        SPIN = (float)((ld)SPIN + 0.05000000074505806f);
        RADIUS = 1.0f;
        if (SIDE == 0 && hit(0x43d556, p)) { if (MORE <= 0) return GONE; MORE--; }
        PUFF(0x43d59d, 29, SIZED(0.20000000298023224f), i);
        ends(p, 256);
        return WALLS;
    case 0x12: return bomb(p);
    case 0x37: return bottle(p);
    case 0x47: return wheel(p);
    case 0x2c:
        SPIN = (float)((ld)SPIN + 0.05000000074505806f);
        RADIUS = 3.0f;
        if (hit(0x43d9d8, p)) return GONE;
        if (T & 1) PUFF(0x43da0b, 33, 0x3f800000u, i);
        ends(p, 120);
        return WALLS;
    case 0x31:
        SPIN = (float)((ld)SPIN + 0.05000000074505806f);
        RADIUS = (float)((ld)SIZE * 3.0f);
        hit(0x43da4f, p);
        ends(p, 256);
        return WALLS;
    case 0x3e:
        from_her(p, F(ITEM + 0x35c), 3.0f, 1.5f);
        RADIUS = 1.0f;
        hit(0x43daac, p);
        if (I(ITEM + 0x348) != 20) KIND = 0;
        ends(p, 25);
        return WALLS;
    case 0x42: case 0x43: case 0x44: return her_blade(p);
    case 0x45:                                       /* the blow that gives her strength back */
        from_her(p, TURN, 2.5f, 2.0f);
        RADIUS = 2.0f;
        if (T == 8 && hit(0x43db49, p)) { I(ITEM + 0x32c) = I(0x9dbe5c8u); I(ITEM + 0x330) = 30; }
        if (I(ITEM + 0x348) != 27) KIND = 0;
        ends(p, 20);
        return WALLS;
    case 0x41: return slam(p);
    case 0x3f: return spin_blow(p);
    case 0x01: case 0x0b: case 0x2d: case 0x2e: case 0x48: return ball(p, i);
    case 0x28: case 0x2a: case 0x36: return homing(p);
    }
    return WALLS;
}
static int32_t stops(const wall *w)                  /* the surface lets nothing through */
{
    const uint32_t how = W(0x5e1520u + 152u * w->mesh + 3112992u * w->part);
    return how == 0 || how == 1;
}
static void at_walls(uint32_t p)
{
    wall w;
    float at;
    if (KIND == 2 || KIND == 3 || KIND == 4 || KIND == 0x16) {                          /* her sword: from a little before */
        const float vx = VX, vy = VY, vz = VZ;
        const float x = (float)((ld)X - (ld)vx * 0.6000000238418579f), y = (float)((ld)Y - (ld)vy * 0.6000000238418579f), z = (float)((ld)Z - (ld)vz * 0.6000000238418579f);
        if (!ray(0x43e69d, x, y, z, vx, vy, vz, &at, &w) || !stops(&w)) return;
        se(0x43e6ed, 0x167);
        const uint32_t hx = bits((ld)vx * at + x), hy = bits((ld)vy * at + y), hz = bits((ld)at * vz + z);
        puff_at(0x43e73e, ITEM, hx, hy, hz, 41, 0x3e4ccccdu, 1);
        puff_at(0x43e753, ITEM, hx, hy, hz, 42, 0x3e4ccccdu, 1);
        gc0(0x43e75b, 0x446ad0u);
        KIND = 0;
        return;
    }
    if (!ray(0x43e5c9, X, Y, Z, VX, VY, VZ, &at, &w) || !stops(&w)) return;
    if (KIND == 0x0e) T = 112; else KIND = 0;
}
/* FUN_0043b020 */
void shots_tick(void)
{
    for (uint32_t i = 0; i != 512; i++) {
        const uint32_t p = 0x9cb0008u + 276u * i;
        if (KIND == 0) continue;
        moved(p);
        T++;
        const int32_t then = step(p, i);
        if (then == GONE) KIND = 0;
        else if (then == WALLS && KIND != 0) at_walls(p);
    }
}
