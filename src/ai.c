/* ai.c — src/ai.h */
#include "ai.h"
#include "actor.h"
#include "actorrun.h"
#include "ground.h"
#include "crt.h"
#include "rng.h"
#include "gate.h"
#include "x87.h"
#include "retail_data.h"

#define A(p) ((uint32_t)(uintptr_t)(p))
#define I32(p) (*(int32_t *)(void *)(p))
#define E(o) (*(float *)(void *)(e + (o)))         /* +0x3ec x y z, +0x3f8 speed, +0x410 home, +0x3dc the ground, +0x41c yaw */
#define I(o) I32(e + (o))
#define KIND I(0x420)
#define VARIANT I(0xa90)
#define ON_GROUND (E(0x3f0) == E(0x3dc))
#define S_WINGS 0x4dfef8u                            /* the boss's two lines (the exe's strings) */
#define S_SHAVES 0x4dfeacu
#define S_ALGO 0x4dfe88u                             /* "ALGO:%d  " */
#define SHOOT 0x4426c0u                              /* (e, pattern, 1) */

RETAIL_STATIC(0x9c48d90, const float, s_pl_pos, [3]);
RETAIL_STATIC(0x9b27394, int32_t, s_stage_phase, );  /* audio.c */
RETAIL_STATIC(0x9b27398, int32_t, s_stage_t, );

static void clip(uint8_t *e, int32_t state) { anim_set((anim_rec *)(void *)e, state); }
static void shoot(uint32_t site, uint8_t *e, uint32_t pattern) { gc3(site, SHOOT, A(e), pattern, 1); }
static void push(uint8_t *e, float yaw, float k)
{
    E(0x3f8) = (float)(x87_fsin(yaw) * k + E(0x3f8));
    E(0x400) = (float)(x87_fcos(yaw) * k + E(0x400));
}

/* FUN_0041bae0 */
uint8_t *model_clip(uint8_t *e, int32_t c)
{
    int32_t s = I(0x2c);
    if (I(0x30 + 4 * s) != c) {
        s ^= 1;
        I(0x2c) = s;
        E(0x28) = s != 0 ? 0.0f : 1.0f;
        I(0x30 + 4 * s) = c;
        I(0x50 + 4 * s) = 0;
    }
    return e;
}

/* FUN_0041bbd0 */
void turn_to_player(uint8_t *e, float step)
{
    long double want = x87_fpatan((long double)s_pl_pos[0] - E(0x3ec), (long double)s_pl_pos[2] - E(0x3f4)), dl = (long double)E(0x41c) - want;
    float d = (float)dl;
    long double a = !(dl >= 0.0f) ? -(long double)d : d, b = !(d >= 0.0f) ? -(long double)d : d;
    if (!(a >= step) || b > (long double)3.1415927f - step) E(0x41c) = (float)want;
    else {
        int up = want > E(0x41c) ? !(want - E(0x41c) >= 3.1415927f) : d >= 3.1415927f;
        E(0x41c) = (float)(up ? (long double)step + E(0x41c) : (long double)E(0x41c) - step);
    }
    if (E(0x41c) > 3.1415927f) E(0x41c) = (float)((long double)E(0x41c) - 6.2831855f);
    else if (!(E(0x41c) >= -3.1415927f)) E(0x41c) = (float)((long double)E(0x41c) + 6.2831855f);
}

/* ---- FUN_0041e260: state +0xa18, its ticks +0xa1c ---- */
static void hopper_walk(uint8_t *e)
{
    clip(e, 0);
    if (++I(0xa1c) == 1) {                           /* towards a point 8 from the player (kind 51: from its home) */
        long double al = (long double)rand01() * 6.2831855f;
        float a = (float)al;
        long double sl = x87_fsin(al) * 8.0f, cl = x87_fcos(a) * 8.0f;
        float s = (float)sl, c = (float)cl;
        long double x = sl + s_pl_pos[0], z = cl + s_pl_pos[2];
        if (KIND == 51) { x = (long double)s + E(0x410); z = (long double)c + E(0x418); }
        E(0x41c) = (float)x87_fpatan(x - E(0x3ec), z - E(0x3f4));
        I(0xa24) = crt_rand() & 0x3f;
        if (VARIANT == 2 || VARIANT == 3) I(0xa24) = crt_rand() & 7;
    }
    int32_t v = VARIANT, wait = v == 3 ? 0 : 30, more = v == 3 ? 10 : 30, t = I(0xa1c);
    if (t < wait) return;
    t -= wait;
    if (ON_GROUND && (t == 2 || t == 18 || t == 34)) E(0x3fc) = 0.3f;
    if (v == 2 ? t >= 18 : v == 3 && (I(0xa24) & 1)) turn_to_player(e, 0.1f);
    if (t >= 1 && t < 40) push(e, E(0x41c), 0.02f);
    if (t < I(0xa24) + more) return;
    I(0xa1c) = 0;
    if (ON_GROUND) I(0xa18) = KIND == 27 || KIND == 51 ? 2 : 1;
}
static void hopper_jump(uint8_t *e)
{
    if (++I(0xa1c) == 10) shoot(0x41e354, e, 16);
    if (I(0xa1c) < 1) return;
    int32_t v = VARIANT, t = I(0xa1c) - 1;
    if (v == 1) { if (t == 1) E(0x3fc) = 0.6f; }
    else if (v == 2 || v == 3) { if (t == 1) E(0x3fc) = 0.8f; }
    else {
        long double vy = (long double)E(0x3fc) * 0.7f;
        E(0x3fc) = (float)vy;
        if (t < 15) E(0x3fc) = (float)(vy + 0.17f);
    }
    if (t >= 1 && t < 40) push(e, E(0x41c), v == 1 ? 0.08f : 0.04f);
    if (t == (v == 3 ? 60 : 90)) { I(0xa1c) = 0; I(0xa18) = 0; }
}
void ai_hopper(uint8_t *e)
{
    int32_t st = I(0xa18);
    I(0x3d8) = 191;
    switch (st) {
    case 10:                                         /* back home */
        E(0x3f8) = (float)(((long double)E(0x410) - E(0x3ec)) * 0.05f);
        E(0x400) = (float)(((long double)E(0x418) - E(0x3f4)) * 0.05f);
        if (++I(0xa1c) == 90) { I(0xa1c) = 0; I(0xa18) = 0; }
        break;
    case 0: hopper_walk(e); break;
    case 1: hopper_jump(e); break;
    case 2:
        ++I(0xa1c);
        for (int32_t k = 20; k != 100; k += 8) if (I(0xa1c) == k) shoot(0x41e320, e, KIND == 27 ? 29 : 30);
        if (I(0xa1c) == 100) { I(0xa1c) = 0; I(0xa18) = 0; }
        break;
    }
}

/* FUN_0041c5f0 */
void ai_41c5f0(uint8_t *e)
{
    int32_t t;
    switch (I(0xa18)) {
    case 0:
        clip(e, 0);
        if (++I(0xa1c) == 1) {
            long double a = (long double)rand01() * 6.2831855f;
            E(0x41c) = (float)x87_fpatan(x87_fsin(a) * 8.0f + s_pl_pos[0] - E(0x3ec), x87_fcos(a) * 8.0f + s_pl_pos[2] - E(0x3f4));
            I(0xa24) = (crt_rand() & 0x3f) + (VARIANT == 0 ? 10 : 30);
        }
        t = I(0xa1c);
        if (t < 0) return;
        push(e, E(0x41c), 0.01f);
        if (t < I(0xa24)) return;
        I(0xa1c) = 0;
        if (ON_GROUND) I(0xa18) = VARIANT == 0 ? 1 : VARIANT == 1 ? 2 : 3;
        return;
    case 1:
        ++I(0xa1c);
        clip(e, 7);
        if (I(0xa1c) == 10) { shoot(0x41c634, e, 16); E(0x3fc) = 0.6f; }
        t = I(0xa1c);
        if (t < 1) return;
        if (!ON_GROUND) push(e, E(0x41c), 0.02f);
        if (t == 41) { I(0xa1c) = 0; I(0xa18) = 0; }
        return;
    case 2:
        ++I(0xa1c);
        clip(e, 8);
        if (I(0xa1c) == 10) { shoot(0x41c6e1, e, 32); E(0x3fc) = 1.0f; I(0xa70) = I(0x41c); }
        t = I(0xa1c);
        if (t < 10) return;
        if (!ON_GROUND) {
            E(0x41c) = (float)((long double)E(0x41c) + 0.4f);
            push(e, E(0xa70), 0.05f);
        }
        if (t == 51) { I(0xa1c) = 0; I(0xa18) = 0; }
        return;
    case 3:
        clip(e, 6);
        ++I(0xa1c);
        for (int32_t k = 20; k != 52; k += 4) if (I(0xa1c) == k) shoot(0x41c7ae, e, 20);
        if (I(0xa1c) == 64) { I(0xa1c) = 0; I(0xa18) = 0; }
        return;
    }
}

/* FUN_00426f60: ticks +0xa20 */
void ai_426f60(uint8_t *e)
{
    I(0xab8) = 1; I(0xabc) = 1;
    if (I(0xa1c) > 0) return;
    switch (I(0xa18)) {
    case 0: break;
    case 1:
        if (++I(0xa20) == 120) {
            I(0xa20) = 0; I(0xa18) = 2;
            clip(e, 2);
            E(0x41c) = (float)((long double)E(0x41c) + 3.1415927f);
        }
        return;
    case 2: {
        long double yaw = (long double)E(0x41c) + 0.001f;
        ++I(0xa20);
        E(0x41c) = (float)yaw;
        E(0x3f8) = (float)(x87_fsin(yaw) * 0.05f);
        E(0x400) = (float)(x87_fcos(yaw) * 0.05f);
        if (I(0xa20) == 120) { I(0xa20) = 0; I(0xa18) = 1; clip(e, 0); }
        return;
    }
    default: return;
    }
    clip(e, 0);
    if (KIND == 60) {
        ++I(0xa20);
        if (VARIANT != 2 && s_stage_phase == 1) {
            int32_t t = s_stage_t;
            clip(e, t >= 230 && t < 400 ? 2 : 0);
            if (t < 190) E(0x400) = 0.05f;
        }
    } else E(0x41c) = 3.1415927f;
    if (KIND == 57) {
        int32_t t = ++I(0xa20), i = I(0xa14);
        E(0x41c) = (float)((long double)i * 0.7853982f);
        if (t == 10 * i) { I(0xa20) = 0; I(0xa18) = 2; clip(e, 2); }
    }
}

/* FUN_00427130 */
void ai_427130(uint8_t *e)
{
    int32_t v = VARIANT;
    I(0xa5c) = 1;
    I(0x41c) = (int32_t)(v == 0 ? 0xc0490fdbu : v == 1 ? 0xc00cbe4cu : v == 3 || v == 4 ? 0x3fc90fdbu : 0x80000000u);   /* -pi, -2.2, pi / 2, -0 */
}

/* FUN_00427190 */
void ai_427190(uint8_t *e)
{
    long double dx = (long double)E(0x3ec) - s_pl_pos[0], dz = (long double)E(0x3f4) - s_pl_pos[2];
    I(0xab8) = 1; I(0xabc) = 1;
    float d = (float)(dz * dz + dx * dx);
    if (d > 0.0f) d = (float)x87_fsqrt(d);
    switch (I(0xa18)) {
    case 0:
        clip(e, 0);
        if (++I(0xa20) == 1) I(0xa24) = (crt_rand() & 0x3f) + 64;
        if (!(d >= 10.0f)) { clip(e, 4); I(0xa18) = 1; I(0xa20) = 0; }
        return;
    case 1: {
        if (I(0xa20) != 180 || d > 15.0) I(0xa20)++;
        int32_t t = I(0xa20);
        push(e, E(0x41c), 0.02f);
        E(0x41c) = (float)((long double)E(0x41c) + 0.02f);
        if (t < 60) E(0x3fc) = (float)((long double)E(0x3fc) + 0.02f);
        else if (t <= 180) clip(e, 5);
        else {
            long double vy = (long double)E(0x3fc) - 0.02f;
            E(0x3fc) = (float)vy;
            if (!(vy >= -0.2f)) E(0x3fc) = -0.2f;
        }
        E(0x3fc) = (float)((long double)E(0x3fc) * 0.95f);
        if (t >= 120 && !(E(0x3f0) > E(0x3dc))) { I(0xa20) = 0; I(0xa18) = 0; }
        return;
    }
    case 2:
        if (++I(0xa20) == 100) { I(0xa20) = 0; I(0xa18) = 0; }
        return;
    }
}

/* ---- batch 10: what the flyers and walkers share ---- */
typedef struct vec2l { long double x, z; } vec2l;
#define FX 0x443b50u                                 /* (0, x, y, z, kind, size, 1): an effect */
RETAIL_STATIC(0x9e6dd7c, const float, s_cam_yaw, );
RETAIL_STATIC(0x57fd30, uint8_t, s_actors, [128 * 0xb20]);
RETAIL_STATIC(0x5249f8, const float, s_kind_f, [25 * 128]);   /* the actor kinds' rows (actor.c), as floats */

static uint32_t fb(long double v) { union { float f; uint32_t u; } x; x.f = (float)v; return x.u; }
static void effect(uint32_t site, long double x, long double y, long double z, uint32_t kind, long double size)
{
    uint32_t a[7] = { 0, fb(x), fb(y), fb(z), kind, fb(size), 1 };
    gcn(site, FX, 7, a);
}
static void sound(uint32_t site, uint32_t id) { gc1(site, 0x47b710u, id); }
static void rest(uint8_t *e) { I(0xa1c) = 0; I(0xa18) = 0; }
/* the height: climbs below lo, sinks above hi, at most 0.1 a tick */
static void hover(uint8_t *e, long double lo, long double hi)
{
    if (lo > E(0x3f0)) E(0x3fc) = (float)((long double)E(0x3fc) * 0.95f + 0.019f);
    else if (!(hi >= E(0x3f0))) E(0x3fc) = (float)(((long double)E(0x3fc) - 0.02f) * 0.95f);
    if (E(0x3fc) > 0.1f) E(0x3fc) = 0.1f;
    if (!(E(0x3fc) >= -0.1f)) E(0x3fc) = -0.1f;
}
/* the followed point +0xa60 / +0xa68, 0.3 of the way to (x, z) -> its unrounded value */
static vec2l follow(uint8_t *e, float x, float z)
{
    vec2l p;
    p.x = ((long double)x - E(0xa60)) * 0.3f + E(0xa60); E(0xa60) = (float)p.x;
    p.z = ((long double)z - E(0xa68)) * 0.3f + E(0xa68); E(0xa68) = (float)p.z;
    return p;
}
static long double slot_angle(const uint8_t *e) { return (long double)((I32((uint8_t *)(uintptr_t)e + 0xa14) & 7) - 4) * 0.31415927f; }
static void accel(uint8_t *e, float dx, float dz, float k, float d)
{
    E(0x3f8) = (float)((long double)dx * k / d + E(0x3f8));
    E(0x400) = (float)((long double)dz * k / d + E(0x400));
}
static void glide(uint8_t *e, float dx, float dz, float k, float d)
{
    E(0x3f8) = (float)((long double)dx * k / d + (long double)E(0x3f8) * 0.96f);
    E(0x400) = (float)((long double)dz * k / d + (long double)E(0x400) * 0.96f);
}
/* a place r from the player, by slot and the camera's yaw; accelerates to it when over 1 away */
static void circle(uint8_t *e, float r, float k)
{
    follow(e, s_pl_pos[0], s_pl_pos[2]);
    long double a = slot_angle(e) - s_cam_yaw;
    float dx = (float)(x87_fsin(a) * r + E(0xa60) - E(0x3ec));
    long double dzl = x87_fcos(a) * r + E(0xa68) - E(0x3f4);
    float dz = (float)dzl;
    long double d2 = dzl * dz + (long double)dx * dx;
    if (!(d2 > 0.0f)) return;
    float d = (float)x87_fsqrt(d2);
    turn_to_player(e, 0.1f);
    if (d > 1.0) accel(e, dx, dz, k, d);
}
/* its other compilation (0x426a50, 0x427600): the distance rounded before the root, the turn unconditional */
static void circle_f(uint8_t *e, float r)
{
    follow(e, s_pl_pos[0], s_pl_pos[2]);
    long double a = slot_angle(e) - s_cam_yaw;
    float dx = (float)(x87_fsin(a) * r + E(0xa60) - E(0x3ec));
    long double dzl = x87_fcos(a) * r + E(0xa68) - E(0x3f4);
    float dz = (float)dzl;
    long double d2 = dzl * dz + (long double)dx * dx;
    float d = (float)d2;
    if (d2 > 0.0f) d = (float)x87_fsqrt(d);
    turn_to_player(e, 0.1f);
    if (d > 1.0) accel(e, dx, dz, 0.02f, d);
}
/* the tick +0xa20 in its period; a new random wait +0xa24 at 1 */
static int32_t period(uint8_t *e, int32_t n, int32_t mask)
{
    int32_t m = I(0xa20) % n;
    I(0xa20)++;
    if (m == 1) I(0xa24) = crt_rand() & mask;
    return m;
}
/* ... and whether the wait is over (the wait read after the redraw) */
static int due(uint8_t *e, int32_t n, int32_t mask, int32_t after)
{
    int32_t m = period(e, n, mask);
    return m == I(0xa24) + after;
}
static float player_dist(const uint8_t *q)
{
    uint8_t *e = (uint8_t *)(uintptr_t)q;
    long double dx = (long double)E(0x3ec) - s_pl_pos[0], dz = (long double)E(0x3f4) - s_pl_pos[2], d2 = dz * dz + dx * dx;
    return d2 > 0.0f ? (float)x87_fsqrt(d2) : 0.01f;
}
static void fade_alpha(uint8_t *e, int32_t d)
{
    I(0x3d8) += d;
    if (I(0x3d8) < 64) I(0x3d8) = 64;
    if (I(0x3d8) > 255) I(0x3d8) = 255;
}

/* FUN_0041e840 */
void ai_41e840(uint8_t *e)
{
    if (I(0x394) % 180 == 1) {                       /* kind 45, its group: one of three shows itself */
        uint32_t r = (uint32_t)crt_rand() % 3u;
        for (uint8_t *o = s_actors; o != s_actors + 128 * 0xb20; o += 0xb20) {
            if (I32(o + 0x424) != 1 || I32(o + 0x420) != 45 || I32(o + 0xadc) != I(0xadc)) continue;
            int32_t v = (uint32_t)I32(o + 0xae0) != r;
            I32(o + 0xab4) = v; I32(o + 0xa28) = v;
        }
    }
    int32_t kind = KIND;
    if (kind == 45) fade_alpha(e, I(0xa28) == 1 ? -4 : 4);
    long double h = kind == 86 ? 5.0f : 3.5f;
    float r = (float)((long double)VARIANT * 4.0f + 8.0f);
    hover(e, h + E(0x3dc), h + 1.0f + E(0x3dc));
    if (I(0xa18) == 0) {
        if (due(e, 160, 0x3f, 100)) { I(0xa18) = 1; clip(e, 6); return; }
        circle(e, r, 0.02f);
        clip(e, 0);
        return;
    }
    if (I(0xa18) != 1) return;
    ++I(0xa1c);
    if (kind == 86) { if (I(0xa1c) == 25) shoot(0x41ea03, e, 10); }
    else if (kind == 0) {
        for (int32_t k = 25; k != 55; k += 10) if (I(0xa1c) == k) { shoot(0x41ea22, e, 14); sound(0x41ea2c, 330); }
    } else
        for (int32_t k = 25; k != 50; k += 5) if (I(0xa1c) == k) { shoot(0x41ea4a, e, 14); sound(0x41ea54, 330); }
    if (I(0xa1c) == 20) clip(e, 7);
    if (I(0xa1c) == 120) { rest(e); clip(e, 6); }
}

/* FUN_00426a50 */
void ai_426a50(uint8_t *e)
{
    if (I(0xa18) == 0) {
        if (due(e, 160, 0x3f, 100)) { I(0xa18) = 1; clip(e, 6); return; }
        circle_f(e, 8.0f);
        clip(e, 0);
        return;
    }
    if (I(0xa18) != 1) return;
    if (++I(0xa1c) == 25) shoot(0x426a87, e, 15);
    int32_t t = I(0xa1c);
    if (t >= 15 && t < 32) push(e, E(0x41c), 0.08f);
    if (t == 60) rest(e);
}

static void walker(uint8_t *e, uint32_t se_site, uint32_t shot_site)
{
    int32_t t;
    switch (I(0xa18)) {
    case 0:
        if (due(e, 160, 0x3f, 100)) { I(0xa18) = 1; clip(e, 6); return; }
        circle_f(e, 8.0f);
        clip(e, 0);
        return;
    case 1:
        if (++I(0xa1c) == 15) sound(se_site, 327);
        if (I(0xa1c) == 25) shoot(shot_site, e, 13);
        t = I(0xa1c);
        if (t >= 15 && t < 32) push(e, E(0x41c), 0.08f);
        if (t == 60) { rest(e); clip(e, 6); }
        return;
    case 2:
        if (++I(0xa1c) == 50) { I(0xa1c) = 0; I(0xa18) = 3; clip(e, 8); }
        return;
    case 3:
        if (++I(0xa1c) == 45) { rest(e); clip(e, 2); }
        return;
    }
}

/* FUN_00427600 */
void ai_427600(uint8_t *e) { walker(e, 0x4276a9, 0x4276bf); }

/* FUN_00425da0 */
void ai_425da0(uint8_t *e)
{
    if (I(0xa18) == 0) {
        if (due(e, 160, 0x1f, 60)) { I(0xa20) = 0; I(0xa18) = 1; }
        else circle(e, 8.0f, 0.002f);
    } else if (I(0xa18) == 1) {
        ++I(0xa1c);
        for (int32_t k = 20; k != 36; k += 4) if (I(0xa1c) == k) shoot(0x425dda, e, 20);
        if (I(0xa1c) == 40) rest(e);
    }
    clip(e, 0);
}

/* FUN_00425fb0: +0xad0 / +0xad4 set while it guards (the player within 10) */
void ai_425fb0(uint8_t *e)
{
    float d = player_dist(e);
    int32_t st = I(0xa18);
    I(0xad4) = 0; I(0xad0) = 0;
    if (st == 1) {
        if (++I(0xa1c) == 13 && !(d >= 40.0f)) { shoot(0x426044, e, 33); sound(0x42604e, 535); }
        if (I(0xa1c) == 30) clip(e, 2);
        if (I(0xa1c) == 45) rest(e);
        return;
    }
    if (st != 0) return;
    int32_t m = period(e, 160, 0x3f);
    if (m == 2 || m == 20 || m == 38) E(0x3fc) = 0.4f;
    turn_to_player(e, 0.1f);
    if (m == I(0xa24) + 100) { I(0xa18) = 1; clip(e, 7); }
    else if (!(d >= 10.0f)) { clip(e, 6); I(0xad0) = 1; I(0xad4) = 1; }
    else clip(e, 0);
}

/* towards a point given unrounded in x, rounded in z (0x41cc80, 0x41f650) -> 0: there (no turn) */
static int to_point(uint8_t *e, long double x, long double zl, float *dx, float *dz, float *d)
{
    float z = (float)zl;
    *dx = (float)(x - E(0x3ec));
    long double dzl = (long double)z - E(0x3f4);
    *dz = (float)dzl;
    long double d2 = dzl * *dz + (long double)*dx * *dx;
    if (!(d2 > 0.0f)) return 0;
    *d = (float)x87_fsqrt(d2);
    turn_to_player(e, 0.1f);
    return 1;
}

/* FUN_0041f650: a flyer, dives; variant 2 keeps to its home */
void ai_41f650(uint8_t *e)
{
    if (I(0xa18) != 0) {
        if (I(0xa18) != 1) return;
        if (++I(0xa1c) == 15) shoot(0x41f687, e, 26);
        if (I(0xa1c) < 20) turn_to_player(e, 0.1f);
        int32_t t = I(0xa1c);
        if (t >= 15 && t < 55) { E(0x3fc) = -0.18f; push(e, E(0x41c), 0.08f); }
        if (t == 70) rest(e);
        return;
    }
    long double y = E(0x3dc);
    if (VARIANT == 2) y = x87_fsin((long double)I(0x394) * 0.02f) * 0.5f + E(0x414);
    hover(e, y + 3.5f, y + 4.5f);
    if (due(e, 288, 0x7f, 130)) { I(0xa18) = 1; clip(e, 6); return; }
    float a = (float)(x87_fsin((long double)(I(0xa20) + 2 * I(0xa24)) * 0.05f) * 0.62831855f + slot_angle(e));
    long double x, z;
    if (VARIANT == 2) {
        vec2l p = follow(e, E(0x410), E(0x418));
        float r = (float)(x87_fsin((long double)I(0x394) * 0.05f) * 3.0f);
        long double bl = 1.5707964f - (long double)s_cam_yaw;
        float b = (float)bl;
        x = p.x + x87_fsin(bl) * r;
        z = x87_fcos(b) * r + E(0xa68);
    } else {
        vec2l p = follow(e, s_pl_pos[0], s_pl_pos[2]);
        long double bl = (long double)a - s_cam_yaw;
        float b = (float)bl;
        x = p.x + x87_fsin(bl) * 8.0f;
        z = x87_fcos(b) * 8.0f + E(0xa68);
    }
    float dx, dz, d;
    if (to_point(e, x, z, &dx, &dz, &d) && d > 1.0) accel(e, dx, dz, 0.04f, d);
    clip(e, 0);
}

/* FUN_0041cc80: kinds 41 42 43: trails particles, charges; variant 2 keeps to its home */
void ai_41cc80(uint8_t *e)
{
    const float *k = &s_kind_f[25 * KIND];
    long double px = (long double)s_pl_pos[0] - E(0x3ec), pz = (long double)s_pl_pos[2] - E(0x3f4), d2 = pz * pz + px * px;
    float dist = 0.01f;
    if (d2 < 0.0f || d2 > 0.0f) dist = (float)x87_fsqrt(d2);
    if (e[0x394] & 1) {
        long double r = (long double)rand01() * 3.1415927f;
        float c = (float)(x87_fcos(r) * k[9]), a = (float)(1.5707964f - (long double)s_cam_yaw), b = (float)(3.1415927f - (long double)s_cam_yaw);
        long double sb = x87_fsin(b), cb = x87_fcos(b);
        float x = (float)(x87_fsin(a) * c + (sb + sb) + E(0x3ec));
        float y = (float)(x87_fsin(r) * k[9] * 0.75f + (long double)k[9] * 2.8f + E(0x3f0));
        float z = (float)(x87_fcos(a) * c + (cb + cb) + E(0x3f4));
        if (KIND == 42) effect(0x41ce07, x, y, z, 111, (long double)k[9] * 0.125f);
        else if (KIND == 43) effect(0x41ce07, x, y - (long double)k[9] * 0.8f, z, 95, (long double)k[9] * 0.25f);
        else effect(0x41ce07, x, y, z, 92, (long double)k[9] * 0.125f);
    }
    int32_t st = I(0xa18);
    I(0x9c8) = 1;
    if (st != 0) {
        if (st != 1) return;
        if (++I(0xa1c) == 15) shoot(0x41ce42, e, 16);
        if (I(0xa1c) < 25) {
            int32_t kd = KIND;
            effect(0x41cef1, E(0x3ec), (long double)k[9] * (kd == 43 ? 1.3f : 1.8f) + E(0x3f0), E(0x3f4), kd == 42 ? 111 : kd == 43 ? 95 : 92,
                   (long double)k[9] * 0.6f);
        }
        if (I(0xa1c) < 20) turn_to_player(e, 0.1f);
        int32_t t = I(0xa1c);
        if (t < 15) E(0x3fc) = 0.0f;
        else if (t < 25) { E(0x3fc) = 0.0f; push(e, E(0x41c), 0.08f); }
        else if (t < 35) E(0x3fc) = (float)((long double)E(0x3fc) + 0.01f);
        E(0x3f8) = (float)((long double)E(0x3f8) * 0.9f);
        E(0x400) = (float)((long double)E(0x400) * 0.9f);
        if (t == 50) rest(e);
        return;
    }
    if (due(e, 288, 0x7f, 130)) {
        if (!(dist >= 10.0f)) { I(0xa18) = 1; clip(e, 6); }
        return;
    }
    float yr = E(0x3dc);
    long double a = x87_fsin((long double)(I(0xa20) + 2 * I(0xa24)) * 0.05f) * 0.62831855f + slot_angle(e), tl = (long double)I(0x394);
    float tf = (float)tl, bob = (float)((x87_fsin(tl * 0.15f) + 1.0f) * 1.5f);
    long double x, z;
    if (VARIANT == 2) {
        yr = (float)(x87_fsin((long double)tf * 0.02f) * 0.5f + E(0x414));
        vec2l p = follow(e, E(0x410), E(0x418));
        float r = (float)(x87_fsin((long double)tf * 0.05f) * 1.5f);
        long double bl = 1.5707964f - (long double)s_cam_yaw;
        float b = (float)bl;
        x = p.x + x87_fsin(bl) * r;
        z = x87_fcos(b) * r + E(0xa68);
    } else {
        follow(e, s_pl_pos[0], s_pl_pos[2]);
        long double bl = a - s_cam_yaw;
        float b = (float)bl;
        x = x87_fsin(bl) * 8.0f + E(0xa60);
        z = x87_fcos(b) * 8.0f + E(0xa68);
    }
    float dx, dz, d;
    if (to_point(e, x, z, &dx, &dz, &d)) glide(e, dx, dz, 0.005f, d);
    I(0x9bc) = 1;
    clip(e, 0);
    long double y = (long double)yr + bob;
    hover(e, y, y + 1.0f);
}

/* FUN_0041c470: kinds 11 12: wanders by the player in three small hops */
void ai_41c470(uint8_t *e)
{
    if (KIND == 11) I(0x3d8) = 160;
    clip(e, 0);
    if (I(0xa18) != 0) return;
    clip(e, 0);
    if (++I(0xa1c) == 1) {
        long double a = (long double)rand01() * 6.2831855f;
        E(0x41c) = (float)x87_fpatan(x87_fsin(a) * 8.0f + s_pl_pos[0] - E(0x3ec), x87_fcos(a) * 8.0f + s_pl_pos[2] - E(0x3f4));
        I(0xa24) = crt_rand() & 0x3f;
    }
    int32_t quick = KIND == 12, t = I(0xa1c) - (quick ? 10 : 30);
    if (t < 0) return;
    if (t == 2 || t == 18 || t == 34) E(0x3fc) = 0.3f;
    if (t >= 1 && t < 40) push(e, E(0x41c), quick ? 0.045f : 0.015f);
    if (t == I(0xa24) + (quick ? 50 : 80)) I(0xa1c) = 0;
}

/* out of the camera: r ahead of her, as the camera looks, w to its side -> dz unrounded, *dx */
static long double sway_to(uint8_t *e, long double w, float r, float *dx)
{
    E(0xa60) = (float)((long double)s_pl_pos[0] - E(0xa60) + E(0xa60));
    E(0xa68) = (float)((long double)s_pl_pos[2] - E(0xa68) + E(0xa68));
    long double b = 1.5707964f - (long double)s_cam_yaw;
    float c = -s_cam_yaw;
    *dx = (float)(x87_fsin(b) * w + x87_fsin(c) * r + E(0xa60) - E(0x3ec));
    return x87_fcos(b) * w + x87_fcos(c) * r + E(0xa68) - E(0x3f4);
}
static void sway(uint8_t *e, long double a, float k)
{
    float dx;
    long double dzl = sway_to(e, x87_fsin(a) * 8.0f, 8.0f, &dx);
    float dz = (float)dzl;
    long double d2 = dzl * dz + (long double)dx * dx;
    if (!(d2 > 0.0f)) return;
    float d = (float)x87_fsqrt(d2);
    turn_to_player(e, 0.1f);
    glide(e, dx, dz, k, d);
}

/* FUN_0041ec20: a ghost (lead): circles the player, fades out between its shots (+0xa28; +0xab8 = 1 at the faintest) */
void ai_41ec20(uint8_t *e)
{
    if (I(0xa18) == 0) clip(e, 0);
    else if (I(0xa18) == 1) {
        clip(e, 6);
        if (++I(0xa1c) == 43) { shoot(0x41ec60, e, 1); sound(0x41ec6a, 537); }
        if (I(0xa1c) == 90) rest(e);
    }
    int32_t m = period(e, 400, 0x3f), w = I(0xa24);
    if (m == w + 300) { I(0xa1c) = 0; I(0xa18) = 1; }
    if (m == w + 20) I(0xa28) = 1;
    if (m == w + 280) I(0xa28) = 0;
    long double a = ((long double)(I(0xa14) & 7) * 50.0f + m) * 0.015707964f, s3 = x87_fsin(a * 3.0f);
    float up = (float)(s3 + s3 + 2.5f);
    sway(e, a, 0.005f);
    long double y = (long double)up + E(0x3dc);
    I(0x9bc) = 1;
    hover(e, y, y + 1.0f);
    I(0xab8) = 0;
    I(0x3d8) += I(0xa28) == 0 ? 4 : -4;
    if (I(0x3d8) < 64) { I(0x3d8) = 64; I(0xab8) = 1; }
    if (I(0x3d8) > 255) I(0x3d8) = 255;
}

/* FUN_00426450: near: state 1, five shots; beyond 12: state 2, a fan of three */
void ai_426450(uint8_t *e)
{
    float d = player_dist(e);
    int32_t st = I(0xa18), t;
    I(0xad4) = 0; I(0xad0) = 0;
    switch (st) {
    case 4:
        if (++I(0xa1c) == 20) { rest(e); clip(e, 2); }
        return;
    case 1: case 2:
        clip(e, 6);
        if (++I(0xa1c) == 15) sound(0x42651d, 327);
        if (I(0xa1c) == 15)
            effect(0x426578, x87_fsin(E(0x41c)) * 0.2f + E(0x3ec), (long double)E(0x3f0) + 4.5f, x87_fcos(E(0x41c)) * 0.2f + E(0x3f4), 94, 0.07f);
        t = I(0xa1c);
        if (I(0xa18) == 1) { if (t >= 29 && t <= 33) shoot(0x4265a0, e, 39); }
        else if (t == 29) {
            int32_t yaw = I(0x41c);
            E(0x41c) = (float)((long double)E(0x41c) - 0.47123894f);
            for (int k = 0; k != 3; k++) {
                shoot(0x4265d5, e, 41);
                E(0x41c) = (float)((long double)E(0x41c) + 0.47123894f);
            }
            I(0x41c) = yaw;
        }
        t = I(0xa1c);
        if (t >= 16 && t < 33) push(e, E(0x41c), 0.02f);
        if (t == 60) { I(0xa20) = 0; rest(e); clip(e, 6); }
        return;
    case 0: break;
    default: return;
    }
    t = I(0xa20);
    I(0xa20) = t + 1;
    if (t == 1) {
        I(0xa24) = crt_rand() & 0x3f;
        if (crt_rand() & 7) {
            E(0xa60) = (float)(x87_fsin(-(long double)s_cam_yaw) * 8.0f + s_pl_pos[0]);
            E(0xa68) = (float)(x87_fcos(-(long double)s_cam_yaw) * 8.0f + s_pl_pos[2]);
        } else { I(0xa60) = I(0x410); I(0xa68) = I(0x418); }
    }
    if (t < I(0xa24) + 100) {
        clip(e, 0);
        float dx = (float)((long double)E(0xa60) - E(0x3ec));
        long double dzl = (long double)E(0xa68) - E(0x3f4);
        float dz = (float)dzl;
        long double d2 = dzl * dz + (long double)dx * dx;
        if (d2 > 1.0) {
            float n = (float)x87_fsqrt(d2);
            turn_to_player(e, 0.1f);
            accel(e, dx, dz, 0.02f, n);
            return;
        }
        if (t < 60) return;
    }
    I(0xa18) = d > 12.0f ? 2 : 1;
}

/* ---- batch 11 ---- */
/* FUN_0041bce0: kind 28: wanders by its home, a shot each hop; stops at the water's edge, splashes */
static int wet_stop(uint8_t *e, ground_hit *h)       /* water_y: retail reads its frame's old bytes where no water was met (UNDEF_READ) */
{
    if (!ground_at((float)((long double)E(0x3f8) + E(0x3ec)), (float)((long double)E(0x3f0) + 3.0f), (float)((long double)E(0x3f4) + E(0x400)), h)) return 0;
    if ((long double)h->y + 1.0f > h->water_y) { E(0x3f8) = 0.0f; E(0x400) = 0.0f; }
    return 1;
}
void ai_41bce0(uint8_t *e)
{
    ground_hit *h = (ground_hit *)(void *)g_gate.buf(0x41bce0u);
    clip(e, 0);
    if (I(0xa18) != 0) return;
    clip(e, 0);
    if (++I(0xa1c) == 1) {
        long double a = (long double)rand01() * 6.2831855f;
        E(0x41c) = (float)x87_fpatan(x87_fsin(a) * 8.0f + E(0x410) - E(0x3ec), x87_fcos(a) * 8.0f + E(0x418) - E(0x3f4));
        I(0xa24) = crt_rand() & 0x3f;
    }
    int32_t t = I(0xa1c) - 30;
    if (t >= 0) {
        if (t >= 1 && t < 40) {
            if (t == 8) shoot(0x41bd94, e, 16);
            push(e, E(0x41c), 0.045f);
        }
        if (t == I(0xa24) + 80) I(0xa1c) = 0;
    }
    if (!wet_stop(e, h) || I(0xa1c) % 7 != 0) return;
    uint32_t z = fb((long double)rand01() - 0.5f + E(0x3f4)), x = fb((long double)rand01() - 0.5f + E(0x3ec));
    uint32_t g[7] = { 0, x, *(const uint32_t *)(const void *)&h->water_y, z, 17, 0x3f000000u, 1 };
    gcn(0x41be9e, FX, 7, g);
}

/* FUN_0041bec0: kind 52: dashes about its home, one in three at the player */
void ai_41bec0(uint8_t *e)
{
    ground_hit *h = (ground_hit *)(void *)g_gate.buf(0x41bec0u);
    clip(e, 0);
    if (I(0xa18) != 0) return;
    if (++I(0xa1c) == 1) {
        long double a = (long double)rand01() * 6.2831855f, sl = x87_fsin(a), cl = x87_fcos(a);
        float s = (float)sl, c = (float)cl, x = (float)(sl * 8.0f + E(0x410)), z = (float)(cl * 8.0f + E(0x418));
        long double xl = x;
        if ((uint32_t)crt_rand() % 3u == 0) { xl = (long double)s * 3.0f + s_pl_pos[0]; z = (float)((long double)c * 3.0f + s_pl_pos[2]); }
        E(0x41c) = (float)x87_fpatan(xl - E(0x3ec), (long double)z - E(0x3f4));
        I(0xa24) = crt_rand() & 0x1f;
    }
    int32_t t = I(0xa1c);
    I(0x9bc) = 1;
    if (t >= 0) {
        if (t >= 1 && t < 40) {
            if (t == 20) shoot(0x41bfc5, e, 16);
            clip(e, t < 8 ? 0 : t < 20 ? 6 : 8);
            E(0x3f8) = (float)(x87_fsin(E(0x41c)) * 0.00441f + (long double)E(0x3f8) * 0.98f);
            E(0x400) = (float)(x87_fcos(E(0x41c)) * 0.00441f + (long double)E(0x400) * 0.98f);
        }
        if (t == I(0xa24) + 40) I(0xa1c) = 0;
    }
    wet_stop(e, h);
}

/* FUN_00428680: kind 3 (other variants): leaps from place to place round the player, every 4th time a lunge */
void ai_428680(uint8_t *e)
{
    int32_t t;
    switch (I(0xa18)) {
    case 2:
        if (++I(0xa1c) == 15) { E(0x3fc) = 0.5f; sound(0x4286c8, 327); }
        t = I(0xa1c);
        if (t >= 15 && t < 24) {
            long double left = 25.0f - (long double)t;
            float vx = (float)(((long double)E(0xa60) - E(0x3ec)) / left);
            E(0x3f8) = vx;
            long double vz = ((long double)E(0xa68) - E(0x3f4)) / left;
            E(0x400) = (float)vz;
            long double v = vz * vz + (long double)vx * vx;
            if (v > 0.0f) v = x87_fsqrt(v);
            if (v > 1.0f) { E(0x3f8) = (float)(vx / v); E(0x400) = (float)(vz / v); }
        } else {
            E(0x3f8) = (float)((long double)E(0x3f8) * 0.95f);
            E(0x400) = (float)((long double)E(0x400) * 0.95f);
        }
        if (t == 25) sound(0x428790, 320);
        if (I(0xa1c) == 28) rest(e);
        return;
    case 1:
        if (++I(0xa1c) == 15) { sound(0x4287ce, 327); E(0x3fc) = 0.5f; }
        if (I(0xa1c) == 25) shoot(0x4287ee, e, 13);
        t = I(0xa1c);
        if (t >= 15 && t < 32) push(e, E(0x41c), 0.08f);
        if (t == 60) { rest(e); clip(e, 6); }
        return;
    case 0: break;
    default: return;
    }
    t = I(0xa1c) % 160;
    clip(e, 0);
    ++I(0xa1c);
    turn_to_player(e, 0.1f);
    if (t != 4) return;
    I(0xa1c) = 0; I(0xa18) = 2;
    int32_t n = ++I(0xa20);
    if (n == 4) { I(0xa20) = 0; I(0xa18) = 1; clip(e, 6); return; }
    float r = (float)(32.0f - (long double)((n & 3) << 3));
    long double side = ((long double)(n & 1) - 0.5f) * 8.0f, c = -(long double)s_cam_yaw;
    E(0xa60) = (float)(x87_fcos(c) * side + x87_fsin(c) * r + s_pl_pos[0]);
    E(0xa68) = (float)(x87_fsin(c) * side + x87_fcos(c) * r + s_pl_pos[2]);
}

/* FUN_00428970: kinds 38 85: 0x427600's walker that lies in wait (state 10) until the player is within 5; 85: gone beyond 50 */
void ai_428970(uint8_t *e)
{
    long double dx = (long double)s_pl_pos[0] - E(0x3ec), dz = (long double)s_pl_pos[2] - E(0x3f4), d2 = dz * dz + dx * dx;
    float d = 0.01f, a;
    if (d2 < 0.0f || d2 > 0.0f) { d = (float)x87_fsqrt(d2); a = (float)x87_fpatan(dx, dz); }
    else a = (float)x87_fpatan(dx, 0.01f);
    if (KIND == 85 && d > 50.0f) { I(0x424) = 0; return; }
    if (I(0xa18) != 10) { walker(e, 0x428b4f, 0x428b65); return; }
    I(0xab4) = 1;
    if (I(0xa1c) == 0) clip(e, 7);
    if (!(d >= 5.0f) && I(0xa1c) == 0) I(0xa1c) = 1;
    if (I(0xa1c) <= 0) return;
    if (++I(0xa1c) == 2) { clip(e, 8); sound(0x428a6c, 334); }
    if (I(0xa1c) != 42) return;
    E(0x41c) = a;
    I(0xab4) = 0; I(0xa1c) = 0; I(0xa18) = 1;
    clip(e, 6);
}

/* FUN_0041f380: kind 55: 0x41ec20's circler without a shot, half seen */
void ai_41f380(uint8_t *e)
{
    if (I(0xa18) == 0) clip(e, 0);
    else if (I(0xa18) == 1) { clip(e, 6); if (++I(0xa1c) == 50) rest(e); }
    int32_t m = period(e, 1000, 0x3f);
    if (m % 500 == I(0xa24) + 300) { I(0xa1c) = 0; I(0xa18) = 1; }
    long double a = ((long double)(I(0xa14) & 7) * 125.0f + m) * 0.0062831854f;
    float up = (float)((x87_fsin(a * 3.0f) + 1.0f) * 1.5f);
    sway(e, a, 0.0015f);
    I(0x9bc) = 1;
    if (VARIANT == 1) E(0x3dc) = -2.0f;
    long double y = (long double)up + E(0x3dc);
    hover(e, y, y + 0.5f);
    I(0x3d8) = 191;
}

/* FUN_0041c0c0: kinds 50 54: swings to and fro, backs off, then leaps at the player */
void ai_41c0c0(uint8_t *e)
{
    ++I(0xa1c);
    int32_t m = period(e, 400, 0x3f);
    if (I(0xa18) == 0) {
        if (m % 400 == I(0xa24) + 30) { I(0xa1c) = 0; I(0xa18) = 1; }
        clip(e, 0);
    } else {
        if (++I(0xa1c) == 1) clip(e, 6);
        if (I(0xa1c) == 40) clip(e, 8);
        if (I(0xa1c) == 80) { I(0xa20) = 0; I(0xa18) = 0; }
    }
    int32_t t = I(0xa1c);
    if (I(0xa18) != 1) {
        long double a = ((long double)(I(0xa14) & 7) * 50.0f + m) * 0.015707964f;
        float r = (float)(x87_fsin(a * 0.5f) * 4.0f + 6.5f), dx;
        long double dz = sway_to(e, x87_fsin(a) * 18.0f, r, &dx), d2 = dz * dz + (long double)dx * dx;
        if (d2 > 0.0f) {
            long double d = x87_fsqrt(d2);
            float vx = (float)((long double)dx * 0.005f / d + (long double)E(0x3f8) * 0.96f);
            E(0x3f8) = vx;
            long double vz = dz * 0.005f / d + (long double)E(0x400) * 0.96f;
            E(0x400) = (float)vz;
            E(0x41c) = (float)x87_fpatan(vx, vz);
        }
    } else if (t < 40) {
        long double dx = (long double)s_pl_pos[0] - E(0x3ec), dz = (long double)s_pl_pos[2] - E(0x3f4), d2 = dz * dz + dx * dx;
        if (d2 > 0.0f) {
            long double d = x87_fsqrt(d2);
            E(0x3f8) = (float)(E(0x3f8) - dx * 0.02f / d);
            E(0x400) = (float)(E(0x400) - dz * 0.02f / d);
        }
        E(0x3f8) = (float)((long double)E(0x3f8) * 0.96f);
        E(0x400) = (float)((long double)E(0x400) * 0.96f);
    } else if (t == 40) {
        long double a = (long double)rand01() * 6.2831855f, s = x87_fsin(a), c = x87_fcos(a);
        float dx = (float)(s + s + s_pl_pos[0] - E(0x3ec));
        long double dz = c + c + s_pl_pos[2] - E(0x3f4), d2 = dz * dz + (long double)dx * dx;
        if (d2 > 0.0f) {
            long double d = x87_fsqrt(d2);
            E(0x3fc) = 1.0f;
            float vx = (float)((long double)dx * 0.5f / d);
            E(0x3f8) = vx;
            long double vz = dz * 0.5f / d;
            E(0x400) = (float)vz;
            E(0x41c) = (float)x87_fpatan(vx, vz);
            shoot(0x41c2e5, e, 16);
        } else shoot(0x41c2fa, e, 16);
    }
    E(0x3fc) = (float)((long double)E(0x3fc) * 0.92f);
    I(0x9bc) = 1;
}

/* towards a random point 8 from (x, z) */
static void aim_near(uint8_t *e, float x, float z)
{
    long double a = (long double)rand01() * 6.2831855f;
    E(0x41c) = (float)x87_fpatan(x87_fsin(a) * 8.0f + x - E(0x3ec), x87_fcos(a) * 8.0f + z - E(0x3f4));
}

/* FUN_00426800: kinds 21 87 88 89: weaves about, pounces; state 2 (held: +0xad0 / +0xad4) ends once none of five effects lives */
typedef struct fx_rec { int32_t kind; uint8_t rest[0x110]; } fx_rec;
RETAIL_STATIC(0x9cb0008, const fx_rec, s_fx, [512]);
void ai_426800(uint8_t *e)
{
    int lives = 0;
    for (int i = 0; i != 512; i++) { int32_t k = s_fx[i].kind; if (k == 2 || k == 3 || k == 4 || k == 22 || k == 25) lives = 1; }
    int32_t st = I(0xa18), t;
    I(0xad0) = 0; I(0xad4) = 0;
    if (st == 2) {
        I(0xad0) = 1; I(0xad4) = 1;
        if (lives) return;
        int hit = E(0xa78) < 0.0f || E(0xa78) > 0.0f;
        rest(e);
        if (hit) { E(0xa78) = 0.0f; I(0xa18) = 1; }
    } else if (st == 1) {
        t = ++I(0xa1c) - 20;
        if (t < 0) return;
        if (t == 1) { E(0x3fc) = 0.6f; clip(e, 6); }
        else if (t == 5) shoot(0x4268e5, e, 16);
        if (t >= 1 && t < 40) push(e, E(0x41c), 0.04f);
        if (t >= 30 && !(E(0x3f0) > E(0x3dc))) rest(e);
    } else if (st == 0) {
        clip(e, 0);
        if (++I(0xa1c) == 1) {
            aim_near(e, s_pl_pos[0], s_pl_pos[2]);
            I(0xa60) = I(0x41c);
            I(0xa24) = (crt_rand() & 0x3f) + 30;
        }
        t = I(0xa1c);
        long double yaw = x87_fsin((long double)t * 0.25f) * 0.2f + E(0xa60);
        E(0x41c) = (float)yaw;
        E(0x3f8) = (float)(x87_fsin(yaw) * 0.18f);
        E(0x400) = (float)(x87_fcos(E(0x41c)) * 0.18f);
        if (t < I(0xa24)) return;
        I(0xa1c) = 0;
        if ((crt_rand() & 7) == 0) { I(0xa18) = 1; clip(e, 6); }
    }
}

/* FUN_00426c70: kind 53: circles at 12, draws back, rushes */
void ai_426c70(uint8_t *e)
{
    if (I(0xa18) == 0) {
        if (due(e, 160, 0x3f, 10)) { I(0xa18) = 1; clip(e, 6); return; }
        circle_f(e, 12.0f);
        clip(e, 0);
        return;
    }
    if (I(0xa18) != 1) return;
    if (++I(0xa1c) == 55) shoot(0x426ca7, e, 26);
    if (I(0xa1c) < 45) { turn_to_player(e, 0.1f); clip(e, 6); } else clip(e, 8);
    int32_t t = I(0xa1c);
    if (t == 45) E(0x3fc) = 0.3f;
    if (t < 45) {
        E(0x3f8) = (float)(E(0x3f8) - x87_fsin(E(0x41c)) * 0.008f);
        E(0x400) = (float)(E(0x400) - x87_fcos(E(0x41c)) * 0.008f);
    } else if (t < 92) push(e, E(0x41c), 0.12f);
    if (t == 120) rest(e);
}

/* FUN_00426ef0: kind 73: grows in over 20 ticks (+0xa7c up to 1, +0xa80 down to 1) */
void ai_426ef0(uint8_t *e)
{
    I(0xab4) = 1; I(0xab8) = 1; I(0xabc) = 1;
    int32_t t = ++I(0xa1c);
    if (t < 0) return;
    long double k = (long double)t * 0.05f;
    if (k > 1.0f) k = 1.0f;
    E(0xa7c) = (float)k;
    E(0xa80) = (float)(2.0f - k);
}

/* FUN_0041e610: kind 51: hovers about its home, five shots */
void ai_41e610(uint8_t *e)
{
    int32_t n = (I(0xa28) + 2 * I(0xa14)) & 0x7f;
    I(0xa28)++;
    long double h = x87_fsin((long double)n * 0.049087387f) * 0.2f + 2.5f;
    hover(e, h + E(0x3dc), h + 1.0f + E(0x3dc));
    if (I(0xa18) == 2) {
        clip(e, I(0xa1c) < 40 ? 6 : 7);
        ++I(0xa1c);
        for (int32_t k = 40; k != 120; k += 16) if (I(0xa1c) == k) shoot(0x41e72d, e, 30);
        if (I(0xa1c) == 200) rest(e);
        return;
    }
    if (I(0xa18) != 0) return;
    clip(e, 0);
    if (++I(0xa1c) == 1) { aim_near(e, E(0x410), E(0x418)); I(0xa24) = crt_rand() & 0x7f; }
    int32_t t = I(0xa1c);
    if (t < 0) return;
    push(e, E(0x41c), 0.01f);
    if (t - 30 >= I(0xa24) + 30) { I(0xa1c) = 0; I(0xa18) = 2; }
}

/* FUN_0041df10: kind 19, the kind-20 hoppers' mother: hops, then by turns spawns up to three (below 10) or leaps on the player */
void ai_41df10(uint8_t *e)
{
    I(0x3d8) = (int32_t)(int64_t)(x87_fsin((long double)I(0x394) * 0.1f) * 32.0f + 192.0f);
    float dx = (float)((long double)s_pl_pos[0] - E(0x3ec)), dz = (float)((long double)s_pl_pos[2] - E(0x3f4));
    int32_t kids = 0, t;
    for (uint8_t *o = s_actors; o != s_actors + 128 * 0xb20; o += 0xb20) if (I32(o + 0x424) != 0 && I32(o + 0x420) == 20) kids++;
    switch (I(0xa18)) {
    case 2:
        t = ++I(0xa1c);
        if (t == 1) E(0x3fc) = 1.0f;
        E(0x3f8) = (float)((long double)E(0x3f8) * 0.95f);
        E(0x400) = (float)((long double)E(0x400) * 0.95f);
        if (t < 20 && (long double)dz * dz + (long double)dx * dx > 0.0f) { E(0x3f8) = (float)((long double)dx * 0.05f); E(0x400) = (float)((long double)dz * 0.05f); }
        if (t == 31) {
            shoot(0x41e027, e, 17);
            gc4(0x41e037, 0x446a90u, 30, 4, 4, 0x3f800000u);
            sound(0x41e041, 365);
            gc1(0x41e048, 0x458e40u, 32);
        }
        if (I(0xa1c) > 60) rest(e);
        return;
    case 1:
        if (++I(0xa1c) == 10 && kids < 10)
            for (int k = kids < 5 ? 3 : kids < 8 ? 2 : 1; k != 0; k--) {
                uint8_t *o = (uint8_t *)(uintptr_t)gc4(0x41e0c6, 0x41de00u, (uint32_t)I(0x3ec), fb((long double)E(0x3f0) + 2.0f), (uint32_t)I(0x3f4), 20);
                long double a = (long double)rand01() * 6.2831855f;
                I32(o + 0xa90) = 2;
                *(float *)(void *)(o + 0x41c) = (float)a;
            }
        if (I(0xa1c) == 90) rest(e);
        return;
    case 0: break;
    default: return;
    }
    clip(e, 0);
    if (++I(0xa1c) == 1) { aim_near(e, s_pl_pos[0], s_pl_pos[2]); I(0xa24) = crt_rand() & 0x3f; }
    t = I(0xa1c) - 30;
    if (t < 0) return;
    if (ON_GROUND && (t == 2 || t == 18 || t == 34)) E(0x3fc) = 0.3f;
    if (t >= 1 && t < 40) push(e, E(0x41c), 0.02f);
    if (t < I(0xa24) + 30) return;
    I(0xa1c) = 0;
    if (ON_GROUND) I(0xa18) = ++I(0xa20) & 1 ? 1 : 2;
}

/* ---- batch 12: the bosses that play out on the stage clock, and the golem ---- */
#define AFTER_IMAGE 0x458e40u
#define SHAKE 0x446a90u
#define CUT 0x40adc0u                                /* (n): lead: a camera cut */
static void effect_n(uint32_t site, long double x, long double y, long double z, uint32_t kind, long double size, uint32_t n)
{
    uint32_t a[7] = { 0, fb(x), fb(y), fb(z), kind, fb(size), n };
    gcn(site, FX, 7, a);
}
static void gone(uint8_t *e) { I(0x424) = 0; }
/* rises from the ground at k a tick after `from`, up to `top` (as bits: retail's literal) */
static void rise_to(uint8_t *e, long double y, float top) { E(0x3f0) = (float)y; if (y > top) E(0x3f0) = top; }
/* squashed flat / stretched by k in 0..1 (+0xa7c: width, +0xa80: height; lead) */
static long double upto1(int32_t t) { long double k = (long double)t * 0.05f; return k > 1.0f ? 1.0f : k; }
static void shrink(uint8_t *e, int32_t t) { long double k = upto1(t); E(0xa7c) = (float)(1.0f - k); E(0xa80) = (float)(k + 1.0f); }
static void grow(uint8_t *e, int32_t t) { long double k = upto1(t); E(0xa7c) = (float)k; E(0xa80) = (float)(2.0f - k); }

/* FUN_00428d60: kind 8 */
void ai_428d60(uint8_t *e)
{
    int32_t b = s_stage_t, end = 980, off = 0;
    I(0xa5c) = 1;
    I(0x41c) = 0;
    if (VARIANT == 2) {
        I(0x41c) = 0x4016cbe4;                       /* 3 pi / 4 */
        off = s_stage_phase != 2;
        b = s_stage_t + 320; end = 970;
    }
    if (off || b < 340) { E(0x3f0) = -10.0f; clip(e, 0); return; }
    if (b >= end) { gone(e); return; }
    if (b >= 420) { clip(e, 3); if ((b & 7) == 0) sound(0x428df5, 324); return; }
    clip(e, 0);                                      /* (retail's rise from 690 on sits behind b < 420: dead code) */
    E(0x3f0) = 1.0f;
    E(0x3ec) = -0.25f;
}

/* FUN_00428e90: kind 7, variant 2 */
static void ai_428e90(uint8_t *e)
{
    I(0x41c) = 0x4016cbe4;
    if (s_stage_phase != 2) return;
    int32_t b = s_stage_t + 320, pose = b < 340 ? -1 : b < 460 ? 7 : 8;
    if (b == 420) {
        sound(0x428eca, 614);
        gc1(0x428ed7, 0x407750u, 0x3ecccccdu);
        gc4(0x428eed, 0x407070u, 0x43b90000u, 0x42b80000u, 0, S_WINGS);
        gc1(0x428ef7, 0x407760u, 0x41a00000u);
    } else if (b == 570) {
        sound(0x428f11, 615);
        gc4(0x428f2a, 0x407070u, 0x43b90000u, 0x42b80000u, 0, S_SHAVES);
        gc1(0x428f34, 0x407760u, 0x41a00000u);
    } else if (b == 810) sound(0x428f4d, 616);
    else if (b == 970) { sound(0x428f66, 617); gc1(0x428f70, 0x407140u, 1); }
    if (pose >= 0) {
        clip(e, pose);
        I(0xa5c) = 1;
        rise_to(e, ((long double)b - 340.0f) * 0.02f, 0.3f);
    }
    if (b == 790) {
        effect(0x429003, E(0x3ec), (long double)E(0x3f0) + 1.0f, E(0x3f4), 36, 3.0f);
        gc1(0x42900d, AFTER_IMAGE, 150);
        sound(0x429017, 374);
        gc1(0x42901e, CUT, 0);
        return;
    }
    if (b == 886) {
        sound(0x429036, 379);
        effect(0x429067, E(0x3ec), (long double)E(0x3f0) + 1.0f, E(0x3f4), 49, 1.0f);
        return;
    }
    if (b >= 970) { I(0xa5c) = 1; rise_to(e, (long double)(b - 970) * 0.4f + 0.3f, 33.3f); }
    if (b == 1002) gone(e);
}

/* FUN_00429410: kind 7 */
void ai_429410(uint8_t *e)
{
    if (VARIANT == 2) { ai_428e90(e); return; }
    I(0x41c) = 0;
    if (s_stage_t >= 1280) gone(e);
    if (s_stage_t >= 340) {
        clip(e, s_stage_t < 460 ? 7 : 8);
        I(0xa5c) = 1;
        rise_to(e, ((long double)s_stage_t - 340.0f) * 0.02f, 0.3f);
    }
    if (s_stage_t == 790) {
        effect(0x4294d9, E(0x3ec), (long double)E(0x3f0) + 1.0f, E(0x3f4), 36, 3.0f);
        gc1(0x4294e3, AFTER_IMAGE, 150);
        sound(0x4294ed, 374);
        gc1(0x4294f4, CUT, 1);
    }
    if (s_stage_t == 886) {
        sound(0x42950d, 379);
        effect(0x42953e, E(0x3ec), (long double)E(0x3f0) + 1.0f, E(0x3f4), 49, 1.0f);
    }
    if (s_stage_t >= 970) { I(0xa5c) = 1; rise_to(e, (long double)(s_stage_t - 970) * 0.2f + 0.3f, 12.3f); }
}

/* FUN_004290d0: kind 56, a part by variant */
void ai_4290d0(uint8_t *e)
{
    int32_t t = s_stage_t;
    I(0xab8) = 1; I(0xabc) = 1;
    switch (VARIANT) {
    case 1:
        if (t == 401) gone(e);
        if (t >= 381) shrink(e, t - 381);
        clip(e, 2);
        return;
    case 4: clip(e, 1); I(0x41c) = 0; return;
    case 3:
        I(0x41c) = 0x40490fdb;                       /* pi */
        if (t == 60) clip(e, 8);
        if (s_stage_t == 2) {
            effect(0x4291db, E(0x3ec), (long double)E(0x3f0) + 0.05f, E(0x3f4), 36, 1.0f);
            gc1(0x4291e5, AFTER_IMAGE, 150);
            sound(0x4291ef, 374);
            gc1(0x4291f6, CUT, 2);
        }
        if (s_stage_t == 120) { sound(0x42920c, 349); shoot(0x429216, e, 1); }
        if (s_stage_t == 160) clip(e, 0);
        return;
    case 5:
        I(0x41c) = (int32_t)0xbea0d97cu;             /* -pi / 10 */
        if (++I(0xa20) > 0) grow(e, I(0xa20));
        return;
    }
    I(0x41c) = 0;
    if (t >= 511) {
        clip(e, t < 631 ? 7 : 8);
        I(0xa5c) = 1;
        rise_to(e, (long double)(s_stage_t - 511) * 0.02f, 0.3f);
    }
    if (s_stage_t == 541) {
        effect(0x429335, E(0x3ec), E(0x3f0), E(0x3f4), 36, 1.0f);
        sound(0x42933f, 374);
        gc1(0x429346, CUT, 1);
    }
    if (s_stage_t == 601) { sound(0x42935f, 379); effect(0x429384, E(0x3ec), E(0x3f0), E(0x3f4), 49, 0.3f); }
    if (s_stage_t == 680) gc1(0x42939a, AFTER_IMAGE, 60);
    if (s_stage_t >= 700) gone(e);
    if (s_stage_t >= 680) shrink(e, s_stage_t - 680);
}

/* FUN_0046c890: a, one step towards want the short way round, in -pi .. pi; within a step: want itself */
double turn_towards(float a, float want, float step)
{
    long double x = a, w = want;
    if (!(x >= -3.1415927f)) { do x += 6.2831855f; while (!(x >= -3.1415927f)); a = (float)x; }
    if (x > 3.1415927f) { do x -= 6.2831855f; while (x > 3.1415927f); a = (float)x; }
    while (!(w >= -3.1415927f)) w += 6.2831855f;
    while (w > 3.1415927f) w -= 6.2831855f;
    long double d = a - w, m = !(d >= 0.0f) ? -d : d;
    if (!(m >= step) || m > 6.2831855f - (long double)step) return (double)w;
    int up = !(a >= w) ? !(w - 3.1415927f > a) : !(w + 3.1415927f >= a);
    long double r = up ? (long double)a + step : (long double)a - step;
    while (!(r >= -3.1415927f)) r += 6.2831855f;
    while (r > 3.1415927f) r -= 6.2831855f;
    return (double)r;
}

/* FUN_00429d00: kind-11 hoppers on a half circle of 30 before the camera until 8 actors live */
void golem_brood(void)
{
    int32_t n = 8;
    for (uint8_t *o = s_actors; o != s_actors + 128 * 0xb20; o += 0xb20) if (I32(o + 0x424) != 0) n--;
    for (; n > 0; n--) {
        long double a = ((long double)rand01() - 0.5f) * 3.1415927f + s_cam_yaw;
        uint32_t z = fb(x87_fcos(a) * 30.0f), x = fb(x87_fsin(a) * -30.0f);
        uint8_t *o = actor_spawn(x, 0, z, 11);
        I32(o + 0xa14) = crt_rand() & 0x3f;
        I32(o + 0xaac) = 60;
    }
}

/* FUN_004295a0: kind 4, the golem: a 12-step script of punches (its arms: kinds 5 and 6), shots and jumps */
RETAIL_STATIC(0x4df934, const int32_t, s_golem_script, [12][2]);   /* ticks to wait, action */
static void golem_next(uint8_t *e, int dead5, int dead6)
{
    int32_t i = I(0xa24), act = s_golem_script[i][1];
    if (I(0xa1c) < s_golem_script[i][0]) return;
    I(0xa1c) = 0;
    I(0xa24) = (i + 1) % 12;
    switch (act) {
    case 0: case 1: case 2:                          /* a punch; 1 sets arm 0 as well (quirk) */
        I(0xa20) = act == 2 ? crt_rand() & 1 : 0;
        if (I(0xa20) == 0 ? dead5 : dead6) { I(0xa18) = 4; return; }
        model_clip(e, I(0xa20) == 0 ? 1 : 2);
        I(0xa18) = 1;
        return;
    case 3:
        if (dead5 && dead6) { I(0xa18) = 1; return; }
        I(0xa18) = 2;
        effect(0x4297e8, E(0x3ec), (long double)E(0x3f0) + 6.0f, E(0x3f4), 44, 4.0f);
        return;
    case 4: case 5:
        I(0xa18) = 3; I(0xa1c) = 0;
        I(0xa20) = act != 4;
        model_clip(e, 6);
        sound(0x4298a5, 373);
        return;
    case 6: I(0xa18) = 4; sound(0x429746, 349); return;
    }
}
void ai_4295a0(uint8_t *e)
{
    const float ex = E(0x3ec), ez = E(0x3f4);
    const float dx = (float)((long double)s_pl_pos[0] - ex), dz = (float)((long double)s_pl_pos[2] - ez);
    float to = (float)x87_fpatan(dx, dz);
    int dead5 = 0, dead6 = 0, over = 0;
    int32_t strike[2] = { 0, 0 }, t;
    for (uint8_t *o = s_actors; o != s_actors + 128 * 0xb20; o += 0xb20) {
        if (*(float *)(void *)(o + 0x428) > 0.0f) continue;
        if (I32(o + 0x420) == 6) dead6 = 1;
        if (I32(o + 0x420) == 5) dead5 = 1;
    }
    int32_t st = I(0xa18);
    I(0x9c0) = 1;
    switch (st) {
    case 10:                                         /* comes up out of the ground */
        I(0xa5c) = 1;
        model_clip(e, 3);
        t = I(0xa1c);
        rise_to(e, (long double)t * 0.2f - 12.0f, 0.0f);
        if (t >= 320) { I(0xa5c) = 0; over = 1; }
        break;
    case 9: over = I(0xa1c) >= 90; break;
    case 0: {
        golem_brood();
        model_clip(e, 0);
        if (ON_GROUND) golem_next(e, dead5, dead6);
        float yaw = E(0x41c);
        E(0x3f8) = (float)(x87_fsin(yaw) * 0.12f);
        E(0x400) = (float)(x87_fcos(yaw) * 0.12f);
        E(0x41c) = (float)turn_towards(yaw, to, 0.031415928f);
        break;
    }
    case 4:
        if (I(0xa1c) == 20) shoot(0x4298c5, e, 10);
        over = I(0xa1c) > 120;
        break;
    case 3:                                          /* a jump: at the player, or back to the middle */
        t = I(0xa1c);
        if (t == 20) E(0x3fc) = 2.3f;
        E(0x3f8) = (float)((long double)E(0x3f8) * 0.95f);
        E(0x400) = (float)((long double)E(0x400) * 0.95f);
        if (t >= 20 && t < 80 && (long double)dz * dz + (long double)dx * dx > 0.0f) {
            E(0x3f8) = (float)(I(0xa20) == 0 ? (long double)dx * 0.05f : (long double)E(0x3ec) * -0.05f);
            E(0x400) = (float)(I(0xa20) == 0 ? (long double)dz * 0.05f : (long double)E(0x3f4) * -0.05f);
        }
        if (t == 84 || t == 88) effect_n(0x4299d0, ex, (long double)E(0x3f0) - 4.0f, ez, 51, 2.0f, 4);
        if (I(0xa1c) == 90) {
            shoot(0x4299e6, e, 17);
            gc4(0x4299f6, SHAKE, 30, 4, 4, 0x3f800000u);
            sound(0x429a00, 365);
            gc1(0x429a07, AFTER_IMAGE, 32);
        }
        over = I(0xa1c) > 140;
        break;
    case 2:                                          /* both arms fire */
        if (I(0xa1c) == 61) { model_clip(e, 7); sound(0x429a43, 349); }
        if (I(0xa1c) == 68) effect(0x429a7c, E(0x3ec), (long double)E(0x3f0) + 4.0f, E(0x3f4), 50, 3.0f);
        t = I(0xa1c);
        if (t > 75 && t < 105) strike[0] = strike[1] = 1;
        over = t > 180;
        break;
    default:                                         /* 1: a punch */
        to = (float)(I(0xa20) == 0 ? (long double)to + 0.15707964f : (long double)to - 0.15707964f);
        if (I(0xa1c) < 80) E(0x41c) = (float)turn_towards(E(0x41c), to, 0.062831856f);
        t = I(0xa1c);
        if (t == 80) E(0x3fc) = 0.5f;
        if (t > 80 && t < 100) { E(0x3f8) = (float)(x87_fsin(E(0x41c)) * 0.4f); E(0x400) = (float)(x87_fcos(E(0x41c)) * 0.4f); }
        if (t == 100) {
            strike[I(0xa20)] = 1;
            gc4(0x429b5f, SHAKE, 8, 4, 4, 0x3f800000u);
            sound(0x429b69, 328);
            gc1(0x429b70, AFTER_IMAGE, 32);
        }
        if (I(0xa1c) == 130) model_clip(e, I(0x30 + 4 * I(0x2c)) == 1 ? 8 : 9);
        over = I(0xa1c) > 160;
        break;
    }
    if (over) rest(e);
    I(0xa1c)++;
    for (uint8_t *o = s_actors; o != s_actors + 128 * 0xb20; o += 0xb20) {   /* the arms that strike: a shot from the fist */
        int32_t k = I32(o + 0x420) - 5, was[3];
        if (I32(o + 0x424) == 0 || k < 0 || k > 1 || strike[k] == 0) continue;
        const int32_t *fist = (const int32_t *)(const void *)(o + 0x6c4 + 12 * k);
        int32_t *at = (int32_t *)(void *)(o + 0x3ec);
        for (int i = 0; i != 3; i++) { was[i] = at[i]; at[i] = fist[i]; }
        shoot(0x429c3a, o, 17);
        for (int i = 0; i != 3; i++) at[i] = was[i];
        if (I(0xa18) != 1) continue;
        for (int i = 0; i != 2; i++) {
            uint32_t g[7] = { 0, (uint32_t)fist[0], 0, (uint32_t)fist[2], 2, 0x3e4ccccdu, 1 };
            gcn(i == 0 ? 0x429c79 : 0x429c96, FX, 7, g);
        }
    }
    char *b = g_gate.buf(0x4295a0u);
    gc3(0x429cc3, 0x4c238fu, A(b), S_ALGO, (uint32_t)I(0xa18));
    gc3(0x429cd1, 0x457d20u, 30, 10, A(b));
}

/* ---- batch 23: the flying bosses' and the crab's ---- */
#define S_KANI 0x4dfe70u                             /* "KANI:%4d " */
RETAIL_STATIC(0x4df8e4, const uint32_t, s_holes, [4][2]);   /* the crab's four holes: x, z (float bits) */
RETAIL_STATIC(0x9dbe6bc, int32_t, s_hole_used, [4]);
RETAIL_STATIC(0x5dfcc8, int32_t, s_crab_out, );      /* ticks risen above the ground */
static int nil(long double v) { return !(v > 0.0f || v < 0.0f); }

/* shoots from one of its joints (+0x6c4, 12 bytes each) */
static void shoot_at(uint32_t site, uint8_t *e, int joint, uint32_t pattern)
{
    int32_t was[3];
    for (int i = 0; i != 3; i++) { was[i] = I(0x3ec + 4 * i); I(0x3ec + 4 * i) = I(0x6c4 + 12 * joint + 4 * i); }
    shoot(site, e, pattern);
    for (int i = 0; i != 3; i++) I(0x3ec + 4 * i) = was[i];
}
static void yaw_wrap(uint8_t *e)                     /* the loops compare the unrounded sum */
{
    long double v = E(0x41c);
    while (!(v >= -3.1415927f)) { v = (long double)E(0x41c) + 6.2831855f; E(0x41c) = (float)v; }
    v = E(0x41c);
    while (v > 3.1415927f) { v = (long double)E(0x41c) - 6.2831855f; E(0x41c) = (float)v; }
}
static long double wrapped(long double w)
{
    while (!(w >= -3.1415927f)) w += 6.2831855f;
    while (w > 3.1415927f) w -= 6.2831855f;
    return w;
}
static void crab_hole(uint32_t site, uint8_t *e, uint32_t kind, uint32_t size)
{
    const uint32_t *h = s_holes[I(0xa28)], a[7] = { 0, h[0], 0xc0000000u, h[1], kind, size, 1 };
    gcn(site, FX, 7, a);
}

/* FUN_00424c00: kind 34 */
void ai_424c00(uint8_t *e)
{
    long double dx = (long double)s_pl_pos[0] - E(0x3ec), dz = (long double)s_pl_pos[2] - E(0x3f4), d2 = dz * dz + dx * dx;
    float dist = 0.01f;
    if (nil(d2)) dz = 0.01f; else dist = (float)x87_fsqrt(d2);
    long double w = x87_fpatan(dx, dz);
    I(0x9bc) = 0;
    yaw_wrap(e);
    w = wrapped(w);
    float want = (float)w;
    long double dl = w - E(0x41c);
    float off = (float)dl;                           /* how far she is off its front */
    if (!(dl >= -3.1415927f)) off = (float)((long double)off + 6.2831855f);
    if (off > 3.1415927f) off = (float)((long double)off - 6.2831855f);
    for (dl = off; !(dl >= -3.1415927f);) { dl = (long double)off + 6.2831855f; off = (float)dl; }
    for (dl = off; dl > 3.1415927f;) { dl = (long double)off - 6.2831855f; off = (float)dl; }
    const int front = off > -0.94247788f && !(off >= 0.94247788f), near = !(dist >= 15.0f) && front;
    int32_t t;

    if (I(0xa18) == 10) {                            /* its entrance */
        model_clip(e, s_stage_t >= 400 ? 12 : 0);
        I(0xa1c)++;
        if (s_stage_t >= 500) rest(e);
        return;
    }
    if (I(0x438) > 0) I(0x438)--;
    E(0x3f8) = (float)((long double)E(0x3f8) * 0.9f);
    I(0x9c8) = 0; I(0xa5c) = 0; I(0x9c4) = 0;
    E(0x400) = (float)((long double)E(0x400) * 0.9f);
    if (!(E(0x3f0) >= -10.0f)) {                     /* fell off: up again from a hole 20 away at least */
        const int32_t st = I(0xa18);
        E(0x3f0) = -10.0f;
        if (st != 6) {
            I(0xa18) = 6; I(0xa1c) = 0; I(0xa20) = 0; I(0xa24) = 0;
            for (int i = 0; i != 4; i++) {
                float hx, hz;
                __builtin_memcpy(&hx, &s_holes[i][0], 4); __builtin_memcpy(&hz, &s_holes[i][1], 4);
                long double x = (long double)hx - E(0x3ec), z = (long double)hz - E(0x3f4);
                if (!(nil(x) && nil(z)) && x87_fsqrt(z * z + x * x) >= 20.0f) continue;
                I(0xa28) = i;
                I(0x3ec) = (int32_t)s_holes[i][0]; I(0x3f4) = (int32_t)s_holes[i][1];
                s_hole_used[i] = 1;
            }
        }
    }
    int go = 0;
    switch (I(0xa18)) {
    case 0: {                                        /* walks: ahead, or sideways towards her */
        if (++I(0xa1c) == 1) {
            I(0xa24) = (int32_t)((uint32_t)crt_rand() % 3u);
            if (crt_rand() & 1) I(0xa24) = 0;
            I(0xa24) = 0;                            /* the draws are lost (retail) */
            if (off > 0.15707964f) I(0xa24) = 2;
            if (!(off >= -0.15707964f)) I(0xa24) = 1;
        }
        t = I(0xa1c);
        if (t == 60 && near) go = 2;
        if (t >= 120) go = 1;
        else if (I(0xa24) >= 0 && I(0xa24) <= 2) {
            const int32_t way = I(0xa24);
            model_clip(e, way + 1);
            long double a = E(0x41c);
            if (way == 1) a -= 1.5707964f; else if (way == 2) a += 1.5707964f;
            E(0x3f8) = (float)(x87_fsin(a) * 0.02f + E(0x3f8));
            E(0x400) = (float)(x87_fcos(a) * 0.02f + E(0x400));
        }
        break;
    }
    case 9: go = 1; break;
    case 1: case 2:                                  /* one claw */
        model_clip(e, I(0xa18) == 1 ? 4 : 5);
        if (++I(0xa1c) == 20) sound(0x4256f9, 535);
        t = I(0xa1c);
        if (t >= 25 && t < 40) shoot_at(0x42577f, e, I(0xa18) == 2 ? 7 : 6, 17);
        if (I(0xa1c) != 110) break;
        I(0xa1c) = 0;
        I(0xa18) = (crt_rand() & 1) && near ? (I(0xa18) == 1 ? 2 : 1) : 0;
        break;
    case 3:                                          /* both claws, turning to her */
        model_clip(e, 6);
        if (++I(0xa1c) == 35) {
            sound(0x425133, 373);
            yaw_wrap(e);
            long double d = wrapped(want) - E(0x41c);
            I(0xa6c) = I(0x41c);
            E(0xa70) = (float)d;
            if (!(d >= -3.1415927f)) E(0xa70) = (float)(d + 6.2831855f);
            if (E(0xa70) > 3.1415927f) E(0xa70) = (float)((long double)E(0xa70) - 6.2831855f);
        }
        if (I(0xa1c) == 75) { gc4(0x425251, SHAKE, 10, 4, 4, 0x3f800000u); sound(0x42525b, 365); }
        t = I(0xa1c);
        if (t >= 35 && t < 65) E(0x41c) = (float)(x87_fsin((long double)(t - 35) * 0.05235988f) * E(0xa70) + E(0xa6c));
        if (t >= 75 && t < 80) for (int i = 0; i != 2; i++) shoot_at(0x4252ea, e, 6 + i, 17);
        if (I(0xa1c) == 95) rest(e);
        break;
    case 4: case 5:                                  /* bubbles in a fan; a jet from its mouth (leads) */
        model_clip(e, 12);
        I(0xa1c)++;
        for (int32_t k = 0; k != 80; k++) {
            if (I(0xa1c) != k + 20) continue;
            if (I(0xa18) == 5) { shoot_at(0x4253a5, e, 5, 37); if (k == 0) sound(0x4253d4, 545); continue; }
            const int32_t yaw = I(0x41c);
            E(0x41c) = (float)(((long double)rand01() - 0.5f) * 0.31415927f + E(0x41c));
            if (k > 30) { shoot(0x42540f, e, 36); if ((k & 3) == 0) sound(0x425421, 330); }
            I(0x41c) = yaw;
        }
        if (I(0xa1c) == (I(0xa18) == 5 ? 200 : 160)) rest(e);
        break;
    case 6: {                                        /* out of the hole */
        const int32_t step = I(0xa20);
        I(0xab8) = 1; I(0x9c4) = 1;
        t = ++I(0xa1c);
        if (step == 1) {
            I(0xab8) = 0;
            if (++I(0xa24) >= 60) model_clip(e, 9);
            if (I(0xa1c) == 180) { I(0xa1c) = 0; I(0xa20) = 2; }
            break;
        }
        if (step != 0) {
            model_clip(e, 11);
            if (I(0xa1c) == 120) { I(0xab8) = 0; rest(e); }
            break;
        }
        if (t >= 30 && t < 140) crab_hole(0x4254d0, e, 78, 0x3f800000u);
        if (I(0xa1c) == 30) {
            crab_hole(0x425506, e, 85, 0x40000000u);
            sound(0x425510, 545);
            gc4(0x425520, SHAKE, 30, 4, 4, 0x3f800000u);
            I(0x3f8) = 0; E(0x3fc) = 2.51f; I(0x400) = 0;
            s_crab_out = 0;
        }
        if (I(0xa1c) > 30 && E(0x3f0) > -1.29f) { s_crab_out++; model_clip(e, 8); }
        if (I(0xa1c) < 30) model_clip(e, 9);
        t = I(0xa1c);
        if (t < 30) break;
        long double x = E(0x3ec), z = E(0x3f4);      /* towards the middle */
        if (!(nil(x) && nil(z))) {
            long double r = x87_fsqrt(z * z + x * x);
            E(0x3f8) = (float)(x * -0.3f / r);
            E(0x400) = (float)(z * -0.3f / r);
        }
        if (t < 40 || E(0x3f0) > -1.29f) break;
        I(0xa20) = 1; I(0xa1c) = 0; I(0xa24) = 0;
        gc4(0x425636, SHAKE, 30, 4, 4, 0x3f800000u);
        sound(0x425640, 365);
        break;
    }
    default: break;
    }
    if (go != 0) {                                   /* the next attack */
        I(0xa1c) = 0;
        if (near || go == 2) I(0xa18) = crt_rand() & 1 ? 1 : 2;
        else if ((crt_rand() & 1) && (off > 0.94247788f || !(off >= -0.94247788f))) I(0xa18) = 3;
        else I(0xa18) = (crt_rand() & 1) && front ? 4 : 5;
    }
    const int32_t s = I(0x2c);
    if (I(0x30 + 4 * s) == 1 && (I(0x50 + 4 * s) == 0x425c0000 || I(0x50 + 4 * s) == 0x42e60000)) sound(0x4258b7, 552);   /* its steps */
    char *b = g_gate.buf(0x424c00u);
    gc3(0x4258d0, 0x4c238fu, A(b), S_KANI, (uint32_t)s_crab_out);
    gc3(0x4258de, 0x457d20u, 30, 11, A(b));
}

/* FUN_0041d2e0: kinds 46 83 84 */
static float turn(void) { return (float)((long double)rand01() * 6.2831855f); }
static void ring_shot(uint32_t site, uint8_t *e, const float *cx, const float *cz, int wide)
{
    const int32_t x = I(0x3ec), y = I(0x3f0), z = I(0x3f4);
    float a = turn();
    long double r = (long double)rand01() * 8.0f;
    if (wide) r += 4.0f;
    I(0x3f0) = I(0x3dc);
    E(0x3ec) = (float)(x87_fsin(a) * r + *cx);
    E(0x3f4) = (float)(x87_fcos(a) * r + *cz);
    shoot(site, e, 70);
    I(0x3ec) = x; I(0x3f0) = y; I(0x3f4) = z;
}
static void slam_dust(uint32_t site, uint8_t *e, uint32_t kind) { effect(site, E(0x3ec), E(0x3f0), E(0x3f4), kind, (long double)s_kind_f[25 * KIND + 9] * 0.425f); }
static void here_n(uint32_t site, uint8_t *e, float dy, uint32_t kind, float size, uint32_t n) { effect_n(site, E(0x3ec), (long double)E(0x3f0) - dy, E(0x3f4), kind, size, n); }
static void till(uint8_t *e, int32_t t) { if (I(0xa1c) == t) rest(e); }
void ai_41d2e0(uint8_t *e)
{
    long double dx = (long double)s_pl_pos[0] - E(0x3ec), dz = (long double)s_pl_pos[2] - E(0x3f4);
    if (nil(dz * dz + dx * dx)) dz = 0.01f;
    const float want = (float)x87_fpatan(dx, dz);
    const int32_t kind = KIND;
    int32_t t;
    I(0x9c8) = 1;
    if (e[0x394] & 1) actor_sparks(0x41d465, A(e), 83, 84);
    switch (I(0xa18)) {
    case 10: {                                       /* swoops in */
        t = ++I(0xa1c);
        long double a = (long double)t * 0.03f;
        if (a > 1.5707964f) a = 1.5707964f;
        E(0x3f0) = (float)((1.0f - x87_fsin(a)) * 20.0f + 2.5f);
        E(0x3f4) = (float)(x87_fcos(a) * 10.0f);
        if (t == 180) rest(e);
        break;
    }
    case 1:                                          /* by kind: two from rings, ten from its wings, one */
        clip(e, 6);
        I(0xa1c)++;
        if (kind == 84) {
            for (t = 20; t != 80; t += 30) if (I(0xa1c) == t) ring_shot(0x41d59e, e, &s_pl_pos[0], &s_pl_pos[2], 0);
            till(e, 90);
        } else if (kind == 83) {
            for (int32_t i = 0; i != 10; i++) {
                if (I(0xa1c) != 30 + 2 * i) continue;
                if (i % 2 == 0) sound(0x41d60d, 663);
                const int32_t x = I(0x3ec), y = I(0x3f0), z = I(0x3f4);
                float a = turn();
                long double r = rand01(), s = x87_fsin(a);
                r = r + r + 4.0f;
                E(0x3ec) = (float)(x87_fcos(E(0x41c)) * s * r + E(0x3ec));
                E(0x3f4) = (float)(x87_fsin(E(0x41c)) * s * r + E(0x3f4));
                E(0x3f0) = (float)(x87_fcos(a) * r * 0.8f + E(0x414) + 4.8f);
                shoot(0x41d6ae, e, 71);
                I(0x3ec) = x; I(0x3f0) = y; I(0x3f4) = z;
            }
            till(e, 60);
        } else {
            if (I(0xa1c) == 43) shoot(0x41d72a, e, 40);
            till(e, 60);
        }
        break;
    case 2:
        if (kind == 83) {                            /* a storm of 100 */
            I(0xa1c)++;
            for (int32_t i = 0; i != 100; i++) {
                if (I(0xa1c) != i / 4 + 30) continue;
                if (i % 16 == 0) sound(0x41d78e, 663);
                const int32_t x = I(0x3ec), y = I(0x3f0), z = I(0x3f4);
                const float yaw = E(0x41c);
                float a = turn();
                long double r = rand01(), s = x87_fsin(a);
                r += r;
                E(0x3ec) = (float)(E(0x3ec) - x87_fcos(yaw) * s * r * 4.0f);
                E(0x3f4) = (float)(x87_fsin(yaw) * s * r * 4.0f + E(0x3f4));
                E(0x3f0) = (float)(x87_fcos(a) * r * 4.0f + E(0x3f0) + 6.0f);
                E(0x41c) = (float)(x87_fsin(-(long double)a) * 0.62831855f + yaw);
                shoot(0x41d856, e, 71);
                E(0x41c) = yaw;
                I(0x3ec) = x; I(0x3f0) = y; I(0x3f4) = z;
            }
            E(0x41c) = (float)turn_towards(E(0x41c), want, 0.15707964f);
            till(e, 150);
            break;
        }
        if (kind == 84) {                            /* a stamp; eight from a ring about its home */
            t = ++I(0xa1c);
            if (t == 8) E(0x3fc) = 1.5f;
            else if (t > 30 && t < 60) slam_dust(0x41d918, e, 95);
            if (I(0xa1c) == 63) { gc4(0x41d934, SHAKE, 30, 4, 4, 0x3f800000u); sound(0x41d93e, 365); gc1(0x41d945, AFTER_IMAGE, 32); }
            if (I(0xa1c) == 1) for (int i = 0; i != 8; i++) ring_shot(0x41d9d6, e, &E(0x410), &E(0x418), 1);
            till(e, 80);
            break;
        }
        clip(e, 6);
        t = ++I(0xa1c);
        if (t == 1) E(0x3fc) = 1.5f;
        else if (t > 30 && t < 60) slam_dust(0x41da7b, e, 92);
        if (I(0xa1c) == 55) {
            shoot(0x41da94, e, 17);
            gc4(0x41daa4, SHAKE, 30, 4, 4, 0x3f800000u); sound(0x41daae, 365); gc1(0x41dab5, AFTER_IMAGE, 32);
            here_n(0x41dad8, e, 0.0f, 15, 1.0f, 1);
            here_n(0x41daff, e, 0.0f, 54, 0.8f, 64);
            here_n(0x41db22, e, 0.0f, 42, 0.4f, 1);
            here_n(0x41db51, e, 2.0f, 75, 1.0f, 1);
        }
        till(e, 80);
        break;
    case 0: {                                        /* three times three shots, then state 2 */
        const int32_t round = I(0xa28);
        t = ++I(0xa1c);
        if (round == 3) {
            if (t == 180) { I(0xa24) = 0; I(0xa28) = 0; I(0xa1c) = 0; I(0xa18) = 2; I(0x3f8) = 0; I(0x400) = 0; }
        } else if (t == (I(0xa24) == 3 ? 160 : 20)) {
            if (++I(0xa24) == 3) I(0xa28) = round + 1;
            else if (I(0xa24) == 4) I(0xa24) = 0;
            I(0xa1c) = 0; I(0xa18) = 1;
        }
        clip(e, 0);
        break;
    }
    default: break;
    }
    if (I(0xa18) == 10) return;
    if (I(0xa18) == 2) { I(0x9c8) = 0; return; }
    /* a figure of eight about its home, across the camera's view */
    const int32_t at = I(0xa20) % 400;
    I(0xa20)++;
    long double a = ((long double)(I(0xa14) & 7) * 50.0f + (long double)(2 * at)) * 0.015707964f;
    long double up = x87_fsin(a * 3.0f);
    float h = (float)(up + up + 1.5f);
    long double r = x87_fsin(a) * 8.0f, b = 1.5707964f - (long double)s_cam_yaw;
    float bf = (float)b;
    I(0xa60) = I(0x410); I(0xa68) = I(0x418);
    float gx = (float)(x87_fsin(b) * r + E(0x410) - E(0x3ec)), gz = (float)(x87_fcos(bf) * r + E(0x418) - E(0x3f4));
    long double d2 = (long double)gz * gz + (long double)gx * gx;
    if (d2 > 0.0f) {
        float d = (float)x87_fsqrt(d2);
        turn_to_player(e, 0.1f);
        glide(e, gx, gz, 0.005f, d);
    }
    I(0x9bc) = 1;
    long double top = (long double)h + E(0x3dc);
    hover(e, top, top + 1.0f);
}

/* ---- batch 24: the jelly, Shadow Elise, the Archdevil's hands ---- */
#define WA(a) (*(uint32_t *)(uintptr_t)(a))
#define IA(a) (*(int32_t *)(uintptr_t)(a))
#define FA(a) (*(float *)(uintptr_t)(a))
#define SHOW 0x457d20u                               /* (column, row, text): a debug line (lead) */
#define SPRINTF 0x4c238fu
#define S_KANI_F 0x4dfea0u                           /* "KANI:%f " */
static void zero(uint8_t *e, int a, int b, int c, int d) { I(a) = 0; I(b) = 0; I(c) = 0; I(d) = 0; }

/* FUN_00421040: two arms (+0xa4c, +0xa50: 0 whole, 1 hit, 2 gone, 3 sweeping; +0xa54 their ticks; +0xa3c their clips) (leads) */
static void jelly_count(uint32_t print, uint32_t show, int32_t row, int32_t v)
{
    char *b = g_gate.buf(0x421040u);
    gc3(print, SPRINTF, A(b), S_KANI, (uint32_t)v);
    gc3(show, SHOW, 30, (uint32_t)row, A(b));
}
static void jelly_down(uint8_t *e) { I(0x430) = 0; I(0xa18) = 1; I(0xa1c) = 0; I(0xa34) = 7; }
static void jelly_stunned(uint8_t *e)
{
    I(0xa1c)++; I(0xa20)++;
    if (I(0xa1c) == 60) gc0(0x421156, 0x401290u);
    if (I(0xa34) == 12) {
        if (I(0xa20) == 60) { I(0xa3c) = 6; I(0xa34) = 8; I(0xa38) = 8; I(0xa40) = 6; }
        return;
    }
    const int32_t t = I(0xa1c);
    if (t >= 90 && t < 390) I(0xa34) = I(0xa38) = 8;
    if (t >= 390) I(0xa34) = I(0xa38) = I(0xa3c) = I(0xa40) = 9;
    if (t >= 510) { I(0xa1c) = 0; I(0xa18) = 0; zero(e, 0xa34, 0xa38, 0xa3c, 0xa40); }
}
static void jelly_spin(uint8_t *e, int32_t s)        /* ticks 0..349 of its spin */
{
    const int r = s % 32;
    if (r == 0) sound(0x4213b1, 661); else if (r == 16) sound(0x4213b1, 662);
    if (s < 140)
        for (int i = 0; i != 2; i++)
            if (I(0xa4c + 4 * i) == 0) effect_n(0x4213fc, E(0x6c4 + 12 * i), (long double)E(0x6c8 + 12 * i) - 1.0f, E(0x6cc + 12 * i), 95, 0.8f, 0);
    if (s < 150) return;
    if (s == 150) {
        IA(0x9dbe6bcu) = 0; IA(0x9dbe6c0u) = 0; IA(0x9dbe6c8u) = 0; IA(0x9dbe6ccu) = 0; IA(0x9dbe6d0u) = 0;
        shoot(0x421439, e, 43);
    }
    long double v = (long double)(s - 150) * 0.001f;
    if (v > 0.03f) v = 0.03f;
    if (s - 150 > 270) v -= (long double)(s - 420) * 0.003f;
    if (!(v >= 0.0f)) v = 0.0f;
    E(0x41c) = (float)(v + E(0x41c));
}
static void jelly_arm(uint8_t *e, int i)
{
    int32_t *st = &I(0xa4c + 4 * i), *t = &I(0xa54 + 4 * i), *c = &I(0xa3c + 4 * i);
    ++*t;
    switch (*st) {
    case 0: if (I(0xa24) == i && I(0xa20) == 100 && I(0xa4c + 4 * (i ^ 1)) != 3) { *t = 0; *st = 3; *c = i + 2; } break;
    case 1: if (*t >= 30) { *t = 0; *st = 2; *c = 6; } break;
    case 2: if (I(0xa20) < 500 && *t >= 600) { *t = 0; *st = 0; *c = 0; } break;
    case 3:
        if (*t == 1) { I(0xa24) = i; I(0xa28) = 400; }
        if (*t == 220) *c = 0;
        if (*t == 340) { *t = 0; *st = 0; }
        break;
    }
}
static void jelly_sweep(uint8_t *e)                  /* an arm's sweep: 400 ticks, the player pushed round (0x9b27454, lead) */
{
    const int32_t q = 400 - --I(0xa28);
    jelly_count(0x421608, 0x421616, 12, q);
    if (q < 1 || q >= 401) return;
    if (q < 281 && q % 15 == 0) { const uint32_t n = (uint32_t)I(0xa24); long double y = (long double)rand01() * 15.0f; effect_n(0x421669, 0.0f, y, 0.0f, 87, 1.0f, n); }
    if (q == 11) { sound(0x42167b, 548); return; }
    if (q < 61) return;
    long double v = (long double)(q - 61) * 0.0001f;
    if (v > 0.005f) v = 0.005f;
    if (q > 351) v -= (long double)(q - 351) * 0.0001f;
    if (!(v >= 0.0f)) v = 0.0f;
    if (I(0xa24) != 0) v = -v;
    FA(0x9b27454u) = (float)v;
}
static void jelly_fights(uint8_t *e)
{
    const int32_t m = ++I(0xa1c) % 400;
    if (I(0xa34) == 11 && ++I(0xa2c) >= 60) I(0xa34) = 0;
    if (m == 190) {                                  /* fills up to four actors with kind 55 */
        int32_t n = 4;
        for (uint8_t *o = s_actors; o != s_actors + 128 * 0xb20; o += 0xb20) if (I32(o + 0x424) != 0) n--;
        for (; n > 0; n--) {
            long double a = (long double)rand01() * 6.2831855f;
            uint32_t z = fb(x87_fcos(a) * 20.0f), y = fb((long double)E(0x3f0) + 2.0f), x = fb(x87_fsin(a) * 20.0f);
            uint32_t o = gc4(0x4212b6, 0x41de00u, x, y, z, 55);   /* actor_spawn */
            long double yaw = (long double)rand01() * 6.2831855f;
            IA(o + 0xa90) = 1;
            FA(o + 0x41c) = (float)yaw;
        }
    }
    if (m >= 150 && m < 250) {
        I(0xa38) = 10;
        for (int32_t k = 170; k != 234; k += 8) if (m == k) { shoot(0x42130d, e, 42); sound(0x421317, 330); }
    } else I(0xa38) = 0;
    const int32_t s = I(0xa20) - 500;
    if (++I(0xa20) == 900) { I(0xa20) = 0; I(0xa24) ^= 1; }
    if (s >= 0 && s < 350) jelly_spin(e, s);
    for (int i = 0; i != 2; i++) jelly_arm(e, i);
    if (I(0xa4c) == 2 && I(0xa50) == 2) { zero(e, 0xa54, 0xa4c, 0xa58, 0xa50); jelly_down(e); }
    jelly_count(0x4215cb, 0x4215d9, 11, I(0xa28));
    if (I(0xa28) > 0) jelly_sweep(e);
}
void ai_421040(uint8_t *e)
{
    long double bob = x87_fsin((long double)I(0xa20) * 0.01f);
    E(0x3f0) = (float)(bob + bob + 10.0f);
    FA(0x9b27454u) = 0.0f;
    I(0x3f8) = 0; I(0x3fc) = 0; I(0x400) = 0;
    if (I(0xa18) == 10) {                            /* comes down from 50 */
        const int32_t t = I(0xa1c)++;
        E(0x3f0) = (float)(50.0f - (long double)(38 * t) * 0.005f);
        if (t + 1 >= 200) rest(e);
        return;
    }
    E(0x3f0) = 12.0f;
    if (I(0xa18) != 1 && I(0xa4c) == 6 && I(0xa50) == 6) jelly_down(e);
    if (I(0xa18) == 1) jelly_stunned(e); else jelly_fights(e);
    clips_fade(e, I(0xa34), I(0xa38), I(0xa3c), I(0xa40));
}

/* FUN_004278c0: kind 66, Shadow Elise: takes a pickup and attacks by its kind; else slashes near her */
static void elise_show(uint32_t print, uint32_t show, int32_t row, double v)
{
    char *b = g_gate.buf(0x4278c0u);
    uint32_t a[4] = { A(b), S_KANI_F };
    __builtin_memcpy(&a[2], &v, 8);
    gcn(print, SPRINTF, 4, a);
    gc3(show, SHOW, 30, (uint32_t)row, A(b));
}
static void elise_idle(uint8_t *e) { zero(e, 0xa1c, 0xa20, 0xa24, 0xa18); }
static void face(uint8_t *e, long double want, float step) { E(0x41c) = (float)turn_towards(E(0x41c), (float)want, step); }
static void elise_attack(uint8_t *e)                 /* state 5: +0xa38 the pickup's kind + 1, +0xa90 0..2 by its hp */
{
    const int32_t t = ++I(0xa1c), level = I(0xa90);
    I(0xab8) = 0;
    clip(e, 15);
    const int32_t ate = I(0xa38);
    if (ate == 1) I(0xa88) = 2;
    if (ate == 2) I(0xa88) = 3;
    if (ate == 3) I(0xa88) = 0;
    if (ate == 4) I(0xa88) = 1;
    if (ate == 2) {
        if (t == 1) {
            sound(0x427ce3, 381);
            effect_n(0x427d06, E(0x3ec), E(0x3f0), E(0x3f4), 114, 1.0f, 1);
            effect_n(0x427d2a, E(0x3ec), E(0x3f0), E(0x3f4), 114, 1.0f, 2);
            I(0xae4) = I(0xa90) == 0 ? 300 : I(0xa90) == 1 ? 600 : 900;
        }
    } else if (ate == 1) {
        const int n = level == 1 ? 2 : level == 2 ? 3 : 1;
        for (int i = 0; i != n; i++) {
            if (I(0xa1c) != 20 + 10 * i) continue;
            sound(0x427db8, 378);
            const float from = (float)((long double)i * 0.07853982f);
            for (int j = 0; j != 16; j++) {          /* a ring of 16 */
                const int32_t x = I(0x3ec), y = I(0x3f0), z = I(0x3f4);
                const float yaw = E(0x41c);
                E(0x3f0) = (float)((long double)E(0x3f0) + 3.0f);
                E(0x41c) = (float)((long double)j * 0.3926991f + from + yaw);
                shoot(0x427e2b, e, 61);
                I(0x3ec) = x; I(0x3f0) = y; I(0x3f4) = z; E(0x41c) = yaw;
            }
        }
    } else if (ate == 4) {
        const int n = level == 1 ? 3 : level == 2 ? 5 : 1;
        for (int i = 0; i != n; i++) if (I(0xa1c) == 1 + 20 * i) shoot(0x427ebe, e, 58);
        if (I(0xa1c) >= (n * 5 + 15) * 4) elise_idle(e);
        return;
    } else if (ate == 3) {
        const int n = level == 2 ? 2 : 1;
        if (I(0xa1c) == 50) E(0x41c) = (float)((long double)E(0x41c) + 3.1415927f);
        for (int i = 0; i != n; i++) if (I(0xa1c) == 20 + 30 * i) { shoot(0x427f49, e, 59); sound(0x427f53, 557); }
    }
    if (I(0xa1c) >= 60) elise_idle(e);
}
static int elise_fetch(uint8_t *e)                   /* state 4: to pickup +0xa14, then eats it; -> 1 while it chases */
{
    const uint32_t k = 0x9cd2808u + 128u * (uint32_t)I(0xa14);
    if (I(0xa1c) == 0) {
        if (++I(0xa20) >= 180 || IA(k + 0x28) < 0 || IA(k + 0x28) > 3) { I(0xa18) = 0; I(0xa1c) = 0; I(0xa20) = 0; return 0; }
        const float yaw = E(0x41c);
        long double gx = FA(k) - (x87_fsin(yaw) * 1.8f + E(0x3ec)), gz = FA(k + 8) - (x87_fcos(yaw) * 1.8f + E(0x3f4)), d2 = gz * gz + gx * gx;
        float d = 0.01f;
        if (d2 > 0.0f) d = (float)x87_fsqrt(d2); else gz = 0.01f;
        long double a = turn_towards(yaw, (float)x87_fpatan(gx, gz), 0.15707964f);
        E(0x41c) = (float)a;
        I(0xa84)++;
        E(0x3f8) = (float)(x87_fsin(a) * 0.08f + (long double)E(0x3f8) * 0.95f);
        E(0x400) = (float)(x87_fcos(a) * 0.08f + (long double)E(0x400) * 0.95f);
        if (I(0xa84) > 10) I(0xa84) = 10;
        if (!(d > 1.8f)) I(0xa1c)++;
        return 1;
    }
    if (++I(0xa1c) == 8) { sound(0x427b6b, 538); I(0xa34) = I(0xa38); }
    if (I(0xa1c) == 8) {
        const int32_t kind = IA(k + 0x28);
        I(0xa38) = kind >= 0 && kind <= 3 ? kind + 1 : 0;
        if (I(0xa38) != 0) I(0xa88) = kind == 0 ? 2 : kind == 1 ? 3 : kind == 2 ? 0 : 1;
        IA(k + 0x28) = -1;
    }
    clip(e, I(0xa1c) < 15 ? 14 : 0);
    if (I(0xa1c) == 60) { I(0xa18) = 5; I(0xa1c) = 0; I(0xa20) = 0; }
    return 0;
}
static void elise_prowl(uint8_t *e, float dist)      /* state 0 */
{
    I(0xa20)++; I(0xa24)++;
    clip(e, 2);
    if (I(0xa20) == 1) {                             /* a point of the circle of 10, or where she is */
        long double a = ((long double)rand01() + 0.5f) * 3.1415927f + E(0xa70);
        E(0xa70) = (float)a;
        E(0xa6c) = (float)(x87_fsin(a) * 10.0f);
        E(0xa74) = (float)(x87_fcos(a) * 10.0f);
        if ((crt_rand() & 3) == 0) { E(0xa6c) = s_pl_pos[0]; E(0xa74) = s_pl_pos[2]; }
    }
    float gx = (float)((long double)E(0xa6c) - E(0x3ec));
    long double gzl = (long double)E(0xa74) - E(0x3f4);
    float gz = (float)gzl, d = 0.01f;
    long double d2 = gzl * gz + (long double)gx * gx;
    if (d2 > 0.0f) d = (float)x87_fsqrt(d2); else gz = 0.01f;
    elise_show(0x42832a, 0x428338, 11, d);
    face(e, x87_fpatan(gx, gz), 0.031415928f);
    if (!(dist >= 8.0f) && I(0xa20) > 30) {
        const int32_t next = (crt_rand() & 3) == 0 ? 1 : crt_rand() & 3 ? 2 : 3;
        elise_idle(e);
        I(0xa18) = next;
        return;
    }
    if (d > 4.0f && I(0xa20) < 180) {
        if (I(0xa20) == 60 && (uint32_t)crt_rand() % 3u == 0) { elise_idle(e); I(0xa18) = 3; }
        push(e, E(0x41c), 0.05f);
        return;
    }
    float best = 1000.0f;                            /* the nearest pickup over 4 away, within 40 of the middle */
    I(0xa14) = -1;
    for (uint32_t i = 0; i != WA(0x57fd08u); i++) {
        const uint32_t k = 0x9cd2808u + 128u * i;
        if (IA(k + 0x28) < 0 || IA(k + 0x28) > 3) continue;
        long double x = FA(k), z = FA(k + 8), r = x * x + z * z;
        if (r > 0.0f) r = x87_fsqrt(r);
        if (r > 40.0f) continue;
        x = (long double)FA(k) - E(0x3ec); z = (long double)FA(k + 8) - E(0x3f4); r = x * x + z * z;
        if (r > 0.0f) r = x87_fsqrt(r);
        if (r > 4.0f && !(r >= best)) { best = (float)r; I(0xa14) = (int32_t)i; }
    }
    I(0xa34) = 0;
    if (I(0xa14) != -1) { I(0xa18) = 4; I(0xa1c) = 0; }
    I(0xa20) = 0;
}
void ai_4278c0(uint8_t *e)
{
    long double dx = (long double)s_pl_pos[0] - E(0x3ec), dz = (long double)s_pl_pos[2] - E(0x3f4), d2 = dz * dz + dx * dx;
    float dist = 0.01f;
    int32_t t;
    int chases = 0;
    if (nil(d2)) dz = 0.01f; else dist = (float)x87_fsqrt(d2);
    const float want = (float)x87_fpatan(dx, dz);
    I(0xab8) = 0; I(0x24) = 1;
    I(0xa90) = (long double)E(0x42c) * 0.33f > E(0x428) ? 2 : (long double)E(0x42c) * 0.66f > E(0x428) ? 1 : 0;
    if (I(0xae4) > 60) effect_n(0x4279c5, E(0x3ec), (long double)E(0x3f0) + 2.0f, E(0x3f4), 149, 0.05f, (uint32_t)I(0xae8));
    switch (I(0xa18)) {
    case 10: if (s_stage_phase == 3) rest(e); break;
    case 0: elise_prowl(e, dist); break;
    case 1:                                          /* a leaping slash */
        if (++I(0xa1c) == 1) clip(e, 3);
        if (I(0xa1c) == 10) clip(e, 8);
        t = I(0xa1c);
        if (t == 1) E(0x3fc) = 0.7f;
        if (t < 10) face(e, want, 0.31415927f);
        if (I(0xa1c) == 16) { sound(0x4281ce, 327); if (I(0xa1c) == 16) shoot(0x4281e4, e, 13); }
        t = I(0xa1c);
        if (t >= 0 && t < 15) push(e, E(0x41c), 0.08f);
        if (t >= 80) elise_idle(e);
        break;
    case 2:                                          /* two slashes */
        clip(e, ++I(0xa1c) >= 30 ? 7 : 6);
        if (I(0xa1c) < 10) face(e, want, 0.31415927f);
        if (I(0xa1c) == 8) { sound(0x428097, 327); shoot(0x4280a0, e, 51); }
        if (I(0xa1c) == 38) { sound(0x4280b6, 327); shoot(0x4280bf, e, 52); }
        t = I(0xa1c);
        if (t >= 0 && t < 10) push(e, E(0x41c), 0.08f);
        if (t >= 30 && t < 40) push(e, E(0x41c), 0.08f);
        if (t >= 100) elise_idle(e);
        break;
    case 3:                                          /* turns tail */
        ++I(0xa1c);
        clip(e, 9);
        if (I(0xa1c) < 20) I(0xab8) = 0;
        if (I(0xa1c) < 3) face(e, (long double)want + 3.1415927f, 0.62831855f);
        t = I(0xa1c);
        if (t == 1) E(0x3fc) = 0.2f;
        if (t < 30) push(e, E(0x41c), 0.08f);
        if (t >= 40) elise_idle(e);
        break;
    case 4: chases = elise_fetch(e); break;
    case 5: elise_attack(e); break;
    default: break;
    }
    long double v = (long double)E(0x3f8) * E(0x3f8) + (long double)E(0x400) * E(0x400);
    if (v > 0.0f) v = x87_fsqrt(v);
    long double top = I(0xa18) == 0 ? 0.18f : 0.4f;
    if (v > top) {
        E(0x3f8) = (float)(top * E(0x3f8) / v);
        E(0x400) = (float)(top * E(0x400) / v);
    }
    elise_show(0x4285ce, 0x4285dc, 12, (double)v);
    elise_show(0x4285f7, 0x428605, 13, E(0x3f8));
    elise_show(0x428620, 0x42862e, 14, E(0x400));
    if (!chases && --I(0xa84) < 0) I(0xa84) = 0;
}

/* FUN_00422db0: kinds 63, 64: the Archdevil's hands, one each side; his body (62) calls them (+0xa2c: 1 called, 2 there, 3 fire) (leads) */
static void hand_spark(uint32_t site, uint8_t *e, float wide, float tall, float up, int low, uint32_t kind, float size, uint32_t n)
{
    float x = (float)(((long double)rand01() - 0.5f) * wide + E(0x3ec));
    long double h = rand01();
    if (!low) h -= 0.5f;
    float y = (float)(h * tall + E(0x3f0) + up);
    long double z = ((long double)rand01() - 0.5f) * wide + E(0x3f4);
    z = x87_fcos(E(0x41c)) * 8.0f + z;
    effect_n(site, x87_fsin(E(0x41c)) * 8.0f + x, y, z, kind, size, n);
}
/* to +0xa60 / +0xa68, at most 3 a step; -> the distance */
static long double hand_go(uint8_t *e, float k, float damp, int always)
{
    float gx = (float)((long double)E(0xa60) - E(0x3ec));
    long double gzl = (long double)E(0xa68) - E(0x3f4);
    float gz = (float)gzl;
    long double d = gzl * gz + (long double)gx * gx, gxl = gx;
    if (d > 0.0f) {
        d = x87_fsqrt(d);
        I(0x9bc) = 1;
        if (d > 3.0f) { gxl = (long double)gx * 3.0f / d; gz = (float)((long double)gz * 3.0f / d); }
    }
    if (always) I(0x9bc) = 1;
    E(0x3f8) = (float)(gxl * k + (long double)E(0x3f8) * damp);
    E(0x400) = (float)((long double)gz * k + (long double)E(0x400) * damp);
    return d;
}
static void hand_gale(uint8_t *e)                    /* a rush with wind: two effects a tick, their records (0x9d2e598, 144 bytes) then changed */
{
    push(e, E(0x41c), 0.2f);
    effect(0x423444, E(0x3ec), (long double)E(0x3f0) + 5.0f, E(0x3f4), 81, 0.5f);
    if (IA(0x527654u) != -1) {
        const uint32_t p = 0x9d2e598u + 144u * WA(0x527654u);
        FA(p + 0x1c) = (float)((long double)E(0x41c) + 1.5707964f);
        IA(p + 0x18) = 0; IA(p + 0x20) = 0;
        long double v = (long double)rand01() + 0.2f;
        IA(p + 0x34) = 0;
        FA(p + 0xc) = (float)(v * 0.2f);
        IA(p + 0x44) = crt_rand() & 0xff;
    }
    effect(0x4234c5, E(0x3ec), (long double)E(0x3f0) + 5.0f, E(0x3f4), 148, 0.5f);
    if (IA(0x527654u) == -1) return;
    const uint32_t p = 0x9d2e598u + 144u * WA(0x527654u);
    long double v = ((long double)rand01() + 1.2f) * 0.2f;
    const float yaw = E(0x41c);
    IA(p + 0x10) = 0;
    FA(p + 0xc) = (float)-(x87_fsin(yaw) * FA(p + 0x38) * v);
    FA(p + 0x14) = (float)-(x87_fcos(yaw) * FA(p + 0x38) * v);
    for (uint32_t i = 0; i != 12; i += 4) FA(p + i) = (float)(((long double)rand01() - 0.5f) * FA(p + 0x38) * 15.0f + FA(p + i));
    uint32_t r = (uint32_t)crt_rand() % 100u;
    IA(p + 0x34) = 0;
    IA(p + 0x40) = (int32_t)r + 20;
}
static void hand_joint(uint8_t *e, float ang, float side)   /* state 3: side by side with the body, then both fire */
{
    model_clip(e, 0);
    face(e, ang, 0.015707964f);
    long double a = 3.1415927f - (long double)ang;
    E(0xa60) = (float)(x87_fcos(a) * side * 4.0f + x87_fsin(ang) * 10.0f);
    E(0xa68) = (float)(x87_fsin(a) * side * 4.0f + x87_fcos(ang) * 10.0f);
    if (I(0xa2c) <= 2) hand_spark(0x422fba, e, 5.0f, 5.5f, 2.0f, 1, 95, 0.4f, 1);
    long double d = hand_go(e, 0.017f, 0.85f, 0);
    if (!(d >= 3.0f) && I(0xa2c) == 1) I(0xa2c) = 2;
    if (I(0xa2c) != 3) return;
    if (++I(0xa1c) == 1) {
        for (int i = 0; i != 5; i++) effect(0x4230cb, E(0x3ec), E(0x3f0), E(0x3f4), 25, 2.2f);
        effect(0x4230f5, E(0x3ec), E(0x3f0), E(0x3f4), 66, 2.8f);
    }
    if (KIND == 63) {
        if (I(0xa1c) == 1) { gc1(0x423117, AFTER_IMAGE, 32); sound(0x423121, 365); }
        if (I(0xa1c) == 15) { sound(0x423136, 655); gc4(0x423146, SHAKE, 80, 4, 4, 0x3f800000u); }
    }
    for (int32_t k = 15; k != 95; k += 4) if (I(0xa1c) == k) gc3(0x42315a, SHOOT, A(e), 49, 2);
    if (I(0xa1c) > 180) zero(e, 0xa2c, 0xa1c, 0xa18, 0xa30);
}
static void hand_next(uint8_t *e) { I(0xa1c) = 0; I(0xa18) = I(0xa2c) == 1 ? 3 : 0; }
void ai_422db0(uint8_t *e)
{
    long double dx = (long double)s_pl_pos[0] - E(0x3ec), dz = (long double)s_pl_pos[2] - E(0x3f4);
    if (nil(dz * dz + dx * dx)) dz = 0.01f;
    const float want = (float)x87_fpatan(dx, dz);
    I(0x3f0) = 0; I(0x3fc) = 0;
    float ang = 0.0f;
    uint8_t *o = s_actors;                           /* the body; none: the last record (retail's loop variable) */
    for (int i = 0; i != 128; i++) {
        o = s_actors + 0xb20 * i;
        if (I32(o + 0x424) != 0 && I32(o + 0x420) == 62) { ang = *(float *)(void *)(o + 0x41c); break; }
    }
    const float side = KIND == 63 ? 1.0f : -1.0f;
    I(0xab4) = 0;
    switch (I(0xa18)) {
    case 10: if (s_stage_phase == 6) { I(0xa5c) = 0; rest(e); } return;
    case 3: hand_joint(e, ang, side); return;
    case 2:
        ++I(0xa1c);
        I(0x9bc) = 0;
        model_clip(e, 3);
        if (I(0xa1c) < 30) hand_spark(0x423253, e, 2.0f, 2.0f, 5.5f, 0, 112, 1.0f, 1);
        if (I(0xa30) % 3 == 2) { if (I(0xa1c) == 30) { shoot(0x42327a, e, 35); sound(0x423284, 546); } }
        else for (int32_t k = 30; k != 150; k += 40) {
            if (I(0xa1c) != k) continue;
            const int second = KIND == 63;
            if (second) sound(0x4232b2, 378); else sound(0x4232c1, 535);
            shoot(0x4232ca, e, second ? 57 : 56);
        }
        if (I(0xa1c) == 220) hand_next(e);
        return;
    case 1: {
        if (++I(0xa1c) >= 60) { I(0x9bc) = 0; I(0xab4) = 1; model_clip(e, 2); }
        if (I(0xa1c) < 60) hand_spark(0x4233b3, e, 2.0f, 2.0f, 20.5f, 0, 149, 0.1f, (uint32_t)I(0xae8));
        if (I(0xa1c) == 62) sound(0x4233c9, 349);
        if (I(0xa1c) >= 60 && I(0xa1c) < 120) hand_gale(e);
        if (I(0xa1c) == 85) shoot(0x42358d, e, 17);
        if (I(0xa1c) == 240) hand_next(e);
        return;
    }
    case 0: {
        I(0xa1c)++; I(0xa20)++;
        model_clip(e, 0);
        const float off = I(0xa24) == 1 ? -4.0f : 4.0f;
        face(e, want, 0.015707964f);
        if (I(0xa20) == 1) I(0xa28) = (crt_rand() & 31) + 200;
        if (I(0xa2c) == 1) { I(0xa1c) = 0; I(0xa20) = 0; I(0xa18) = 3; }
        else if (I(0xa20) == I(0xa28)) {
            I(0xa1c) = 0; I(0xa20) = 0;
            I(0xa18) = ++I(0xa30) % 3 != 0 ? 2 : 1;
            if (I32(o + 0xa28) == 1) I(0xa18) = 0;
        }
        if (I(0xa1c) == 1) {                         /* her left or right on the screen, 16 or 24 away */
            E(0xa60) = (float)(((long double)off + 20.0f) * x87_fcos(s_cam_yaw) * side);
            E(0xa68) = (float)(((long double)off + 20.0f) * x87_fsin(s_cam_yaw) * side);
        }
        if (!(hand_go(e, 0.00322f, 0.92f, 1) >= 3.0f)) { I(0xa1c) = 0; I(0xa24) ^= 1; }
        return;
    }
    default: return;
    }
}

/* ---- batch 25: the Archdevil's body, the one with two arms, the wyvern ---- */
#define S_KANI_4F 0x4dfe94u                          /* "KANI:%4f  " */
#define S_STAT 0x4dfe7cu                             /* "STAT:%d " */
RETAIL_STATIC(0x5dfcb0, int32_t, s_devil_ring, );    /* which of five paths its ten followers (kind 96) take (lead) */
static void shoot_n(uint32_t site, uint8_t *e, uint32_t pattern, uint32_t n) { gc3(site, SHOOT, A(e), pattern, n); }
static void shoot_mouth(uint32_t site, uint8_t *e, uint32_t pattern, uint32_t n)   /* from its first joint, place and yaw kept */
{
    const int32_t x = I(0x3ec), y = I(0x3f0), z = I(0x3f4), yaw = I(0x41c);
    for (int i = 0; i != 3; i++) I(0x3ec + 4 * i) = I(0x6c4 + 4 * i);
    shoot_n(site, e, pattern, n);
    I(0x41c) = yaw; I(0x3ec) = x; I(0x3f0) = y; I(0x3f4) = z;
}
static uint8_t *actor_of(int32_t kind, uint8_t *none)   /* the last live one */
{
    for (uint8_t *o = s_actors; o != s_actors + 128 * 0xb20; o += 0xb20) if (I32(o + 0x424) != 0 && I32(o + 0x420) == kind) none = o;
    return none;
}
static void done(uint8_t *e, int32_t t) { if (I(0xa1c) >= t) rest(e); }

/* FUN_00423ff0: kind 62, the Archdevil's body, between his hands 63 / 64; 65: a part, turned like actor 0 (leads) */
static void devil_slam(uint8_t *e)                   /* state 1 */
{
    ++I(0xa1c);
    model_clip(e, 5);
    if (I(0xa1c) == 10) sound(0x424419, 556);
    if (I(0xa90) == 1 && IA(0x9c48e1cu) > 0) {       /* ends what she has running (lead) */
        if (I(0xa1c) == 150) {
            for (int i = 0; i != 3; i++) effect(0x424474, (long double)s_pl_pos[0] + 2.0f, s_pl_pos[1], s_pl_pos[2], 25, 0.5f);
            gc4(0x42448a, SHAKE, 30, 4, 4, 0x3f800000u);
            sound(0x424494, 365);
            gc1(0x42449b, AFTER_IMAGE, 32);
            IA(0x9c48e1cu) = 0;
        }
    } else for (int i = 0; i != 3; i++) {
        if (I(0xa1c) != 150 + 10 * i) continue;
        const float k = (float)((long double)i * 0.5f + 1.0f);
        shoot_n(0x4244e4, e, 28, 2);
        effect(0x424515, E(0x3ec), E(0x3f0), E(0x3f4), 66, (long double)k * 1.4f);
        effect(0x42453a, E(0x3ec), E(0x3f0), E(0x3f4), 67, k);
        gc4(0x42454a, SHAKE, 30, 4, 4, 0x3f800000u);
        sound(0x424557, 365);
        gc1(0x42455e, AFTER_IMAGE, 32);
    }
    done(e, 180);
}
static void devil_joint(uint8_t *e, uint8_t *a, uint8_t *b)  /* state 5: 1 called, 2 there, 3 fire; 1200 ticks at most */
{
    I(0xa20)++;
    model_clip(e, 9);
    if (I32(a + 0xa2c) == 2 && I32(b + 0xa2c) == 2) I32(a + 0xa2c) = I32(b + 0xa2c) = 3;
    if (I32(a + 0xa2c) == 3 && I32(b + 0xa2c) == 3) { ++I(0xa1c); done(e, 240); }
    if (I32(a + 0xa2c) == 0 && I32(b + 0xa2c) == 0) rest(e);
    if (I(0xa20) < 1200) return;
    rest(e);
    uint8_t *both[2] = { a, b };
    for (int i = 0; i != 2; i++) if (I32(both[i] + 0xa2c) != 0) { I32(both[i] + 0xa2c) = 0; rest(both[i]); }
}
void ai_423ff0(uint8_t *e)
{
    if (KIND == 65) { I(0xab4) = 1; I(0x41c) = I32(s_actors + 0x41c); return; }
    long double dx = (long double)s_pl_pos[0] - E(0x3ec), dz = (long double)s_pl_pos[2] - E(0x3f4), d2 = dz * dz + dx * dx;
    float dist = 0.01f;
    if (nil(d2)) dz = 0.01f; else dist = (float)x87_fsqrt(d2);
    const float want = (float)x87_fpatan(dx, dz);
    uint8_t *none = (uint8_t *)(uintptr_t)fb(want);  /* retail: an unset pointer, the angle's bits */
    uint8_t *a = actor_of(63, none), *b = actor_of(64, none);
    if (!(E(0x428) >= (long double)E(0x42c) * 0.5f)) { I(0xa90) = 1; if (++I(0xb1c) > 30) I(0xb1c) = 30; } else I(0xa90) = 0;
    if (I(0xa90) != 0) {
        float x = (float)(((long double)rand01() - 0.5f) * 15.0f + E(0x3ec));
        float y = (float)((long double)rand01() * 15.5f + E(0x3f0) + 5.0f);
        effect(0x424178, x, y, ((long double)rand01() - 0.5f) * 15.0f + E(0x3f4), 146, 0.2f);
    }
    char *t = g_gate.buf(0x423ff0u);
    const double dd = dist;
    uint32_t g[4] = { A(t), S_KANI_4F };
    __builtin_memcpy(&g[2], &dd, 8);
    gcn(0x424194, SPRINTF, 4, g);
    gc3(0x4241a2, SHOW, 30, 12, A(t));
    gc0(0x4241aa, 0x4249a0u);
    if (I(0xa28) == 1) {
        if (++I(0xa20) == 1) model_clip(e, 1);
        if (I(0xa20) == 180) model_clip(e, 2);
        if (I(0xa20) == 360) model_clip(e, 3);
        if (I(0xa20) == 600) { I(0xa20) = 0; I(0xa28) = 0; }
        I(0x3f0) = 0;
        return;
    }
    const int32_t st = I(0xa18);
    if (st == 10) { if (s_stage_phase == 6) { I(0xa5c) = 0; rest(e); } return; }
    switch (st) {
    case 0: {
        ++I(0xa1c);
        model_clip(e, 0);
        if (I(0xa1c) < 100) break;
        static const int32_t next[2][6] = { { 3, 2, 8, 6, 4, 6 }, { 3, 3, 8, 6, 4, 1 } };   /* 6: 7 when hurt */
        I(0xa1c) = 0;
        const int32_t r = ++I(0xa24) % 6;
        if (r < 0) break;
        const int32_t n = next[!(dist >= 15.0f)][r];
        I(0xa18) = n == 6 ? (I(0xa90) != 0) + 6 : n;
        break;
    }
    case 1: devil_slam(e); break;
    case 2:
        ++I(0xa1c);
        model_clip(e, 6);
        if (I(0xa1c) == 1) { sound(0x4245cd, 345); shoot_mouth(0x424623, e, 55, 2); }
        done(e, 60);
        break;
    case 3:
        ++I(0xa1c);
        model_clip(e, 7);
        if (I(0xa1c) == 30) { shoot(0x424721, e, 54); sound(0x42472b, 665); }
        if (I(0xa1c) >= 90) { s_devil_ring = (s_devil_ring + 1) % 5; rest(e); }
        break;
    case 4:                                          /* calls the hands */
        ++I(0xa1c);
        model_clip(e, 8);
        face(e, want, 0.015707964f);
        if (I(0xa1c) == 1) { I32(a + 0xa2c) = 1; I32(b + 0xa2c) = 1; }
        if (I(0xa1c) == 30) sound(0x4247c7, 548);
        if (I(0xa1c) >= 180) { I(0xa1c) = 0; I(0xa18) = 5; }
        break;
    case 5: devil_joint(e, a, b); break;
    case 6: case 7:
        ++I(0xa1c);
        model_clip(e, 5);
        if (I(0xa1c) == 80) {
            sound(0x424377, 557);
            for (int i = 0; i != 8; i++) {
                const int32_t yaw = I(0x41c);
                E(0x41c) = (float)((long double)i * 0.7853982f);
                shoot(0x4243b3, e, I(0xa18) == 6 ? 73 : 74);
                I(0x41c) = yaw;
            }
        }
        done(e, 250);
        break;
    case 8:                                          /* ten followers, 16 ticks apart */
        ++I(0xa1c);
        model_clip(e, 7);
        for (int32_t i = 0; i != 10; i++) {
            if (I(0xa1c) != 16 * i + 1) continue;
            const uint32_t o = gc4(0x4246a5, 0x41de00u, 0, 0, 0, 96);   /* actor_spawn */
            if (i == 0) gc1(0x4246ba, 0x424940u, (uint32_t)s_devil_ring);
            IA(o + 0xa28) = i;
            IA(o + 0xa24) = s_devil_ring;
        }
        done(e, 90);
        break;
    default: break;
    }
    I(0x3f0) = 0;
}

/* FUN_00423800: kind 69 with its arms 71, 70 (72: a part, turned like actor 0) */
static void arms_place(uint8_t *e, uint8_t *l, uint8_t *r)
{
    const int32_t t = ++I(0xa20);
    if (l != 0) {
        *(float *)(void *)(l + 0x3f0) = (float)x87_fsin((long double)t * 0.05f);
        *(float *)(void *)(l + 0x3ec) = (float)(x87_fcos(-(long double)E(0x41c)) * 10.0f);
        *(float *)(void *)(l + 0x3f4) = (float)(x87_fsin(-(long double)E(0x41c)) * 10.0f - 5.0f);
    }
    if (r != 0) {
        *(float *)(void *)(r + 0x3f0) = (float)x87_fsin((long double)t * 0.05f + 1.5707964f);
        *(float *)(void *)(r + 0x3ec) = (float)(x87_fcos(3.1415927f - (long double)E(0x41c)) * 10.0f);
        *(float *)(void *)(r + 0x3f4) = (float)(x87_fsin(3.1415927f - (long double)E(0x41c)) * 10.0f - 5.0f);
    }
}
void ai_423800(uint8_t *e)
{
    int32_t t;
    if (KIND == 72) { E(0x3f0) = -1.3f; I(0x41c) = I32(s_actors + 0x41c); }
    if (KIND == 70 || KIND == 71 || KIND == 72) { I(0xab4) = 1; return; }
    E(0x3f0) = -1.3f;
    long double dx = (long double)s_pl_pos[0] - E(0x3ec), dz = (long double)s_pl_pos[2] - E(0x3f4);
    if (nil(dz * dz + dx * dx)) dz = 0.01f;
    const float want = (float)x87_fpatan(dx, dz);
    uint8_t *arm[2] = { actor_of(71, 0), actor_of(70, 0) };
    arms_place(e, arm[0], arm[1]);
    const int32_t st = I(0xa18);
    if (st == 10) { if (s_stage_phase == 3) rest(e); return; }
    if (st < 0 || st > 4) return;
    static const uint8_t pose[5] = { 0, 7, 7, 5, 7 };
    ++I(0xa1c);
    model_clip(e, pose[st]);
    if (st == 0 || st == 2 || st == 3) {
        face(e, want, 0.031415928f);
        for (int i = 0; i != 2; i++) if (arm[i] != 0) face(arm[i], want, 0.031415928f);
    }
    switch (st) {
    case 0: if (I(0xa1c) >= 100) { I(0xa1c) = 0; I(0xa18) = (crt_rand() & 3) + 1; } break;
    case 1:                                          /* the arms sweep outwards */
        if (I(0xa1c) < 60) {
            if (arm[0] != 0) face(arm[0], 1.5707964f, 0.031415928f);
            if (arm[1] != 0) face(arm[1], -1.5707964f, 0.031415928f);
        } else for (int i = 0; i != 2; i++) {
            if (arm[i] == 0) continue;
            float *yaw = (float *)(void *)(arm[i] + 0x41c);
            *yaw = (float)(i == 0 ? (long double)*yaw + 0.02617994f : (long double)*yaw - 0.02617994f);
        }
        for (int32_t k = 60; k != 160; k += 10)
            for (int i = 0; i != 2; i++) if (arm[i] != 0 && I(0xa1c) == k) shoot_mouth(0x423f56, arm[i], 49, 1);
        till(e, 130);
        break;
    case 2:                                          /* five volleys of ten */
        for (int32_t k = 60; k != 1060; k += 200)
            for (int i = 0; i != 10; i++) if (I(0xa1c) == k + 17 * i) shoot_mouth(0x423c68, e, 49, 1);
        till(e, 1100);
        break;
    case 3:
        if (I(0xa1c) == 90) { shoot(0x423b55, e, 50); sound(0x423b5f, 665); }
        till(e, 200);
        break;
    case 4:                                          /* the arms by turns, every 100 ticks */
        for (int i = 0; i != 4; i++) {
            uint8_t *m = arm[i & 1];
            t = I(0xa1c) - 100 * i;
            if (t < 0 || t > 120 || m == 0) continue;
            float *yaw = (float *)(void *)(m + 0x41c);
            if (t < 60) face(m, want, 0.031415928f);
            else *yaw = (float)(*yaw - ((i & 1) == 1 ? -1.0f : 1.0f) * (long double)0.009424779f);
            for (int32_t k = 60; k != 105; k += 5) if (t == k) shoot_mouth(0x423dc9, m, 49, 1);
        }
        till(e, 530);
        break;
    }
}

/* FUN_004217e0: kinds 47 90 93: the wyvern: +0xa28 0 flies, 1 comes down, 2 on the ground, 3 takes off; +0xa24 the ticks */
RETAIL_STATIC(0x4df8c4, const float, s_perch, [4][2]);   /* where it lands: x, z */
static void wyvern_steps(uint8_t *e)                 /* its clips' sounds, by the clock's bits */
{
#define CL I(0x30 + 4 * I(0x2c))
#define CK I(0x50 + 4 * I(0x2c))
    if (CL >= 0 && CL <= 3 && (CK == 0x41a00000 || CK == 0x42c80000)) sound(0x4219f4, 373);
    if (CL == 4) {
        if (CK == 0x41200000) sound(0x421a15, 373);
        if (nil((long double)E(0x50 + 4 * I(0x2c)) - 60.0f)) sound(0x421a36, 373);
    }
    if (CL == 5 && CK == 0x42200000) sound(0x421a5b, 373);
    if (CL == 6 && CK == 0x42700000) sound(0x421a7c, 373);
    if (CL == 8 && (CK == 0x420c0000 || CK == 0x42960000)) sound(0x421aa7, 552);
#undef CL
#undef CK
}
static void wyvern_lands(uint8_t *e)
{
    if (++I(0xa24) < 80) I(0x3fc) = 0;
    float best = 60.0f;
    int near = 0;
    for (int i = 0; i != 4; i++) {
        long double x = (long double)s_perch[i][0] - E(0x3ec), z = (long double)s_perch[i][1] - E(0x3f4), d = z * z + x * x;
        if (d > 0.0f) d = x87_fsqrt(d);
        if (best > d) { best = (float)d; near = i; }
    }
    if (I(0xa20) > 0) {
        if (++I(0xa20) == 45) sound(0x421c10, 365);
        if (I(0xa20) >= 110) { I(0xa28) = 2; I(0xa20) = 0; I(0xa24) = 0; I(0xa18) = 0; }
    }
    I(0x9bc) = 0;
    if (!(E(0x3f0) > E(0x3dc))) { I(0x3f8) = 0; I(0x400) = 0; return; }
    if ((long double)E(0x3dc) + 10.0f >= E(0x3f0) && I(0xa20) == 0) { I(0xa20) = 1; model_clip(e, 16); }
    if (I(0xa24) <= 60) return;
    E(0x3f8) = (float)(((long double)s_perch[near][0] - E(0x3ec)) * 0.025f);
    E(0x400) = (float)(((long double)s_perch[near][1] - E(0x3f4)) * 0.025f);
    face(e, x87_fpatan(E(0x3ec), E(0x3f4)) + 3.1415927f, 0.04712389f);
    E(0x3fc) = (float)((long double)E(0x3fc) * 0.8f);
}
static void wyvern_next(uint8_t *e, float dist, float off)
{
    I(0xa24) = 0; I(0xa18) = 0;
    if (!(dist >= 10.0f)) I(0xa18) = !((!(off >= 0.0f) ? -(long double)off : off) >= 0.7853982f) ? 4 : 1;
    else if (dist > 20.0f) I(0xa18) = 2;
}
static void wyvern_again(uint8_t *e, int32_t t) { if (I(0xa24) == t) { I(0xa24) = 0; I(0xa18) = 0; } }
static uint32_t last_shot(void) { return IA(0x527650u) == -1 ? 0 : 0x9cb0008u + 276u * WA(0x527650u); }   /* the shot just made, 276 bytes */
static void wyvern_fights(uint8_t *e, float want, float dist, float off)
{
    const int32_t st = I(0xa18), x = I(0x3ec), y = I(0x3f0), z = I(0x3f4);
    I(0xab8) = 0;
    E(0x3f8) = (float)((long double)E(0x3f8) * 0.88f);
    I(0xa24)++; I(0x9c4) = 1;
    E(0x400) = (float)((long double)E(0x400) * 0.88f);
    switch (st) {
    case 0: {
        long double a = turn_towards(E(0x41c), want, 0.04712389f);
        E(0x41c) = (float)a;
        E(0x3f8) = (float)(x87_fsin(a) * 0.015f + E(0x3f8));
        E(0x400) = (float)(x87_fcos(a) * 0.015f + E(0x400));
        model_clip(e, 8);
        if (I(0xa24) != 60) return;
        if (++I(0xa20) == 5) { I(0xa28) = 3; I(0xab8) = 1; I(0xa24) = 0; return; }
        crt_rand();                                  /* retail picks 1 3 4 5 by distance, side and this draw, then always takes 3 */
        I(0xa18) = 3; I(0xa24) = 0;
        return;
    }
    case 1:
        model_clip(e, 10);
        if (I(0xa24) == 60) {
            sound(0x421edc, 530);
            gc1(0x421ee3, AFTER_IMAGE, 32);
            shoot(0x421eec, e, 28);
            effect(0x421f10, E(0x3ec), E(0x3f0), E(0x3f4), 66, 2.8f);
            effect(0x421f34, E(0x3ec), E(0x3f0), E(0x3f4), 67, 2.0f);
        }
        wyvern_again(e, 160);
        return;
    case 2: {                                        /* its breath: 90 shots */
        model_clip(e, 11);
        if (I(0xa24) < 160) face(e, want, 0.031415928f);
        const float yaw = E(0x41c), wide = I(0xa90) == 0 ? 0.125f : I(0xa90) == 1 ? 0.2f : 0.25f;
        for (int i = 0; i != 3; i++) I(0x3ec + 4 * i) = I(0x6c4 + 4 * i);
        if (I(0xa24) == 130) sound(0x421ffa, 554);
        for (int32_t i = 0; i != 90; i++) {
            if (I(0xa24) != i + 130) continue;
            E(0x41c) = (float)(((long double)rand01() - 0.5f) * wide * 3.1415927f + yaw);
            shoot(0x422061, e, 47);
        }
        I(0x3ec) = x; I(0x3f0) = y; I(0x3f4) = z; E(0x41c) = yaw;
        wyvern_again(e, 340);
        return;
    }
    case 3: {                                        /* three fireballs (lead) */
        model_clip(e, 12);
        const float wide = I(0xa90) == 1 ? 0.15f : I(0xa90) == 2 ? 0.35f : 0.125f;
        for (int i = 0; i != 3; i++) {
            if (I(0xa24) != 45) continue;
            const float yaw = E(0x41c);
            for (int j = 0; j != 3; j++) I(0x3ec + 4 * j) = I(0x6c4 + 4 * j);
            if (i == 1) E(0x41c) = (float)((long double)wide * 3.1415927f + yaw);
            else if (i == 2) E(0x41c) = (float)(yaw - (long double)wide * 3.1415927f);
            shoot(0x422188, e, 72);
            if (last_shot() != 0) FA(last_shot() + 0x68) = -0.16f;
            sound(0x4221b2, 376);
            E(0x41c) = yaw; I(0x3ec) = x; I(0x3f0) = y; I(0x3f4) = z;
        }
        if (I(0xa24) == 70) wyvern_next(e, dist, off);
        return;
    }
    case 4:
        if (I(0xa24) == 40) sound(0x422208, 373);
        if (I(0xa24) == 50) shoot_at(0x42225f, e, 0, 17);
        model_clip(e, 13);
        wyvern_again(e, 80);
        return;
    case 5: {                                        /* its wings' wind */
        model_clip(e, 14);
        if (I(0xa24) == 40) sound(0x4222d3, 373);
        if (I(0xa24) == 80) sound(0x4222e9, 373);
        if (I(0xa24) == 40) { IA(0x9b27458u) = 100; IA(0x9b2745cu) = I(0x41c); }
        const float yaw = E(0x41c), fx = E(0x3ec), fy = E(0x3f0), fz = E(0x3f4);
        for (int32_t k = 30; k != 70; k += 4) {
            if (I(0xa24) != k) continue;
            E(0x3ec) = (float)(((long double)rand01() - 0.5f) * 12.0f + fx);
            E(0x3f0) = (float)((long double)rand01() * 8.0f + fy + 1.0f);
            E(0x3f4) = (float)(((long double)rand01() - 0.5f) * 12.0f + fz);
            E(0x41c) = (float)(((long double)rand01() - 0.5f) * 0.07853982f + yaw);
            shoot(0x4223b5, e, 71);
        }
        I(0x3f0) = y; E(0x41c) = yaw; I(0x3ec) = x; I(0x3f4) = z;
        if (I(0xa24) == 150) wyvern_next(e, dist, off);
        return;
    }
    default: return;
    }
}
static void wyvern_aims(uint8_t *e)                  /* the last shot, at her, faster with its wounds */
{
    const uint32_t p = last_shot();
    if (p == 0) return;
    long double dyl = (long double)s_pl_pos[1] - FA(p + 0x5c);
    float dy = (float)dyl, dz = (float)((long double)s_pl_pos[2] - FA(p + 0x60));
    long double dxl = (long double)s_pl_pos[0] - FA(p + 0x58);
    FA(p + 0x6c) = dz;
    float dx = (float)dxl;
    FA(p + 0x64) = (float)dxl; FA(p + 0x68) = (float)dyl;
    long double k = I(0xa90) == 1 ? 1.0f : I(0xa90) == 2 ? 1.5f : 0.8f, d = (long double)dz * dz + (long double)dy * dy + (long double)dx * dx;
    d = x87_fsqrt(d);
    if (!(d > k)) return;
    FA(p + 0x64) = (float)(k * dx / d);
    FA(p + 0x68) = (float)(k * dy / d);
    FA(p + 0x6c) = (float)(k * dz / d);
}
static void wyvern_flies(uint8_t *e, float want)
{
    const int32_t st = I(0xa18);
    I(0xab8) = 0;
    I(0xa20)++;
    E(0x3f0) = 25.0f;
    if (st == 0) {                                   /* to a point of the circle of 30 */
        model_clip(e, ++I(0xa24) > 120 ? 5 : 4);
        if (I(0xa20) == 1) {
            long double a = ((long double)rand01() + 0.5f) * 3.1415927f + E(0xa70);
            E(0xa70) = (float)a;
            E(0xa6c) = (float)(x87_fsin(a) * 30.0f);
            E(0xa74) = (float)(x87_fcos(a) * 30.0f);
        }
        float gx = (float)((long double)E(0xa6c) - E(0x3ec));
        long double gzl = (long double)E(0xa74) - E(0x3f4);
        float gz = (float)gzl;
        long double d2 = gzl * gz + (long double)gx * gx;
        float d = (float)d2;
        if (d > 0.0f) d = (float)x87_fsqrt(d);
        if (d > 0.01f) face(e, x87_fpatan(gx, gz), 0.031415928f);
        if (d > 5.0f) {
            if (I(0xa24) > 60) { E(0x3f8) = (float)((long double)gx * 0.001f + E(0x3f8)); E(0x400) = (float)((long double)gz * 0.001f + E(0x400)); }
        } else { const int one = crt_rand() & 1; I(0xa24) = 0; I(0xa18) = one ? 1 : 2; }
    } else if (st == 1 || st == 2) {
        E(0x3f8) = (float)((long double)E(0x3f8) * 0.95f);
        const int32_t t = ++I(0xa24);
        E(0x400) = (float)((long double)E(0x400) * 0.95f);
        if (t >= 20 && t <= 80) face(e, want, 0.062831856f);
        if (I(0xa24) == 1) model_clip(e, 6);
        if (I(0xa24) == 80) { model_clip(e, 0); if (I(0xa24) == 80) model_clip(e, I(0xa18) == 1 ? 2 : 3); }
        const int32_t x = I(0x3ec), y = I(0x3f0), z = I(0x3f4);
        const float yaw = E(0x41c);
        if (I(0xa18) == 1) {                         /* its breath */
            for (int i = 0; i != 3; i++) I(0x3ec + 4 * i) = I(0x6c4 + 4 * i);
            if (I(0xa24) == 190) sound(0x4227ba, 554);
            for (int32_t i = 0; i != 30; i++) {
                if (I(0xa24) != i + 190) continue;
                E(0x41c) = (float)(((long double)rand01() - 0.5f) * 0.7853982f + yaw);
                shoot(0x4227f5, e, 48);
            }
            E(0x41c) = yaw; I(0x3ec) = x; I(0x3f0) = y; I(0x3f4) = z;
        } else for (int32_t k = 110; k != 190; k += 40) {
            if (I(0xa24) != k) continue;
            for (int i = 0; i != 3; i++) I(0x3ec + 4 * i) = I(0x6c4 + 4 * i);
            E(0x41c) = (float)(((long double)rand01() - 0.5f) * 0.3926991f + yaw);
            shoot(0x4228ac, e, 72);
            wyvern_aims(e);
            sound(0x422987, 376);
            E(0x41c) = yaw; I(0x3ec) = x; I(0x3f0) = y; I(0x3f4) = z;
        }
        if (I(0xa24) == (I(0x30 + 4 * I(0x2c)) == 2 ? 240 : 160)) model_clip(e, 0);
        if (I(0xa24) == (I(0xa18) == 2 ? 240 : 320)) { model_clip(e, 4); I(0xa20) = 0; I(0xa24) = 0; I(0xa18) = 0; }
    }
    long double v = (long double)E(0x3f8) * E(0x3f8) + (long double)E(0x400) * E(0x400);
    if (v > 0.0f) {
        v = x87_fsqrt(v);
        if (v > 2.0f) { E(0x3f8) = (float)(((long double)E(0x3f8) + E(0x3f8)) / v); E(0x400) = (float)(((long double)E(0x400) + E(0x400)) / v); }
    }
    char *b = g_gate.buf(0x4217e0u);
    gc3(0x422a98, SPRINTF, A(b), S_ALGO, (uint32_t)I(0xa24));
    gc3(0x422aa6, SHOW, 30, 12, A(b));
    gc3(0x422abc, SPRINTF, A(b), S_STAT, (uint32_t)I(0xa18));
    gc3(0x422aca, SHOW, 30, 13, A(b));
}
void ai_4217e0(uint8_t *e)
{
    long double dx = (long double)s_pl_pos[0] - E(0x3ec), dz = (long double)s_pl_pos[2] - E(0x3f4), d2 = dz * dz + dx * dx;
    float dist = 0.01f;
    if (nil(d2)) dz = 0.01f; else dist = (float)x87_fsqrt(d2);
    long double w = x87_fpatan(dx, dz);
    yaw_wrap(e);
    w = wrapped(w);
    const float want = (float)w, off = (float)wrapped(w - E(0x41c));
    I(0xa90) = !(E(0x428) >= (long double)E(0x42c) * 0.33f) ? 2 : (long double)E(0x42c) * 0.66f > E(0x428) ? 1 : 0;
    wyvern_steps(e);
    if (I(0xa18) == 10) {                            /* comes up from below */
        I(0x41c) = 0; I(0xa5c) = 1;
        ++I(0xa1c);
        model_clip(e, 0);
        const int32_t t = I(0xa1c);
        rise_to(e, (long double)t * 0.4f - 20.0f, 25.0f);
        if (t == 10) sound(0x421b24, 530);
        if (I(0xa1c) >= 320) { I(0xa5c) = 0; rest(e); }
        return;
    }
    const int32_t mode = I(0xa28);
    I(0x9bc) = 1; I(0x9c0) = 1;
    if (mode == 1) wyvern_lands(e);
    else if (mode == 2) wyvern_fights(e, want, dist, off);
    else if (mode == 3) {
        model_clip(e, I(0xa24) < 120 ? 17 : 0);
        if (++I(0xa24) > 60) E(0x3fc) = 0.3f;
        if (!(E(0x3f0) >= 25.0f)) return;
        E(0x3f0) = 25.0f;
        zero(e, 0xa18, 0xa20, 0xa24, 0xa28);
    } else wyvern_flies(e, want);
}
