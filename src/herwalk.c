/* herwalk.c — src/herwalk.h. Names: leads. */
#include "herwalk.h"
#include "gate.h"
#include "pacer.h"
#include "x87.h"
#include <string.h>

#define I(a) (*(int32_t *)(uintptr_t)(a))
#define W(a) (*(uint32_t *)(uintptr_t)(a))
#define F(a) (*(float *)(uintptr_t)(a))
#define P(x) ((uint32_t)(uintptr_t)(x))
#define HER_X F(0x9c48d90u)
#define HER_Y F(0x9c48d94u)
#define HER_Z F(0x9c48d98u)
#define STEP_X F(0x9c48d9cu)
#define STEP_Y F(0x9c48da0u)
#define STEP_Z F(0x9c48da4u)
#define FLOOR F(0x9c48c10u)
#define GROUND 0x9c48e30u                            /* ground_hit: normal, +12 y, +16 triangle, +20 mesh */
#define GROUND_N F(GROUND + 4)
#define GROUND_Y F(GROUND + 12)
#define TRIANGLE(hit) (0x5e1490u + 0x2f8020u * W((hit) + 20) + 152u * W((hit) + 16))
#define KIND(t) I((t) + 0x90)                        /* 0 plain, 1 2 7 not to be walked on */
#define PI 3.1415927410125732f

static uint32_t bits(long double v) { float f = (float)v; uint32_t u; __builtin_memcpy(&u, &f, 4); return u; }
static long double size(long double v) { return v < 0.0f ? -v : v; }
static long double speed(void) { return x87_fsqrt((long double)STEP_Z * STEP_Z + (long double)STEP_X * STEP_X); }
static uint32_t kept(uint32_t site, uint32_t c, long double r, long double reach) { return gc3(site, 0x46ca00u, c, bits(r), bits(reach)); }

/* actors and objects she may not walk into */
static uint32_t round_bodies(void)
{
    static const struct { uint32_t site; uint16_t at; uint8_t whole; } k_parts[6] = {   /* kind 34's */
        { 0x46cf29, 0x6c4, 0 }, { 0x46cf59, 0x6d0, 0 }, { 0x46cf89, 0x6dc, 0 }, { 0x46cfb9, 0x6e8, 0 }, { 0x46cfdd, 0x70c, 1 }, { 0x46d001, 0x718, 1 } };
    uint32_t bent = 0;
    for (uint32_t e = 0x57fd30u; e != 0x5d8d30u; e += 2848) {
        if (I(e + 0x424) == 0 || I(e + 0xaa4) > 0 || F(e + 0x440) < -70.0f || I(e + 0xab4) != 0) continue;
        const uint32_t row = 0x5249f8u + 100u * W(e + 0x420);
        if (I(row) == 0 && I(0x9c48ed0u) == 20) continue;
        const long double h = (long double)F(row + 0x2c) * F(row + 0x24), r = (long double)F(row + 0x28) * F(row + 0x24);
        bent |= kept(0x46cedd, e + 0x3ec, r, h + h);
        if (I(e + 0x420) == 34 && I(0x9c48e28u) == 0)
            for (int i = 0; i != 6; i++) bent |= kept(k_parts[i].site, e + k_parts[i].at, k_parts[i].whole ? r : r * 0.3f, k_parts[i].whole ? h : h * 0.6f);
        if (I(e + 0x420) == 5) bent |= kept(0x46d031, e + 0x6c4, r, h + h);
        if (I(e + 0x420) == 6) bent |= kept(0x46d061, e + 0x6d0, r, h + h);
    }
    for (uint32_t o = 0x9ce37b0u; o != 0x9cf3ca0u; o += 668) {
        const int32_t id = I(o), now = I(o + 0x1dc);
        if (id == -1 || now == 1 || now == 3) continue;
        const uint32_t row = 0x527108u + 36u * (uint32_t)id;
        if (id == 0 || id == 2) {                    /* the nearer, the stronger: full within twice its size */
            const long double dx = (long double)F(o - 0x88) - HER_X, dz = (long double)F(o - 0x80) - HER_Z, wl = (long double)F(o - 12) * F(row + 12);
            const float d = (float)x87_fsqrt(dz * dz + dx * dx), w = (float)wl;
            if (wl * 3.0f > d) {
                const long double full = (long double)w + w;
                F(0x9c48ef4u) = d < full ? 0.0f : (float)(((long double)d - full) / w);
            }
        }
        if (I(row + 24) != 0) bent |= kept(0x46d151, o - 0x88, (long double)F(o - 12) * F(row + 12), (long double)F(o - 8) * F(row + 16));
    }
    return bent;
}

static int32_t foot(uint32_t site, const uint32_t *from)
{
    const uint32_t a[7] = { from[0], from[1], from[2], W(0x9c48d9cu), W(0x9c48da0u), W(0x9c48da4u), GROUND };
    return (int32_t)gcn(site, 0x46cdb0u, 7, a);
}
static int steep(void) { return size(GROUND_N) < 0.05f; }
/* may she stand on what `footing` found */
static int walkable(void)
{
    const int32_t kind = KIND(TRIANGLE(GROUND));
    return kind != 1 && kind != 2 && !(kind == 0 && steep());
}
/* the edge of the triangle under her that the step crosses: x z, x z */
static int edge_crossed(uint32_t site, const uint32_t *from, float *edge)
{
    const uint32_t t = TRIANGLE(GROUND);
    const uint32_t step[4] = { from[0], from[2], bits((long double)STEP_X + F(P(from))), bits((long double)STEP_Z + F(P(from) + 8)) };
    for (uint32_t k = 0; k != 3; k++) {
        const uint32_t next = (k + 1) % 3;
        edge[0] = -F(t + 0x18 + 4 * k); edge[1] = F(t + 0x38 + 4 * k);
        edge[2] = -F(t + 0x18 + 4 * next); edge[3] = F(t + 0x38 + 4 * next);
        if (gc2(site, 0x42fb10u, P(step), P(edge)) != 0) return 1;
    }
    return 0;
}
/* the step turned along it. again: the second look compares x with x (retail's slip: always the same angle) */
static void along(const float *edge, int again)
{
    const float v = (float)speed();
    const long double ex = (long double)edge[0] - edge[2], ezl = (long double)edge[1] - edge[3];
    const float ez = (float)ezl, len = (float)x87_fsqrt(ex * ex + ezl * ez);
    long double x = ex * v / len, z = (long double)ez * v / len;
    const long double a = x87_fpatan(STEP_X, STEP_Z) + PI, b = x87_fpatan(x, again ? x : z) + PI, d = a < b ? b - a : a - b;
    if (!(d < 1.5707963705062866f) && !(d > 4.71238899230957f)) { z = -z; x = -x; }
    STEP_Z = (float)z;
    STEP_X = (float)x;
}
static void shown(uint32_t site, uint32_t text, int col, int row, long double v)
{
    char b[256];
    const double d = (double)v;
    uint32_t a[4] = { P(b), text };
    memcpy(&a[2], &d, 8);
    gcn(site, 0x4c238fu, 4, a);
    dbg_text_put(col, row, b);
}
static void told(uint32_t site, uint32_t text)
{
    char b[256];
    gc3(site, 0x4c238fu, P(b), text, 0);
    dbg_text_put(0, 10, b);
}

/* 1: she may take the step (bent along a ledge if need be) */
static int stepped(const uint32_t *from)
{
    float edge[4];
    const int32_t r = foot(0x46d20f, from);
    if (r == 0) return 0;
    told(0x46d252, 0x52cd2cu);                       /* "GROUND A" */
    I(0x9c48eccu) = 0;
    if (r != 1) return 1;
    const int32_t kind = KIND(TRIANGLE(GROUND));
    if (kind != 1 && kind != 2) return 1;
    I(0x9c48eccu) = 1;
    if (FLOOR > GROUND_Y) return 1;
    I(0x9c48eccu) = 0;
    told(0x46d332, 0x52cd20u);                       /* "GROUND B" */
    if (edge_crossed(0x46d3db, from, edge)) {
        along(edge, 0);
        const int32_t s = foot(0x46d5bb, from);
        if (s == 2 || (s != 0 && walkable())) return 1;
    }
    foot(0x46d41b, from);
    if (!edge_crossed(0x46d4b3, from, edge)) return 0;
    along(edge, 1);
    const int32_t s = foot(0x46d741, from);
    if (s == 0) return 0;
    if (s == 2 || walkable()) return 1;
    STEP_Z = (float)((long double)STEP_Z * -0.4f);   /* back off */
    STEP_X = (float)((long double)STEP_X * -0.4f);
    return foot(0x46d81c, from) == 1 && walkable();
}

/* 24 feelers: eight ways at three heights */
static void off_walls(void)
{
    for (int32_t i = 0; i != 24; i++) {
        uint32_t hit[24] = { 0 };
        float t = 0.0f;
        const long double a = (long double)(i & 7) * 0.7853981852531433f;
        const float dx = (float)(x87_fsin(a) * 1.5f), dz = (float)(x87_fcos(a) * 1.5f);
        const uint32_t v[8] = { W(0x9c48d90u), bits((long double)HER_Y + (i >= 16 ? 2.0f : i >= 8 ? 1.0f : 0.7f)), W(0x9c48d98u), bits(dx), 0, bits(dz), P(&t), P(hit) };
        if (gcn(0x46d97a, 0x42f110u, 8, v) == 0) continue;
        const int32_t kind = KIND(TRIANGLE(P(hit)));
        const float n = F(P(hit) + 4);
        if (kind == 1 || kind == 2 || kind == 7 || (kind == 0 && size(n) < 0.75f)) {
            const long double in = 1.0f - (long double)t;
            HER_X = (float)(HER_X - in * dx);
            HER_Z = (float)(HER_Z - in * dz);
        }
        shown(0x46da60, 0x52cd18u, 0, 27, n);        /* "N %f " */
        shown(0x46da8c, 0x52cd0cu, 0, 26, t);        /* "LEN %f " */
    }
}

static void fallen(void)
{
    if (gc4(0x46dac7, 0x42ebd0u, W(0x9c48d90u), W(0x9c48d94u), W(0x9c48d98u), GROUND) != 1) {   /* nothing under her */
        const long double y = (long double)STEP_Y + HER_Y;
        W(0x9c48c14u) = 0xc2c80000u; W(0x9c48c10u) = 0xc2c80000u;   /* -100 */
        HER_Y = y < -100.0f ? -100.0f : (float)y;
        return;
    }
    W(0x9c48c14u) = W(GROUND + 12);
    shown(0x46dafb, 0x52cd04u, 30, 15, STEP_Y);      /* "VEL %f" */
    const long double y = (long double)STEP_Y + HER_Y;
    const uint32_t t = TRIANGLE(GROUND);
    HER_Y = (float)y;
    FLOOR = GROUND_Y;
    if (y < GROUND_Y) HER_Y = GROUND_Y;
    if (STEP_Y > 0.0f) {                             /* her head */
        uint32_t hit[24] = { 0 };
        float far = 0.0f;
        const uint32_t v[8] = { W(0x9c48d90u), bits((long double)HER_Y + 3.200000047683716f), W(0x9c48d98u), 0, 0x3f000000u, 0, P(&far), P(hit) };
        if (gcn(0x46dbb6, 0x42f110u, 8, v) != 0) {
            STEP_Y = 0.0f;
            HER_Y = (float)(HER_Y - (1.0f - (long double)far) * 0.5f);
        }
    }
    if (HER_Y == GROUND_Y && (size(GROUND_N) < 0.5f || KIND(t) == 1 || KIND(t) == 2 || KIND(t) == 7)) {   /* slides down */
        STEP_X = (float)((long double)F(GROUND) * 0.1f + STEP_X);
        STEP_Z = (float)(STEP_Z - (long double)F(GROUND + 8) * 0.1f);
    }
}

/* FUN_0046cdb0 */
int32_t footing(float x, float y, float z, float dx, float dy, float dz, uint32_t hit)
{
    if (dx != 0.0f || dy != 0.0f || dz != 0.0f) { I(hit + 20) = 0; I(hit + 16) = 0; }
    if (gc4(0x46ce16, 0x42ebd0u, bits((long double)x + dx), bits((long double)y + dy), bits((long double)z + dz), hit) == 1) return 1;
    I(hit + 20) = 0; I(hit + 16) = 0;
    W(hit + 12) = 0xc2c80000u;
    return 2;
}

/* FUN_0046ce40 */
void her_walk(void)
{
    if (round_bodies() != 0) {
        const long double v = speed();
        if (v > 0.05f) {                             /* no faster than that along a body */
            STEP_X = (float)((long double)STEP_X * 0.05f / v);
            STEP_Z = (float)((long double)STEP_Z * 0.05f / v);
        }
    }
    const uint32_t from[3] = { W(0x9c48d90u), W(0x9c48d94u), W(0x9c48d98u) };
    int in_air = 0;
    if (stepped(from)) {
        in_air = HER_Y > FLOOR;
        if (I(0x9c48f58u) <= 0) {
            const float part = I(0x9c48f54u) > 0 ? 0.5f : 1.0f;
            HER_X = (float)((long double)STEP_X * part + HER_X);
            HER_Z = (float)((long double)STEP_Z * part + HER_Z);
        }
    }
    off_walls();
    fallen();
    if (HER_Y > FLOOR && (STEP_Y > 0.0f || !((long double)FLOOR + 0.5f > HER_Y))) return;
    W(0x9c48d94u) = W(0x9c48c10u);                   /* on the ground */
    if (in_air) gc1(0x46dd0f, 0x47b710u, I(0x9c48e28u) > 0 ? 0x168u : 0x140u);
    if (STEP_Y < 0.0f) STEP_Y = 0.0f;
}
