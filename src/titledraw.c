/* titledraw.c — src/titledraw.h. Names: leads. */
#include "titledraw.h"
#include "com.h"
#include "gate.h"
#include "x87.h"
#include <stdint.h>

#define I(a) (*(int32_t *)(uintptr_t)(a))
#define W(a) (*(uint32_t *)(uintptr_t)(a))
#define F(a) (*(float *)(uintptr_t)(a))
#define B(a) (*(uint8_t *)(uintptr_t)(a))
#define P(x) ((uint32_t)(uintptr_t)(x))
#define DEV ((void *)(uintptr_t)W(0x9e6f69cu))       /* IDirect3DDevice8 */
#define WINFONT (B(0x9b277b0u) & 1)                  /* fontmode2: all text in a Windows font */
#define SLID I(0x9e9f204u)                           /* 0 .. 10: a page comes in from the right */
#define PAGE I(0x9e9f208u)                           /* 0, 1 the slots; 2, 3 the options; 4 the jukebox; 5 the event player */
#define ROW I(0x9e9f210u)
#define SCROLL W(0x9e9f214u)
#define SOLID 0xff000000u
#define ONE 0x3f800000u
typedef uint32_t (COM_STDCALL *fn7)(void *, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t);

static uint32_t bits(long double v) { float f = (float)v; uint32_t u; __builtin_memcpy(&u, &f, 4); return u; }
static int32_t ftol(long double v) { return (int32_t)(int64_t)v; }
static void texture(uint32_t rec) { void *d = DEV; COM_FN(com_fn3, d, 0xf4)(d, 0, W(rec)); }
static void state(uint32_t s, uint32_t v) { void *d = DEV; COM_FN(com_fn3, d, 0xc8)(d, s, v); }
static void stage(uint32_t t, uint32_t v) { void *d = DEV; COM_FN(com_fn4, d, 0xfc)(d, 0, t, v); }
static void text(uint32_t site, uint32_t x, long double y, uint32_t s, uint32_t colour, uint32_t scale)
{
    const uint32_t a[5] = { x, bits(y), s, colour, scale };
    g_gate.callf(site, 0x466d00u, 5, a);             /* the width in st0: dropped */
}
static void quad(uint32_t site, uint32_t tex, float x, float y, float w, float h, float u, float v, uint32_t colour)
{
    float to[4] = { x, y, w, h }, from[4] = { 0.0f, 0.0f, u, v };
    gc4(site, 0x405980u, P(to), P(from), tex, colour);
}
static long double out(void) { return (long double)(10 - SLID) * 48.0f; }

/* the chosen row loses its blue */
static void options(uint32_t chosen, uint32_t other)
{
    const uint32_t x = bits(out() + 184.0f);
    float left; __builtin_memcpy(&left, &x, 4);
    char b[256];
    for (int32_t i = 0; i != 5; i++) text(0x47d766, x, (long double)(32 * i) + 278.0f, W(0x531cc0u + 4 * (uint32_t)i), i == ROW ? chosen : other, ONE);
    const uint32_t at = bits((long double)left + 240.0f);
    gc3(0x47d7ad, 0x4c238fu, P(b), 0x4df5c4u, W(0x9c5a94cu)); text(0x47d7d5, at, 278.0f, P(b), ROW == 0 ? chosen : other, ONE);
    gc3(0x47d806, 0x4c238fu, P(b), 0x4df5c4u, W(0x9c5a948u)); text(0x47d81c, at, 310.0f, P(b), ROW == 1 ? chosen : other, ONE);
    gc3(0x47d84d, 0x4c238fu, P(b), 0x4df5c4u, W(0x9c5a950u)); text(0x47d863, at, 342.0f, P(b), ROW == 2 ? chosen : other, ONE);
    gc3(0x47d89b, 0x4c238fu, P(b), 0x4df5c8u, W(0x531cd4u + 4 * W(0x9c5a958u))); text(0x47d8b1, at, 374.0f, P(b), ROW == 3 ? chosen : other, ONE);
    gc3(0x47d8e6, 0x4c238fu, P(b), 0x4df5c8u, W(0x531ce0u + 4 * W(0x9c5a954u))); text(0x47d8fc, at, 406.0f, P(b), ROW == 4 ? chosen : other, ONE);
}
/* five numbered names of a longer list */
static void names(uint32_t print, uint32_t draw, uint32_t list, long double x, uint32_t scale, uint32_t chosen, uint32_t other)
{
    const uint32_t left = bits(x);
    char b[256];
    for (int32_t i = 0; i != 5; i++) {
        const uint32_t n = SCROLL + (uint32_t)i;
        gc4(print, 0x4c238fu, P(b), 0x532650u, n + 1, W(list + 4 * n));
        text(draw, left, (long double)(32 * i) + 278.0f, P(b), i == ROW ? chosen : other, scale);
    }
}
static void slots(uint32_t chosen, uint32_t other)
{
    static const uint32_t digit[3] = { 0x531f24u, 0x531f20u, 0x531f1cu };
    char b[256];
    for (int32_t i = 0; i != 3; i++) {
        const int32_t t = I(0x9c4e148u + 17068u * (uint32_t)i);   /* its play time, 60 a second */
        if (t == 0) gc3(0x47db23, 0x4c238fu, P(b), 0x532630u, W(0x531e58u + 4 * (uint32_t)i));
        else {
            const uint32_t a[6] = { P(b), 0x532610u, digit[i], (uint32_t)(t / 216000 % 60), (uint32_t)(t / 3600 % 60), (uint32_t)(t / 60 % 60) };
            gcn(0x47dba9, 0x4c238fu, 6, a);
        }
        text(0x47dc0b, bits((long double)(48 * (10 - SLID)) + 184.0f), (long double)(58 * i) + 278.0f, P(b), i == ROW ? chosen : other, ONE);
    }
}
static void menu(void)
{
    for (int32_t i = 0; i != I(0x9e9f1f4u); i++) {
        uint32_t colour;
        if (i == I(0x9e9f218u)) colour = WINFONT ? 0xffffff37u : 0xff9b9b00u;
        else {
            const int32_t a = 255 - 26 * I(0x9e9f21cu);   /* the others fade once one is taken */
            colour = (uint32_t)(a < 0 ? 0 : a) << 24 | (WINFONT ? 0xffffffu : 0x7f7f7fu);
        }
        const long double x = 320.0f - (long double)SLID * 48.0f;
        if (!(x > -160.0f)) continue;
        gc5(0x47dcf5, 0x467550u, bits(x), bits((long double)(i * I(0x5319b4u)) + F(0x9e9f1d4u) + 256.0f), W(0x531e64u + 4 * W(0x9e9f1d8u + 4 * (uint32_t)i)), colour, ONE);
    }
}
static void question(void)
{
    const long double open = (long double)I(0x9e9f220u) * 0.125f;
    const float k = (float)open;
    const uint32_t colour = (uint32_t)ftol(open * 255.0f) << 24 | 0xffffffu;
    texture(0x9e56968u);
    quad(0x47ddde, 0x9e56968u, (float)(320.0f - (long double)k * 256.0f), (float)(224.0f - (long double)k * 64.0f), (float)((long double)k * 512.0f), (float)((long double)k * 128.0f), 512.0f, 128.0f, ~0u);
    gc0(0x47dde6, 0x405e00u);
    if (I(0x9e9f218u) == 1) {
        gc5(0x47de12, 0x467550u, bits(320.0f), bits(192.0f), 0x5325f0u, colour, ONE);   /* "Deleting Game. Are you sure?" */
        text(0x47de68, bits(136.0f), 232.0f, 0x52cae4u, colour, ONE);
    } else {
        text(0x47de4c, bits(232.0f), 192.0f, 0x5325e4u, colour, ONE);
        text(0x47de68, bits(232.0f), 232.0f, 0x5325d8u, colour, ONE);
    }
    gc0(0x47de72, 0x405e00u);
}

/* FUN_0047d3e0 */
void title_screen_draw(void)
{
    gc0(0x47d3ea, 0x406230u);
    void *d = DEV;
    COM_FN(fn7, d, 0x90)(d, 0, 0, 1, SOLID, ONE, 0);   /* Clear: the target only */
    gc0(0x47d40e, 0x47d2e0u);
    texture(0x9e56938u);
    quad(0x47d46a, 0x9e56938u, 0.0f, 0.0f, 640.0f, 480.0f, 640.0f, 480.0f, ~0u);
    gc0(0x47d472, 0x405e00u);
    texture(0x9e56948u);
    if (SLID > 0 && PAGE < 2) quad(0x47d4ff, 0x9e56948u, (float)(out() + 160.0f), 256.0f, 320.0f, 192.0f, 320.0f, 192.0f, ~0u);
    gc0(0x47d507, 0x405e00u);
    state(19, 2); state(20, 2);                      /* both ONE: added to the picture */
    const uint32_t glow = (uint32_t)ftol((x87_fsin((long double)I(0x9e9f20cu) * 0.05f) + 1.0f) * 32.0f);
    texture(0x9e56958u);
    quad(0x47d5c8, 0x9e56958u, 16.0f, 4.0f, 640.0f, 256.0f, 640.0f, 256.0f, (((glow | 0xffffff00u) << 8 | glow) << 8) | glow);
    gc0(0x47d5d0, 0x405e00u);
    if (SLID > 0 && PAGE >= 2) gc4(0x47d63c, 0x46b690u, bits(out() + 320.0f), bits(352.0f), bits(PAGE == 5 ? 460.0f : 350.0f), bits(160.0f));
    state(20, 6); state(19, 5);
    stage(17, 2); stage(16, 2); stage(1, 8); stage(1, 5);
    const uint32_t g = WINFONT ? 254 : 127, chosen = SOLID | g << 16 | g << 8, other = chosen | g;
    if (SLID > 0) {
        if (PAGE >= 2 && PAGE <= 3) options(chosen, other);
        if (PAGE == 4) names(0x47d9a8, 0x47d9ce, 0x531ce8u, out() + 184.0f, ONE, chosen, other);
        if (PAGE == 5) names(0x47da83, 0x47daa9, 0x531d54u, out() + 184.0f - 50.0f, 0x3f4ccccdu, chosen, other);
        if (PAGE < 2) slots(chosen, other);
    }
    menu();
    stage(1, 4);
    if (I(0x9e9f220u) > 0) question();
    gc0(0x47de77, 0x4307f0u);
    gc0(0x47de7c, 0x405e00u);
}
