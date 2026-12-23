/* fieldpass.c — src/fieldpass.h. Names: leads. */
#include "fieldpass.h"
#include "com.h"
#include "fielddraw.h"
#include "gate.h"
#include <string.h>

#define I(a) (*(int32_t *)(uintptr_t)(a))
#define W(a) (*(uint32_t *)(uintptr_t)(a))
#define F(a) (*(float *)(uintptr_t)(a))
#define B(a) (*(uint8_t *)(uintptr_t)(a))
#define P(x) ((uint32_t)(uintptr_t)(x))
#define DEV ((void *)(uintptr_t)W(0x9e6f69cu))       /* IDirect3DDevice8 */
#define MAP W(0x9c5af10u)
#define GREY 0xff7f7f7fu
#define VIEW 0x9b27724u                              /* the rotation that turns a sheet to the camera */

static uint32_t bits(long double v) { float f = (float)v; uint32_t u; __builtin_memcpy(&u, &f, 4); return u; }
static int32_t ftol(long double v) { return (int32_t)(int64_t)v; }
static uint32_t be16(uint32_t a) { return (uint32_t)B(a) << 8 | B(a + 1); }
static void texture(uint32_t t) { void *d = DEV; COM_FN(com_fn3, d, 0xf4)(d, 0, t); }
static void state(uint32_t s, uint32_t v) { void *d = DEV; COM_FN(com_fn3, d, 0xc8)(d, s, v); }
static void stage(uint32_t t, uint32_t v) { void *d = DEV; COM_FN(com_fn4, d, 0xfc)(d, 0, t, v); }
static void transform(uint32_t m) { void *d = DEV; COM_FN(com_fn3, d, 0x94)(d, 256, m); }
static void light_on(uint32_t on) { void *d = DEV; COM_FN(com_fn3, d, 0xb8)(d, 0, on); }
static void triangles(uint32_t n, const void *v) { void *d = DEV; COM_FN(com_fn5, d, 0x120)(d, 4, n, P(v), 24); }
static void subset(uint32_t mesh_at, uint32_t material, uint32_t k)
{
    void *d = DEV;
    COM_FN(com_fn2, d, 0xa8)(d, material);
    void *m = (void *)(uintptr_t)W(mesh_at);
    COM_FN(com_fn2, m, 0xc)(m, k);
}
static void moved(uint32_t site, float *m, uint32_t x, uint32_t y, uint32_t z) { gc4(site, 0x481043u, P(m), x, y, z); }
static void scaled(uint32_t site, float *m, uint32_t x, uint32_t y, uint32_t z) { gc4(site, 0x480fb3u, P(m), x, y, z); }
static void times(uint32_t site, float *to, uint32_t a, float *b) { gc3(site, 0x4806e0u, P(to), a, P(b)); }

typedef struct corner { float x, y, z; uint32_t colour; float u, v; } corner;

/* FUN_004346d0 */
void sheet_draw(uint32_t anim, int32_t sheet, int32_t tex, uint32_t at, uint32_t colour)
{
    corner quads[1024][6];
    const uint32_t dir = W(anim + 0x18), base = W(0x9ab1efcu), row = 20568u * (uint32_t)sheet;
    const uint32_t file = be16(base + 4 * (uint32_t)sheet) << 16 | be16(base + 4 * (uint32_t)sheet + 2);
    const uint32_t pic = W(0x9b27838u + 4 * (W(0x52743cu + 4 * dir) + 6 * (857u * (uint32_t)sheet + W(anim + 0x10)) + 256u * W(anim)));
    const uint32_t head = base + 2 * pic + file;
    const int32_t n = (int32_t)be16(head + 0x100), first = (int32_t)be16(head + 0x300);
    transform(at);
    const float s = (float)((long double)I(0x9b27830u + row) * 0.009999999776482582f);
    if (n != 0) {
        const int32_t w = I(0x9b27828u + row), cols = w / 8, left = -(w / 2), top = I(0x9b27834u + row);
        const long double tw = I(0x9e0d1bcu + 16 * (uint32_t)tex);
        const float th = (float)I(0x9e0d1c0u + 16 * (uint32_t)tex);
        const int32_t across = ftol(tw * 0.125f), white = I(anim + 0x1c), mirrored = I(0x52745cu + 4 * dir);
        uint32_t cells = base + 2 * (uint32_t)first + 0x500 + file;
        for (int32_t i = 0; i != n; i++, cells += 2) {
            corner *q = quads[i];
            const int32_t cell = (int32_t)be16(cells), c8 = 8 * (cell % cols), from = first + i;
            const long double y = (long double)top - (long double)(cell / cols) * 8.0f;
            const float x = (float)((long double)left + c8), u8 = (float)((long double)(from % across) * 8.0f), v8 = (float)(8 * (from / across));
            const float ue = (float)(((long double)(from % across) + 1.0f) * 8.0f), ve = (float)((long double)v8 + 8.0f);
            const float y1 = (float)((y - 8.0f) * s), y0 = (float)(y * s);
            const float v0 = (float)(((long double)v8 + 0.5f) / th), v1 = (float)(((long double)ve - 0.5f) / th);
            const float u0 = (float)(((long double)u8 + 0.5f) / tw), u1 = (float)(((long double)ue - 0.5f) / tw);
            float xa, xb;
            if (mirrored != 0) {
                const long double r = (long double)(w / 2) - c8;
                xa = (float)((r - 8.0f) * s); xb = (float)(r * s);
            } else { xa = (float)(((long double)x + 8.0f) * s); xb = (float)((long double)x * s); }
            if (white > 0) colour |= 0xffffffu;      /* hit: white */
            else if (I(anim + 0x20) > 0 && I(anim + 0x24) == 0) colour = (colour & 0xff9f209fu) | 0x9f209fu;   /* purple */
            q[0] = (corner){ xa, y0, 0, colour, u1, v0 };
            q[1] = (corner){ xa, y1, 0, colour, u1, v1 };
            q[2] = (corner){ xb, y1, 0, colour, u0, v1 };
            q[3] = (corner){ xb, y0, 0, colour, u0, v0 };
            q[4] = q[0]; q[5] = q[2];
        }
    }
    const int glow = (I(anim + 0x20) <= 0 || I(anim + 0x24) != 0) && I(anim + 0x1c) > 0;
    if (glow) stage(1, 7);
    triangles(2 * (uint32_t)n, quads);
    if (glow) stage(1, 8);
}

/* sheet `s` (a name of the caller's) turned to the camera: at = view * (scale * at) */
static void turned(uint32_t s1, uint32_t s2, float *at, float *scale)
{
    float r[16];
    times(s1, at, P(scale), at);
    times(s2, r, VIEW, at);
    memcpy(at, r, 64);
}

/* FUN_00432330 */
void fairy_shine_draw(void)
{
    { void *d = DEV; COM_FN(com_fn2, d, 0x130)(d, 0x142); }
    state(28, 0);
    stage(4, 4); stage(1, 8); stage(5, 2); stage(6, 0);
    state(7, 1); state(14, 0);
    if (I(0x9b273a8u) == 0)
        for (int32_t i = 0; i != I(0x9b27388u); i++) {
            const uint32_t e = 0x9c48c24u + 10868u * (uint32_t)i;
            const float s = (float)((long double)F(e + 0x194) * 0.05000000074505806f);
            float at[16], k[16];
            moved(0x432417, at, W(e - 8), W(e - 4), W(e));
            const uint32_t sx = bits((long double)s * F(e + 0x18c)), sy = bits((long double)s * F(e + 0x190));
            scaled(0x432443, k, sx, sy, sx);
            turned(0x432457, 0x43246e, at, k);
            state(19, 2); state(20, 2);
            if (F(e + 0x18c) > 0.0f && F(e + 0x190) > 0.0f) {
                const int32_t one = I(0x9b27350u) != 0;
                texture(one ? W(0x9e0d468u) : W(0x9e0d1d8u));
                gc5(0x432527, 0x4346d0u, e - 0x74, one ? 43 : 2, 2, P(at), GREY);
            }
            if (F(e + 0x1c) != 0.0f) {
                moved(0x432554, at, W(e + 0x10), W(e + 0x14), W(e + 0x18));
                scaled(0x432568, k, bits(s), bits(s), bits(s));
                turned(0x43257f, 0x432596, at, k);
                texture(W(0x9e0d468u));
                gc5(0x4325d6, 0x4346d0u, e - 0x4c, 43, 43, P(at), GREY);
            }
        }
    stage(16, 2); stage(17, 2);
    const uint32_t map = MAP;
    if ((I(map + 0x1adc) != 1 || I(map + 0x1ae0) == 2) && I(map + 0x1a88) == 0) { light_on(0); state(137, 0); }
    I(0x9dbe5b8u) = 1;
    state(28, 0);
    const int32_t clear = I(0x9b27610u) == 1;
    state(19, 5); state(20, clear ? 6 : 2);
    state(22, 3);
    for (uint32_t e = 0x57fd30u; e != 0x5d8d30u; e += 2848) {
        if (I(e + 0x424) == 0 || I(e + 0xaa4) > 0 || I(0x5249f8u + 100u * W(e + 0x420)) != 1 || I(e + 0x3d8) == 255) continue;
        gc1(0x43270d, 0x431ad0u, e);
    }
    I(0x9dbe5b8u) = 0;
    stage(4, 4); stage(5, 2); stage(6, 0);
}

#define OBJECTS 0x9ce37b0u
#define OBJECT(i) (OBJECTS + 668u * (uint32_t)(i))
#define OBJECT_ROW(id) (0x527108u + 36u * (uint32_t)(id))   /* +0 1: animated, +4 its model, +28 the pass, +32 only near the camera */

static uint32_t sum(uint32_t a, uint32_t b) { return bits((long double)F(a) + F(b)); }
static uint32_t fifth(uint32_t a, float k) { return bits((long double)F(a) * k); }
/* of this pass and in sight */
static int object_shown(uint32_t site, uint32_t o, int32_t pass)
{
    const int32_t id = I(o);
    if (id == -1 || I(o + 0x1dc) == 3 || I(OBJECT_ROW(id) + 28) != pass) return 0;
    return I(OBJECT_ROW(id) + 32) == 0 || gc4(site, 0x478b10u, sum(o - 0x88, o - 0x70), W(o - 0x84), sum(o - 0x80, o - 0x68), 0x3f800000u) != 0;
}
static void object_animated(uint32_t o)
{
    const uint32_t model = 752u * W(OBJECT_ROW(I(o)) + 4), self = 0x9e55a48u + model;
    const uint32_t key[3] = { o + 0x48, o + 0x48, 0 }, none = 0;
    float t[16], r[16];
    moved(0x433c0e, t, sum(o - 0x88, o - 0x70), W(o - 0x84), sum(o - 0x80, o - 0x68));
    memcpy((void *)(uintptr_t)(0x9e55cacu + model), t, 64);
    scaled(0x433c5b, t, fifth(o - 0xc, -0.2f), fifth(o - 8, 0.2f), fifth(o - 4, 0.2f));
    gc2(0x433c6c, 0x48115du, P(r), W(o - 0x1c));     /* D3DXMatrixRotationY (leads: X 0x4810c1, Z 0x4811fa) */
    times(0x433c80, t, P(r), t);
    memcpy((void *)(uintptr_t)(0x9e55c6cu + model), t, 64);
    g_gate.call(0x433ca5, 0x404570u, self, 3, key);
    g_gate.call(0x433cae, 0x4052a0u, self, 1, &none);
    g_gate.call(0x433cb5, 0x4054f0u, self, 0, 0);
}
static void object_placed(uint32_t o, float *m)
{
    float s[16], r[16];
    moved(0x433dae, m, sum(o - 0x88, o - 0x70), W(o - 0x84), sum(o - 0x80, o - 0x68));
    scaled(0x433ddf, s, fifth(o - 0xc, -0.2f), fifth(o - 8, 0.2f), fifth(o - 4, 0.2f));
    times(0x433deb, m, P(s), m);
    gc2(0x433dfc, 0x48115du, P(r), W(o - 0x1c)); times(0x433e08, m, P(r), m);
    gc2(0x433e1c, 0x4810c1u, P(r), W(o - 0x18)); times(0x433e2b, m, P(r), m);
    gc2(0x433e3f, 0x4811fau, P(r), W(o - 0x14)); times(0x433e4e, m, P(r), m);
}

/* FUN_00433a60 */
void objects_draw(int32_t pass)
{
    float at[100][16];
    int32_t on[100];
    if (pass == 3) { state(20, 2); state(19, 2); }
    else {
        state(22, 3); state(19, 5); state(20, 6);
        stage(1, 4); stage(4, 4);
        state(7, 1); state(14, 1);
    }
    const uint32_t lit = I(MAP + 0x1adc) != 0;
    light_on(lit); state(137, lit);
    for (int32_t i = 0; i != 100; i++) {
        const uint32_t o = OBJECT(i);
        if (object_shown(0x433bcf, o, pass) && I(OBJECT_ROW(I(o))) == 1) object_animated(o);
    }
    for (int32_t i = 0; i != 100; i++) {
        const uint32_t o = OBJECT(i);
        on[i] = 0;
        if (!object_shown(0x433d48, o, pass) || I(OBJECT_ROW(I(o))) == 1) continue;
        const int32_t id = I(o);
        if ((id == 4 || id == 3 || id == 14) && I(0x9b277bcu) != 0 && I(o + 0x1dc) == 1) continue;
        on[i] = 1;
        object_placed(o, at[i]);
    }
    map_states();
    for (int32_t m = 0; m != I(0x9e55748u); m++) {
        int32_t bound = 0;
        for (int32_t i = 0; i != 100; i++) {
            if (!on[i]) continue;
            const uint32_t mesh = 0x9c5ac30u + 36u * W(OBJECT_ROW(I(OBJECT(i))) + 4);
            if (W(mesh) == 0) continue;
            transform(P(at[i]));
            for (int32_t k = 0; k < I(mesh + 16); k++) {
                if (I(W(mesh + 4) + 4 * (uint32_t)k) != m) continue;
                if (!bound) { bound = 1; texture(W(0x9e4f1b8u + 4 * (uint32_t)m)); map_material(m); }
                subset(mesh, W(mesh + 8) + 68 * (uint32_t)k, (uint32_t)k);
            }
        }
    }
    stage(13, 1); stage(14, 1);
}
