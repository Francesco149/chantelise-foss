/* smallbits.c — src/smallbits.h. Names: leads. */
#include "smallbits.h"
#include "com.h"
#include "gate.h"
#include "x87.h"

#define I(a) (*(int32_t *)(uintptr_t)(a))
#define W(a) (*(uint32_t *)(uintptr_t)(a))
#define F(a) (*(float *)(uintptr_t)(a))
#define B(a) (*(uint8_t *)(uintptr_t)(a))
#define P(x) ((uint32_t)(uintptr_t)(x))
#define DEV ((void *)(uintptr_t)W(0x9e6f69cu))       /* IDirect3DDevice8 */
#define SLOT (0x9c3c368u + 17068u * W(0x9b272acu))
#define WIDTH I(0x52bda0u)
#define HEIGHT I(0x52bda4u)
#define VERTS I(0x57c98cu)                           /* vertices waiting at 0x539d88 */
#define TARGET 0x9e6f6c0u                            /* the back buffer, kept while a texture is the target */
#define DEPTH 0x9e6f6c4u
#define FONT_H I(0x4df2a8u)
#define FONT_W I(0x4df2acu)
#define ONE 0x3f800000u
typedef uint32_t (COM_STDCALL *fn7)(void *, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t);
typedef uint32_t (COM_STDCALL *fn8)(void *, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t);

static uint32_t bits(long double v) { float f = (float)v; uint32_t u; __builtin_memcpy(&u, &f, 4); return u; }
static int32_t ftol(long double v) { return (int32_t)(int64_t)v; }
static float real(uint32_t u) { float f; __builtin_memcpy(&f, &u, 4); return f; }
static void texture(uint32_t t) { void *d = DEV; COM_FN(com_fn3, d, 0xf4)(d, 0, t); }
static void state(uint32_t s, uint32_t v) { void *d = DEV; COM_FN(com_fn3, d, 0xc8)(d, s, v); }
static void stage(uint32_t t, uint32_t v) { void *d = DEV; COM_FN(com_fn4, d, 0xfc)(d, 0, t, v); }
static void drop(uint32_t at) { if (W(at) != 0) { com_release((void *)(uintptr_t)W(at)); W(at) = 0; } }

/* 0x466d00 / 0x4676e0 return the width in st0: callf pops it (the plain gate would leave it on the x87 stack) */
static void text_draw_at(uint32_t site, uint32_t x, uint32_t y, uint32_t text, uint32_t colour)
{
    const uint32_t a[5] = { x, y, text, colour, ONE };
    g_gate.callf(site, 0x466d00u, 5, a);
}

/* FUN_00405e00 */
void quad_flush(void)
{
    if (VERTS == 0) return;
    void *d = DEV;
    COM_FN(com_fn2, d, 0x130)(d, 0x1c4);             /* SetVertexShader: XYZRHW | DIFFUSE | SPECULAR (0) | TEX1 */
    d = DEV;
    COM_FN(com_fn5, d, 0x120)(d, 4, (uint32_t)(VERTS / 3), 0x539d88u, 32);   /* DrawPrimitiveUP: triangles */
    VERTS = 0;
}
/* FUN_004060d0 */
uint32_t text_at(uint32_t x, uint32_t y, uint32_t text, uint32_t r, uint32_t g, uint32_t b)
{
    const long double px = (long double)WIDTH * real(x) * 0.0015625f, py = (long double)HEIGHT * real(y) * 0.0020833334f;
    const uint32_t a[5] = { text, (uint32_t)ftol(px), (uint32_t)ftol(py), ((((r | 0xffffff00u) << 8) | g) << 8) | b, 0 };
    return g_gate.call(0x406124, 0x405fc0u, 0x539d68u, 5, a);
}
/* FUN_004063d0 */
void font_size(void)
{
    if (B(0x9b277b0u) & 1) {
        const long double h = (long double)(18 * WIDTH) * 0.0015625f;
        if ((long double)FONT_H == h && FONT_W == 100) return;
        FONT_H = ftol(h); FONT_W = 100;
        if (gc0(0x406422, 0x405e60u) != 0) FONT_H = ftol((long double)(18 * WIDTH) * 0.0015625f - 1.0f);
    } else if ((B(0x9b277b0u) & 2) && (FONT_H != 44 || FONT_W != 200)) {
        FONT_H = 44; FONT_W = 200;
        if (gc0(0x406480, 0x405e60u) != 0) FONT_H = 43;
    }
}
/* FUN_00406880 */
void target_back(void)
{
    void *d = DEV;
    COM_FN(com_fn3, d, 0x7c)(d, W(TARGET), W(DEPTH));   /* SetRenderTarget */
    drop(TARGET); drop(DEPTH);
}
/* FUN_004068d0 */
void target_take(void)
{
    char b[256];
    void *d = DEV;
    COM_FN(com_fn2, d, 0x80)(d, TARGET);             /* GetRenderTarget */
    d = DEV;
    COM_FN(com_fn2, d, 0x84)(d, DEPTH);              /* GetDepthStencilSurface */
    d = DEV;
    if ((int32_t)COM_FN(com_fn3, d, 0x7c)(d, W(0x9e6e018u), 0) >= 0) gc3(0x406936, 0x4c238fu, P(b), 0x4df390u, 0);
    else gc3(0x406920, 0x4c238fu, P(b), 0x4df3a0u, 0);
    gc3(0x406944, 0x457d20u, 10, 30, P(b));
    d = DEV;
    COM_FN(fn7, d, 0x90)(d, 0, 0, 1, 0xff000000u, ONE, 0);   /* Clear: the target only */
    d = DEV;
    COM_FN(com_fn3, d, 0x94)(d, 3, 0x9e6dcbcu);      /* SetTransform: the projection */
}
/* FUN_0042a1d0 */
uint32_t pair_listed(uint32_t a, uint32_t b)
{
    for (uint32_t p = 0x5dbc24u; p != 0x5ddc24u; p += 8) {
        if (W(p) == a && W(p + 4) == b) return 1;
        if (W(p) == ~0u) return 0;
    }
    return 0;
}
/* FUN_004307f0 */
void arrow_draw(void)
{
    long double s = x87_fsin((long double)I(0x9b273acu) * 0.1f) * 8.0f;
    if (s < 0.0f) s = -s;
    const float up = (float)s;
    texture(W(0x9e56678u));
    float to[4] = { (float)((long double)F(0x9ab1f0cu) - up), (float)((long double)F(0x9ab1f10u) - 20.0f), 40.0f, 40.0f };
    float from[4] = { 192.0f, 0.0f, 232.0f, 40.0f };
    gc4(0x430890, 0x405980u, P(to), P(from), 0x9e56678u, ~0u);
    gc0(0x430895, 0x405e00u);
}
/* FUN_00430df0 */
void priest_setup(void)
{
    gc1(0x430df2, 0x476da0u, 1);
    gc0(0x430dfa, 0x4798d0u);
    W(0x9ab1f38u) = ~0u; W(0x9ab1f30u) = 0; W(0x9ab1f14u) = 0; W(0x9ab1f3cu) = 0;
}
/* FUN_004467c0 */
void coins_drop(uint32_t a, uint32_t b, uint32_t c, uint32_t d, int32_t n)
{
    const int32_t tens = n / 10;
    int32_t low = tens % 10, five = 0;
    if (low >= 5) { low -= 5; five = 1; }
    const uint32_t x[7] = { a, b, c, d, 6, (uint32_t)low, ONE }, y[7] = { a, b, c, d, 5, (uint32_t)five, ONE };
    const uint32_t z[7] = { a, b, c, d, 4, (uint32_t)(tens / 10 % 10), ONE };
    gcn(0x44683b, 0x446880u, 7, x); gcn(0x446850, 0x446880u, 7, y); gcn(0x446865, 0x446880u, 7, z);
}
/* FUN_004469b0 */
void popup_add(uint32_t a, uint32_t b, uint32_t c, uint32_t d, uint32_t kind)
{
    for (uint32_t p = 0x9c3be38u; p != 0x9c3c1b8u; p += 28) {
        if (W(p + 12) != 0) continue;
        W(p) = a; W(p + 8) = c; W(p + 4) = b;
        W(p + 12) = kind == 5 ? 90 : 60;             /* ticks left, and how many it began with */
        W(p + 16) = W(p + 12); W(p + 24) = kind; W(p + 20) = d;
        return;
    }
}
/* FUN_004473a0 */
void partner_hit(uint32_t actor)
{
    const uint32_t p = 0x57fd30u + 2848u * W(0x9dbe618u), kind = W(actor + 0x420);
    if (kind == 4) return;
    gc2(0x4473d5, 0x41bae0u, p, kind == 5 ? 4 : 5);
    W(p + 0xa18) = 9; W(p + 0xa1c) = 0;
    W(actor + 0xa1c) = 1;
}
/* FUN_0044b770 */
uint32_t drops_allowed(void)
{
    const uint32_t map = W(0x9b272dcu);
    const int32_t step = I(0x9b272a8u);
    if (map == 0 || W(0x9c5b01cu + 6968u * map) == 42) return 0;
    return step == -1 || step == 2 || (step == 1 && I(0x9dbe650u) >= 46);
}
/* FUN_0045e190 */
void table_9e0cf38_clear(void) { for (uint32_t i = 0; i != 160; i++) W(0x9e0cf38u + 4 * i) = 0; }
/* FUN_00459960 */
void pause_wash(void)
{
    gc0(0x459963, 0x459a90u);
    if (I(0x9dc1010u) <= 0) return;
    gc0(0x459975, 0x47d2e0u);
    void *d = DEV;
    COM_FN(com_fn2, d, 0x84)(d, DEPTH);              /* GetDepthStencilSurface */
    d = DEV;
    COM_FN(com_fn3, d, 0x7c)(d, W(TARGET), W(DEPTH));
    drop(TARGET); drop(DEPTH);
    texture(W(0x9e6e028u + 4 * W(0x9dc1030u)));
    const uint32_t a = 255u - (uint32_t)ftol(x87_fsin((long double)I(0x9dc1010u) * 3.1415927f / I(0x52a14cu)) * 200.0f);
    W(0x9dc1034u) = a;
    float from[4] = { 0.0f, 0.0f, 640.0f, 480.0f }, to[4] = { 0.0f, 0.0f, 640.0f, 480.0f };
    gc4(0x459a7b, 0x405980u, P(to), P(from), 0x9e55a28u, (a << 24) | 0xffffffu);
    gc0(0x459a83, 0x405e00u);
}
/* FUN_00464ec0 */
uint32_t screen_textures(void)
{
    if (W(0x9b277b4u) == 0 || W(0x9b277b8u) == 0) {  /* retail: a loop of one */
        void *d = DEV;
        if ((int32_t)COM_FN(fn8, d, 0x50)(d, W(0x52bda0u), W(0x52bda4u), 1, 1, W(0x9e6f67cu), 0, 0x9e6e028u) >= 0) {   /* CreateTexture */
            void *t = (void *)(uintptr_t)W(0x9e6e028u);
            COM_FN(com_fn3, t, 0x3c)(t, 0, 0x9e6e010u);   /* GetSurfaceLevel */
        }
    }
    gc0(0x464f20, 0x464f40u);
    gc0(0x464f25, 0x464f90u);
    return 1;
}
/* FUN_00477430 */
uint32_t worldmap_shuffle(void)
{
    uint32_t pick[4] = { 8, 15, 23, 31 };
    for (uint32_t i = 0; i != 72; i++) W(0x9e887fcu + 4 * i) = W(0x52db98u + 4 * (i % 24));
    for (uint32_t i = 0; i != 72; i++) {
        const uint32_t k = gc0(0x477461, 0x45d540u) % 62u, v = W(0x9e887fcu + 4 * i);
        W(0x9e887fcu + 4 * i) = W(0x9e887fcu + 4 * k);
        W(0x9e887fcu + 4 * k) = v;
    }
    for (uint32_t i = 0; i != 4; i++) {
        const uint32_t k = gc0(0x4774b6, 0x45d540u) & 3, v = pick[i];
        pick[i] = pick[k];
        pick[k] = v;
    }
    W(0x9e88820u) = pick[0]; W(0x9e88870u) = pick[1]; W(0x9e88898u) = pick[2];
    W(0x9e88848u) = 47; W(0x9e888c0u) = 47; W(0x9e888e8u) = 31;
    return 47;
}
/* FUN_00477510 */
uint32_t floor_next_map(void) { return gc1(0x47751d, 0x468770u, W(0x9e887fcu + 4 * W(0x9b272bcu))); }
/* FUN_00479060 */
void slot_336c_clear(void) { for (uint32_t i = 0; i != 8; i++) W(SLOT + 0x336c + 4 * i) = 0; }
/* FUN_00479a40 */
void ask_draw(void)
{
    if (I(0x9e8bb68u) <= 0) return;
    const long double open = (long double)I(0x9e8bb68u) * 0.125f;
    const float k = (float)open;
    const uint32_t colour = ((uint32_t)ftol(open * 255.0f) << 24) | 0xffffffu;
    texture(W(0x9e567e8u));
    float from[4] = { 0.0f, 0.0f, 512.0f, 128.0f };
    float to[4] = { (float)(320.0f - (long double)k * 256.0f), (float)(224.0f - (long double)k * 64.0f),
                    (float)((long double)k * 512.0f), (float)((long double)k * 128.0f) };
    gc4(0x479afa, 0x405980u, P(to), P(from), 0x9e567e8u, ~0u);
    gc0(0x479aff, 0x405e00u);
    gc5(0x479b22, 0x467550u, bits(320.0f), bits(192.0f), 0x9e8bb6cu, colour, ONE);
    text_draw_at(0x479b3c, bits(136.0f), bits(232.0f), 0x52cae4u, colour);
    gc0(0x479b46, 0x405e00u);
}
/* FUN_0047c640 */
uint32_t value_5319d4(uint32_t v) { W(0x5319d4u) = v; return v; }
/* FUN_0047d2e0 */
void draw_states(void)
{
    void *d = DEV;
    COM_FN(com_fn2, d, 0x130)(d, 0x142);             /* SetVertexShader: XYZ | DIFFUSE | TEX1 */
    state(28, 0); state(27, 1);                      /* fog off, alpha blending on */
    state(19, 5); state(20, 6); state(19, 5); state(20, 6);
    stage(4, 4); stage(1, 4);                        /* alpha, colour: modulate */
    if (WIDTH == 640) { stage(16, 1); stage(17, 1); }   /* the filters: point at the textures' own size, else linear */
    else { stage(17, 2); stage(16, 2); }
}
/* FUN_0047e040 */
void leave_menu_draw(void)
{
    gc0(0x47e045, 0x47d2e0u);
    texture(W(0x9e55a08u));
    float from[4] = { 0.0f, 0.0f, 512.0f, 128.0f }, to[4] = { 64.0f, 96.0f, 512.0f, 128.0f };
    gc4(0x47e0ab, 0x405980u, P(to), P(from), 0x9e55a08u, ~0u);
    gc0(0x47e0b3, 0x405e00u);
    for (int32_t i = 0; i != 3; i++)                 /* Return to Town, Load Game, Return to Title Screen */
        text_draw_at(0x47e0ef, bits(256.0f), bits((long double)(40 * i) + 256.0f), W(0x531e80u + 4 * (uint32_t)i),
            i == I(0x9e9f240u) ? 0xffffff37u : ~0u);
    gc0(0x47e110, 0x47d2e0u);
    gc0(0x47e115, 0x4307f0u);
}
