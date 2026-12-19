/* shops.c — src/shops.h */
#include "shops.h"
#include "com.h"
#include "gate.h"

#define I(a) (*(int32_t *)(uintptr_t)(a))
#define W(a) (*(uint32_t *)(uintptr_t)(a))
#define P(x) ((uint32_t)(uintptr_t)(x))
#define DEV ((void *)(uintptr_t)W(0x9e6f69cu))       /* IDirect3DDevice8 */
#define SLOT (0x9c3c368u + 17068u * W(0x9b272acu))
#define ONE 0x3f800000u

static uint32_t bits(long double v) { float f = (float)v; uint32_t u; __builtin_memcpy(&u, &f, 4); return u; }
static float real(uint32_t u) { float f; __builtin_memcpy(&f, &u, 4); return f; }
static void texture(uint32_t rec) { void *d = DEV; COM_FN(com_fn3, d, 0xf4)(d, 0, W(rec)); }
static void stage(uint32_t t, uint32_t v) { void *d = DEV; COM_FN(com_fn4, d, 0xfc)(d, 0, t, v); }
static void text(uint32_t site, uint32_t x, uint32_t y, uint32_t s, uint32_t colour, uint32_t scale)
{
    const uint32_t a[5] = { x, y, s, colour, scale };
    g_gate.callf(site, 0x466d00u, 5, a);             /* the width in st0: dropped */
}

/* FUN_0046b690 */
void window_frame(uint32_t x, uint32_t y, uint32_t w, uint32_t h)
{
    static const uint32_t site[9] = { 0x46b760, 0x46b7be, 0x46b81c, 0x46b87a, 0x46b8d6, 0x46b92c, 0x46b98a, 0x46b9e0, 0x46ba3c };
    static const uint8_t row[3] = { 0, 2, 1 };       /* the top, the bottom, then the middle */
    gc0(0x46b693, 0x47d2e0u);
    stage(17, 1); stage(16, 1);
    texture(0x9e56d60u);
    const float hw = (float)((long double)real(w) * 0.5f), hh = (float)((long double)real(h) * 0.5f);
    const float xs[3] = { (float)((long double)real(x) - 20.0f - hw), (float)((long double)real(x) - hw), (float)((long double)hw + real(x)) };
    const float ys[3] = { (float)((long double)real(y) - 20.0f - hh), (float)((long double)real(y) - hh), (float)((long double)hh + real(y)) };
    for (int i = 0; i != 9; i++) {
        const int c = i % 3, r = row[i / 3];
        float to[4] = { xs[c], ys[r], c == 1 ? real(w) : 20.0f, r == 1 ? real(h) : 20.0f };
        float from[4] = { (float)(20 * c), (float)(20 * r), (float)(20 * c + 20), (float)(20 * r + 20) };
        gc4(site[i], 0x405980u, P(to), P(from), 0x9e56d60u, ~0u);
    }
    gc0(0x46ba41, 0x405e00u);
    gc0(0x46ba46, 0x47d2e0u);
}
/* FUN_00430af0 */
void exchange_draw(void)
{
#define OFFER(i) (0x50fd80u + 52u * (i))             /* item, then six (item or -1, count) */
    const uint32_t have = SLOT + 0x3e58;
    char b[256];
    gc0(0x430b18, 0x47d2e0u);
    gc4(0x430b31, 0x46b690u, bits(320.0f), bits(192.0f), bits(520.0f), bits(260.0f));
    gc4(0x430b4a, 0x46b690u, bits(320.0f), bits(400.0f), bits(540.0f), bits(80.0f));
    for (int32_t i = 0; i != 4; i++) {
        const uint32_t p = OFFER(W(0x9ab1f44u) + (uint32_t)i), colour = i == I(0x9ab1f40u) ? 0xffffff37u : ~0u;
        const float y = (float)(68 * i - 8);
        texture(0x9e567d8u);
        const int32_t icon = I(p);
        const long double u = (long double)(icon % 8) * 32.0f, v = (long double)(icon / 8) * 32.0f;
        const float v0 = (float)v;
        float from[4] = { (float)u, v0, (float)(u + 32.0f), (float)((long double)v0 + 32.0f) };
        float to[4] = { 64.0f, (float)((long double)y + 62.0f), 32.0f, 32.0f };
        gc4(0x430c3c, 0x405980u, P(to), P(from), 0x9e567d8u, ~0u);
        gc0(0x430c44, 0x405e00u);
        text(0x430c75, bits(96.0f), bits((long double)y + 64.0f), 0x9e8bc84u + 596u * W(p), colour, ONE);
        for (int32_t j = 0; j != 6; j++) {
            const uint32_t q = p + 4 + 8 * (uint32_t)j, item = W(q);
            if (item == ~0u) continue;
            const uint32_t a[5] = { P(b), 0x510904u, 0x5109dcu + 820u * item, W(q + 4), W(have + 4 * item) };   /* "%sx%d(%d)" */
            gcn(0x430cb6, 0x4c238fu, 5, a);
            text(0x430d2f, bits((long double)(j % 3) * 180.0f + 64.0f), bits((long double)(18 * (j / 3)) + y + 92.0f), P(b),
                 I(q + 4) > I(have + 4 * item) ? 0xff9b9b9bu : ~0u, bits(0.7f));   /* too few: grey */
        }
    }
    const uint32_t chosen = W(OFFER(W(0x9ab1f40u) + W(0x9ab1f44u)));
    text(0x430da0, bits(48.0f), bits(364.0f), 0x9e8bcc4u + 596u * chosen, ~0u, ONE);
    text(0x430dcb, bits(48.0f), bits(404.0f), 0x9e8bdc4u + 596u * W(OFFER(W(0x9ab1f40u) + W(0x9ab1f44u))), ~0u, ONE);
    gc0(0x430dd5, 0x4307f0u);
}
static void picture(uint32_t add, uint32_t flush, uint32_t tex, float x, float y, float w, float h)
{
    float from[4] = { 0.0f, 0.0f, w, h }, to[4] = { x, y, w, h };
    texture(tex);
    gc4(add, 0x405980u, P(to), P(from), tex, ~0u);
    gc0(flush, 0x405e00u);
}
/* FUN_00430e30 */
void map_teller_draw(void)
{
    const uint32_t x = bits(48.0f), y1 = bits(380.0f), y2 = bits(420.0f), step = W(0x9ab1f14u);
    char b[256];
    gc0(0x430e36, 0x47d2e0u);
    picture(0x430ea3, 0x430eab, 0x9e56978u, 0.0f, 0.0f, 640.0f, 480.0f);
    picture(0x430f18, 0x430f20, 0x9e56998u, 0.0f, 288.0f, 640.0f, 192.0f);
    if (step == 0) {
        text(0x430f44, x, y1, 0x510990u, ~0u, ONE);  /* "Welcome, children!" */
        text(0x430f61, x, y2, 0x510968u, ~0u, ONE);
    } else if (step == 2) text(0x430f8b, x, y1, 0x510944u, ~0u, ONE);
    else if (step == 3) {                            /* the hint: two lines of the table 0x510188 */
#define HINT (0x510188u + 8u * (uint32_t)*(const int8_t *)(uintptr_t)(0x510128u + 8u * W(0x9ab1f34u) + W(0x9ab1f20u)))
        gc3(0x430fc9, 0x4c238fu, P(b), 0x4df5c8u, W(HINT));
        text(0x430fe4, x, y1, P(b), ~0u, ONE);
        gc3(0x431011, 0x4c238fu, P(b), 0x4df5c8u, W(HINT + 4));
        text(0x43102c, x, y2, P(b), ~0u, ONE);
    } else {
        gc3(0x431049, 0x4c238fu, P(b), 0x510920u, W(0x9ab1f3cu));   /* "You'll need to donate %d Max HP;" */
        text(0x431064, x, y1, P(b), ~0u, ONE);
        text(0x431081, x, y2, 0x510910u, ~0u, ONE);
    }
    gc1(0x431090, 0x478690u, bits(0.7f));
    picture(0x431100, 0x431105, 0x9e56988u, 320.0f, 0.0f, 512.0f, 512.0f);
    gc0(0x43110a, 0x479a40u);
    gc0(0x43110f, 0x4307f0u);
}
