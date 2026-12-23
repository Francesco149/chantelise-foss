/* actorpass.c — src/actorpass.h. Names: leads. */
#include "actorpass.h"
#include "com.h"
#include "fielddraw.h"
#include "gate.h"
#include "x87.h"
#include <string.h>

#define I(a) (*(int32_t *)(uintptr_t)(a))
#define W(a) (*(uint32_t *)(uintptr_t)(a))
#define F(a) (*(float *)(uintptr_t)(a))
#define P(x) ((uint32_t)(uintptr_t)(x))
#define DEV ((void *)(uintptr_t)W(0x9e6f69cu))       /* IDirect3DDevice8 */
#define MAP W(0x9c5af10u)
#define VIEW 0x9b27724u                              /* turns a sheet to the camera */
#define ROCK 0x9e0cdf4u                              /* a mesh record: train_iwa.x */
#define LIT 0x9c3bdd0u                               /* D3DLIGHT8s from the map's settings: as they are, */
#define SHADED 0x9c3c220u                            /* four fifths, */
#define REDDER 0x9c3c288u                            /* more red, */
#define DARK 0x9c3c1b8u                              /* half */
#define MODELS 0x9e0de98u                            /* 752 bytes each: the spirits' (the fish: 4, 5); + 548 / 612: its turn and its place */
#define ONE 0x3f800000u
#define PI 3.1415927410125732f

static uint32_t bits(long double v) { float f = (float)v; uint32_t u; __builtin_memcpy(&u, &f, 4); return u; }
static int32_t ftol(long double v) { return (int32_t)(int64_t)v; }
static void texture(uint32_t t) { void *d = DEV; COM_FN(com_fn3, d, 0xf4)(d, 0, t); }
static void state(uint32_t s, uint32_t v) { void *d = DEV; COM_FN(com_fn3, d, 0xc8)(d, s, v); }
static void stage(uint32_t t, uint32_t v) { void *d = DEV; COM_FN(com_fn4, d, 0xfc)(d, 0, t, v); }
static void transform(uint32_t which, uint32_t m) { void *d = DEV; COM_FN(com_fn3, d, 0x94)(d, which, m); }
static void light_on(uint32_t on) { void *d = DEV; COM_FN(com_fn3, d, 0xb8)(d, 0, on); }
static void light(uint32_t l) { void *d = DEV; COM_FN(com_fn3, d, 0xb0)(d, 0, l); }
static void moved(uint32_t site, float *m, uint32_t x, uint32_t y, uint32_t z) { gc4(site, 0x481043u, P(m), x, y, z); }
static void scaled(uint32_t site, float *m, uint32_t x, uint32_t y, uint32_t z) { gc4(site, 0x480fb3u, P(m), x, y, z); }
static void times(uint32_t site, float *m, float *by) { gc3(site, 0x4806e0u, P(m), P(by), P(m)); }   /* m = by * m */
static uint32_t shade(int32_t n) { const uint32_t u = (uint32_t)n; return ((u | 0xffffff00u) << 8 | u) << 8 | u; }

static void light_made(uint32_t l, uint32_t map, float k)
{
    memset((void *)(uintptr_t)l, 0, 104);
    I(l) = 3;                                        /* D3DLIGHT_DIRECTIONAL */
    for (uint32_t i = 0; i != 12; i += 4) {
        W(l + 64 + i) = W(map + 0x1ab4 + i);
        F(l + 4 + i) = (float)((long double)F(map + 0x1ac0 + i) * k);
        F(l + 36 + i) = (float)((long double)F(map + 0x1acc + i) * k);
    }
}
static void lights(void)
{
    const uint32_t map = MAP;
    light_made(LIT, map, 1.0f);
    light_made(SHADED, map, 0.8f);
    light_made(REDDER, map, 1.0f);
    light_made(DARK, map, 0.5f);
    const long double red = (long double)F(map + 0x1acc) * 0.5f + 0.25f;
    F(DARK + 36) = red > 1.0f ? 1.0f : (float)red;
    F(REDDER + 36) = (float)((long double)F(map + 0x1acc) + 0.5f);
    if (F(REDDER + 36) > 1.0f) F(REDDER + 36) = 1.0f;
}
/* full light only while nothing stands between it and the map's lamp */
static void lamp(uint32_t site, uint32_t at)
{
    const uint32_t map = MAP;
    uint32_t hit = 0, a[7] = { W(at), W(at + 4), W(at + 8) };
    if (I(map + 0x1a88) == 0) return;
    for (uint32_t i = 0; i != 3; i++) a[3 + i] = bits((long double)F(map + 0x1a7c + 4 * i) - F(at + 4 * i));
    a[6] = P(&hit);
    light(gcn(site, 0x42f5d0u, 7, a) != 0 ? SHADED : LIT);
}
static void posed(uint32_t s1, uint32_t s2, uint32_t s3, uint32_t self, uint32_t from, uint32_t to, uint32_t t)
{
    const uint32_t key[3] = { from, to, t }, none = 0;
    g_gate.call(s1, 0x404570u, self, 3, key);
    if (s1 == 0x436bf0) gc1(0x436bf7, 0x405290u, 0);
    g_gate.call(s2, 0x4052a0u, self, 1, &none);
    g_gate.call(s3, 0x4054f0u, self, 0, 0);
}

static void rocks(void)
{
    float at[16], m[16];
    for (int32_t i = 0; i != I(0x57fd00u); i++) {
        const uint32_t q = 0x9d2e5c8u + 144u * (uint32_t)i;
        if (I(q) != 116 && I(q) != 121) continue;
        const float s = (float)((long double)F(q + 8) * 0.02f);
        moved(0x436716, at, W(q - 0x30), W(q - 0x2c), W(q - 0x28));
        scaled(0x436733, m, bits(-(long double)s), bits(s), bits(s)); times(0x43674a, at, m);
        gc2(0x43675e, 0x4810c1u, P(m), W(q - 0x18)); times(0x436775, at, m);
        scaled(0x436791, m, ONE, ONE, ONE); times(0x4367a8, at, m);
        transform(256, P(at));
        mesh_draw(ROCK);
    }
    for (int32_t i = 0; i != I(0x57fd04u); i++) {
        const uint32_t q = 0x9cb0068u + 276u * (uint32_t)i;
        if (I(q - 0x60) != 23 && I(q - 0x60) != 38) continue;
        const float s = (float)((long double)F(q + 0x9c) * 0.2f);
        moved(0x436833, at, W(q - 8), W(q - 4), W(q));
        scaled(0x436850, m, bits(-(long double)s), bits(s), bits(s)); times(0x436867, at, m);
        gc2(0x43687b, 0x4810c1u, P(m), W(q + 0x28)); times(0x436892, at, m);
        gc3(0x4368a8, 0x4806e0u, P(m), q + 0x5c, P(at));   /* its tumbling */
        memcpy(at, m, 64);
        scaled(0x4368d6, m, ONE, ONE, ONE); times(0x4368ed, at, m);
        transform(256, P(at));
        mesh_draw(ROCK);
    }
}

static void spirits(void)
{
    for (int32_t i = 0; i != I(0x9b27388u); i++)
        for (uint32_t k = 0; k != 10; k++) {
            const uint32_t b = 0x9c48f70u + 10868u * (uint32_t)i + 988 * k, model = 752u * W(b - 12);
            float m[16], r[16];
            if (I(b - 12) < 0) continue;
            I(0x4dee60u) = 2;
            map_blend(4);
            lamp(0x4369ea, b - 8);
            const float s = (float)((long double)F(b + 0x28) * 0.08f);
            if (I(b + 0x3c) != 255) {
                state(60, W(b + 0x3c) << 24 | 0xffffffu);
                stage(4, 4); stage(5, 2); stage(6, 3);
            }
            moved(0x436b44, m, W(b - 8), W(b - 4), W(b));
            memcpy((void *)(uintptr_t)(MODELS + 612 + model), m, 64);
            const float sx = (float)((long double)s * F(b + 0x30));
            scaled(0x436b92, m, bits(-(long double)sx), bits((long double)s * F(b + 0x34)), bits(sx));
            gc2(0x436bac, 0x48115du, P(r), bits((long double)PI - F(b + 0x1c))); times(0x436bc3, m, r);
            memcpy((void *)(uintptr_t)(MODELS + 548 + model), m, 64);
            posed(0x436bf0, 0x436c03, 0x436c0a, MODELS + model, b + 0x64, b + 0x1f4, W(b + 0x4c));
            if (I(b + 0x3c) != 255) stage(4, 2);
        }
}

static void fish_draw(void)
{
    for (uint32_t b = 0x9ce283cu; b != 0x9ce375cu; b += 484) {
        float m[16], r[16];
        if (I(b - 8) == -1) continue;
        const int orb = I(b + 0x10) == 4;            /* faces the camera, its own picture, added */
        float s = (float)((long double)F(b) * 0.01f);
        if (orb) {
            map_blend(4);
            stage(1, 7);
            I(0x539d3cu) = 1;
            texture(W(0x9e56d70u + 16 * W(0x5109a8u + 820u * W(b - 8))));
            s = (float)((long double)F(b) * 0.04f);
        } else map_blend(1);
        const uint32_t model = orb ? 5u * 752 : 4u * 752;
        const int32_t t = I(b - 12);
        state(60, (uint32_t)(t > 64 ? 767 - 8 * t : 255) << 24 | 0xffffffu);
        moved(0x436e24, m, W(b - 0x28), W(b - 0x24), W(b - 0x20));
        memcpy((void *)(uintptr_t)(MODELS + 612 + model), m, 64);
        scaled(0x436e5a, m, bits(-(long double)s), bits(s), bits(s));
        if (orb) gc2(0x436e74, 0x48115du, P(r), W(0x9e6dd7cu));
        else {
            gc2(0x436ea2, 0x48115du, P(r), bits((long double)PI - F(b - 0x18))); times(0x436eb9, m, r);
            gc2(0x436ecd, 0x4810c1u, P(r), W(b - 0x14));
        }
        times(0x436ee4, m, r);
        memcpy((void *)(uintptr_t)(MODELS + 548 + model), m, 64);
        posed(0x436f09, 0x436f12, 0x436f19, MODELS + model, b + 0x1c, b + 0x1c, 0);
    }
}

/* at: placed, sized, turned to the camera */
static void sheet_at(const uint32_t site[4], float *at, uint32_t x, uint32_t y, uint32_t z, float sx, float sy)
{
    float k[16], r[16];
    moved(site[0], at, x, y, z);
    scaled(site[1], k, bits(sx), bits(sy), bits(sx));
    times(site[2], at, k);
    gc3(site[3], 0x4806e0u, P(r), VIEW, P(at));
    memcpy(at, r, 64);
}
static void sheet(uint32_t site, uint32_t anim, int32_t kind, int32_t tex, float *at, uint32_t colour) { gc5(site, 0x4346d0u, anim, (uint32_t)kind, (uint32_t)tex, P(at), colour); }

static void party_sheets(void)
{
    static const uint32_t k_body[4] = { 0x4370b2, 0x4370df, 0x4370f6, 0x43710d }, k_hand[4] = { 0x43727f, 0x4372a8, 0x4372bf, 0x4372d6 },
                          k_mark[4] = { 0x4373df, 0x4373f3, 0x43740a, 0x437421 };
    for (int32_t i = 0; i != I(0x9b27388u); i++) {
        const uint32_t p = 0x9c48d94u + 10868u * (uint32_t)i;
        float at[16];
        light(LIT);
        sheet_at(k_body, at, W(p - 4), W(p), W(p + 4), (float)((long double)F(p + 0x14) * 0.05f), (float)((long double)F(p + 0x18) * 0.05f));
        const int32_t base = ftol((long double)F(p + 0x15c) * 32.0f + 96.0f);
        long double glow = x87_fsin((long double)I(p + 0x148) * 0.2f) * 0.2f + 0.8f;
        if (I(p + 0x88) == 0) glow = 0.0f;
        int32_t r = base + ftol(glow * 127.0f);
        const long double beat = x87_fsin((long double)I(p + 0x98) * 0.10471975803375244f);
        const float beatf = (float)beat;
        const int32_t less = ftol(beat * -48.0f);
        int32_t g = base + (ftol(glow * 63.0f) - less), b = base + ftol((long double)beatf * 96.0f);
        if (r > 255) r = 255;
        if (g > 255) g = 255;
        if (b > 255) b = 255;
        if (F(p + 0x14) > 0.0f && F(p + 0x18) > 0.0f && I(0x9b277c4u) == 0) {
            const int32_t who = I(p + 0x28);
            texture(W(0x9e0d1b8u + 16 * (uint32_t)who));
            sheet(0x437250, p - 0x20c, who, who, at, (((uint32_t)r | 0xffffff00u) << 8 | (uint32_t)g) << 8 | (uint32_t)b);
        }
        const float s = (float)((long double)F(p + 0x24) * 0.05f);
        sheet_at(k_hand, at, W(p - 0x178), W(p - 0x174), W(p - 0x170), (float)((long double)s * F(p + 0x1c)), (float)((long double)s * F(p + 0x20)));
        const uint32_t grey = shade(ftol((long double)F(p + 0x15c) * 32.0f + 96.0f));
        if (F(p + 0x1c) > 0.0f && F(p + 0x20) > 0.0f) {
            const int one = I(0x9b27350u) != 0;
            texture(one ? W(0x9e0d458u) : W(0x9e0d1c8u));
            sheet(0x437399, p - 0x1e4, one ? 42 : 1, 1, at, grey);
        }
        if (F(p - 0x154) != 0.0f) {
            const float t = (float)((long double)F(p + 0x24) * 0.05f);
            sheet_at(k_mark, at, W(p - 0x160), W(p - 0x15c), W(p - 0x158), t, t);
            texture(W(0x9e0d458u));
            sheet(0x437471, p - 0x1bc, 42, 42, at, grey);
        }
    }
}

static void actor_sheets(void)
{
    static const uint32_t k_site[4] = { 0x437585, 0x43759d, 0x4375b4, 0x4375cb };
    int32_t bound = -1;
    for (uint32_t e = 0x57fd30u; e != 0x5d8d30u; e += 2848) {
        const int32_t kind = I(e + 0x420);
        int32_t fade = 255;
        float at[16];
        if (I(e + 0x424) == 0 || I(e + 0xaa4) > 0 || I(e + 0x3d8) != 255) continue;
        if (kind != 7 && kind != 60) {
            if (F(e + 0x440) < -75.0f) continue;
            if (F(e + 0x440) < -70.0f) fade = ftol(((long double)F(e + 0x440) + 70.0f) * 50.0f + 255.0f);
        }
        const uint32_t alpha = (uint32_t)ftol((long double)fade * F(e + 0xaa8)) << 24, row = 0x5249f8u + 100u * (uint32_t)kind;
        if (I(row) != 0) continue;
        const long double s = (long double)F(row + 36) * 0.05f;
        const float sf = (float)s;
        sheet_at(k_site, at, W(e + 0x3ec), W(e + 0x3f0), W(e + 0x3f4), (float)(s * F(e + 0xa7c)), (float)((long double)sf * F(e + 0xa80)));
        const int32_t tex = I(row + 4);
        if (bound != tex) { bound = tex; texture(W(0x9e0d1b8u + 16 * (uint32_t)tex)); }
        if (kind == 66) stage(1, 4);
        sheet(0x437653, e, tex, tex, at, kind == 66 ? alpha : alpha | 0x7f7f7fu);
    }
}

/* FUN_004360f0 */
void actors_draw(void)
{
    stage(1, 7);
    state(7, 1); state(14, 1);
    I(0x539d2cu) = 0; I(0x539d28u) = 0; I(0x4dee60u) = 2; I(0x539d38u) = 0;
    lights();
    state(139, 0xff404040u);
    light_on(1);
    state(137, 1); state(143, 1); state(23, 4); state(7, 1); state(14, 1); state(24, 0); state(15, 1); state(27, 1); state(20, 6); state(19, 5);
    stage(4, 2);
    state(141, 1);
    {                                                /* white; the alphas and the power retail leaves unset */
        const float white[17] = { 1, 1, 1, 0, 1, 1, 1, 0 };
        void *d = DEV;
        COM_FN(com_fn2, d, 0xa8)(d, P(white));
    }
    stage(16, 2); stage(17, 2);
    const uint32_t map = MAP;
    uint32_t from = SHADED;
    if (I(map + 0x1adc) == 1 && I(map + 0x1ae0) != 2) {   /* the map's own light (light_set's dimmed copy) */
        from = 0x9c4e0d8u;
        if (I(map + 0x1a88) == 0) for (uint32_t i = 0; i != 12; i += 4) F(from + 36 + i) = (float)((long double)F(from + 36 + i) * 0.5f);
        light(from);
    } else if (I(map + 0x1a88) == 0) { light_on(0); state(137, 0); }
    memcpy((void *)(uintptr_t)0x9c3c300u, (const void *)(uintptr_t)from, 104);
    I(0x9dbe5b8u) = 1;
    state(28, 0);
    rocks();
    spirits();
    for (uint32_t e = 0x57fd30u; e != 0x5d8d30u; e += 2848)
        if (I(e + 0x424) != 0 && I(e + 0xaa4) <= 0 && I(0x5249f8u + 100u * W(e + 0x420)) == 1 && I(e + 0x3d8) == 255) gc1(0x436ca7, 0x431ad0u, e);
    I(0x9dbe5b8u) = 0;
    state(28, 0);
    stage(1, 2); stage(4, 4); stage(5, 2); stage(6, 3);
    light_on(0); state(137, 0);
    fish_draw();
    if (I(MAP + 0x1adc) == 1 || I(MAP + 0x1a88) != 0) { light_on(1); state(137, 1); }
    const uint32_t a[5] = { 0x9e6dcbcu, bits((long double)F(0x9e6dd80u) * 0.01745329238474369f), 0x3faaaaabu, ONE, 0x47435000u };
    gcn(0x436f95, 0x481733u, 5, a);                  /* D3DXMatrixPerspectiveFovRH: 4 : 3, 1 .. 50000 */
    transform(3, 0x9e6dcbcu);
    stage(16, 1); stage(17, 1);
    state(22, 1);
    { void *d = DEV; COM_FN(com_fn2, d, 0x130)(d, 0x142); }
    map_blend(2);
    stage(18, 0); stage(1, 8); stage(4, 4); stage(5, 2); stage(6, 0);
    if (I(0x9b273a8u) == 0) party_sheets();
    actor_sheets();
    map_blend(3);
}
