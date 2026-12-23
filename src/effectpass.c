/* effectpass.c — src/effectpass.h. Names: leads. */
#include "effectpass.h"
#include "com.h"
#include "fielddraw.h"
#include "gate.h"
#include "shadows.h"
#include "x87.h"

#define I(a) (*(int32_t *)(uintptr_t)(a))
#define W(a) (*(uint32_t *)(uintptr_t)(a))
#define F(a) (*(float *)(uintptr_t)(a))
#define P(x) ((uint32_t)(uintptr_t)(x))
#define DEV ((void *)(uintptr_t)W(0x9e6f69cu))       /* IDirect3DDevice8 */
#define VIEW 0x9b27724u
#define DROP 0x57fac0u                               /* quads: four corners of 24 bytes, +12 colour, +16 u, +20 v */
#define SHOT 0x57f220u
#define SHOTS_TEXTURE W(0x9e56bc8u)

static uint32_t bits(long double v) { float f = (float)v; uint32_t u; __builtin_memcpy(&u, &f, 4); return u; }
static int32_t ftol(long double v) { return (int32_t)(int64_t)v; }
static void state(uint32_t s, uint32_t v) { void *d = DEV; COM_FN(com_fn3, d, 0xc8)(d, s, v); }
static void stage(uint32_t t, uint32_t v) { void *d = DEV; COM_FN(com_fn4, d, 0xfc)(d, 0, t, v); }
static void placed(float *at) { void *d = DEV; COM_FN(com_fn3, d, 0x94)(d, 256, P(at)); }
static void times(uint32_t site, float *m, float *by) { gc3(site, 0x4806e0u, P(m), P(by), P(m)); }   /* m = by * m */
static void faced(uint32_t site, float *m) { gc3(site, 0x4806e0u, P(m), VIEW, P(m)); }
static void laid(const uint32_t site[3], float *at, uint32_t x, uint32_t y, uint32_t z, uint32_t sx, uint32_t sy, uint32_t sz)
{
    float k[16];
    gc4(site[0], 0x481043u, P(at), x, y, z);
    gc4(site[1], 0x480fb3u, P(k), sx, sy, sz);
    times(site[2], at, k);
}
#define SITES(...) ((const uint32_t[]){ __VA_ARGS__ })
static void turned(uint32_t s1, uint32_t axis, uint32_t s2, float *at, uint32_t angle)
{
    float r[16];
    gc2(s1, axis, P(r), angle);
    times(s2, at, r);
}
#define AXIS_X 0x4810c1u
#define AXIS_Y 0x48115du
#define AXIS_Z 0x4811fau
static void drawn(uint32_t quad, float *at)
{
    placed(at);
    void *d = DEV;
    COM_FN(com_fn5, d, 0x120)(d, 5, 2, quad, 24);
}
static void picture(uint32_t quad, float u0, float v0, float u1, float v1)
{
    F(quad + 16) = u0; F(quad + 20) = v0; F(quad + 40) = u0; F(quad + 44) = v1;
    F(quad + 64) = u1; F(quad + 68) = v0; F(quad + 88) = u1; F(quad + 92) = v1;
}
/* cell n of a sheet `across` cells wide */
static void cell(int32_t n, int32_t across, float size, float right, float below, float du, float dv)
{
    const long double u = (long double)(n % across) * size, v = (long double)(n / across) * size;
    picture(DROP, (float)((u + 0.5f) * du), (float)((v + 0.5f) * dv), (float)((u + right) * du), (float)((v + below) * dv));
}
static void alpha(int32_t a) { state(60, (uint32_t)a << 24 | 0xffffffu); }

/* FUN_00410ed0 */
void bound_reset(void) { W(0x57d448u) = 0; }

/* FUN_00410ee0 */
void bound_texture(uint32_t texture)
{
    if (W(0x57d448u) == texture) return;
    W(0x57d448u) = texture;
    void *d = DEV;
    COM_FN(com_fn3, d, 0xf4)(d, 0, texture);
}

static void meshes(void)
{
    float at[16];
    for (uint32_t q = 0x580150u; q != 0x5d9150u; q += 2848) {   /* what the pair 5, 6 swings */
        const int32_t kind = I(q);
        if (I(q + 4) == 0 || I(q + 0x684) > 0 || (kind != 5 && kind != 6) || I(q + 0x5ac) == -1) continue;
        const uint32_t w = kind == 5 ? 0 : 1, p = q + 0x2e0 + 12 * w;
        laid(SITES(0x40f906, 0x40f922, 0x40f939), at, W(p), W(p + 4), W(p + 8), 0xbd75c28fu, 0x3d75c28fu, 0x3d75c28fu);   /* 0.06 */
        turned(0x40f956, AXIS_Y, 0x40f96d, at, bits((long double)I(q - 0x8c) * 0.05f));
        placed(at);
        mesh_draw(0x9e56bf8u + 36 * w);
    }
    for (int32_t i = 0; i != I(0x57fd00u); i++) {    /* kind 96: a fixed place in one map, a disc that opens over it */
        const uint32_t q = 0x9d2e5ccu + 144u * (uint32_t)i;
        if (I(q - 4) != 96) continue;
        alpha(4 * I(q) > 255 ? 255 : 4 * I(q));
        stage(5, 2); stage(6, 3);
        laid(SITES(0x40fa35, 0x40fa51, 0x40fa68), at, 0, 0, 0, 0xbf800000u, 0x3f800000u, 0x3f800000u);
        placed(at);
        mesh_draw(0x9c5ad2cu);
        const int32_t t = I(q);
        const float s = (float)((long double)(t - 32) * 0.01f);
        int32_t a = 4 * (t - 32) > 255 ? 255 : 4 * (t - 32);
        if (t > 200) a += 4 * (200 - t);
        if (a <= 0) continue;
        alpha(a);
        laid(SITES(0x40fb00, 0x40fb1d, 0x40fb34), at, 0x3e9f3b64u, 0x41cdae14u, 0x42ad8419u, bits(-(long double)s), bits(s), bits(s));
        turned(0x40fb4d, AXIS_Z, 0x40fb64, at, bits((long double)I(q) * 0.05f));
        placed(at);
        mesh_draw(0x9c5ad50u);
    }
}

/* a drop's quad: bigger and pulsing when it is the one she would pick up */
static void drop_at(const uint32_t site[4], float *at, int32_t i, uint32_t q, uint32_t texture)
{
    const int near_her = i == I(0x9c48dc0u);
    const uint32_t s = near_her ? 0x3cdc3373u : 0x3c9d4952u;
    const uint32_t c = near_her ? (uint32_t)ftol(x87_fsin((long double)I(q + 4) * 0.3f) * 64.0f + 96.0f) : 0;
    bound_texture(texture);
    laid(site, at, W(q - 0x28), W(q - 0x24), W(q - 0x20), s, s, s);
    quad_shade(DROP, ((c | 0xffffff00u) << 8 | c) << 8 | c);
    faced(site[3], at);
}
static void drops(void)
{
    float at[16];
    for (int32_t i = 0; i != I(0x57fd08u); i++) {
        const uint32_t q = 0x9cd2830u + 128u * (uint32_t)i;
        const int32_t kind = I(q);
        if (kind < 4 || kind > 6) continue;
        drop_at(SITES(0x40fd0a, 0x40fd7d, 0x40fd94, 0x40fda8), at, i, q, W(0x9e566d8u));
        cell(I(q + 4) / 4 % 6 + 6 * (kind - 4), 5, 48.0f, 47.5f, 47.0f, 0.00390625f, 0.00390625f);
        drawn(DROP, at);
    }
    for (int32_t i = 0; i != I(0x57fd00u); i++) {    /* effects of kind 108: twelve stones in the air */
        static const float k_off[4][2] = { { -0.25f, 0.25f }, { 0.25f, 0.15f }, { -0.25f, -0.15f }, { 0.2f, -0.25f } };
        static const int8_t k_stone[12] = { 5, 8, 9, 3, 0, 10, 7, 11, 4, 1, 6, 2 };
        const uint32_t q = 0x9d2e5c8u + 144u * (uint32_t)i;
        if (I(q) != 108) continue;
        bound_texture(W(0x9e566a8u));
        for (int32_t k = 0; k != 12; k++) {
            const int32_t t = I(q + 4);
            const uint32_t y = bits(x87_fcos((long double)(t + 30 * k) * 0.03f) * 0.4f + (long double)k_off[k % 4][1] * 0.5f + F(q - 0x2c));
            const uint32_t x = bits(x87_fsin((long double)(t + 10 * k) * 0.05f) * 0.4f + (long double)k_off[k % 4][0] * 0.5f + F(q - 0x30));
            quad_shade(DROP, 0xff000000u);
            laid(SITES(0x40ffef, 0x410020, 0x410037), at, x, y, bits((long double)F(q - 0x28) + 0.5f), 0x3bebedfbu, 0x3bebedfbu, 0x3bebedfbu);
            faced(0x41004b, at);
            cell(t / 3 % 7 + 8 * (k_stone[k] % 4), 8, 64.0f, 63.5f, 63.0f, 0.001953125f, 0.00390625f);
            drawn(DROP, at);
        }
    }
    for (int32_t i = 0; i != I(0x57fd08u); i++) {    /* stones */
        const uint32_t q = 0x9cd2830u + 128u * (uint32_t)i;
        const int32_t kind = I(q);
        if (kind < 0 || kind > 3) continue;
        drop_at(SITES(0x41026b, 0x4102de, 0x4102f5, 0x410309), at, i, q, W(0x9e566a8u));
        cell(I(q + 4) / 3 % 7 + 8 * kind, 8, 64.0f, 63.5f, 63.0f, 0.001953125f, 0.00390625f);
        drawn(DROP, at);
    }
    for (int32_t i = 0; i != I(0x57fd08u); i++) {    /* items: the menu's pictures */
        const uint32_t q = 0x9cd2830u + 128u * (uint32_t)i;
        const int32_t kind = I(q);
        if (kind < 7) continue;
        drop_at(SITES(0x410481, 0x4104f4, 0x41050b, 0x41051f), at, i, q, W(0x9e567d8u));
        cell(kind - 7, 8, 32.0f, 31.5f, 31.0f, 0.00390625f, 0.001953125f);
        drawn(DROP, at);
    }
}

static void shot_at(const uint32_t site[6], float *at, uint32_t q, float k)
{
    const uint32_t s = bits((long double)F(q) * k);
    bound_texture(SHOTS_TEXTURE);
    laid(site, at, W(q - 0xa4), W(q - 0xa0), W(q - 0x9c), s, s, s);
    quad_shade(SHOT, ~0u);
    if (site[3] == 0) return;
    faced(site[3], at);
    turned(site[4], AXIS_Z, site[5], at, W(q - 0x6c));
}
static void shots(void)
{
    float at[16];
    for (int32_t i = 0; i != I(0x57fd04u); i++) {
        const uint32_t q = 0x9cb0104u + 276u * (uint32_t)i;
        const int32_t kind = I(q - 0xfc);
        if (kind == 8 || kind == 33 || kind == 56) {
            if (kind == 8) shot_at(SITES(0x410687, 0x41069b, 0x4106b2, 0x4106c6, 0x4106da, 0x4106f1), at, q, 0.004f);
            else shot_at(SITES(0x410b26, 0x410b3a, 0x410b51, 0x410b65, 0x410b79, 0x410b90), at, q, 0.004f);
            picture(SHOT, 0.001953125f, 0.001953125f, 0.248046875f, 0.248046875f);
        } else if (kind == 31) {
            shot_at(SITES(0x4107e1, 0x4107f2, 0x410806, 0, 0, 0), at, q, 0.004f);
            if (I(q - 0x64) != 0) {                  /* landed: lies flat */
                turned(0x410838, AXIS_X, 0x41084f, at, 0x3fc90fdbu);
                turned(0x410863, AXIS_Z, 0x41087a, at, W(q - 0x6c));
                picture(SHOT, 0.001953125f, 0.501953125f, 0.498046875f, 0.998046875f);
            } else {
                faced(0x41091a, at);
                turned(0x41092e, AXIS_Z, 0x410945, at, W(q - 0x6c));
                picture(SHOT, 0.251953125f, 0.251953125f, 0.498046875f, 0.498046875f);
            }
        } else if (kind == 37 && I(q - 0x64) == 0) {
            shot_at(SITES(0x4109e7, 0x4109fb, 0x410a12, 0x410a26, 0x410a3a, 0x410a51), at, q, 0.003f);
            picture(SHOT, 0.001953125f, 0.251953125f, 0.248046875f, 0.498046875f);
        } else continue;
        drawn(SHOT, at);
    }
}

static void leaves(void)                             /* blades of grass (21), leaves (22, 24) */
{
    static const uint32_t k_sites[2][9] = { { 0x410c92, 0x410ca6, 0x410cbd, 0x410cd1, 0x410ce8, 0x410cfc, 0x410d13, 0x410d27, 0x410d3e },
                                            { 0x410dc1, 0x410dd5, 0x410dec, 0x410e00, 0x410e17, 0x410e2b, 0x410e42, 0x410e56, 0x410e6d } };
    float at[16];
    for (int32_t i = 0; i != I(0x57fd00u); i++) {
        const uint32_t q = 0x9d2e5c8u + 144u * (uint32_t)i;
        const int32_t kind = I(q);
        if (kind != 21 && kind != 22 && kind != 24) continue;
        const uint32_t *site = k_sites[kind != 21], s = bits((long double)F(q + 8) * 0.003f);
        bound_texture(SHOTS_TEXTURE);
        laid(site, at, W(q - 0x30), W(q - 0x2c), W(q - 0x28), s, s, s);
        turned(site[3], AXIS_X, site[4], at, W(q - 0x18));
        turned(site[5], AXIS_Y, site[6], at, W(q - 0x14));
        turned(site[7], AXIS_Z, site[8], at, W(q - 0x10));
        drawn(kind == 21 ? 0x57f640u + 96u * ((uint32_t)i & 1) : 0x57f700u, at);
    }
}

/* FUN_0040f850 */
void drops_draw(void)
{
    bound_reset();
    stage(17, 2); stage(16, 2);
    meshes();
    state(28, 0); state(27, 1); state(24, 0); state(22, 1);
    stage(17, 2); stage(16, 2); stage(1, 4);
    state(14, 1); state(19, 5); state(20, 6);
    { void *d = DEV; COM_FN(com_fn3, d, 0xb8)(d, 0, 0); }   /* LightEnable */
    state(137, 0);
    { void *d = DEV; COM_FN(com_fn2, d, 0x130)(d, 0x142); }
    stage(1, 7);
    drops();
    stage(1, 4);
    shots();
    leaves();
}
