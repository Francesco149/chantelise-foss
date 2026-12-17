/* ai.c — src/ai.h */
#include "ai.h"
#include "actor.h"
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
