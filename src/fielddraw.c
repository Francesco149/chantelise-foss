/* fielddraw.c — src/fielddraw.h. Names: leads. */
#include "fielddraw.h"
#include "com.h"
#include "gate.h"
#include "x87.h"
#include <string.h>

#define I(a) (*(int32_t *)(uintptr_t)(a))
#define W(a) (*(uint32_t *)(uintptr_t)(a))
#define F(a) (*(float *)(uintptr_t)(a))
#define B(a) (*(uint8_t *)(uintptr_t)(a))
#define P(x) ((uint32_t)(uintptr_t)(x))
#define DEV ((void *)(uintptr_t)W(0x9e6f69cu))       /* IDirect3DDevice8 */
#define MAP W(0x9c5af10u)                            /* the map's settings */
#define KIND I(0x9c5b01cu + 6968u * W(0x9b272dcu))
#define BARE I(0x9b277c0u)
#define MATERIALS I(0x9e55748u)
#define TEXTURE(m) W(0x9e4f1b8u + 4 * (uint32_t)(m))
#define PART(p) (0x9c5a970u + 36u * (uint32_t)(p))   /* -16 mesh, -12 material of each subset, -8 D3DMATERIAL8s, 0 subsets */
#define PART_BOX(p) (0x8d9498u + 0x2f8020u * (uint32_t)(p))
#define PROJECTION 0x9e6dcbcu
#define ONE 0x3f800000u
#define FAR 0x47435000u                              /* 50000 */

static uint32_t bits(long double v) { float f = (float)v; uint32_t u; __builtin_memcpy(&u, &f, 4); return u; }
static int32_t ftol(long double v) { return (int32_t)(int64_t)v; }
static void texture(uint32_t t) { void *d = DEV; COM_FN(com_fn3, d, 0xf4)(d, 0, t); }
static void state(uint32_t s, uint32_t v) { void *d = DEV; COM_FN(com_fn3, d, 0xc8)(d, s, v); }
static void stage(uint32_t t, uint32_t v) { void *d = DEV; COM_FN(com_fn4, d, 0xfc)(d, 0, t, v); }
static void shader(uint32_t fvf) { void *d = DEV; COM_FN(com_fn2, d, 0x130)(d, fvf); }
static void transform(uint32_t which, uint32_t m) { void *d = DEV; COM_FN(com_fn3, d, 0x94)(d, which, m); }
static void light_on(uint32_t on) { void *d = DEV; COM_FN(com_fn3, d, 0xb8)(d, 0, on); }
static void light(uint32_t l) { void *d = DEV; COM_FN(com_fn3, d, 0xb0)(d, 0, l); }
static void subset(uint32_t mesh_at, uint32_t material, uint32_t k)
{
    void *d = DEV;
    COM_FN(com_fn2, d, 0xa8)(d, material);           /* SetMaterial */
    void *m = (void *)(uintptr_t)W(mesh_at);
    COM_FN(com_fn2, m, 0xc)(m, k);                   /* ID3DXBaseMesh::DrawSubset */
}
static void moved(uint32_t site, float *m, uint32_t x, uint32_t y, uint32_t z) { gc4(site, 0x481043u, P(m), x, y, z); }
static void scaled(uint32_t site, float *m, uint32_t x, uint32_t y, uint32_t z) { gc4(site, 0x480fb3u, P(m), x, y, z); }
static void times(uint32_t site, float *to, uint32_t a, float *b) { gc3(site, 0x4806e0u, P(to), a, P(b)); }
static int fogged(void) { return F(MAP + 0x1a38) != 0.0f && I(0x9b27690u) != 1; }

/* FUN_0042e000 */
int32_t map_parts(void) { return I(0x9aa1b70u); }

/* FUN_00433fe0 */
uint32_t walkers_draw_0(void) { return gc1(0x433fe2, 0x433a60u, 0); }
/* FUN_00433ff0 */
uint32_t walkers_draw_1(void) { return gc1(0x433ff2, 0x433a60u, 1); }

/* FUN_00431340 */
void map_blend(int32_t kind)
{
    static const uint8_t op[7] = { 2, 4, 5, 7, 8, 10, 11 };   /* D3DTOP_: SELECTARG1 MODULATE MODULATE2X ADD ADDSIGNED SUBTRACT ADDSMOOTH */
    const int32_t k = kind % 7;
    if (k >= 0) stage(1, op[k]);
}

/* FUN_00431410 */
void map_states(void)
{
    for (uint32_t a = 0x9dbe5a0u; a <= 0x9dbe5acu; a += 4) I(a) = 0;
    state(22, 3);
    stage(18, 2); stage(13, 1); stage(14, 1);
}

static void address(uint32_t last, uint32_t which, uint8_t kind)
{
    const int32_t k = kind < 3 ? kind : 3;
    if (I(last) == k) return;
    I(last) = k;
    stage(which, (uint32_t)k + 1);
}

/* FUN_00431480 */
void map_material(int32_t m)
{
    const uint32_t i = (uint32_t)m;
    if (B(0x9e558dcu + i) != 0) { if (I(0x9dbe5a0u) != 1) { I(0x9dbe5a0u) = 1; state(22, 1); } }   /* two-sided */
    else if (I(0x9dbe5a0u) != 0) { I(0x9dbe5a0u) = 0; state(22, 3); }
    if (B(0x9e55878u + i) == 0 && I(0x9b27260u) != 1) { if (I(0x9dbe5a4u) != 0) { I(0x9dbe5a4u) = 0; stage(18, 2); } }
    else if (I(0x9dbe5a4u) != 1) { I(0x9dbe5a4u) = 1; stage(18, 0); }                              /* no mip maps */
    address(0x9dbe5a8u, 13, B(0x9e55940u + i));
    address(0x9dbe5acu, 14, B(0x9e559a4u + i));
}

/* FUN_00431690 */
void mesh_draw(uint32_t mesh)
{
    map_states();
    for (int32_t m = 0; m != MATERIALS; m++) {
        if (W(mesh) == 0) continue;
        int32_t bound = 0;
        map_material(m);
        for (int32_t k = 0; k < I(mesh + 16); k++) {
            if (I(W(mesh + 4) + 4 * (uint32_t)k) != m) continue;
            if (!bound) { bound = 1; texture(TEXTURE(m)); }
            subset(mesh, W(mesh + 8) + 68 * (uint32_t)k, (uint32_t)k);
        }
    }
    stage(13, 1); stage(14, 1);
}

/* FUN_00431780 */
void sort_pairs(int32_t *key, int32_t *with, int32_t n)
{
    for (int32_t i = 0; i < n - 1; i++)
        for (int32_t k = n - 1; k > i; k--) {
            const int32_t a = key[k - 1], b = key[k];
            if (a <= b) continue;
            key[k] = a; key[k - 1] = b;
            const int32_t t = with[k - 1];
            with[k - 1] = with[k]; with[k] = t;
        }
}

#define L1 0x9c4e070u                                /* D3DLIGHT8 (104 bytes): +4 diffuse, +36 ambient, +64 direction */
#define L2 0x9c4e0d8u                                /* … the same, dimmed by 0x9b2740c */

static float pulse(uint32_t map, int32_t t, uint32_t lo)
{
    return (float)((x87_fsin((long double)t * F(map + 0x1ae4)) + 1.0f) * 0.5f * ((long double)F(map + lo + 4) - F(map + lo)) + F(map + lo));
}

/* FUN_00432f10 */
void light_set(void)
{
    const uint32_t map = MAP;
    const int32_t own = I(map + 0x1adc);
    I(0x539d2cu) = 1;
    const int32_t t = ++I(0x9dbe5c0u);
    if (own == 0 && F(0x9b27410u) == 1.0f) { light_on(0); state(137, 0); return; }
    const long double a = -(long double)F(0x9e6dd7cu);
    memset((void *)(uintptr_t)L1, 0, 104);
    I(L1) = 3;                                       /* D3DLIGHT_DIRECTIONAL */
    F(L1 + 68) = -0.5f;
    F(L1 + 64) = (float)(x87_fsin(a) * 0.5f);
    F(L1 + 72) = (float)(x87_fcos(a) * 0.5f);
    if (own == 0) {
        const float v = (float)((long double)F(0x9b27410u) * 0.75f);
        F(L1 + 36) = v; F(L1 + 40) = v; F(L1 + 44) = v;
    } else for (uint32_t k = 0; k != 3; k++) {
        F(L1 + 4 + 4 * k) = pulse(map, t, 0x1ae8 + 8 * k);
        F(L1 + 36 + 4 * k) = pulse(map, t, 0x1b00 + 8 * k);
    }
    memcpy((void *)(uintptr_t)L2, (void *)(uintptr_t)L1, 104);
    for (uint32_t k = 0; k != 3; k++) {
        F(L2 + 4 + 4 * k) = (float)((long double)F(0x9b2740cu) * F(L2 + 4 + 4 * k));
        F(L2 + 36 + 4 * k) = (float)((long double)F(0x9b2740cu) * F(L2 + 36 + 4 * k));
    }
    light(L1); light_on(1); state(137, 1);
}

/* FUN_00432ea0 */
void light_again(void)
{
    if (I(MAP + 0x1adc) == 0) { light_on(0); state(137, 0); return; }
    light(L1); light_on(1); state(137, 1);
}

/* where each part of the map goes, mirrored */
static void parts_placed(float (*m)[16], uint32_t s1, uint32_t s2, uint32_t s3)
{
    float flip[16];
    for (uint32_t p = 0; p != W(MAP + 0x1a2c); p++) {
        moved(s1, m[p], W(0x9b27468u + 4 * p), W(0x9b274b8u + 4 * p), W(0x9b27508u + 4 * p));
        scaled(s2, flip, 0xbf800000u, ONE, ONE);
        times(s3, m[p], P(flip), m[p]);
    }
}
/* every part's subsets of material m, but the parts farther from the camera than the map allows */
static void parts_drawn(float (*at)[16], int32_t m)
{
    for (uint32_t p = 0; p != W(MAP + 0x1a2c); p++) {
        const uint32_t part = PART(p), box = PART_BOX(p);
        const int32_t reach = I(MAP + 0x1a78);
        if (reach > 0) {
            const long double x = -(((long double)F(box + 12) - F(box)) * 0.5f + F(box)) - F(0x9e6dcfcu);
            const long double z = ((long double)F(box + 20) - F(box + 8)) * 0.5f + F(box + 8) - F(0x9e6dd04u);
            if ((long double)reach < x87_fsqrt(z * z + x * x)) continue;
        }
        transform(256, P(at[p]));
        if (W(part - 16) == 0) continue;
        for (int32_t k = 0; k < I(part); k++)
            if (I(W(part - 12) + 4 * (uint32_t)k) == m) subset(part - 16, W(part - 8) + 68 * (uint32_t)k, (uint32_t)k);
    }
}

/* the collision triangles (debug) */
static void map_walls(void)
{
    float a[16], b[16], c[16];
    state(22, 1); state(28, 0);
    texture(W(0x9e0d828u));
    shader(0x142);
    for (int32_t p = 0; p != map_parts(); p++) {
        const uint32_t at = 4 * (uint32_t)p, n = 0x8d9494u + 0x2f8020u * (uint32_t)p;
        moved(0x4335d9, a, 0, 0, 0);
        moved(0x4335fa, b, W(0x9b27468u + at), W(0x9b274b8u + at), W(0x9b27508u + at));
        times(0x433611, a, P(b), a);
        scaled(0x43362d, c, 0xbf800000u, ONE, ONE);
        times(0x433644, a, P(c), a);
        transform(256, P(a));
        for (int32_t k = 0; k != I(n); k++) {
            const uint32_t t = n - 0x17bfdcu + 152u * (uint32_t)k;
            const int32_t kind = (int32_t)(8u * W(t + 0x68));
            const uint32_t u = bits((long double)kind * 0.0078125f), u1 = bits((long double)(kind + 9) * 0.0078125f), v = 0x3d900000u;
            const uint32_t tri[18] = { W(t - 16), W(t), W(t + 16), ~0u, u, 0, W(t - 8), W(t + 8), W(t + 24), ~0u, u, v,
                                       W(t - 12), W(t + 4), W(t + 20), ~0u, u1, v };
            void *d = DEV;
            COM_FN(com_fn5, d, 0x120)(d, 5, 1, P(tri), 24);   /* DrawPrimitiveUP */
        }
    }
}

/* FUN_004332f0 */
void map_draw(void)
{
    float at[20][16];
    if (I(0x9e6f6ccu) == 0) {
        parts_placed(at, 0x433330, 0x433349, 0x433355);
        map_blend(I(0x9b272e0u) != 0 ? 2 : I(MAP + 0x1a40));
        map_states();
        for (int32_t m = 0; m != MATERIALS; m++) {
            const uint32_t i = (uint32_t)m;
            if (B(0x9e5574cu + i) != 0 || B(0x9e55814u + i) != 0 || B(0x9e557b0u + i) != 0) continue;
            texture(TEXTURE(m));
            map_material(m);
            parts_drawn(at, m);
        }
        map_blend(I(MAP + 0x1a40));
    } else map_walls();
    stage(13, 1); stage(14, 1);
}

/* FUN_00433790 */
void map_draw_clear(void)
{
    float at[20][16];
    if (I(0x9e6f6ccu) == 0) {
        parts_placed(at, 0x4337cc, 0x4337e5, 0x4337f1);
        map_blend(I(0x9b272e0u) != 0 ? 2 : I(MAP + 0x1a40));
        map_states();
        state(28, fogged() ? 1 : 0);
        for (int32_t m = 0; m != MATERIALS; m++) {
            if (B(0x9e5574cu + (uint32_t)m) != 0 || B(0x9e55814u + (uint32_t)m) == 0) continue;
            texture(TEXTURE(m));
            map_material(m);
            parts_drawn(at, m);
        }
        map_blend(I(MAP + 0x1a40));
    }
    stage(13, 1); stage(14, 1);
    state(22, 1);
}

/* FUN_004317f0 */
void flat_actors_draw(void)
{
    int32_t height[128], order[128], bound = -1;
    shader(0x142);
    state(28, 0);
    stage(4, 4); stage(1, 8); stage(5, 2); stage(6, 0);
    state(7, 1); state(14, 0);
    for (int32_t i = 0; i != 128; i++) { height[i] = ftol(F(0x580170u + 2848u * (uint32_t)i)); order[i] = i; }
    sort_pairs(height, order, 128);
    for (int32_t i = 0; i != 128; i++) {
        const uint32_t e = 0x57fd30u + 2848u * (uint32_t)order[i];
        int32_t alpha = I(e + 0x3d8), fade = 255;
        if (I(e + 0x424) == 0 || I(e + 0xaa4) > 0 || alpha == 255 || F(e + 0x440) < -75.0f) continue;
        const uint32_t row = 0x5249f8u + 100u * W(e + 0x420);
        if (I(row) != 0) continue;
        if (F(e + 0x440) < -70.0f) fade = ftol(((long double)F(e + 0x440) + 70.0f) * 50.0f + 255.0f);
        alpha = ftol((long double)alpha * fade * 0.003921568859368563f);
        const uint32_t a = (uint32_t)ftol((long double)alpha * F(e + 0xaa8));
        const uint32_t size = bits((long double)F(row + 36) * 0.05f);
        float at[16], s[16], r[16];
        moved(0x431a06, at, W(e + 0x3ec), W(e + 0x3f0), W(e + 0x3f4));
        scaled(0x431a1e, s, size, size, size);
        times(0x431a32, at, P(s), at);
        times(0x431a49, r, 0x9b27724u, at);
        memcpy(at, r, 64);
        const int32_t tex = I(row + 4);
        if (bound != tex) { bound = tex; texture(W(0x9e0d1b8u + 16 * (uint32_t)tex)); }
        gc5(0x431aa0, 0x4346d0u, e, (uint32_t)tex, (uint32_t)tex, P(at), (a << 24) | 0x7f7f7fu);
    }
}

static void projection(uint32_t site, uint32_t far)
{
    const uint32_t a[5] = { PROJECTION, bits((long double)F(0x9e6dd80u) * 0.01745329238474369f), 0x3faaaaabu, ONE, far };
    gcn(site, 0x481733u, 5, a);                      /* D3DXMatrixPerspectiveFovLH */
    transform(3, PROJECTION);
}
static uint32_t map_far(void) { return bits((long double)I(MAP + 0x1a60)); }
static int32_t used(uint32_t from, uint32_t to, uint32_t step, int32_t empty)
{
    int32_t n = 0, i = 0;
    for (; from != to; from += step) { i++; if (I(from) != empty) n = i; }
    return n;
}
static void sky(void)
{
    float a[16], b[16];
    moved(0x434202, a, 0, 0, 0);
    scaled(0x43421b, b, 0xbf800000u, ONE, ONE);
    times(0x43422f, a, P(b), a);
    transform(256, P(a));
    mesh_draw(0x9c5ac0cu);
}

/* FUN_00434000 */
void field_draw(void)
{
    I(0x9dbe5c4u) += 17;
    I(0x57fd00u) = used(0x9d2e5c8u, 0x9dbe5c8u, 144, 0);
    I(0x57fd04u) = used(0x9cb0008u, 0x9cd2808u, 276, 0);
    I(0x57fd08u) = used(0x9cd2830u, 0x9ce2830u, 128, -1);
    state(22, 3);
    stage(17, 2); stage(16, 2);
    if (I(0x9b27260u) == 0) { stage(18, 2); stage(19, W(0x9e6f6d0u)); } else stage(18, 0);
    shader(0x152);
    light_on(0); state(137, 0);
    state(28, 0); state(7, 0); state(14, 0);
    stage(1, 4);
    projection(0x4341b7, FAR);
    if (I(MAP + 0x108) != 0 && BARE == 0 && I(0x9c5ac0cu) != 0) sky();
    if (BARE == 0 || KIND == 40) gc0(0x434280, 0x406ca0u);
    state(7, 1); state(14, 1);
    if (fogged()) {
        state(28, 1);
        state(36, W(MAP + 0x1a38)); state(37, W(MAP + 0x1a3c));
        state(35, 0); state(140, 3);
        const uint32_t m = MAP;
        state(34, 0xff000000u | (W(m + 0x1a90) & 0xff) << 16 | (W(m + 0x1a94) & 0xff) << 8 | (W(m + 0x1a98) & 0xff));
    } else state(28, 0);
    map_blend(I(MAP + 0x1a40));
    projection(0x4343e1, map_far());
    stage(13, 1); stage(14, 1);
    state(128, 0); state(139, 0xff404040u); state(141, 1); state(25, 5); state(145, 1); state(147, 1);
    stage(3, 2); stage(2, 0);
    state(9, 2);
    light_set();
    gc0(0x4344e0, 0x4332f0u);
    gc0(0x4344e5, 0x433fe0u);
    gc0(0x4344ea, 0x434af0u);
    state(28, fogged() ? 1 : 0);
    gc0(0x434537, 0x433ff0u);
    gc0(0x43453c, 0x4360f0u);
    gc0(0x434541, 0x40f850u);
    light_again();
    gc0(0x43454b, 0x433790u);
    stage(18, 0);
    gc0(0x434564, 0x4317f0u);
    projection(0x434598, map_far());
    gc0(0x4345b2, 0x432780u);
    projection(0x4345db, FAR);
    stage(18, 0);
    gc0(0x434609, 0x432330u);
    projection(0x434632, FAR);
    gc0(0x43464c, 0x410f10u);
    projection(0x434675, 0x43fa0000u);               /* 500 */
    if (BARE == 0 || KIND == 40) gc0(0x4346b6, 0x4069f0u);
}

/* every material of one kind with the water's picture, bound once */
static void water_drawn(float (*at)[16], uint32_t kind, int *bound)
{
    for (int32_t m = 0; m != MATERIALS; m++) {
        if (B(kind + (uint32_t)m) == 0) continue;
        if (!*bound) {
            *bound = 1;
            texture(W(0x9e0d838u + 16 * (uint32_t)(I(0x9dbe5bcu) / I(MAP + 0x1a24) % I(MAP + 0x1a20))));
        }
        parts_drawn(at, m);
    }
}

/* FUN_00432780 */
void water_draw(void)
{
    float at[20][16];
    int bound = 0;
    parts_placed(at, 0x4327af, 0x4327c8, 0x4327d4);
    I(0x539d2cu) = 1;
    I(0x9dbe5bcu)++;
    state(7, 1); state(14, 0); state(19, 5); state(20, 6);
    stage(1, 4); stage(4, 4); stage(5, 2); stage(6, 0); stage(3, 2); stage(2, 0);
    state(19, 2);
    if (I(MAP + 0x1a50) != 0) { state(20, 2); state(19, 2); } else { state(19, 5); state(20, 6); }
    map_blend(I(MAP + 0x1a44));
    const int32_t room = I(0x9c48ed0u);
    uint32_t alpha = W(MAP + 0x1a48);
    if (room >= 13 && room <= 15 && I(MAP + 0x1a4c) != -1) alpha = W(MAP + 0x1a4c);
    state(60, alpha << 24 | 0xffffffu);
    stage(4, 4); stage(5, 2); stage(6, 3); stage(17, 2); stage(16, 2);
    if (I(0x9e6f6ccu) == 0) {
        if (I(0x9b272e0u) != 0) map_blend(2);
        water_drawn(at, 0x9e5574cu, &bound);
        if (I(MAP + 0x1a5c) != 0) { state(20, 2); state(19, 2); } else { state(19, 5); state(20, 2); }
        map_blend(I(MAP + 0x1a54));
        state(60, (uint32_t)ftol((long double)I(MAP + 0x1a58) * F(0x9b27384u)) << 24 | 0xffffffu);
        stage(4, 4); stage(5, 2); stage(6, 3);
        water_drawn(at, 0x9e557b0u, &bound);
        map_blend(I(MAP + 0x1a40));
    }
    gc1(0x432df5, 0x433a60u, 2);
    gc1(0x432dfc, 0x433a60u, 3);
    state(22, 1); state(60, ~0u);
    stage(4, 4); stage(5, 2); stage(6, 3); stage(4, 2); stage(6, 1);
}
