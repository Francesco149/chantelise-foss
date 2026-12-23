/* text.c — src/text.h. A glyph record: +0 width, +4 advance, +0xc its texture's number, +0x18 its age. */
#include "text.h"
#include "com.h"
#include "gate.h"

#define I(a) (*(int32_t *)(uintptr_t)(a))
#define W(a) (*(uint32_t *)(uintptr_t)(a))
#define B(a) (*(uint8_t *)(uintptr_t)(a))
#define P(x) ((uint32_t)(uintptr_t)(x))
#define DEV ((void *)(uintptr_t)W(0x9e6f69cu))       /* IDirect3DDevice8 */
#define WINFONT (B(0x9b277b0u) & 1)                  /* fontmode2: all text in a Windows font */
#define PAGE 0x9e0f188u                              /* the glyph textures' size record */

static float real(uint32_t u) { float f; __builtin_memcpy(&f, &u, 4); return f; }
static void stage(uint32_t t, uint32_t v) { void *d = DEV; COM_FN(com_fn4, d, 0xfc)(d, 0, t, v); }
static void texture(uint32_t t) { void *d = DEV; COM_FN(com_fn3, d, 0xf4)(d, 0, t); }
static int blank(uint32_t p) { return B(p) == ' ' || (B(p) == 0x81 && B(p + 1) == 0x40); }   /* 0x8140: the wide space */
static uint32_t next(uint32_t p) { return p + ((int8_t)B(p) > 0 ? 1 : 2); }
static float advance(uint32_t glyph, float k, float x) { return (float)((long double)(I(glyph + 4) - 3) * k + x); }
static void glyph_quad(uint32_t add, uint32_t flush, uint32_t glyph, float k, float x, uint32_t y, uint32_t colour)
{
    float from[4] = { 1.0f, 1.0f, 41.0f, 41.0f }, to[4] = { x, real(y), (float)((long double)I(glyph) * k), (float)((long double)k * 42.0f) };
    gc4(add, 0x405980u, P(to), P(from), PAGE, colour);
    gc0(flush, 0x405e00u);
}

/* FUN_00466d00 */
double text_draw(uint32_t x, uint32_t y, uint32_t text, uint32_t colour, uint32_t scale)
{
    if (WINFONT) {
        const uint32_t a[7] = { x, y, text, (colour >> 16) & 255, (colour >> 8) & 255, colour & 255, 0 };
        const int32_t w = (int32_t)gcn(0x466d64, 0x4060d0u, 7, a);
        return (double)((long double)w * 640.0f / I(0x52bda0u));
    }
    const float k = (float)((long double)real(scale) * 0.64999998f * 0.75999999f), from = real(x);
    float at = from;
    stage(17, 2); stage(16, 2);
    for (uint32_t p = text; B(p) != 0; p = next(p)) {
        if ((int8_t)B(p) >= 0 && B(p) < ' ') continue;
        const uint32_t g = gc1(0x466de4, 0x466ee0u, p);
        if (g == 0) continue;
        W(g + 0x18) = 0;
        if (!blank(p)) {
            texture(W(0x9e6d824u + 4 * W(g + 12)));
            glyph_quad(0x466e8d, 0x466e95, g, k, at, y, colour);
        }
        at = advance(g, k, at);
    }
    return (double)((long double)at - from);
}
/* FUN_004676e0 */
double text_shown(uint32_t x, uint32_t y, uint32_t text, uint32_t colour, uint32_t scale, int32_t left)
{
    const float k = (float)((long double)real(scale) * 0.85000002f * 0.64999998f), from = real(x);
    float at = from;
    stage(17, 2); stage(16, 2);
    for (uint32_t p = text; B(p) != 0; p = next(p), left--) {
        const uint32_t g = gc1(0x467760, 0x466ee0u, p);
        if (g == 0) continue;
        W(g + 0x18) = 0;
        if (!blank(p)) {
            texture(W(0x9e6d824u + 4 * W(g + 12)));
            long double t = (long double)left * 0.2f;    /* the last five letters fade in */
            if (t > 1.0f) t = 1.0f;
            const uint32_t alpha = (uint32_t)(int32_t)(int64_t)((long double)(int32_t)(colour >> 24) * t);
            glyph_quad(0x467857, 0x46785f, g, k, at, y, (alpha << 24) | (colour & 0xffffffu));
        }
        at = advance(g, k, at);
    }
    return (double)((long double)at - from);
}
