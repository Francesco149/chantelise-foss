/* eventdraw.c — src/eventdraw.h. Names: leads. */
#include "eventdraw.h"
#include "com.h"
#include "crt.h"
#include "fielddraw.h"
#include "gate.h"
#include "x87.h"

#define I(a) (*(int32_t *)(uintptr_t)(a))
#define W(a) (*(uint32_t *)(uintptr_t)(a))
#define F(a) (*(float *)(uintptr_t)(a))
#define B(a) (*(uint8_t *)(uintptr_t)(a))
#define P(x) ((uint32_t)(uintptr_t)(x))
#define DEV ((void *)(uintptr_t)W(0x9e6f69cu))       /* IDirect3DDevice8 */
#define PLAIN 0x9e0d828u                             /* texture records */
#define BUBBLE 0x9dc5e10u
#define BACKDROP (0x9dc3e30u + 16 * W(0x9e0c324u))
#define BUBBLE_Y I(0x52a1e8u)
#define LINE I(0x9e0bfd8u)                           /* the first line shown, -1: no bubble */
#define LINES I(0x9e0c170u)
#define WORDS(i) (0x9dcd238u + 256u * (uint32_t)(LINE + (i)))
#define BACK I(0x9e0c16cu)                           /* >= 0: the message log is browsed, that many back: grey words, its own name plate */
#define SHAKE 0x9e0bb5cu
#define ONE 0x3f800000u

static uint32_t bits(long double v) { float f = (float)v; uint32_t u; __builtin_memcpy(&u, &f, 4); return u; }
static int32_t ftol(long double v) { return (int32_t)(int64_t)v; }
static int32_t byte_of(int32_t n) { return n > 255 ? 255 : n < 0 ? 0 : n; }
static int32_t jolt(void) { return (crt_rand() & 31) - 16; }
static void texture(uint32_t rec) { void *d = DEV; COM_FN(com_fn3, d, 0xf4)(d, 0, W(rec)); }
static void state(uint32_t s, uint32_t v) { void *d = DEV; COM_FN(com_fn3, d, 0xc8)(d, s, v); }
static void stage(uint32_t t, uint32_t v) { void *d = DEV; COM_FN(com_fn4, d, 0xfc)(d, 0, t, v); }
static void transform(uint32_t which, uint32_t m) { void *d = DEV; COM_FN(com_fn3, d, 0x94)(d, which, m); }

typedef struct box { float x, y, w, h; } box;
static void put(uint32_t site, uint32_t how, box to, box from, uint32_t tex, uint32_t colour) { gc4(site, how, P(&to), P(&from), tex, colour); }
static void quad(uint32_t site, box to, box from, uint32_t tex, uint32_t colour) { put(site, 0x405980u, to, from, tex, colour); }
static void part(uint32_t site, box to, box from) { put(site, 0x405bc0u, to, from, BUBBLE, ~0u); }
static void flush(uint32_t site) { gc0(site, 0x405e00u); }
static const box k_screen = { 0.0f, 0.0f, 640.0f, 480.0f }, k_dot = { 1.0f, 1.0f, 7.0f, 7.0f };

static void stage_set(void)
{
    const float up[3] = { 0.0f, 1.0f, 0.0f };
    void *d;
    gc0(0x45b278, 0x406150u);
    state(22, 3);
    stage(17, 2); stage(16, 2);
    d = DEV; COM_FN(com_fn2, d, 0x130)(d, 0x152);
    d = DEV; COM_FN(com_fn3, d, 0xb8)(d, 0, 0);
    state(137, 0); state(28, 0); state(7, 0); state(14, 0);
    stage(1, 4);
    for (uint32_t i = 0; i != 12; i += 4) W(0x9e6dd08u + i) = 0;      /* from 5000 away at the middle */
    W(0x9e6dcfcu) = 0; W(0x9e6dd00u) = 0; F(0x9e6dd04u) = 5000.0f;
    const uint32_t a[5] = { 0x9e6dcbcu, 0x3f490fdbu, 0x3faaaaabu, ONE, 0x47667800u };
    gcn(0x45b375, 0x481733u, 5, a);
    gc4(0x45b39e, 0x4815ebu, 0x9e6dc7cu, 0x9e6dcfcu, 0x9e6dd08u, P(up));
    transform(3, 0x9e6dcbcu); transform(2, 0x9e6dc7cu);
}
static void model_behind(void)
{
    float at[16], flip[16];
    if (I(0x9e0bb38u) == 0 || I(0x9dc5f60u) == 0) return;
    gc4(0x45b3e5, 0x481043u, P(at), 0, 0, 0);
    gc4(0x45b401, 0x480fb3u, P(flip), 0xbf800000u, ONE, ONE);
    gc3(0x45b418, 0x4806e0u, P(at), P(flip), P(at));
    transform(256, P(at));
    mesh_draw(0x9dc5f60u);
}
static void backdrop(void)
{
    if (I(0x9e0bb2cu) <= 0) return;
    texture(BACKDROP);
    if (I(0x9e0c318u) == 0 && I(0x9e0c328u) == 0) quad(0x45b4de, k_screen, k_screen, BACKDROP, ~0u);
    else {                                           /* a wide one that scrolls round */
        static const uint32_t k_site[3] = { 0x45b580, 0x45b601, 0x45b682 };
        static const int32_t k_at[3] = { 0, 1024, -1024 };
        const float y = (float)(I(0x9e0c32cu) != 0 ? jolt() : 0);
        for (int i = 0; i != 3; i++)
            quad(k_site[i], (box){ (float)(I(0x9e0c318u) / 1000 + k_at[i]), y, 1024.0f, 480.0f }, (box){ 0.0f, 0.0f, 1024.0f, 480.0f }, BACKDROP, ~0u);
    }
    flush(0x45b68a);
    if (I(0x9e0bb30u) == 0) return;                  /* it glows */
    I(0x9e0bb58u)++;
    const int32_t a = byte_of(ftol((x87_fsin((long double)I(0x9e0bb58u) * F(0x52a188u)) + 1.0f) * F(0x52a18cu)));
    texture(PLAIN);
    quad(0x45b746, k_screen, k_dot, PLAIN, (uint32_t)a << 24 | 0xffffffu);
    flush(0x45b74e);
}
static void portrait(uint32_t p)
{
    const uint32_t k = W(p), rec = 0x9dc1038u + 16 * k;
    const float w = (float)I(0x9e0ba38u + 8 * k), h = (float)I(0x9e0ba3cu + 8 * k);
    texture(rec);
    const uint32_t r = (uint32_t)ftol(F(p + 4)), g = (uint32_t)ftol(F(p + 8)), b = (uint32_t)ftol(F(p + 12)), a = (uint32_t)ftol(F(p + 16));
    if (I(p + 0x34) >= 2) { state(20, 2); state(19, 5); } else { state(19, 5); state(20, 6); }
    stage(1, (B(p + 0x34) & 1) != 0 ? 7 : 4);
    int32_t y = ftol(F(p - 0x30));
    if (I(0x9e0c330u) != 0) y += jolt();
    const box to = { F(p - 0x34), (float)y, (float)((long double)w + 0.5f), (float)((long double)h + 0.5f) }, from = { 0.0f, 0.0f, w, h };
    const uint32_t colour = ((a << 8 | r) << 8 | g) << 8 | b;
    if (I(p - 8) == 1) put(0x45b8d2, 0x4058d0u, to, from, rec, colour);   /* mirrored */
    else quad(0x45b8fc, to, from, rec, colour);
    flush(0x45b904);
}

/* the bubble: its body, the tail under whoever speaks (drawn between two halves of the upper edge), the name plate */
static void bubble(void)
{
    const uint32_t who = 112u * W(0x9e0c338u);
    const int wide = (float)I(0x52bda0u) == 1024.0f; /* at 1024 pixels across: half a pixel less all round */
    if (wide) F(SHAKE) = -0.2f;
    long double v = (long double)(I(0x9e0ba38u + 8 * W(0x9e0bba8u + who)) / 2) + F(0x9e0bb74u + who) - 32.0f;
    if (I(0x9e0bba0u + who) == 0) v += F(0x9e0bb8cu + who); else v -= F(0x9e0bb8cu + who);
    const float x = (float)(v - ftol(v) % 5);
    part(0x45baab, (box){ 0.0f, (float)(BUBBLE_Y + 16), 640.0f, 128.0f }, (box){ 0.0f, 184.0f, 640.0f, 312.0f });
    const float edge = wide ? (float)((long double)(BUBBLE_Y - 8) + F(SHAKE)) : (float)(BUBBLE_Y - 8);
    if (wide) part(0x45bb3a, (box){ (float)((long double)F(0x9e0bb60u) + x), (float)((long double)(BUBBLE_Y - 44) + F(SHAKE) - 0.5f), 61.5f, 60.5f }, (box){ 1.0f, 356.0f, 63.0f, 416.0f });
    else part(0x45bc49, (box){ x, (float)(BUBBLE_Y - 44), 60.0f, 60.0f }, (box){ 2.0f, 356.0f, 62.0f, 416.0f });
    part(wide ? 0x45bba0 : 0x45bca9, (box){ 0.0f, edge, x, 24.0f }, (box){ 0.0f, 160.0f, x, 184.0f });
    const long double right = (long double)x + (wide ? 62.0f : 60.0f);
    part(0x45bd14, (box){ (float)right, edge, (float)(640.0f - right), 24.0f }, (box){ (float)right, 160.0f, 640.0f, 184.0f });
    flush(0x45bd1c);
    stage(17, 2); stage(16, 2);
    const int32_t n = BACK >= 0 ? 7 : I(0x9e0bb44u);
    if (n < 8) quad(0x45be27, (box){ 0.0f, (float)(BUBBLE_Y - 8), 128.0f, 32.0f }, (box){ 640.0f, (float)(64 * n), 896.0f, (float)(64 * (n + 1)) }, BUBBLE, ~0u);
}
static void words(void)
{
    const float top = (float)((long double)BUBBLE_Y + 16.0f);
    if ((B(0x9b277b0u) & 2) != 0) {                  /* the system's font: whole lines */
        for (int32_t i = 0; i != LINES; i++) {
            const uint32_t a[7] = { 0x42000000u, bits((long double)(30 * i) + top + 8.0f), WORDS(i), 255, 255, BACK < 0 ? 255 : 0, 0 };
            gcn(0x45beba, 0x4060d0u, 7, a);
            I(0x9dc3e18u + 4 * (uint32_t)i) = 0;
        }
        I(0x9e0bb3cu) = I(0x9e0c30cu) == 1 ? 1 : 2048;
        I(0x9e0c30cu) = 0;
        return;
    }
    if (I(0x9e0c30cu) == 1) I(0x9e0bb3cu) = 1;
    float left = (float)((long double)(int32_t)(W(0x52a190u) * W(0x9e0bb3cu)) * 0.03125f);   /* letters shown so far */
    I(0x9e0c30cu) = 0;
    for (int32_t i = 0; i != LINES; i++) {
        const uint32_t a[6] = { 0x42000000u, bits((long double)(30 * i) + top + 8.0f), WORDS(i), BACK < 0 ? ~0u : 0xffffff00u, ONE, (uint32_t)ftol(left) };
        const int32_t n = (int32_t)gcn(0x45bfa1, 0x40a750u, 6, a);
        I(0x9dc3e18u + 4 * (uint32_t)i) = 0;
        left = (float)((long double)left - n);
        if (!(left > 0.0f)) break;
    }
}
static void faded(void)
{
    const int32_t kind = I(0x9e0c33cu);
    if (kind == 0) return;
    int32_t a = I(0x9e0bb68u) * 255 / I(0x9e0c344u);
    if (kind != 1 && kind != 3) a = 255 - a;
    a = byte_of(a);
    texture(PLAIN);
    quad(0x45c0fd, k_screen, k_dot, PLAIN, (((uint32_t)(B(0x9e0c343u) * a / 255) << 8 | B(0x9e0c342u)) << 8 | B(0x9e0c341u)) << 8 | B(0x9e0c340u));
    flush(0x45c105);
}

/* FUN_0045b270 */
void event_draw(void)
{
    stage_set();
    model_behind();
    gc0(0x45b442, 0x47d2e0u);
    backdrop();
    for (uint32_t p = 0x9e0bba8u; p != 0x9e0c008u; p += 112) if (I(p - 12) != 0) portrait(p);
    texture(BUBBLE);
    if (I(0x52a1e4u) >= 0) quad(0x45b998, (box){ 0.0f, (float)(4 * (120 - I(0x52a1e4u))), 640.0f, 160.0f }, (box){ 0.0f, 0.0f, 640.0f, 160.0f }, BUBBLE, ~0u);
    texture(BUBBLE);
    if (LINE >= 0) bubble();
    flush(0x45be2f);
    if (LINE >= 0) words();
    faded();
}
