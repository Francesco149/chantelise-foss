/* hits.c — src/hits.h. Names: leads. */
#include "hits.h"
#include "crt.h"
#include "gate.h"
#include "pacer.h"
#include "rng.h"
#include "x87.h"

#define B(a) (*(uint8_t *)(uintptr_t)(a))
#define I(a) (*(int32_t *)(uintptr_t)(a))
#define W(a) (*(uint32_t *)(uintptr_t)(a))
#define F(a) (*(float *)(uintptr_t)(a))
#define P(x) ((uint32_t)(uintptr_t)(x))
#define SLOT (0x9c3c368u + 17068u * W(0x9b272acu))
#define HER_X F(0x9c48d90u)
#define HER_Y F(0x9c48d94u)
#define HER_Z F(0x9c48d98u)
#define HER_HP F(0x9c48f44u)
#define HER_STUN I(0x9c48e28u)
#define HER_SAFE I(0x9c48f4cu)                       /* ticks nothing can hit her */
#define HER_PARALYSIS I(0x9c48f54u)
#define HER_HELD I(0x9c48f58u)
#define HIT_STOP I(0x9b27420u)
#define OWN 0x9c48b88u
#define KINDS(k) (0x5249f8u + 100u * (k))            /* the actor kinds' table */
#define SHOT I(h)                                    /* its kind */
#define SIDE I(h + 4)
#define THROWER W(h + 0x10)                          /* on her side (side 0): her own record, 0x9c48b88 */
#define OWNER W(h + 0x14)
#define RADIUS F(h + 0xa4)
#define ID W(h + 0x10c)

static uint32_t bits(long double v) { float f = (float)v; uint32_t u; __builtin_memcpy(&u, &f, 4); return u; }
static int32_t ftol(long double v) { return (int32_t)(int64_t)v; }
static void se(uint32_t site, uint32_t id) { gc1(site, 0x47b710u, id); }
static void puff(uint32_t site, uint32_t x, uint32_t y, uint32_t z, uint32_t kind, uint32_t size, uint32_t n)
{
    const uint32_t a[7] = { 0, x, y, z, kind, size, n };
    gcn(site, 0x443b50u, 7, a);
}
static void bits_out(uint32_t site, uint32_t at, uint32_t kind, uint32_t how)   /* pickups from a place */
{
    const uint32_t a[7] = { OWN, W(at), W(at + 4), W(at + 8), kind, 1, how };
    gcn(site, 0x446880u, 7, a);
}
static long double flat(float x, float z) { return x87_fsqrt((long double)z * z + (long double)x * x); }
static void not_zero(float x, float *z) { if (x == 0.0f && *z == 0.0f) *z = 0.009999999776482582f; }
static long double turned(long double a)
{
    while (a < -3.1415927410125732f) a += 6.2831854820251465f;
    while (a > 3.1415927410125732f) a -= 6.2831854820251465f;
    return a;
}
static int32_t spread(int32_t n)                     /* at least 1, and up to a fifth more */
{
    if (n < 1) n = 1;
    else if (n >= 5) { const uint32_t r = (uint32_t)crt_rand(); return n + (int32_t)(r % (uint32_t)(n / 5)); }
    return n + (crt_rand() & 1);
}
static int32_t met_before(uint32_t list, uint32_t id)
{
    for (uint32_t i = 0; i != 10; i++) if (W(list + 4 * i) == id) return 1;
    return 0;
}
static int32_t opposite(int32_t el) { return el == 2 ? 3 : el == 3 ? 2 : el == 0 ? 1 : 0; }

typedef struct met { uint32_t e, t; int32_t n, part, shut, hard; float x, y, z, dx, dy, dz, scale, d; } met;

/* one part of an actor: is it touched, and is it an armoured one */
static int32_t touched(uint32_t h, met *m, int32_t p)
{
    const uint32_t e = m->e, t = m->t;
    const int32_t kind = I(e + 0x420);
    m->part = p; m->shut = 0; m->scale = 1.0f;
    m->x = F(e + 0x3e0); m->y = F(e + 0x3e4); m->z = F(e + 0x3e8);
    if (p != 0) {
        const uint32_t bone = e + 12 * W(0x5274ecu + 4 * (uint32_t)p);
        m->shut = 1; m->scale = 0.5f;
        m->x = F(bone + 0x6c4); m->y = F(bone + 0x6c8); m->z = F(bone + 0x6cc);
    } else if (kind == 35) { m->x = F(e + 0x730); m->y = F(e + 0x734); m->z = F(e + 0x738); }
    m->dx = (float)((long double)m->x - F(h + 0x58));
    m->dy = (float)((long double)m->y - F(h + 0x5c));
    m->dz = (float)((long double)m->z - F(h + 0x60));
    not_zero(m->dx, &m->dz);
    const long double d = flat(m->dx, m->dz);
    m->d = (float)d;
    if (!((long double)m->scale * F(t + 0x30) * F(t + 0x24) > d - RADIUS)) return 0;
    const long double half = (long double)RADIUS * 0.5f, high = (long double)m->scale * F(t + 0x2c) * F(t + 0x24);
    if (!((long double)m->dy - half < high) || !(-high < half + m->dy)) return 0;
    if (kind == 34) {                                /* the crab: its shell, but from the front */
        if (I(e + 0xa18) == 6 && I(e + 0xa20) == 1) m->shut = 0;
        else {
            char b[256];
            const long double a = turned(x87_fpatan(m->dx, m->dz) - F(e + 0x41c) + 3.1415927410125732f);
            const float v = (float)a;
            const double shown = (double)(a * 0.31830987334251404f);
            uint32_t w[4] = { P(b), 0x527514u };                                 /* "ANG:%f" */
            __builtin_memcpy(w + 2, &shown, 8);
            gcn(0x4387cc, 0x4c238fu, 4, w);
            dbg_text_put(30, 33, b);
            if (!(v < 0.9424778819084167f) || v <= -0.9424778819084167f) m->shut = 1;
        }
    }
    if (kind == 35) {                                /* the jelly: its arms while they are there */
        if (p == 0) { if (I(e + 0xa18) != 1) m->hard = 1; }
        else if (I(e + 0xa18) == 1 || I(e + (p == 1 ? 0xa4c : 0xa50)) == 2) return 0;
    }
    return 1;
}

/* her sword's harm */
static int32_t sword_harm(uint32_t h, const met *m, int32_t *how, float *push, float dx, float dz, int32_t *shut)
{
    const uint32_t e = m->e, t = m->t;
    const int32_t shot = SHOT;
    int32_t n;
    W(0x9c48c00u) |= 2;
    *how = 0;
    if (I(e + 0x420) == 36 || I(e + 0x420) == 78) {  /* held before it, its guard goes up */
        const long double a = turned(x87_fpatan(dx, dz) - F(e + 0x41c) + 3.1415927410125732f);
        if (a < 1.5707963705062866f && a > -1.5707963705062866f) {
            *shut = 1;
            gc2(0x438be3, 0x46c7d0u, e, 7);
            I(e + 0xa1c) = 0; I(e + 0xa18) = 4;
        }
    }
    const long double power = I(0x9c48f34u), guard = (long double)I(t + 0x14) * 0.25f;
    switch (shot) {
    case 4: case 0x16: case 0x19: case 0x3e: case 0x3f: case 0x45: case 0x42:
        n = ftol(power - guard);
        if (shot == 4) *push = (float)((long double)*push * 3.0f);
        break;
    default: n = ftol(power * 0.5f - guard);
    }
    if (SIDE == 0 && I(THROWER + 0x294) != 0) {
        if (B(THROWER + 0x29c) & 8) n = ftol((long double)n + n);
        else if (B(THROWER + 0x29c) & 4) n = ftol((long double)n * 1.2000000476837158f);
    }
    if (I(e + 0xae4) > 0) n /= 2;
    switch (I(e + 0x420)) {
    case 0x2f: case 0x30: case 0x31: case 0x5a: case 0x5b: case 0x5c: case 0x5d: case 0x5e: case 0x5f:
        for (uint32_t i = 0; i != 5; i++) if (I(SLOT + 0x3634 + 4 * i) == 6) n += n;
    }
    if (SIDE == 0) {
        const uint32_t it = THROWER;
        if (I(it + 0x364) != 0) n *= 3;
        if (B(it + 0x393) || B(it + 0x394) || B(it + 0x395) || B(it + 0x396)) *how = 2;
        const float times = shot == 0x3e || shot == 0x3f || shot == 0x41 ? 3.0f : 2.0f;
        const int32_t el = I(e + 0xa88) != -1 ? I(e + 0xa88) : I(t + 0x20);
        static const struct { uint16_t flag; uint8_t strong, weak; } by[4] = { { 0x396, 3, 2 }, { 0x395, 2, 3 }, { 0x393, 1, 0 }, { 0x394, 0, 1 } };
        for (uint32_t i = 0; i != 4; i++) {
            if (B(it + by[i].flag) == 0) continue;
            if (el == by[i].strong) n = ftol((long double)n * times);
            if (el == by[i].weak) n = ftol((long double)n / times);
        }
    }
    if (I(e + 0xad4) == 0 && *shut == 0) n = I(e + 0x420) == 12 ? (n < 0 ? 0 : n) : spread(n);
    else { n = 0; gc0(0x439057, 0x4015a0u); }
    I(e + 0x430) = shot == 0x42 ? 300 : 40;
    if (*shut == 0) I(e + 0x1c) = 6;
    if (SIDE == 0 && B(THROWER + 0x396) != 0) { *push = (float)((long double)*push * 0.5f); HIT_STOP = 2; }
    else HIT_STOP = 4;
    if (n <= 0 && I(e + 0xad4) == 0) return n;
    if ((shot == 2 || shot == 3 || shot == 4 || shot == 0x16) && gc0(0x4390f0, 0x44b770u) != 0) {
        const uint32_t far_ = I(e + 0x420) == 30 ? 0x3dcccccdu : 0x3f800000u;
        const uint32_t r = (uint32_t)crt_rand() % 100u;
        if ((long double)r < F(t + 0x4c)) bits_out(0x43916f, e + 0x3e0, gc0(0x439148, 0x4383c0u), far_);
    }
    return n;
}
/* a spell's harm */
static int32_t spell_harm(uint32_t h, const met *m)
{
    const uint32_t e = m->e, t = m->t;
    int32_t least = 0, base = 80, el = 2;
    switch (SHOT) {
    case 1: base = 100; el = 0; break;
    case 5: el = 1; break;
    case 8: base = 10; el = 3; break;
    case 11: base = 200; el = 1; break;
    case 12: base = 90; break;
    case 18: base = I(h + 0x98) != 0 ? 50 : 100; el = 0; break;
    case 19: base = 150; break;
    case 23: base = 300; least = 50; el = 3; break;
    case 24: base = 40; least = 2; break;
    case 35: base = 90; least = 5; el = 0; break;
    }
    const int32_t guard = ftol((long double)I(t + 0x1c) * 0.25f + (long double)I(0x9c48f3cu) * -0.5f);
    int32_t n = ftol((long double)base * F(h + 0xb0)) - guard;
    if (n < least) n = least;
    const int32_t own = I(e + 0xa88) != -1 ? I(e + 0xa88) : I(t + 0x20);
    if (own == el) { n /= 2; if (I(e + 0x420) == 29) n /= 2; }
    if (own == opposite(el)) n += n;
    if (I(e + 0xae4) > 0) n /= 2;
    if (I(t + 0x48) != 0 || m->hard != 0) return 0;
    n = I(e + 0x420) == 12 ? (n < 0 ? 0 : n) : spread(n);
    const int32_t numb = (int8_t)B(h + 0xb8);
    I(e + 0x430) = numb != 0 ? (numb + 4) * 60 : 30;
    switch (SHOT) {
    case 8: case 35: I(e + 0x1c) = 6; HIT_STOP = 2; break;
    case 24: break;
    case 23:
        if (I(h + 0x98) == 0) { I(e + 0x1c) = 6; HIT_STOP = 0; }
        else { I(e + 0x1c) = 30; HIT_STOP = 8; }
        break;
    default: I(e + 0x1c) = 30; HIT_STOP = 8; gc1(0x43947b, 0x458e40u, 32);
    }
    return n;
}

static int32_t actor_met(uint32_t h, met *m)
{
    const uint32_t e = m->e, t = m->t;
    if (I(e + 0x420) == 62 && I(e + 0xa28) == 0) { m->hard = 1; m->shut = 1; }
    const long double reach = (long double)F(t + 0x30) * F(t + 0x24) * m->scale;
    const uint32_t px = bits((long double)m->x - reach * m->dx / m->d);
    const float py_ = (float)((long double)m->dy * 0.8500000238418579f + F(h + 0x5c));
    const uint32_t py = bits(py_), pz = bits((long double)m->z - reach * m->dz / m->d);
    const float dx = F(h + 0x64);
    float dz = F(h + 0x6c);
    not_zero(dx, &dz);
    const long double len = flat(dx, dz);
    const float long_ = (float)len;
    float push = long_;
    if (len > 0.0f) push = (float)(0.699999988079071f / (long double)push);
    W(e + 0xaec + 4 * W(e + 0xb14)) = ID;
    I(e + 0xb14) = (I(e + 0xb14) + 1) % 10;
    if (I(e + 0x420) == 4) gc1(0x438a8b, 0x4473a0u, e);

    const int32_t shot = SHOT;
    int32_t how = 1, n;                              /* how: 1 magic, 0 a plain blow, 2 a crystal's */
    switch (shot) {
    case 1: case 5: case 11: case 18: case 12: case 19: case 8: case 24: case 23: case 35: n = spell_harm(h, m); break;
    case 27:
        n = ftol(20.0f - (long double)I(t + 0x14) * 0.25f);
        if (n < 0) n = 0;
        HIT_STOP = 4;
        gc0(0x438b33, 0x446ba0u);
        break;
    default: n = sword_harm(h, m, &how, &push, dx, dz, &m->shut);
    }

    const int32_t bounced = (I(t + 0x48) != 0 || m->hard != 0) && how == 1;
    if (I(t + 0x40) == 1 || I(e + 0xad0) != 0 || m->shut != 0) I(e + 0x430) = 0;
    else if (!bounced) {
        I(e + 0xa18) = 0; I(e + 0xa1c) = 0; I(e + 0xa20) = 0;
        gc2(0x4394df, 0x46c7d0u, e, 1);
        if (shot == 24) { I(e + 0x434) = 30; F(e + 0x3f8) = 0.0f; W(e + 0x3fc) = 0x3f99999au; F(e + 0x400) = 0.0f; }
        else {
            F(e + 0x3f8) = (float)((long double)push * dx);
            W(e + 0x3fc) = 0x3e99999au;
            F(e + 0x400) = (float)((long double)push * dz);
        }
    }
    if (bounced) {
        F(e + 0x3f8) = 0.0f; F(e + 0x3fc) = 0.0f; F(e + 0x400) = 0.0f;
        se(0x43956f, 0x29b);
        gc0(0x439574, 0x401240u);
        puff(0x439593, px, py, pz, 91, 0x3dcccccdu, 1);
    } else if (shot == 11) {
        if (I(t) == 0) I(e + 0xac8) = 200;
        F(e + 0x3f8) = 0.0f; F(e + 0x3fc) = 0.0f; F(e + 0x400) = 0.0f;
        puff(0x4395e3, px, py, pz, 26, 0x3e4ccccdu, (uint32_t)m->n);
        puff(0x439606, px, bits((long double)py_ + 2.0f), pz, 27, 0x3ecccccdu, 5);
    } else {
        uint32_t then = 25;
        if (SIDE == 2) puff(0x439633, px, py, pz, 1, 0x3e4ccccdu, 1);
        else if (I(t + 0x44) != 0 || m->shut != 0) { puff(0x4396d5, px, py, pz, 41, 0x3e4ccccdu, 1); then = 42; }
        else if (I(THROWER + 0x364) != 0) { puff(0x43967c, px, py, pz, 3, 0x3e4ccccdu, 1); then = 15; }
        else puff(0x4396a5, px, py, pz, 1, 0x3e4ccccdu, 1);
        puff(0x4396ec, px, py, pz, then, 0x3e4ccccdu, 1);
    }
    if (SHOT == 0x45) puff(0x43970e, px, py, pz, 117, 0x3e4ccccdu, 32);
    if (I(e + 0x420) == 35) {
        if (m->part == 0) gc1(0x439728, 0x420f70u, e);
        else gc2(0x439738, 0x420f00u, e, (uint32_t)m->part);
    }
    if (I(e + 0x420) == 62) gc1(0x43974a, 0x4237f0u, e);
    if (I(e + 0x420) == 29) gc1(0x43975c, 0x41fa20u, e);
    if (I(e + 0x420) == 47 || I(e + 0x420) == 90 || I(e + 0x420) == 93) gc1(0x43977a, 0x421740u, e);
    if (I(e + 0x420) == 34 && n > 0) {
        gc1(0x439794, 0x424b70u, e);
        if (I(e + 0xa18) == 6) n += n;
        if (I(e + 0x430) > 0) {                      /* retail: x is divided by the length, z multiplied */
            F(e + 0x3f8) = (float)((long double)dx * 1.7999999523162842f / long_);
            W(e + 0x3fc) = 0x3f4ccccdu;
            I(e + 0x9bc) = 1;
            F(e + 0x400) = (float)((long double)long_ * dz * 1.7999999523162842f);
        }
    }
    if (!(I(t + 0x48) != 0 && how == 1)) {
        const int32_t k = SHOT;
        if (k == 1 || k == 5 || k == 11) se(0x4398e7, 0x13f);
        else if (k == 8) se(0x439832, 0x179);
        else if (m->shut != 0) { se(0x43984c, 0x167); gc0(0x439854, 0x4012e0u); }
        else if (I(t + 0x44) == 2) se(0x43986b, 0x229);
        else if (I(t + 0x44) == 1) se(0x43987f, 0x229);
        else if (SIDE == 2) se(0x439894, 0x154);
        else if (I(THROWER + 0x364) != 0) se(0x4398b0, 0x148);
        else if (k == 2 || k == 3) se(0x4398d8, 0x153);
        else se(0x4398c9, 0x154);
    }
    if (SIDE == 0) {                                 /* paralysis, poison */
        if (SHOT == 0x42) I(e + 0xac4) = 300;
        else if (SHOT == 0x43) I(e + 0xac0) = 600;
        else if (B(THROWER + 0x392) != 0) I(e + 0xac4) = 120;
        else if (B(THROWER + 0x391) != 0) I(e + 0xac0) = 120;
    }
    if (I(t + 0x48) == 0 && m->hard == 0 && m->shut == 0) {
        if (B(h + 0xb8) != 0) I(e + 0xac4) = (int8_t)B(h + 0xb8) * 150;
        if (B(h + 0xb9) != 0) I(e + 0xac0) = (int8_t)B(h + 0xb9) * 150;
    }
    if (I(t) == 1) I(e + 0xac4) = 0;
    if (SIDE == 0 && I(THROWER + 0x364) != 0) HIT_STOP = 8;
    I(0x9dbe5c8u) = n;
    gc4(0x4399de, 0x42a210u, e, (uint32_t)n, 0, (uint32_t)how);
    F(e + 0xa78) = 1.0f;
    return 1;
}
static int32_t spared(uint32_t h, uint32_t e)        /* a shot of side 2 leaves some actors alone, by whose it is */
{
    const int32_t by = I(OWNER + 0x420), k = I(e + 0x420);
    if (k == 62 || k == 65) return 1;
    return by != 96 && (k == 64 || k == 63);
}
static int32_t actors(uint32_t h)
{
    for (int32_t n = 0; n != 1000000; n++) {
        const uint32_t e = 0x57fd30u + 2848u * (uint32_t)n;
        if (e == 0x5d8d30u) return 0;
        if (I(e + 0xaa4) > 0 || I(e + 0xab4) == 1 || I(e + 0xab8) == 1 || I(e + 0x424) != 1) continue;
        if (met_before(e + 0xaec, ID)) continue;
        if (SIDE == 2 && spared(h, e)) continue;
        met m = { .e = e, .t = KINDS(W(e + 0x420)), .n = n };
        const int32_t parts = I(e + 0x420) == 34 ? 7 : I(e + 0x420) == 35 ? 3 : 1;
        for (int32_t p = 0; p != parts; p++) if (touched(h, &m, p)) return actor_met(h, &m);
    }
    return 0;
}

static int32_t halved(int32_t n, uint32_t guard) { return B(guard) == 1 ? n / 2 : n; }
/* what she loses: by the element of the shot, or by the actor's blow */
static int32_t her_harm(uint32_t h, uint32_t t)
{
    const int32_t shot = SHOT;
    uint32_t guard = 0;
    switch (shot) {
    case 1: case 10: case 20: case 35: case 36: case 37: case 40: case 50: case 59: case 60: case 73: case 74: guard = 0x9c48f2cu; break;
    case 30: case 42: case 54: case 55: case 58: case 71: guard = 0x9c48f2du; break;
    case 14: case 29: case 43: case 45: case 46: case 47: case 48: case 57: case 61: case 70: case 72: guard = 0x9c48f2fu; break;
    case 28: case 33: guard = 0x9c48f2eu; break;
    }
    if (guard != 0) {
        const long double hp = g_gate.callf(0x439bdb, 0x41b7e0u, 0, 0);
        return halved(ftol(hp * I(t + 0x18) * 0.5f - (long double)I(0x9c48f40u) * 0.25f), guard);
    }
    const long double hp = (long double)g_gate.callf(0x439c45, 0x41b7e0u, 0, 0) * I(t + 0x10);
    int32_t n = ftol((shot == 0x22 ? hp * 0.25f : hp * 0.5f) - (long double)I(0x9c48f38u) * 0.25f);
    if (shot == 0x20) n *= 2;
    if (shot != 0x26) {
        const int32_t el = I(OWNER + 0xa88) != -1 ? I(OWNER + 0xa88) : I(t + 0x20);
        if (el == 3) n = halved(n, 0x9c48f2au);
        if (el == 2) n = halved(n, 0x9c48f2bu);
        if (el == 0) n = halved(n, 0x9c48f28u);
        if (el == 1) n = halved(n, 0x9c48f29u);
    }
    if (I(SLOT + 0x14) < I(0x9c48f38u) && (uint32_t)crt_rand() % 20u == 19) n = 0;
    return n;
}
static void paralyses(void) { if (B(0x9c48f18u) == 0 && HER_PARALYSIS < 300) HER_PARALYSIS = 300; }
/* how she is thrown */
static void thrown(uint32_t h, float push, float dx, float dz)
{
    const uint32_t o = OWNER;
    const int32_t shot = SHOT, by = o != 0 ? I(o + 0x420) : 0;
#define ALONG(k) do { HER_STUN = 50; push = (k); dx = (float)(x87_fsin(F(o + 0x41c)) * 0.5f); dz = (float)(x87_fcos(F(o + 0x41c)) * 0.5f); } while (0)
    if (by == 0x42) { push = (float)((long double)push * 0.20000000298023224f); HER_STUN = 20; HER_SAFE = 10; }
    else if (by == 0x51 || by == 0x32 || by == 0x34 || by == 0x35) { HER_STUN = 20; HER_SAFE = 10; }
    else if (by == 0x1d) {
        if (shot == 0x1c) HER_STUN = 80;
        else if (shot == 0x11) { HER_STUN = 20; HER_SAFE = 10; if (HER_HELD > 200) HER_HELD = 200; }
        else if (shot == 0x1d) paralyses();
        else HER_STUN = 30;
    } else if (by == 0x22) { if (shot == 0x11) ALONG(1.0f); else HER_STUN = 30; }
    else if (by == 0x3f || by == 0x40) { HER_STUN = 30; if (shot == 0x11) ALONG(3.0f); }
    else if (shot == 0x2f || shot == 0x30) HER_SAFE = 120;
    else HER_STUN = shot == 0x20 || shot == 0x11 ? 50 : 30;
    I(0x9c48ed0u) = 1;
    gc2(0x43a147, 0x46c7d0u, OWN, 1);
    F(0x9c48d9cu) = (float)((long double)push * dx);
    W(0x9c48da0u) = 0x3ecccccdu;
    F(0x9c48da4u) = (float)((long double)push * dz);
}
/* -1: not met; else what the shot gets back */
static int32_t her(uint32_t h)
{
    float dx = (float)((long double)HER_X - F(h + 0x58)), dz = (float)((long double)HER_Z - F(h + 0x60));
    const float dy = (float)((long double)HER_Y - F(h + 0x5c));
    not_zero(dx, &dz);
    const long double d = flat(dx, dz);
    const float d_ = (float)d;
    const int32_t shot = SHOT, close = d - RADIUS < 2.0f;
    if (shot == 0x1f) {                              /* it holds her */
        if (close && dy < 0.10000000149011612f && dy > -5.0f && HER_HELD == 0) { HER_HELD = 500; W(0x9c48f5cu) = W(h + 8); }
        return 1;
    }
    if (!close || !(dy < RADIUS) || !(-((long double)RADIUS + 5.0f) < dy)) return -1;
    const uint32_t py = W(h + 0x5c);
    const uint32_t px = bits((long double)HER_X - ((long double)dx + dx) / d_), pz = bits((long double)HER_Z - ((long double)dz + dz) / d_);
    if (F(h + 0x64) != 0.0f || F(h + 0x68) != 0.0f || F(h + 0x6c) != 0.0f) { dx = F(h + 0x64); dz = F(h + 0x6c); }
    not_zero(dx, &dz);
    float push = (float)flat(dx, dz);
    if (push > 0.0f) push = (float)((shot == 0x1c ? 1.0f : 0.30000001192092896f) / (long double)push);
    I(0x9c48ba4u) = 6;
    HIT_STOP = 4;
    HER_SAFE = 30;
    const uint32_t o = OWNER, t = o != 0 ? KINDS(W(o + 0x420)) : 0x52586cu;
    if (shot == 14 && I(SLOT + 0x1c) == I(0x9c48f40u)) gc0(0x439b82, 0x4011f0u);
    if (shot == 17 && I(o + 0x420) >= 41 && I(o + 0x420) <= 43) gc0(0x439ba4, 0x401380u);
    int32_t n = her_harm(h, t);
    if (shot == 0x31) { HER_SAFE = 120; HER_STUN = 50; n *= 3; }
    if (o != 0 && I(o + 0x420) >= 62 && I(o + 0x420) <= 64 && I(o + 0xa90) == 1) n += n / 2;
    if (I(0x9c48e1cu) != 0) n /= B(0x9c48e24u) & 0x20 ? 4 : B(0x9c48e24u) & 0x10 ? 3 : 2;
    n = spread(n);
    gc1(0x439e64, 0x46f950u, (uint32_t)n);
    if (n > 0) se(0x439ee4, I(0x9b2734cu) != 0 ? 0x263 + (uint32_t)crt_rand() % 3u : crt_rand() & 1 ? 0x201 : 0x202);
    if (I(0x9c48e1cu) != 0 && HER_HP > 0.0f) HER_STUN = 0;
    else thrown(h, push, dx, dz);
    if (n == 0 && HER_STUN > 2) HER_STUN = 2;
    if (shot != 0x26 && (shot == 0x1a || I(OWNER + 0x420) == 55)) paralyses();
    gc1(0x43a1c2, 0x4554f0u, h);
    if (!(HER_HP > 0.0f)) { HER_HP = 0.0f; W(0x9c48da0u) = 0x3f000000u; I(0x9b273e8u) = 1; }
    const uint32_t a[5] = { W(0x9c48d90u), W(0x9c48d94u), W(0x9c48d98u), (uint32_t)n, 5 };
    gcn(0x43a212, 0x4469b0u, 5, a);
    switch (SHOT) {
    case 9: se(0x43a259, 0x14b); break;
    case 13: case 0x33: case 0x34: case 0x35: case 0x27: se(0x43a259, 0x155); break;
    case 14: se(0x43a259, 0x15e); break;
    default: se(0x43a259, 0x13f);
    }
    puff(0x43a27b, px, py, pz, 1, 0x3e4ccccdu, 1);
    puff(0x43a28e, px, py, pz, 25, 0x3e4ccccdu, 1);
    return 1;
}

static int32_t strong(int32_t shot) { return shot == 2 || shot == 3 || shot == 4 || shot == 0x16 || shot == 0x19; }
static void at_shot(uint32_t site, uint32_t h, uint32_t kind) { puff(site, W(h + 0x58), W(h + 0x5c), W(h + 0x60), kind, 0x3e4ccccdu, 1); }
static void thing_gives(uint32_t o, int32_t n)       /* what was in it, once */
{
    char b[256];
    if (I(o + 0x8c) != 0 || gc0(0x43a7c2, 0x44b770u) == 0) return;
    gc3(0x43a7de, 0x4c238fu, P(b), 0x527508u, (uint32_t)n);                    /* "TREENO:%3d" */
    dbg_text_put(30, 30, b);
    I(o + 0x8c) = 1;
    if (I(o + 0x88) == 4) {
        const uint32_t kind = gc1(0x43a80a, 0x438360u, (uint32_t)n);
        if (kind == ~0u) bits_out(0x43a872, o, 3, 0x3f800000u);
        else if (gc2(0x43a821, 0x429e40u, W(0x9b272dcu), (uint32_t)n) == 0) {
            gc2(0x43a835, 0x429e10u, W(0x9b272dcu), (uint32_t)n);
            bits_out(0x43a84f, o, kind, 0);
        }
    }
    if (I(o + 0x88) == 3) bits_out(0x43a89c, o, 2, 0x3f800000u);
}
static int32_t thing_met(uint32_t h, uint32_t o, int32_t n, float dx, float dz)
{
#define BESIDE(high) bits((long double)F(o) - (long double)dx * 0.5f), bits((long double)F(o + 0x80) * (high) + F(o + 4)), bits((long double)F(o + 8) - (long double)dz * 0.5f)
    const int32_t shot = SHOT;
    if (shot == 2) W(0x9c48c00u) |= 2;
    if (I(o + 0x8c) == 0) {
        if (I(o + 0x88) == 1 && gc0(0x43a4c9, 0x44b770u) != 0) {
            I(o + 0x8c) = 1;
            if (n % 3 == 0) bits_out(0x43a506, o, 0, 0x3f800000u);
            if (n % 3 == 1) gc5(0x43a525, 0x4467c0u, OWN, W(o), W(o + 4), W(o + 8), 10);
        }
        if ((I(o + 0x88) == 0 || I(o + 0x88) == 2) && gc0(0x43a53c, 0x44b770u) != 0) { I(o + 0x8c) = 1; bits_out(0x43a568, o, 1, 0x3f800000u); }
    }
    if (I(o + 0x88) == 1) {
        I(o + 0x24) = 0;
        puff(0x43a5c4, BESIDE(0.5f), 21, W(o + 0x7c), 6);
        se(0x43a5ce, 0x159);
    } else se(0x43a5e9, I(o + 0x88) == 21 ? 0x180 : 0x169);
    if (I(o + 0x88) == 0) puff(0x43a639, BESIDE(20.5f), 22, W(o + 0x7c), 6);
    if (I(o + 0x260) == -1) { if (I(o + 0x88) != 1) at_shot(0x43a672, h, 1); return 1; }
    if (I(o + 0x260) > 0) I(o + 0x260) -= shot == 2 || shot == 3 ? 1 : shot == 4 || shot == 0x16 ? 2 : 5;
    if (I(o + 0x260) > 0) { at_shot(0x43a8c5, h, 1); return 1; }
    const int32_t kind = I(o + 0x88);
    I(o + 0x260) = 0;
    if (kind == 7 || kind == 8) { I(o + 0x264) = 2; gc1(0x43a7ac, 0x437ef0u, o); }
    else if (kind == 21) {
        I(o + 0x88) = -1;
        for (int32_t i = 0; i != 5; i++) {
            const float up = (float)((long double)i * 4.0f);
            puff(0x43a73d, W(o), bits((long double)rand01() + up + F(o + 4)), W(o + 8), 2, 0x3ecccccdu, 1);
            puff(0x43a767, W(o), bits((long double)rand01() + up + F(o + 4)), W(o + 8), 15, 0x3f4ccccdu, 1);
        }
    } else { I(o + 0x264) = 1; at_shot(0x43a797, h, 2); }
    thing_gives(o, n);
    return 1;
}
static int32_t things(uint32_t h)
{
    const int32_t shot = SHOT;
    for (int32_t n = 0; n != 100; n++) {
        const uint32_t o = 0x9ce3728u + 668u * (uint32_t)n;
        switch (I(o + 0x88)) { case -1: case 5: case 6: case 9: case 10: case 11: case 12: case 13: case 18: case 19: continue; }
        if (I(o + 0x264) != 0) continue;
        if (I(o + 0x88) == 1 && !strong(shot)) continue;
        if (met_before(o + 0x26c, ID)) continue;
        const uint32_t t = 0x527108u + 36u * W(o + 0x88);
        const float dx = (float)((long double)F(o) - F(h + 0x58));
        const long double dy = (long double)F(o + 4) - F(h + 0x5c);
        float dz = (float)((long double)F(o + 8) - F(h + 0x60));
        not_zero(dx, &dz);
        if (!((long double)F(t + 12) * F(o + 0x7c) > flat(dx, dz) - RADIUS)) continue;
        if (!(dy < 0.0f) || !(dy > -((long double)F(t + 16) * F(o + 0x7c)))) continue;
        W(o + 0x26c + 4 * W(o + 0x294)) = ID;
        I(o + 0x24) = 5;
        I(o + 0x294) = (I(o + 0x294) + 1) % 10;
        if ((I(o + 0x88) == 7 || I(o + 0x88) == 8) && !strong(shot) && shot != 0x1b) continue;
        return thing_met(h, o, n, dx, dz);
    }
    return 0;
}

/* FUN_00438480 */
int32_t shot_hits(uint32_t h)
{
    I(0x9dbe5c8u) = 0;
    if (I(0x9b273e8u) > 0 || I(0x9b273ecu) > 0) return 0;
    if ((SIDE == 0 || SIDE == 2) && HER_HP > 0.0f && actors(h)) return 1;
    if ((SIDE == 1 || SIDE == 2) && HER_SAFE == 0) { const int32_t r = her(h); if (r >= 0) return r; }
    return SIDE == 1 ? 0 : things(h);
}
