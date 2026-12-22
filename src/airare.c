/* airare.c — src/airare.h. No scenario reaches them: checked by rhost's --probe (called on a live field with every state). */
#include "airare.h"
#include "actor.h"
#include "ai.h"
#include "crt.h"
#include "gate.h"
#include "rng.h"
#include "x87.h"

#define P(x) ((uint32_t)(uintptr_t)(x))
#define G(a) (*(float *)(uintptr_t)(a))
#define E(o) (*(float *)(void *)(e + (o)))
#define I(o) (*(int32_t *)(void *)(e + (o)))
#define HER_X G(0x9c48d90u)
#define HER_Z G(0x9c48d98u)
#define SWAY G(0x9e6dd7cu)
typedef long double ld;

static uint32_t bits(ld v) { float f = (float)v; uint32_t u; __builtin_memcpy(&u, &f, 4); return u; }
static void clip(uint8_t *e, int32_t state) { anim_set((anim_rec *)(void *)e, state); }
static void shoot(uint32_t site, uint8_t *e, uint32_t pattern) { gc3(site, 0x4426c0u, P(e), pattern, 1); }
static void push(uint8_t *e, float yaw, float k)
{
    E(0x3f8) = (float)(x87_fsin(yaw) * k + E(0x3f8));
    E(0x400) = (float)(x87_fcos(yaw) * k + E(0x400));
}
static void rest(uint8_t *e) { I(0xa1c) = 0; I(0xa18) = 0; }
/* towards a random point 8 from x, z */
static float near_to(uint8_t *e, float x, float z)
{
    const ld a = (ld)rand01() * 6.2831854820251465f;
    return (float)x87_fpatan(x87_fsin(a) * 8.0f + x - E(0x3ec), x87_fcos(a) * 8.0f + z - E(0x3f4));
}
static int32_t living(int32_t kind)
{
    int32_t n = 0;
    for (uint32_t a = 0x580150u; a != 0x5d9150u; a += 2848)
        if (*(int32_t *)(uintptr_t)(a + 4) != 0 && *(int32_t *)(uintptr_t)a == kind) n++;
    return n;
}

/* FUN_0041c900 */
void ai_41c900(uint8_t *e)
{
    int32_t t;
    switch (I(0xa18)) {
    case 0:
        clip(e, 0);
        if (++I(0xa1c) == 1) {
            E(0x41c) = near_to(e, HER_X, HER_Z);
            if (I(0xa28) == 0) I(0xa24) = (crt_rand() & 63) + 60;
            else if (I(0xa28) == 1 || I(0xa28) == 2) I(0xa24) = 20;
            else if (I(0xa28) == 3) I(0xa24) = (crt_rand() & 63) + 90;
        }
        t = I(0xa1c);
        if (t < 0) return;
        push(e, E(0x41c), 0.01f);
        if (t < I(0xa24)) return;
        I(0xa1c) = 0;
        if (E(0x3f0) != E(0x3dc)) return;
        t = I(0xa28) % 4;
        if (t >= 0) I(0xa18) = t == 0 ? 1 : t;
        if (++I(0xa28) == 4) I(0xa28) = 0;
        return;
    case 1:
        I(0xa1c)++;
        clip(e, 7);
        if (I(0xa1c) == 10) { shoot(0x41c944, e, 16); E(0x3fc) = 0.6f; }
        t = I(0xa1c);
        if (t < 1) return;
        if (E(0x3f0) != E(0x3dc)) push(e, E(0x41c), 0.02f);
        if (t == 41) rest(e);
        return;
    case 2:
        I(0xa1c)++;
        clip(e, 8);
        if (I(0xa1c) == 10) { shoot(0x41c9f1, e, 32); E(0x3fc) = 1.0f; I(0xa70) = I(0x41c); }
        t = I(0xa1c);
        if (t < 10) return;
        if (E(0x3f0) != E(0x3dc)) { E(0x41c) = (float)((ld)E(0x41c) + 0.4f); push(e, E(0xa70), 0.05f); }
        if (t == 51) rest(e);
        return;
    case 3:
        clip(e, 0);
        I(0xa1c)++;
        for (t = 60; t != 92; t += 4) if (I(0xa1c) == t) shoot(0x41cac0, e, 20);
        if (I(0xa1c) == 128) rest(e);
        return;
    default: return;
    }
}

/* FUN_0041ef40 */
void ai_41ef40(uint8_t *e)
{
    const int32_t others = living(85);
    if (I(0xa18) == 0) clip(e, 0);
    else if (I(0xa18) == 1) {
        clip(e, 6);
        if (++I(0xa1c) == 43 && others < 7) {
            for (int32_t n = others < 2 ? 3 : others < 5 ? 2 : 1; n != 0; n--) {
                float hit[16];
                const ld a = ((ld)rand01() - 0.5f) * 1.5707963705062866f + E(0x41c);
                hit[7] = -1000.0f;
                const float x = (float)(x87_fsin(a) * 5.0f + E(0x3ec)), z = (float)(x87_fcos(a) * 5.0f + E(0x3f4));
                if (gc4(0x41f03c, 0x42ebd0u, bits(x), bits((ld)E(0x3f0) + 5.0f), bits(z), P(hit)) == 0 || !(hit[3] > hit[7])) continue;
                const uint32_t made = gc4(0x41f060, 0x41de00u, bits(x), bits(hit[3]), bits(z), 85);
                G(made + 0x41c) = E(0x41c);
                *(int32_t *)(uintptr_t)(made + 0xa18) = 10;
                clip((uint8_t *)(uintptr_t)made, 7);
            }
        }
        if (I(0xa1c) == 90) rest(e);
    }
    const int32_t t = I(0xa20)++ % 400;
    if (t == 1) I(0xa24) = crt_rand() & 63;
    if (t == I(0xa24) + 20) I(0xa28) = 1;
    if (t == I(0xa24) + 180) I(0xa28) = 0;
    if (t == I(0xa24) + 300) { I(0xa1c) = 0; I(0xa18) = 1; }

    const ld w = ((ld)(I(0xa14) & 7) * 50.0f + t) * 0.015707964077591896f, over = x87_fsin(w) * 8.0f;
    const float bob = (float)(x87_fsin(w * 3.0f) * 0.5f + 1.5f);
    const float x = (float)((ld)HER_X - E(0xa60) + E(0xa60));
    E(0xa60) = x;
    const float z = (float)((ld)HER_Z - E(0xa68) + E(0xa68));
    E(0xa68) = z;
    const ld side = 1.5707963705062866f - (ld)SWAY;
    const float back = (float)-(ld)SWAY;
    const float dx = (float)(x87_fsin(side) * over + x87_fsin(back) * 8.0f + x - E(0x3ec));
    const ld deep = x87_fcos(side) * over + x87_fcos(back) * 8.0f + z - E(0x3f4);
    const float dz = (float)deep;
    const ld square = deep * dz + (ld)dx * dx;
    if (square > 0.0f) {
        const float far = (float)x87_fsqrt(square);
        turn_to_player(e, 0.1f);
        E(0x3f8) = (float)((ld)dx * 0.005f / far + (ld)E(0x3f8) * 0.96f);
        E(0x400) = (float)((ld)dz * 0.005f / far + (ld)E(0x400) * 0.96f);
    }
    I(0x9bc) = 1;
    const ld high = (ld)(E(0x3dc) < E(0x414) ? E(0x414) : E(0x3dc)) + bob;
    if (high > E(0x3f0)) E(0x3fc) = (float)((ld)E(0x3fc) * 0.95f + 0.0095f);
    else if (high + 1.0f < E(0x3f0)) E(0x3fc) = (float)(((ld)E(0x3fc) - 0.01f) * 0.95f);
    if (E(0x3fc) > 0.1f) E(0x3fc) = 0.1f;
    if (E(0x3fc) < -0.1f) E(0x3fc) = -0.1f;
    I(0xab8) = 0;
    I(0x3d8) += I(0xa28) == 0 ? 4 : -4;
    if (I(0x3d8) < 64) { I(0x3d8) = 64; I(0xab8) = 1; }
    if (I(0x3d8) > 255) I(0x3d8) = 255;
}

static void turned(uint32_t site, uint8_t *e, float yaw, float want)
{
    const uint32_t a[3] = { bits(yaw), bits(want), 0x3c80adfdu };
    E(0x41c) = (float)g_gate.callf(site, 0x46c890u, 3, a);
}
/* FUN_00425920 */
void ai_425920(uint8_t *e)
{
    I(0x9c0) = 1;
    const float want = (float)x87_fpatan((ld)HER_X - E(0x3ec), (ld)HER_Z - E(0x3f4));
    const int32_t both = living(15);
    if (both == 2) I(0xa90) = 1; else if (both == 1) I(0xa90) = 2;
    const int32_t mood = I(0xa90);
    switch (I(0xa18)) {
    case 0: {
        int32_t facing = 0;
        model_clip(e, 0);
        if (++I(0xa1c) == 1) I(0xa24) = crt_rand() & 63;
        if (I(0xa1c) != I(0xa24) + 10) return;
        ld off = (ld)E(0x41c) - want;
        I(0xa1c) = 0;
        if (off < 0.0f) off = -off;
        if (off > 5.654866695404053f || off < 0.6283185482025146f) facing = 1;
        if ((crt_rand() & 7) == 0) facing = 1;
        if ((crt_rand() & 7) != 0 && facing) I(0xa18) = 2;
        else I(0xa18) = (crt_rand() & 3) != 0 ? 1 : 3;
        return;
    }
    case 1: {
        model_clip(e, 1);
        const int32_t t = ++I(0xa1c);
        const float yaw = E(0x41c);
        push(e, yaw, mood == 1 ? 0.025f : mood == 2 ? 0.03f : 0.02f);
        if (t == 180) rest(e);
        turned(0x425a3b, e, yaw, want);
        return;
    }
    case 2: {
        const int32_t t = ++I(0xa1c);
        if (t >= 61 && t < 121) {                    /* the charge, in dust */
            const float yaw = E(0x41c);
            push(e, yaw, mood == 1 ? 0.15f : mood == 2 ? 0.2f : 0.1f);
            turned(0x425ad9, e, yaw, want);
            const uint32_t z = bits(((ld)rand01() - 0.5f) * 5.0f + E(0x3f4)), x = bits(((ld)rand01() - 0.5f) * 5.0f + E(0x3ec));
            const uint32_t a[7] = { 0, x, 0x3f000000u, z, 43, 0x3e99999au, 1 };
            gcn(0x425b2b, 0x443b50u, 7, a);
        }
        if (I(0xa1c) == 1) model_clip(e, 2);
        if (I(0xa1c) == 61) { model_clip(e, 3); gc1(0x425b5b, 0x47b710u, 369); }
        if (I(0xa1c) == 70) shoot(0x425b70, e, 21);
        if (I(0xa1c) == 111) model_clip(e, 4);
        if (I(0xa1c) == 211) rest(e);
        return;
    }
    case 3:
        I(0xa1c)++;
        for (int32_t at = 20; at != 36; at += 4) {
            if (I(0xa1c) != at) continue;
            const float x = E(0x3ec), y = E(0x3f0), z = E(0x3f4), yaw = E(0x41c);
            for (int32_t k = 0; k != 8; k++) {       /* eight shots, from four places on either side */
                const ld turn = (ld)G(0x4df904u + 4u * (k & 3)) * 3.1415927410125732f;     /* 0.6 0.8 0.85 0.45 of half a turn */
                E(0x41c) = k < 4 ? (float)(turn + yaw) : (float)(yaw - turn);
                E(0x3ec) = (float)(x87_fsin(E(0x41c)) * G(0x4df914u + 4u * (k & 3)) + x);              /* 3 3 3 0.5 ahead */
                E(0x3f0) = (float)((ld)y + G(0x4df924u + 4u * (k & 3)));           /* 2 0.5 3.2 3.5 up */
                E(0x3f4) = (float)(x87_fcos(E(0x41c)) * G(0x4df914u + 4u * (k & 3)) + z);
                shoot(0x425c73, e, 20);
            }
            E(0x3ec) = x; E(0x3f0) = y; E(0x3f4) = z; E(0x41c) = yaw;
        }
        if (I(0xa1c) == 60) rest(e);
        return;
    default: return;
    }
}

/* FUN_00426150 */
void ai_426150(uint8_t *e)
{
    const ld dz = (ld)E(0x3f4) - HER_Z, dx = (ld)E(0x3ec) - HER_X, square = dz * dz + dx * dx;
    const float far = square > 0.0f ? (float)x87_fsqrt(square) : 0.01f;
    I(0xad4) = 0; I(0xad0) = 0;
    if (I(0xa18) == 0) {
        const int32_t t = I(0xa20)++ % 160;
        if (t == 1) I(0xa24) = crt_rand() & 63;
        turn_to_player(e, 0.1f);
        if (t == I(0xa24) + 100) {
            if (I(0xa28) & 1) { I(0xa18) = 1; clip(e, 7); } else I(0xa18) = 2;
            I(0xa28)++;
        } else if (far < 10.0f) { clip(e, 6); I(0xad0) = 1; I(0xad4) = 1; }
        else clip(e, 0);
    } else if (I(0xa18) == 1) {
        I(0xa1c)++;
        for (int32_t k = 0; k != 3; k++) {
            if (I(0xa1c) != 13 + 5 * k) continue;
            const float yaw = E(0x41c), y = E(0x3f0);
            E(0x41c) = (float)((ld)(k - 1) * 0.6283185482025146f + yaw);
            E(0x3f0) = (float)((ld)y + 2.5f);
            shoot(0x426302, e, 33);
            E(0x41c) = yaw; E(0x3f0) = y;
            gc1(0x426320, 0x47b710u, 535);
        }
        if (I(0xa1c) == 30) clip(e, 2);
        if (I(0xa1c) == 45) rest(e);
    } else if (I(0xa18) == 2) {
        clip(e, 6);
        if (++I(0xa1c) == 1) E(0xa70) = near_to(e, E(0x410), E(0x418));
        const int32_t t = I(0xa1c);
        if (t < 30) return;
        if (t < 60) { push(e, E(0xa70), 0.08f); return; }
        I(0xa1c) = 0;
        if (E(0x3f0) == E(0x3dc)) I(0xa18) = 0;
    }
}

/* FUN_004273a0 */
void ai_4273a0(uint8_t *e)
{
    if (I(0xa18) == 1) {
        I(0xa1c)++;
        for (int32_t at = 7; at != 97; at += 30) {
            if (I(0xa1c) == at - 6) { clip(e, 0); clip(e, 5); }
            if (I(0xa1c) == at) gc1(0x427402, 0x47b710u, 327);
            if (I(0xa1c) == at + 10) shoot(0x427417, e, 13);
            if (I(0xa1c) >= at && I(0xa1c) < at + 18) push(e, E(0x41c), 0.08f);
        }
        if (I(0xa1c) == 100) { rest(e); clip(e, 6); }
        return;
    }
    if (I(0xa18) != 0) return;
    const int32_t t = I(0xa20)++ % 160;
    if (t == 1) I(0xa24) = crt_rand() & 63;
    if (t == I(0xa24) + 100) { I(0xa18) = 1; return; }
    const ld x = ((ld)HER_X - E(0xa60)) * 0.3f + E(0xa60);
    E(0xa60) = (float)x;
    const float z = (float)(((ld)HER_Z - E(0xa68)) * 0.3f + E(0xa68));
    E(0xa68) = z;
    const float back = (float)-(ld)SWAY;
    const float dx = (float)(x87_fsin(back) * 8.0f + x - E(0x3ec));
    const ld deep = x87_fcos(back) * 8.0f + z - E(0x3f4);
    const float dz = (float)deep;
    const ld square = deep * dz + (ld)dx * dx;
    float far = (float)square;
    if (square > 0.0f) far = (float)x87_fsqrt(far);
    turn_to_player(e, 0.1f);
    if (far > 1.0f) {
        E(0x3f8) = (float)((ld)dx * 0.02f / far + E(0x3f8));
        E(0x400) = (float)((ld)dz * 0.02f / far + E(0x400));
    }
    clip(e, 0);
}
