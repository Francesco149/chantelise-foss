/* effecttick.c — src/effecttick.h. Names: leads. */
#include "effecttick.h"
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
#define FAIRY_X F(0x9c48c1cu)
#define FAIRY_Y F(0x9c48c20u)
#define FAIRY_Z F(0x9c48c24u)
#define VIEW_ANGLE F(0x9e6dd7cu)
#define CASTING I(0x9c48e0cu)
#define HELD_UP I(0x9b27360u)
#define SLOT (0x9c3c368u + 17068u * W(0x9b272acu))

static uint32_t bits(long double v) { float f = (float)v; uint32_t u; __builtin_memcpy(&u, &f, 4); return u; }
static void se(uint32_t site, uint32_t id) { gc1(site, 0x47b710u, id); }
static void puff(uint32_t site, uint32_t x, uint32_t y, uint32_t z, uint32_t kind, uint32_t size, uint32_t n)
{
    const uint32_t a[7] = { 0, x, y, z, kind, size, n };
    gcn(site, 0x443b50u, 7, a);
}

/* ---- the fish in the water ---- */
#define S(o) (s + (uint32_t)(o))
#define TO_X F(S(0x00))                              /* the place it keeps to */
#define TO_Z F(S(0x08))
#define AT_X F(S(0x0c))
#define AT_Y F(S(0x10))
#define AT_Z F(S(0x14))
#define SPEED F(S(0x18))
#define DIR F(S(0x1c))
#define HIGH F(S(0x20))
#define WANT F(S(0x24))
#define KIND I(S(0x2c))
#define SIZE F(S(0x34))
#define PULL F(S(0x38))
#define LEFT I(S(0x3c))
#define STATE I(S(0x44))
#define SPAN I(S(0x48))
#define CLOCK I(S(0x4c))
#define FRAME I(S(0x1e0))
#define FISH(i) (0x9ce2808u + 484u * (i))
#define CARD(k) (0x5109a8u + 820u * (uint32_t)(k))   /* the item kinds' table */

static double towards(uint32_t site, float a, float want, uint32_t step)
{
    const uint32_t v[3] = { bits(a), bits(want), step };
    return g_gate.callf(site, 0x46c890u, 3, v);
}
static void chosen(uint32_t i) { W(0x9c48d4cu) = i; I(0x9c48d40u) = 0; B(0x9c48d48u) = 0; }
static int32_t may_come(uint32_t s, uint32_t i)
{
    const int32_t el = I(CARD(KIND) + 4);
    int32_t ok = 1;
    if (B(0x9c48f21u) == 4) { if (el == 0 || el == 1) ok = 0; }
    else if (B(0x9c48f21u) == 3 && el == 3) ok = 0;
    for (uint32_t j = 0; j != 8; j++)
        if (j != i && I(FISH(j) + 0x2c) != -1 && I(FISH(j) + 0x44) != 0 && I(FISH(j) + 0x44) != 2) ok = 0;
    return ok;
}
static void fish_idle(uint32_t s, uint32_t i, float dist, float toward)
{
    SPEED = 0.0f;
    CLOCK++;
    if (CLOCK == 1) {
        WANT = (float)((long double)rand01() * 6.2831854820251465f);
        if (dist > 8.0f) WANT = (float)(((long double)rand01() - 0.5f) * 0.6283185482025146f + toward);
        SPAN = (int32_t)((uint32_t)crt_rand() % 120u + 60u);
    }
    if (CLOCK >= 60) {
        SPEED = (float)(x87_fsin((long double)(CLOCK - 60) * 3.1415927410125732f / SPAN) * 0.05000000074505806f);
        DIR = (float)towards(0x40d3fa, DIR, WANT, 0x3d00adfdu);
        if (CLOCK >= SPAN + 60) CLOCK = 0;
    }
    if (CLOCK >= 30 && CLOCK < 60 && dist < 8.0f && may_come(s, i)) { STATE = 5; CLOCK = 0; chosen(i); }
}
static void fish_held(uint32_t s, float to_x, float to_z)
{
    SPEED = 0.0f;
    CLOCK++;
    LEFT--;
    if (CLOCK % 60 == 1 && B(0x9c48d48u) == 0 && I(0x9c48d40u) == 0) { I(0x9c48d40u) = 32; B(0x9c48d48u) = 0; }
    if (LEFT == 1) {                                 /* it lets go */
        B(0x9c48d48u) = 1;
        I(0x9c48d40u) = 16;
        B(0x9c48d49u) = B(CARD(KIND) + 0x30);
        puff(0x40d6c6, bits(to_x), W(S(4)), bits(to_z), 145, 0x3e19999au, 12);
        se(0x40d6d0, 0x141);
        se(0x40d6ed, crt_rand() & 1 ? 0x1d9 : 0x1da);
    }
    if (B(0x9c48d48u) != 0) {
        const long double v = (long double)PULL - 0.10000000149011612f;
        PULL = v < 0.5f ? 0.5f : (float)v;
    } else {
        long double c = x87_fcos((long double)I(0x9c48d40u) * 0.09817477315664291f);
        if (c < 0.0f) c = -c;
        PULL = (float)(1.0f - (1.0f - c) * 0.5f);
    }
    AT_X = (float)((long double)TO_X - x87_fsin(DIR) * PULL * SIZE);
    AT_Z = (float)((long double)TO_Z - x87_fcos(DIR) * PULL * SIZE);
}
static void fish_tick(uint32_t i)
{
    const uint32_t s = FISH(i);
    if (KIND == -1) return;
    const float to_x = TO_X, to_z = TO_Z;
    const long double dx = (long double)to_x - AT_X, dz = (long double)to_z - AT_Z;
    const float toward = (float)x87_fpatan(dx, dz);
    I(S(0x30))++;
    const float dist = (float)x87_fsqrt(dz * dz + dx * dx);
    switch (STATE) {
    case 0: fish_idle(s, i, dist, toward); break;
    case 2:                                          /* gone */
        W(S(0x18)) = 0x3dcccccdu;
        DIR = (float)towards(0x40d4f8, DIR, (float)((long double)toward + 3.1415927410125732f), 0x3ea0d97cu);
        if (++I(S(0x28)) >= 96) { KIND = -1; return; }
        break;
    case 5: {
        W(S(0x18)) = 0x3d4ccccdu;
        const long double r = towards(0x40d53f, DIR, toward, 0x3e20d97cu);
        DIR = (float)r;
        if (!(dist < SIZE)) break;
        STATE = 1; CLOCK = 0;
        chosen(i);
        AT_X = (float)((long double)TO_X - x87_fsin(r) * SIZE);
        AT_Z = (float)((long double)TO_Z - x87_fcos(r) * SIZE);
        LEFT = (int32_t)((uint32_t)crt_rand() % 180u);
        if (LEFT < 30) LEFT = 2;
        break;
    }
    case 4:
        W(S(0x0c)) = W(0x9c48c1cu); W(S(0x14)) = W(0x9c48c24u);
        AT_Y = (float)((long double)FAIRY_Y + 1.100000023841858f - (long double)SIZE * 1.2000000476837158f);
        break;
    case 3: {
        const float d = (float)((long double)DIR + 0.05000000074505806f);
        SPEED = 0.0f;
        W(S(0x10)) = W(0x9c48c20u);
        DIR = d;
        AT_X = (float)((long double)FAIRY_X - x87_fsin(d) * PULL * SIZE);
        AT_Z = (float)((long double)FAIRY_Z - x87_fcos(d) * PULL * SIZE);
        break;
    }
    default: fish_held(s, to_x, to_z);
    }
    if (STATE == 1 || STATE == 3) {
        const long double v = (long double)HIGH + 0.009999999776482582f;
        HIGH = (float)v;
        if (v > 0.15000000596046448f) W(S(0x20)) = 0x3e19999au;
    } else {
        const long double v = (long double)HIGH - 0.009999999776482582f;
        HIGH = v < 0.0f ? 0.0f : (float)v;
    }
    uint32_t hit[32];                                /* what the ground query found: +0xc its height, +0x18 how, +0x1c the wall's */
    const float sx = (float)(x87_fsin(DIR) * SPEED), sz = (float)(x87_fcos(DIR) * SPEED);
    int32_t go = 1;
    if (gc4(0x40d802, 0x42ebd0u, bits((long double)sx + AT_X), W(S(0x10)), bits((long double)sz + AT_Z), P(hit)) != 0) {
        go = hit[6] == 1 && (long double)SIZE * 0.30000001192092896f + F(P(hit) + 12) < F(P(hit) + 28);
        if (!go && hit[6] == 1 && STATE == 5) STATE = 0;
    }
    if (go) { AT_X = (float)((long double)sx + AT_X); AT_Z = (float)((long double)sz + AT_Z); }
    if (STATE == 4) FRAME = I(S(0x30)) % 90 + 10;
    else { FRAME = I(S(0x30)) % 120 + 70; if (KIND == 10 || KIND == 4) FRAME = 0; }
    for (uint32_t j = 0; j != 100; j++) I(S(0x50) + 4 * j) = (int32_t)(int64_t)((long double)(FRAME * 1000) * 0.01666666753590107f);
}

/* ---- the effects ---- */
typedef struct effect {                              /* 144 bytes */
    float x, y, z, vx, vy, vz, a, b, c, ox, oy, oz;
    int32_t kind, t;
    float scale, pad3c;
    int32_t n, m;
    uint32_t pad48[18];
} effect;
#define D97 0.9700000286102295f
#define D95 0.949999988079071f
typedef long double ld;

static void age(effect *e, int32_t end) { if (++e->t == end) e->kind = 0; }
static void drift(effect *e) { e->x = (float)((ld)e->vx + e->x); e->y = (float)((ld)e->y + e->vy); e->z = (float)((ld)e->z + e->vz); }
static void drift_by(effect *e)                      /* at its own pace */
{
    e->x = (float)((ld)e->vx * e->scale + e->x);
    e->y = (float)((ld)e->scale * e->vy + e->y);
    e->z = (float)((ld)e->scale * e->vz + e->z);
}
static void slow(effect *e, float k) { e->vx = (float)((ld)e->vx * k); e->vy = (float)((ld)e->vy * k); e->vz = (float)((ld)e->vz * k); }
static void slow_flat(effect *e, float k) { e->vx = (float)((ld)e->vx * k); e->vz = (float)((ld)e->vz * k); }
static void turn(effect *e, float a, float b, float c) { e->a = (float)((ld)e->a - a); e->b = (float)((ld)e->b - b); e->c = (float)((ld)e->c - c); }
static void at(effect *e, uint32_t place) { __builtin_memcpy(&e->x, (const void *)(uintptr_t)place, 12); }
static void puff_there(const effect *e, uint32_t site, uint32_t kind, uint32_t size, uint32_t n) { puff(site, bits(e->x), bits(e->y), bits(e->z), kind, size, n); }

static void moved_to(uint32_t site, float *m, float x, float y, float z) { gc4(site, 0x481043u, P(m), bits(x), bits(y), bits(z)); }   /* D3DXMatrixTranslation */
static void turned(uint32_t site, uint32_t which, uint32_t times, float *m, float angle)
{
    float r[16];
    gc2(site, which, P(r), bits(angle));
    gc3(times, 0x4806e0u, P(m), P(r), P(m));
}
static void then_moved(uint32_t site, uint32_t times, float *m, float x, float y, float z)
{
    float r[16];
    moved_to(site, r, x, y, z);
    gc3(times, 0x4806e0u, P(m), P(r), P(m));
}
static void sparks_round(effect *e)                  /* 0x4a: about the one who casts */
{
    float m[16];
    moved_to(0x40dc96, m, 0.0f, 0.0f, 0.0f);
    turned(0x40dcaa, 0x4810c1u, 0x40dcc4, m, e->a);
    turned(0x40dcd8, 0x4811fau, 0x40dcf2, m, e->c);
    turned(0x40dd06, 0x48115du, 0x40dd20, m, e->b);
    then_moved(0x40dd38, 0x40dd52, m, 0.0f, 1.0f, 1.0f);
    e->vx = m[12]; e->vy = m[13]; e->vz = m[14];
    const ld by = (ld)e->n * 0.00019999999494757503f;
    e->a = (float)(by + e->a); e->b = (float)(by + e->b);
    const uint32_t q = 0x9c48f64u + 988u * (uint32_t)e->n;
    const int32_t fairy = e->n == -1;
    const float facing = fairy ? F(0x9c48ee4u) : F(q + 0x28);
    e->x = (float)(x87_fsin(facing) * 0.5f + (fairy ? FAIRY_X : F(q + 4)));
    e->y = (float)((ld)(fairy ? FAIRY_Y : F(q + 8)) + 1.5f);
    e->z = (float)(x87_fcos(facing) * 0.5f + (fairy ? FAIRY_Z : F(q + 12)));
    age(e, 24);
}
static void drawn_in(effect *e)                      /* 0x75: after a while to her */
{
    drift(e);
    const ld vx = (ld)e->vx * D97;
    e->vx = (float)vx; e->vy = (float)((ld)e->vy * D97); e->vz = (float)((ld)e->vz * D97);
    const float dx = (float)((ld)HER_X - e->x), dy = (float)((ld)HER_Y + 2.0f - e->y), dz = (float)((ld)HER_Z - e->z);
    if (e->t >= e->n) {
        e->vx = (float)(vx * D97 + (ld)dx * 0.019999999552965164f);
        e->vy = (float)((ld)e->vy * D97 + (ld)dy * 0.019999999552965164f);
        e->vz = (float)((ld)e->vz * D97 + (ld)dz * 0.019999999552965164f);
        if (x87_fsqrt((ld)dz * dz + (ld)dy * dy + (ld)dx * dx) < 3.0f) e->kind = 0;
    }
    age(e, 64);
}
static void closing_in(effect *e)                    /* 0x34: a shrinking turn round her, then a flash */
{
    if (e->t >= 0) {
        float m[16];
        const float px = HER_X, py = (float)((ld)HER_Y + 2.0f), pz = HER_Z, far_ = (float)((ld)(24 - e->t) * e->vx);
        moved_to(0x40e079, m, 0.0f, 0.0f, 0.0f);
        turned(0x40e08d, 0x48115du, 0x40e0aa, m, e->vy);
        turned(0x40e0be, 0x4810c1u, 0x40e0db, m, e->vz);
        then_moved(0x40e0ef, 0x40e10c, m, 0.0f, 0.0f, far_);
        e->x = (float)((ld)m[12] + px); e->y = (float)((ld)m[13] + py); e->z = (float)((ld)m[14] + pz);
        e->vz = (float)((ld)e->vz + 0.05000000074505806f);
    }
    if (++e->t == 24) { puff_there(e, 0x40e167, 53, 0x3e4ccccdu, 1); e->kind = 0; }
}
static void ray_out(effect *e)                       /* 0x35 */
{
    if (e->t >= 0) {
        float m[16];
        const float px = HER_X, py = (float)((ld)HER_Y + 2.0f), pz = HER_Z;
        moved_to(0x40e1b1, m, 0.0f, 0.0f, 0.0f);
        turned(0x40e1c5, 0x48115du, 0x40e1dc, m, e->b);
        turned(0x40e1f0, 0x4810c1u, 0x40e207, m, e->c);
        then_moved(0x40e21b, 0x40e232, m, 0.0f, 0.0f, 1.0f);
        e->vx = m[12]; e->vy = m[13]; e->vz = m[14];
        e->x = px; e->y = py; e->z = pz;
    }
    age(e, 48);
}
static void at_fairy(effect *e)
{
    if (HELD_UP > 0) {                               /* in her sister's hands */
        const ld a = 0.3141592741012573f - (ld)VIEW_ANGLE;
        e->x = (float)(x87_fcos(a) * 1.5f + FAIRY_X);
        e->y = (float)((ld)FAIRY_Y + 1.5f);
        e->z = (float)((ld)FAIRY_Z - x87_fsin(a) * 1.5f);
    } else { e->x = FAIRY_X; e->y = (float)((ld)FAIRY_Y + 2.5f); e->z = FAIRY_Z; }
}
static void gathering(effect *e)                     /* 0x20: the light while she casts */
{
    const int32_t mode = I(0x9b27358u);
    if (mode == 3) { e->x = FAIRY_X; e->y = (float)((ld)FAIRY_Y + 1.5f); e->z = (float)((ld)FAIRY_Z - 0.5f); }
    else at_fairy(e);
    e->t++;
    if (mode == 3) { if (e->t == 192) e->kind = 0; return; }
    if ((e->t & 3) == 0) puff_there(e, 0x40e431, 33, 0x3f800000u, ~0u);
    if (CASTING == 0 && HELD_UP == 0) e->kind = 0;
}
static void gathered(effect *e)                      /* 0x21: its motes; m: of a shot */
{
    const uint32_t q = 0x9cb0008u + 276u * (uint32_t)e->m;
    if (e->m != -1) at(e, q + 0x58); else at_fairy(e);
    e->a = (float)((ld)e->a + 0.15000000596046448f);
    const int32_t t = e->t++;
    e->vx = 0.0f; e->vz = 0.0f;
    e->vy = (float)(x87_fcos((ld)t * 0.02454369328916073f) * 0.20000000298023224f + (ld)(e->m - 127) * 0.0020000000949949026f - (ld)t * 0.004999999888241291f);
    if (e->m != -1 ? I(q) == 0 : CASTING == 0 && HELD_UP == 0) e->kind = 0;
    if (e->t == 32) e->kind = 0;
}
static void screw(effect *e)                         /* 0x3d */
{
    e->t++;
    if (e->t >= 0) {
        const ld u = (ld)(e->t - 2 * e->m) * 0.03999999910593033f, m = e->m;
        const float wide = (float)((m * 0.20000000298023224f + 2.0f) * e->scale);
        e->b = (float)((ld)e->vx + e->b);
        e->x = (float)(x87_fsin(u) * wide + e->ox);
        e->y = (float)((m * 0.5f + e->vy) * e->scale + e->oy);
        e->z = (float)(x87_fcos(u) * wide + e->oz);
    }
    if (e->t == e->n * 270 / 100) e->kind = 0;
}
static void homing(effect *e)                        /* 0x6c: out, then back to a point */
{
    if (e->t < 20) { drift(e); e->vy = (float)((ld)e->vy * 0.9800000190734863f + 0.019600000232458115f); }
    else if (e->t < 120) {
        const ld x = (ld)e->vx + e->x;
        e->x = (float)x; e->y = (float)((ld)e->y + e->vy); e->z = (float)((ld)e->z + e->vz);
        e->vx = (float)(-x * 0.0008166666957549751f + (ld)e->vx * 0.9800000190734863f);
        e->vy = (float)((1.5f - (ld)e->y) * 0.0008166666957549751f + (ld)e->vy * 0.9800000190734863f);
        e->vz = (float)((-1.0f - (ld)e->z) * 0.0008166666957549751f + (ld)e->vz * 0.9800000190734863f);
    }
    age(e, 600);
}
static void round_her(effect *e, float lift, int32_t end)   /* 0x22, 0x3c */
{
    if (e->t >= 0) {
        const ld ox = (ld)e->vx + e->ox;
        e->ox = (float)ox; e->oy = (float)((ld)e->oy + e->vy); e->oz = (float)((ld)e->oz + e->vz);
        e->vy = (float)((ld)e->vy + lift);
        e->x = (float)(ox + HER_X); e->y = (float)((ld)HER_Y + e->oy); e->z = (float)((ld)e->oz + HER_Z);
        slow(e, D97);
    }
    age(e, end);
}
static void to_her_hand(effect *e)                   /* 6 .. 9: from the side of the screen to where the spells turn round her */
{
    const ld a = 2.38761043548584f - (ld)VIEW_ANGLE;
    const int16_t form = *(int16_t *)(uintptr_t)(SLOT + 0x26);
    const float px = (float)(x87_fsin(a) * 6.0f + F(0x9e6dd08u)), py = (float)((ld)HER_Y + 1.0f);
    const ld pz = x87_fcos(a) * 6.0f + F(0x9e6dd10u), m = e->m;
    const ld b = (form == 2 ? (ld)3.1415927410125732f : form == 3 ? m * 3.1415927410125732f + 1.5707963705062866f : m * 2.094395160675049f + 3.1415927410125732f) - VIEW_ANGLE;
    const float qx = (float)(x87_fsin(b) * 1.5f + HER_X), qy = (float)((ld)HER_Y + 0.5f);
    const ld qz = x87_fcos(b) * 1.5f + HER_Z;
    ld w = (ld)e->t * 0.07999999821186066f;
    if (w > 1.0f) w = 1.0f;
    e->t++;
    e->x = (float)(((ld)qx - px) * w + px);
    const ld arc = x87_fsin(w * 3.1415927410125732f);
    e->y = (float)(arc + arc + ((ld)qy - py) * w + py);
    e->z = (float)((qz - pz) * w + pz);
    if (CASTING == 0) e->kind = 0;
}
static void on_actor(effect *e)                      /* 0x1a: while it is stunned */
{
    const uint32_t a = 0x57fd30u + 2848u * (uint32_t)e->m;
    int32_t stays = 0;
    if (I(a + 0x424) != 0 && I(a + 0xaa4) <= 0) { at(e, a + 0x3e0); stays = I(a + 0x430) > 0 || I(a + 0xac8) > 0; }
    e->t++;
    if (!stays) { puff_there(e, 0x40f820, 1, 0x3e4ccccdu, 1); e->kind = 0; }
}

static void effect_tick(effect *e)
{
    const int32_t k = e->kind;
    switch (k) {
    case 0x31: if (e->t >= 0) { drift(e); slow(e, D97); } age(e, 24); break;
    case 0x43: case 0x53: case 0x01: case 0x5e: case 0x02: case 0x03: case 0x52: case 0x40: case 0x65: case 0x66: case 0x73: case 0x77: case 0x94:
        drift(e); slow(e, D97); age(e, 24); break;
    case 0x60: if (e->t < 400) e->t++; if (e->t == 2400) e->kind = 0; break;
    case 0x63: {
        const ld ox = (ld)e->vx + e->ox;
        e->ox = (float)ox; e->oy = (float)((ld)e->vy + e->oy); e->oz = (float)((ld)e->vz + e->oz);
        e->x = (float)(ox + HER_X); e->y = (float)((ld)e->oy + HER_Y + 2.0f); e->z = (float)((ld)e->oz + HER_Z);
        age(e, 24); break;
    }
    case 0x78: case 0x95: {
        const uint32_t a = 0x57fd30u + 2848u * (uint32_t)e->m;
        const ld ox = (ld)e->vx + e->ox;
        e->ox = (float)ox; e->oy = (float)((ld)e->vy + e->oy); e->oz = (float)((ld)e->vz + e->oz);
        e->x = (float)(ox + F(a + 0x3ec)); e->y = (float)((ld)e->oy + F(a + 0x3f0) + (k == 0x78 ? 2.0f : 5.0f)); e->z = (float)((ld)e->oz + F(a + 0x3f4));
        age(e, 24); break;
    }
    case 0x68: drift(e); age(e, 48); break;
    case 0x69: case 0x6a: drift(e); slow(e, 0.9800000190734863f); age(e, 128); break;
    case 0x79: drift(e); slow(e, 0.9980000257492065f); age(e, 305); break;
    case 0x5d: age(e, e->n + 62); break;
    case 0x4a: sparks_round(e); break;
    case 0x75: drawn_in(e); break;
    case 0x36: case 0x74: case 0x4e:
        drift(e); slow_flat(e, D97); e->vy = (float)((ld)e->vy * D97 - 0.019999999552965164f); age(e, e->n); break;
    case 0x34: closing_in(e); break;
    case 0x35: ray_out(e); break;
    case 0x2c:
        if (e->t > 0) { e->x = (float)((ld)e->x - e->vx); e->y = (float)((ld)e->y - e->vy); e->z = (float)((ld)e->z - e->vz); }
        age(e, 24); break;
    case 0x29: drift(e); slow_flat(e, D97); e->vy = (float)(((ld)e->vy - 0.0020000000949949026f) * D97); age(e, 40); break;
    case 0x41: case 0x62:
        e->t++;
        e->x = HER_X; e->y = F(0x9c48c10u); e->z = HER_Z;
        if (k == 0x41 ? e->t == 100 : I(0x9c48ebcu) < 60) e->kind = 0;
        break;
    case 0x61: case 0x72: case 0x50: age(e, 300); break;
    case 0x20: gathering(e); break;
    case 0x21: gathered(e); break;
    case 0x4b: e->b = (float)((ld)e->vx + e->b); age(e, e->m + 40); break;
    case 0x55: e->b = (float)((ld)e->vx + e->b); age(e, 144); break;
    case 0x4c: e->b = (float)((ld)e->vx + e->b); age(e, 40); break;
    case 0x33: case 0x4d: case 0x3e: e->a = (float)((ld)e->vx + e->a); age(e, 48); break;
    case 0x51: e->a = (float)((ld)e->vx * 0.5f + e->a); age(e, 32); break;
    case 0x57: e->a = (float)((ld)e->vx * 0.5f + e->a); age(e, 160); break;
    case 0x3d: screw(e); break;
    case 0x32: e->a = (float)((ld)e->a + 0.20000000298023224f); age(e, 64); break;
    case 0x45: case 0x6d: drift(e); slow_flat(e, D97); e->vy = (float)(((ld)e->oy + e->vy) * D97); age(e, k == 0x45 ? 128 : e->m); break;
    case 0x6e:                                       /* it falls out as a stone */
        e->t++;
        if (e->t <= 100) drift(e);
        if (e->t == 100) {
            const uint32_t colour = gc0(0x40e7bf, 0x4383c0u);
            const uint32_t a[7] = { 0x9c48b88u, bits(e->x), bits(e->y), bits(e->z), colour, 1, 0 };
            gcn(0x40e7d7, 0x446880u, 7, a);
        }
        if (e->t == 116) e->kind = 0;
        break;
    case 0x6c: homing(e); break;
    case 0x1f: case 0x64: drift(e); slow_flat(e, D97); e->vy = (float)(((ld)e->vy - 0.0010000000474974513f) * D97); age(e, 32); break;
    case 0x23: e->x = HER_X; e->y = (float)((ld)HER_Y + 0.10000000149011612f); e->z = HER_Z; age(e, 48); break;
    case 0x22: round_her(e, 0.0020000000949949026f, 32); break;
    case 0x3c: round_her(e, -0.0020000000949949026f, 48); break;
    case 0x5a:
        if (e->t >= 0) {
            e->oy = (float)((ld)e->oy + e->vy);
            e->vy = (float)((ld)e->vy + 0.004000000189989805f);
            e->x = (float)((ld)HER_X + e->ox); e->y = (float)((ld)HER_Y + e->oy); e->z = (float)((ld)HER_Z + e->oz);
            slow(e, D97);
        }
        age(e, 48); break;
    case 0x2d:
        if (e->t >= 0) { drift(e); slow_flat(e, D97); e->vy = (float)((ld)e->vy * D97 + 0.0019400001037865877f); }
        age(e, 64); break;
    case 0x24: age(e, 256); break;
    case 0x2a: age(e, 8); break;
    case 0x12: case 0x13: case 0x14:                 /* from a placed thing, once it is open */
        if (I(0x9ce398cu + 668u * (uint32_t)e->n) == 1) {
            e->m++;
            if (k != 0x14) { e->y = (float)((ld)e->scale * e->vy + e->y); e->vy = (float)((ld)e->vy - 0.029999999329447746f); }
            if (e->m == 60) e->kind = 0;
        }
        e->t++; break;
    case 0x54: age(e, 120); break;
    case 0x05: case 0x5c: case 0x6f: case 0x0a: case 0x0b: case 0x0c:
        if (e->t > 0) { drift_by(e); slow(e, D95); if (k != 0x5c && k != 0x6f) e->c = (float)((ld)e->c + 0.10000000149011612f); }
        age(e, 24); break;
    case 0x67:
        if (e->t > 0) {
            drift_by(e);
            e->vx = (float)((ld)e->vx * D95);
            const ld vz = (ld)e->vz * 0.9900000095367432f;
            e->vz = (float)vz;
            e->vy = (float)((ld)e->vy * D95 + 0.009999999776482582f);
            e->c = (float)(vz * 0.10000000149011612f + e->c);
        }
        age(e, 128); break;
    case 0x0d: case 0x0e: case 0x2b: case 0x1b: case 0x3b: case 0x76: if (e->t > 0) { drift_by(e); slow(e, D95); } age(e, 32); break;
    case 0x59: if (e->t > 0) { drift_by(e); slow(e, 1.0499999523162842f); } age(e, 32); break;
    case 0x11: e->vx = (float)((ld)e->vy + e->vx); age(e, 48); break;
    case 0x25: case 0x26: case 0x27: case 0x28: case 0x37: case 0x38: case 0x39: case 0x3a: case 0x46: case 0x47: case 0x48: case 0x49:
    case 0x7a: case 0x7b: case 0x7c: case 0x7d: case 0x7e: case 0x7f: case 0x80: case 0x81: case 0x82: case 0x83: case 0x84:
    case 0x86: case 0x87: case 0x88: case 0x89: case 0x8a: case 0x8b: case 0x8c: case 0x8d: case 0x8e: case 0x8f: case 0x90:
        if (e->t >= 0) { drift_by(e); slow_flat(e, D95); e->vy = (float)(((ld)e->vy - 0.019999999552965164f) * D95); }
        e->c = (float)((ld)e->c + e->b);
        e->b = (float)((ld)e->b * D97);
        age(e, 32); break;
    case 0x0f: if (e->t >= 0) { drift_by(e); slow(e, 0.8999999761581421f); } age(e, 16); break;
    case 0x71:                                       /* 0x6a at twice the pace */
        e->x = (float)((ld)e->vx + e->vx + e->x); e->y = (float)((ld)e->vy + e->vy + e->y); e->z = (float)((ld)e->vz + e->vz + e->z);
        slow(e, 0.9604000449180603f);
        e->t += 2;
        if (e->t >= 128) e->kind = 0;
        break;
    case 0x18: {
        const ld vy = x87_fsin(e->b) * 0.029999999329447746f;
        e->vy = (float)vy;
        e->x = (float)((ld)e->vx * e->scale + e->x); e->y = (float)(vy * e->scale + e->y); e->z = (float)((ld)e->vz * e->scale + e->z);
        turn(e, 0.05000000074505806f, 0.029999999329447746f, 0.05000000074505806f);
        age(e, 1240); break;
    }
    case 0x4f:                                       /* leaves in the wind */
        if (I(0x9b27458u) > 0) { e->vx = (float)(x87_fsin(F(0x9b2745cu)) * 1.399999976158142f); e->vz = (float)(x87_fcos(F(0x9b2745cu)) * 1.399999976158142f); }
        if (e->t < e->m) { drift_by(e); turn(e, 0.05000000074505806f, 0.029999999329447746f, 0.05000000074505806f); }
        age(e, 200); break;
    case 0x58: if (e->t < e->m) { drift_by(e); e->b = (float)((ld)e->b + 0.019999999552965164f); } age(e, 1240); break;
    case 0x3f: case 0x56: drift_by(e); turn(e, 0.05000000074505806f, 0.029999999329447746f, 0.05000000074505806f); age(e, 1240); break;
    case 0x15: case 0x16:
        drift_by(e); slow_flat(e, D95);
        e->vy = (float)(((ld)e->vy - 0.009999999776482582f) * 0.9200000166893005f);
        if (k == 0x15) { turn(e, 0.029999999329447746f, 0.009999999776482582f, 0.029999999329447746f); age(e, 124); }
        else { turn(e, 0.05000000074505806f, 0.029999999329447746f, 0.05000000074505806f); age(e, 224); }
        break;
    case 0x10: case 0x91:
        drift_by(e); slow_flat(e, 0.9200000166893005f);
        e->vy = (float)(((ld)e->vy - (ld)e->n * 0.003000000026077032f) * 0.9200000166893005f);
        age(e, 24); break;
    case 6: case 7: case 8: case 9: to_her_hand(e); break;
    case 0x19: case 0x42: case 0x1e: drift_by(e); age(e, 16); break;
    case 0x5b: drift_by(e); age(e, 32); break;
    case 0x44: age(e, 40); break;
    case 0x6b: drift_by(e); age(e, 160); break;
    case 0x2f:                                       /* until the map is won */
        e->t++;
        if (e->m == 0) { if (gc0(0x40f5fe, 0x447d80u) != 0) { e->m = 1; e->t = 0; } break; }
        if (++e->m == 30) se(0x40f61d, 0x17e);
        if (e->m == 96) e->kind = 0;
        break;
    case 0x30: drift_by(e); e->t++; break;
    case 0x2e: drift_by(e); age(e, 56); break;
    case 0x1d: {                                     /* beside a shot */
        const uint32_t q = 0x9cb0008u + 276u * (uint32_t)e->m;
        e->x = (float)((ld)F(q + 0x58) + e->vx); e->y = (float)((ld)F(q + 0x5c) + e->vy); e->z = (float)((ld)F(q + 0x60) + e->vz);
        age(e, 13); break;
    }
    case 0x5f: case 0x92: age(e, 13); break;
    case 0x04: case 0x70: case 0x1c: drift_by(e); e->c = (float)((ld)e->c + 0.10000000149011612f); age(e, k == 0x70 ? 32 : 16); break;
    case 0x1a: on_actor(e); break;
    }
}

/* FUN_0040d2e0 */
void effects_tick(void)
{
    for (uint32_t i = 0; i != 8; i++) fish_tick(i);
    for (uint32_t i = 0; i != 4096; i++) effect_tick((effect *)(uintptr_t)(0x9d2e598u + 144u * i));
}
