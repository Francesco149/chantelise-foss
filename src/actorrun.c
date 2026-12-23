/* actorrun.c — src/actorrun.h */
#include "actorrun.h"
#include "ground.h"
#include "rng.h"
#include "crt.h"
#include "gate.h"
#include "x87.h"
#include "retail_data.h"

#define I(a) (*(int32_t *)(uintptr_t)(a))
#define W(a) (*(uint32_t *)(uintptr_t)(a))
#define F(a) (*(float *)(uintptr_t)(a))
#define L(a) ((long double)F(a))
#define ACTORS 0x57fd30u
#define SIZE 0xb20u
#define END (ACTORS + 128 * SIZE)
#define KIND(e) I((e) + 0x420)
#define STATE(e) I((e) + 0x424)                      /* 0 free, 1 alive, 2 dying */
#define HP(e) F((e) + 0x428)
#define X(e) ((e) + 0x3ec)                           /* its place; +0x3f8 its speed */
#define V(e) ((e) + 0x3f8)
#define ANGLE(e) ((e) + 0x41c)
#define HOLDER(e) I((e) + 0x9cc)                     /* the actor that holds it, -1 none */
#define AGE(e) I((e) + 0xa1c)
#define AWAY(e) I((e) + 0xaa4)                       /* 1 asleep until she is near, 2 too far; 0 runs */
#define ROW(k) (0x5249f8u + 100u * (uint32_t)(k))    /* the kinds' table: +0 3D, +4 sprite, +0x24 size, +0x28 width, +0x2c eye height */
static uint32_t bits(long double v) { float f = (float)v; uint32_t u; __builtin_memcpy(&u, &f, 4); return u; }
static void sound(uint32_t site, uint32_t id) { gc1(site, 0x47b710u, id); }
static void effect(uint32_t site, uint32_t x, uint32_t y, uint32_t z, uint32_t kind, uint32_t size)
{
    uint32_t a[7] = { 0, x, y, z, kind, size, 1 };
    gcn(site, 0x443b50u, 7, a);
}
static void down(uint32_t a) { if (I(a) > 0) I(a)--; }
static void copy3(uint32_t to, uint32_t from) { for (uint32_t i = 0; i != 12; i += 4) W(to + i) = W(from + i); }

/* loose: flies, falls, lands; sinks away from tick 100 on */
static void loose(uint32_t e, uint32_t ray, uint32_t shake, uint32_t snd, uint32_t image)
{
    ground_hit h;
    F(X(e)) = (float)(L(V(e)) + F(X(e)));
    W(e + 0xab4) = 1;
    F(X(e) + 4) = (float)(L(X(e) + 4) + F(V(e) + 4));
    F(X(e) + 8) = (float)(L(X(e) + 8) + F(V(e) + 8));
    const uint32_t a[4] = { W(X(e)), W(X(e) + 4), W(X(e) + 8), (uint32_t)(uintptr_t)&h };
    F(V(e)) = (float)(L(V(e)) * 0.98f);
    F(V(e) + 8) = (float)(L(V(e) + 8) * 0.98f);
    F(V(e) + 4) = (float)(L(V(e) + 4) * 0.98f - 0.03f);
    if (gcn(ray, 0x42ebd0u, 4, a) != 0 && !(F(X(e) + 4) > h.y)) {
        W(V(e)) = 0; F(X(e) + 4) = h.y; W(V(e) + 4) = 0; W(V(e) + 8) = 0;
    }
    if (I(e + 0xa20) < 20) I(e + 0xa20)++;
    if (I(e + 0xa20) == 18) { gc4(shake, 0x446a90u, 16, 4, 4, 0x3f800000u); sound(snd, 328); gc1(image, 0x458e40u, 32); }
    AGE(e)++;
    if (AGE(e) >= 100) {
        long double y = (long double)(100 - AGE(e)) * 0.2f;
        F(X(e) + 4) = (float)y;
        if (!(y >= -10.0f)) F(X(e) + 4) = -10.0f;
    }
}
static void held(uint32_t e)
{
    const uint32_t by = ACTORS + SIZE * (uint32_t)HOLDER(e);
    copy3(X(e), X(by));
    W(ANGLE(e)) = W(ANGLE(by));
}

/* kinds 5, 6: one of a pair of hands (lead), let go 30 ticks after its clock starts */
static void hand_tick(uint32_t e, int32_t kind)
{
    W(e + 0x9c0) = 1;
    if (HOLDER(e) == -1) loose(e, 0x42d738, 0x42d797, 0x42d7a1, 0x42d7a8);
    else {
        held(e);
        if (AGE(e) != 0 && ++AGE(e) == 30) {
            long double a = F(ANGLE(e));
            AGE(e) = 0; HOLDER(e) = -1; W(V(e) + 4) = 0x3e4ccccdu;
            a = kind == 6 ? a + 1.5707964f : a - 1.5707964f;
            F(V(e)) = (float)(x87_fsin(a) * 0.4f);
            F(V(e) + 8) = (float)(x87_fcos(a) * 0.4f);
            const uint32_t at = e + 0x6c4 + 12u * (uint32_t)(kind == 6 ? 6 : 5);
            effect(0x42d8ed, W(at), W(at + 4), W(at + 8), 15, 0x3f4ccccdu);
            effect(0x42d90d, W(at), W(at + 4), W(at + 8), 2, 0x3ecccccdu);
            int n = 0;
            for (uint32_t o = ACTORS; o != END; o += SIZE) n += (KIND(o) == 6 || KIND(o) == 5) && !(HP(o) > 0.0f);
            if (n == 1) sound(0x42d95d, 540);
            else if (n == 2) sound(0x42d95d, 541);
        }
    }
    down(e + 0x1c); down(e + 0x43c); down(e + 0x434); down(e + 0xac8);
    if (HOLDER(e) != -1 && STATE(ACTORS + SIZE * (uint32_t)HOLDER(e)) != 2) I(e + 0x394)++;
}

/* kinds 48 49 91 92 94 95: parts of a bigger one */
static void part_tick(uint32_t e)
{
    W(e + 0x9c0) = 1;
    if (STATE(e) == 2) gc1(0x42d9ee, 0x42b6c0u, e);  /* actor_die */
    else if (HOLDER(e) == -1) loose(e, 0x42da9c, 0x42dafb, 0x42db05, 0x42db0c);
    else {
        held(e);
        if (AGE(e) != 0 && ++AGE(e) >= 0) { AGE(e) = 0; HOLDER(e) = -1; W(V(e) + 4) = 0x3e4ccccdu; }
    }
    down(e + 0x1c); down(e + 0x43c); down(e + 0x434); down(e + 0xac8);
}

static void clips_tick(uint32_t e, int32_t kind, uint32_t row)
{
    if (W(row) == 0) {
        if (W(e + 0xac8) == 0) gc2(0x42d542, 0x46c800u, e, W(row + 4));   /* anim_step */
        return;
    }
    const uint32_t now = W(e + 0x2c);                /* the two clips fade into each other */
    if (now == 0) {
        long double k = L(e + 0x28) - 0.1f;
        F(e + 0x28) = (float)k;
        if (!(k >= 0.0f)) F(e + 0x28) = 0.0f;
    } else {
        long double k = L(e + 0x28) + 0.1f;
        F(e + 0x28) = (float)k;
        if (k > 1.0f) F(e + 0x28) = 1.0f;
    }
    if (kind == 4 && W(e + 0x30 + 4 * now) == 0) {   /* its steps */
        if (W(e + 0x50 + 4 * now) == 0x42dc0000u) sound(0x42d5ab, 366);
        if (W(e + 0x50 + 4 * now) == 0x425c0000u) sound(0x42d5c2, 366);
    }
    const uint32_t n = kind == 4 || kind == 29 ? 2 : 8;
    for (uint32_t i = 0; i != n; i++) F(e + 0x50 + 4 * i) = (float)(L(e + 0x50 + 4 * i) + 1.0f);
}

static void one(uint32_t e, uint32_t i)
{
    long double dx = L(0x9c48d90u) - F(e + 0x410);
    float dy = (float)(L(0x9c48d94u) - F(e + 0x414));
    long double dz = L(0x9c48d98u) - F(e + 0x418);
    float dz2 = (float)(dz * dz);
    dx *= dx;
    long double q = (long double)dy * dy + dx + dz2, r = dx + dz2;
    float far = (float)q;                            /* from its home to her */
    const uint32_t row = ROW(KIND(e));
    if (q > 0.0f) far = (float)x87_fsqrt(far);
    if (r > 0.0f) r = x87_fsqrt(r);
    if (I(e + 0xaac) > 0) { I(e + 0xaac)--; return; }
    if (AWAY(e) == 1) {
        if (I(e + 0xa9c) != 0) { if (!(r >= 40.0f)) AWAY(e) = 0; }
        else if (!(far >= 40.0f) && !((!(dy >= 0.0f) ? -dy : dy) >= 10.0f)) AWAY(e) = 0;
    }
    if (AWAY(e) == 2 && !(r > 100.0f)) AWAY(e) = 0;
    if (AWAY(e) == 0 && r > 100.0f) AWAY(e) = 2;
    if (AWAY(e) > 0) return;
    long double in = L(e + 0xaa8) + 0.05f;           /* it fades in */
    F(e + 0xaa8) = (float)in;
    if (in > 1.0f) F(e + 0xaa8) = 1.0f;
    down(e + 0xac4); down(e + 0xae4);
    if (I(e + 0xac0) > 0) {                          /* poisoned (lead): a tenth of +0x42c a second, 1..20 */
        I(e + 0xac0)--;
        W(e + 0x20) = 1;
        if (I(e + 0xac0) % 20 == 0) {
            uint32_t z = bits(((long double)rand01() - 0.5f) * 0.5f + F(X(e) + 8)), y = bits(L(X(e) + 4) + 2.0f);
            uint32_t x = bits(((long double)rand01() - 0.5f) * 0.5f + F(X(e)));
            effect(0x42d463, x, y, z, 59, 0x3e19999au);
        }
        if (I(e + 0xac0) % 60 == 0 && HP(e) > 0.0f) {
            long double k = L(e + 0x42c) * 0.1f;
            if (!(k >= 1.0f)) k = 1.0f;
            else if (k > 20.0f) k = 20.0f;
            gc4(0x42d4d2, 0x42a210u, e, (uint32_t)(int32_t)k, 4, 1);
        }
    } else W(e + 0x20) = 0;
    const int32_t kind = KIND(e);
    if (kind == 48 || kind == 49 || kind == 91 || kind == 92 || kind == 94 || kind == 95) { part_tick(e); return; }
    if (kind == 6 || kind == 5) { hand_tick(e, kind); return; }
    clips_tick(e, kind, row);
    down(e + 0x1c); down(e + 0x43c); down(e + 0x430); down(e + 0xac8);
    if (STATE(e) == 2) gc1(0x42d665, 0x42b6c0u, e);  /* actor_die */
    else if (STATE(e) == 1) gc1(0x42d671, 0x42af80u, e);   /* actor_think */
    gc3(0x42d684, 0x42c860u, e, i, bits(far));       /* actor_move */
}

/* a kind 15 and any other actor that overlap push each other apart */
static int pushes(uint32_t e) { return STATE(e) != 0 && AWAY(e) <= 0 && W(e + 0xab4) == 0; }
static void push(uint32_t e, uint32_t o)
{
    float dx = (float)(L(X(e)) - F(X(o)));
    long double dz = L(X(e) + 8) - F(X(o) + 8), d = dz * dz + (long double)dx * dx;
    if (d > 0.0f) d = x87_fsqrt(d);
    else dz = d = 0.01f;
    const uint32_t a = ROW(KIND(e)), b = ROW(KIND(o));
    long double r = (L(b + 0x28) * F(b + 0x24) + L(a + 0x28) * F(a + 0x24)) * 0.5f;
    if (d >= r) return;
    r = (r - d) * 0.5f;
    long double px = r * dx / d;
    float pxf = (float)px;
    F(X(e)) = (float)(px + F(X(e)));
    long double pz = dz * r / d;
    F(X(e) + 8) = (float)(pz + F(X(e) + 8));
    F(X(o)) = (float)(L(X(o)) - pxf);
    F(X(o) + 8) = (float)(L(X(o) + 8) - pz);
}

/* FUN_00478c50: how deep a point lies in the view (0x9e88978: the view matrix; its third column) */
static long double depth_in_view(float x, float y, float z)
{
    return L(0x9e88980u) * x + L(0x9e88990u) * y + L(0x9e889a0u) * z + L(0x9e889b0u);
}
/* the point to aim at (+0x3e0), and how far it is (the sort's key, lead) */
static void eye(uint32_t e)
{
    W(e + 0x440) = 0;
    const int32_t k = KIND(e);
    if (STATE(e) == 0 || k < 0) return;
    const uint32_t x = W(X(e)), y = W(X(e) + 4), z = W(X(e) + 8), to = e + 0x3e0;
    W(to) = x;
    F(to + 4) = (float)(L(ROW(k) + 0x2c) * F(ROW(k) + 0x24) + F(X(e) + 4));
    W(to + 8) = z;
    if (k == 35) copy3(to, e + 0x730);
    if (k == 5) copy3(to, e + 0x700);
    if (k == 6) copy3(to, e + 0x70c);
    if ((k == 49 || k == 92 || k == 95) && HOLDER(e) != -1) copy3(to, e + 0x6f4);
    if ((k == 48 || k == 91 || k == 94) && HOLDER(e) != -1) copy3(to, e + 0x700);
    const union { uint32_t w[3]; float f[3]; } at = { { x, y, z } };
    F(e + 0x440) = (float)depth_in_view(at.f[0], at.f[1], at.f[2]);
}

static void dies(uint32_t site, uint32_t e)
{
    sound(site, 319);
    W(e + 0x428) = 0; W(e + 0xa8c) = 0; W(e + 0xaa0) = 0;
    STATE(e) = 2;
}

/* FUN_0042d220 */
void actors_run(void)
{
    gc0(0x42d22a, 0x429e80u);
    for (uint32_t i = 0; i != 128; i++) if (STATE(ACTORS + SIZE * i) != 0) one(ACTORS + SIZE * i, i);
    for (uint32_t e = ACTORS; e != END; e += SIZE)
        if (pushes(e) && KIND(e) == 15) for (uint32_t o = ACTORS; o != END; o += SIZE) if (o != e && pushes(o)) push(e, o);
    for (uint32_t e = ACTORS; e != END; e += SIZE) eye(e);
    for (uint32_t e = ACTORS; e != END; e += SIZE) {
        if (STATE(e) != 1) continue;
        const int32_t low = I(W(0x9c5af10u) + 0x1b18);   /* the map's bottom, -1000: none */
        if (((long double)low > F(X(e) + 4) || (low == -1000 && W(e + 0x9e8) == 1)) && W(ROW(KIND(e))) == 0) dies(0x42df41, e);
    }
}

/* FUN_00420dd0: +0x2c the clip pair's live side, +0x30.. the clips, +0x50.. their clocks */
void clips_fade(uint8_t *p, int32_t a, int32_t b, int32_t c, int32_t d)
{
    const uint32_t e = (uint32_t)(uintptr_t)p, now = W(e + 0x2c), next = now ^ 1;
    const int32_t want[4] = { a, b, c, d };
    int same = 1;
    for (uint32_t i = 0; i != 4; i++) same &= I(e + 0x30 + 8 * i + 4 * now) == want[i];
    if (same) return;
    for (uint32_t i = 0; i != 4; i++) {
        const uint32_t clip = e + 0x30 + 8 * i, clock = e + 0x50 + 8 * i;
        const int keeps = I(clip + 4 * now) == want[i];
        I(clip + 4 * next) = want[i];
        W(clock + 4 * next) = keeps ? W(clock + 4 * now) : 0;
    }
    W(e + 0x2c) = next;
    F(e + 0x28) = next == 0 ? 1.0f : 0.0f;
}

/* one spark on a ring that faces the camera; by kind: 111, 95, else 92 (inlined in each AI) */
void actor_sparks(uint32_t site, uint32_t e, int32_t cold, int32_t dark)
{
    const uint32_t row = ROW(KIND(e));
    const int32_t kind = KIND(e);
    long double r = (long double)rand01() * 3.1415927f;
    float c = (float)(x87_fcos(r) * F(row + 0x24)), a = (float)(1.5707964f - L(0x9e6dd7cu)), b = (float)(3.1415927f - L(0x9e6dd7cu));
    long double sb = x87_fsin(b), cb = x87_fcos(b);
    float x = (float)(x87_fsin(a) * c + (sb + sb) + F(X(e)));
    float y = (float)(x87_fsin(r) * F(row + 0x24) * 0.75f + L(row + 0x24) * 2.8f + F(X(e) + 4));
    float z = (float)(x87_fcos(a) * c + (cb + cb) + F(X(e) + 8));
    if (kind == cold) effect(site, bits(x), bits(y), bits(z), 111, bits(L(row + 0x24) * 0.125f));
    else if (kind == dark) effect(site, bits(x), bits((long double)y - L(row + 0x24) * 0.8f), bits(z), 95, bits(L(row + 0x24) * 0.25f));
    else effect(site, bits(x), bits(y), bits(z), 92, bits(L(row + 0x24) * 0.125f));
}

/* FUN_00422b00 */
void ai_422b00(uint8_t *p)
{
    const uint32_t e = (uint32_t)(uintptr_t)p;
    long double dx = L(0x9c48d90u) - F(X(e)), dz = L(0x9c48d98u) - F(X(e) + 8), q = dx * dx + dz * dz;
    float far = q > 0.0f || q < 0.0f ? (float)x87_fsqrt(q) : 0.01f;
    W(e + 0xabc) = 1;
    if (*(uint8_t *)(uintptr_t)(e + 0x394) & 1) actor_sparks(0x422c8b, e, 42, 43);
    W(e + 0x9c8) = 1; W(e + 0x9c0) = 1;
    if (W(e + 0xa18) != 0) return;
    W(e + 0xad0) = 1;
    AGE(e)++;
    F(X(e) + 4) = (float)(8.0f - (long double)AGE(e) * 0.0125f);
    const uint32_t at = 0x5d8d30u + 2400u * W(e + 0xa24) + 192u * W(e + 0xa28);
    W(X(e)) = W(at); W(X(e) + 8) = W(at + 4); W(ANGLE(e)) = W(at + 8);
    W(e + 0x9bc) = 1;
    gc2(0x422d2a, 0x46c7d0u, e, 0);                  /* anim_set */
    if (!(F(X(e) + 4) >= 0.0f) || (!(far >= 3.0f) && !(F(X(e) + 4) >= 3.0f))) dies(0x422d6e, e);
}

/* FUN_0046ec70 */
void notice(int32_t id, int32_t ticks)
{
    if (W(0x9c5a954u) == 1 && I(0x9b27370u) >= 200) return;
    if (I(0x9b27368u) > 0 && I(0x9b27370u) >= 200) return;
    W(0x9b27368u) = 1; I(0x9b27370u) = id; I(0x9b2736cu) = ticks;
}
