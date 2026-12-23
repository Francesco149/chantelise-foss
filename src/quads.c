/* quads.c — src/quads.h */
#include "quads.h"
#include "com.h"
#include "gate.h"
#include "x87.h"

#define I(a) (*(int32_t *)(uintptr_t)(a))
#define W(a) (*(uint32_t *)(uintptr_t)(a))
#define F(a) (*(float *)(uintptr_t)(a))
#define B(a) (*(uint8_t *)(uintptr_t)(a))
#define P(x) ((uint32_t)(uintptr_t)(x))
#define DEV ((void *)(uintptr_t)W(0x9e6f69cu))       /* IDirect3DDevice8 */
#define WIDTH I(0x52bda0u)
#define VERTS W(0x57c98cu)
#define FIRST 0x539d88u                              /* a vertex: +0 x, +4 y, +0x10 colour, +0x18 u, +0x1c v */
#define WINFONT (B(0x9b277b0u) & 1)                  /* fontmode2: all text in a Windows font */
typedef uint32_t (COM_STDCALL *fn8)(void *, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t);

static uint32_t bits(long double v) { float f = (float)v; uint32_t u; __builtin_memcpy(&u, &f, 4); return u; }
static float real(uint32_t u) { float f; __builtin_memcpy(&f, &u, 4); return f; }
static int32_t ftol(long double v) { return (int32_t)(int64_t)v; }
static void stage(uint32_t t, uint32_t v) { void *d = DEV; COM_FN(com_fn4, d, 0xfc)(d, 0, t, v); }

/* FUN_00405980 */
void quad_add(float *to, const float *from, uint32_t tex, uint32_t colour)
{
    for (int i = 0; i != 4; i++) to[i] = (float)((long double)WIDTH * to[i] * 0.0015625f);
    const float tw = (float)I(tex + 4), th = (float)I(tex + 8), w = to[2], h = to[3];
    const int32_t x = ftol(to[0]), y = ftol(to[1]);
    const float fy = (float)y, right = (float)((long double)from[2] - 0.5f), low = (float)((long double)from[3] - 0.5f);
    to[0] = (float)((long double)I(0x9b27560u) + x);
    to[1] = (float)((long double)I(0x9b27564u) + fy);
    const uint32_t v = FIRST + 32 * VERTS;
    const long double u1 = ((long double)right + 0.5f) / tw, v1 = ((long double)low + 0.5f) / th;
    static const uint8_t corner[6] = { 3, 2, 1, 2, 0, 1 };   /* 1: right, 2: low */
    for (uint32_t i = 0; i != 6; i++) {
        const uint32_t p = v + 32 * i;
        if (corner[i] & 1) { F(p) = (float)((long double)w + to[0]); F(p + 0x18) = (float)u1; }
        else { F(p) = to[0]; F(p + 0x18) = (float)(((long double)from[0] + 0.5f) / tw); }
        if (corner[i] & 2) { F(p + 4) = (float)((long double)h + to[1]); F(p + 0x1c) = (float)v1; }
        else { F(p + 4) = to[1]; F(p + 0x1c) = (float)(((long double)from[1] + 0.5f) / th); }
        W(p + 0x10) = colour;
    }
    VERTS += 6;
}
/* FUN_004058d0 */
void quad_add_mirrored(float *to, const float *from, uint32_t tex, uint32_t colour)
{
    const float f[4] = { from[2], from[1], from[0], from[3] };
    gc4(0x405906, 0x405980u, P(to), P(f), tex, colour);
}
/* FUN_00405910 */
void quad_add_pixels(const float *to, const float *from, uint32_t tex, uint32_t colour)
{
    float t[4];
    for (int i = 0; i != 4; i++) t[i] = (float)((long double)to[i] * 640.0f / WIDTH);
    gc4(0x40596e, 0x405980u, P(t), P(from), tex, colour);
}
/* FUN_00407160 */
void quad_turned(const float *at, const uint32_t *uv, uint32_t colour)
{
    static const int32_t order[4] = { 0, 1, 3, 2 };
    const long double side = (long double)at[2] * at[2];
    const float r = (float)x87_fsqrt(side + side);
    void *d = DEV;
    COM_FN(com_fn2, d, 0x130)(d, 0x1c4);             /* SetVertexShader: XYZRHW | DIFFUSE | SPECULAR (0) | TEX1 */
    const long double width = WIDTH;
    uint32_t n = VERTS;
    for (int i = 0; i != 4; i++) {
        const uint32_t p = FIRST + 32 * n++;
        const long double a = (long double)order[i] * 1.5707964f + at[3] + 0.78539819f;
        F(p) = (float)((-(x87_fsin(a) * r) + at[0]) * width * 0.0015625f);
        VERTS = n;
        F(p + 4) = (float)((-(x87_fcos(a) * r) + at[1]) * width * 0.0015625f);
        W(p + 0x10) = colour;
    }
    /* retail: always the batch's first four vertices, whatever n was */
    W(FIRST + 0x18) = uv[0]; W(FIRST + 0x1c) = uv[1]; W(FIRST + 0x38) = uv[0]; W(FIRST + 0x3c) = uv[3];
    W(FIRST + 0x58) = uv[2]; W(FIRST + 0x5c) = uv[1]; W(FIRST + 0x78) = uv[2]; W(FIRST + 0x7c) = uv[3];
    d = DEV;
    COM_FN(com_fn5, d, 0x120)(d, 5, n - 2, FIRST, 32);   /* DrawPrimitiveUP: a strip */
    VERTS = 0;
}
/* FUN_00467550 */
void text_centred(uint32_t x, uint32_t y, uint32_t text, uint32_t colour, uint32_t scale)
{
    if (WINFONT) {
        const uint32_t r = (colour >> 16) & 255, g = (colour >> 8) & 255, b = colour & 255;
        const uint32_t off[7] = { 0, bits(-60.0f), text, r, g, b, 0 };   /* drawn above the screen: only its width counts */
        const int32_t w = (int32_t)gcn(0x4675dd, 0x4060d0u, 7, off);
        const uint32_t a[7] = { bits(real(x) - (long double)w * 320.0f / WIDTH), y, text, r, g, b, 0 };
        gcn(0x46760c, 0x4060d0u, 7, a);
        return;
    }
    const float k = (float)((long double)real(scale) * 0.64999998f * 0.75999999f);
    float w = 0.0f;
    stage(17, 2); stage(16, 2);
    for (uint32_t p = text; B(p) != 0; p += (int8_t)B(p) > 0 ? 1 : 2) {
        const uint32_t glyph = gc1(0x467664, 0x466ee0u, p);
        if (glyph != 0) w = (float)((long double)(I(glyph + 4) - 3) * k + w);
    }
    const uint32_t a[5] = { bits(real(x) - (long double)w * 0.5f), y, text, colour, bits((long double)k * 2.0242915f) };
    g_gate.callf(0x4676c5, 0x466d00u, 5, a);         /* its width in st0: dropped */
}
/* FUN_0040a750 */
int32_t text_revealed(uint32_t x, uint32_t y, uint32_t text, uint32_t colour, uint32_t scale, int32_t n)
{
    uint8_t b[256];
    uint32_t s = text, o = 0;
    int32_t k = 0;
    if (n == 0) return 0;
    if (B(s) != 0) for (;; k++) {
        const int shown = k < n;
        if (shown) b[o] = B(s);
        if ((int8_t)B(s) <= 0) {
            if (shown) { b[o + 1] = B(s + 1); o += 2; }
            s += 2;
        } else { s++; if (shown) o++; }
        if (B(s) == 0) break;
    }
    b[o] = 0;
    const uint32_t a[6] = { x, y, P(b), colour, scale, (uint32_t)n };
    g_gate.callf(0x40a7de, 0x4676e0u, 6, a);         /* the same */
    return k;
}
static void made_texture(uint32_t w, uint32_t h, uint32_t tex, uint32_t surface)
{
    void *d = DEV;
    if ((int32_t)COM_FN(fn8, d, 0x50)(d, w, h, 1, 1, W(0x9e6f67cu), 0, tex) < 0) return;   /* CreateTexture: a render target */
    void *t = (void *)(uintptr_t)W(tex);
    COM_FN(com_fn3, t, 0x3c)(t, 0, surface);         /* GetSurfaceLevel */
}
/* FUN_00464f40 */
void wide_texture(void) { if (W(0x9b277b4u) == 0 || W(0x9b277b8u) == 0) made_texture(1280, 256, 0x9e6e02cu, 0x9e6e014u); }
/* FUN_00464f90 */
void magic_circle_texture(void) { made_texture(128, 128, 0x9e6e030u, 0x9e6e018u); }

/* FUN_00405bc0 */
void quad_add_whole(float *to, const float *from, uint32_t tex, uint32_t colour)
{
    for (int i = 0; i != 4; i++) to[i] = (float)((long double)WIDTH * to[i] * 0.0015625f);
    const float tw = (float)I(tex + 4), th = (float)I(tex + 8), w = to[2], h = to[3];
    const int32_t x = ftol(to[0]), y = ftol(to[1]);
    to[0] = (float)((long double)I(0x9b27560u) + x);
    to[1] = (float)((long double)I(0x9b27564u) + (float)y);
    static const uint8_t corner[6] = { 3, 2, 1, 2, 0, 1 };   /* 1: right, 2: low */
    for (uint32_t i = 0; i != 6; i++) {
        const uint32_t p = FIRST + 32 * (VERTS + i);
        const int right = corner[i] & 1, low = (corner[i] & 2) != 0;
        F(p) = right ? (float)((long double)w + to[0]) : to[0];
        F(p + 4) = low ? (float)((long double)h + to[1]) : to[1];
        W(p + 0x10) = colour;
        F(p + 0x18) = (float)(((long double)from[right ? 2 : 0] + 0.5f) / tw);
        F(p + 0x1c) = (float)(((long double)from[low ? 3 : 1] + 0.5f) / th);
    }
    VERTS += 6;
}
