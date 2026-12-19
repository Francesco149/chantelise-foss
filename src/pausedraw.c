/* pausedraw.c — src/pausedraw.h. Names: leads. */
#include "pausedraw.h"
#include "com.h"
#include "gate.h"
#include "x87.h"

#define I(a) (*(int32_t *)(uintptr_t)(a))
#define W(a) (*(uint32_t *)(uintptr_t)(a))
#define F(a) (*(float *)(uintptr_t)(a))
#define P(x) ((uint32_t)(uintptr_t)(x))
#define DEV ((void *)(uintptr_t)W(0x9e6f69cu))       /* IDirect3DDevice8 */
#define SLOT (0x9c3c368u + 17068u * W(0x9b272acu))
#define TICKS I(0x9e88774u)                          /* since the menu opened */
#define OPEN I(0x9e8877cu)                           /* a page's ticks; 0: none open */
#define CHOSEN I(0x9e88778u)
#define PICKED I(0x9e88770u)                         /* ticks since the entry was taken */
#define ENTRY(i) I(0x9e88740u + 4 * (uint32_t)(i))   /* what it opens: 3 options, 4 save, 6 items, 7 magic */
#define ONE 0x3f800000u

static uint32_t bits(long double v) { float f = (float)v; uint32_t u; __builtin_memcpy(&u, &f, 4); return u; }
static int32_t ftol(long double v) { return (int32_t)(int64_t)v; }
static void texture(uint32_t rec) { void *d = DEV; COM_FN(com_fn3, d, 0xf4)(d, 0, W(rec)); }
static void stage(uint32_t t, uint32_t v) { void *d = DEV; COM_FN(com_fn4, d, 0xfc)(d, 0, t, v); }
static uint32_t grey(uint32_t a, uint32_t g) { return (((a << 8 | g) << 8) | g) << 8 | g; }
static double text(uint32_t site, uint32_t x, uint32_t y, uint32_t s, uint32_t colour, uint32_t scale)
{
    const uint32_t a[5] = { x, y, s, colour, scale };
    return g_gate.callf(site, 0x466d00u, 5, a);
}
static void centred(uint32_t site, float y, uint32_t s, uint32_t colour, uint32_t scale)
{
    gc5(site, 0x467550u, bits(320.0f), bits(y), s, colour, scale);
}
static void help(uint32_t site, uint32_t s, uint32_t colour) { text(site, bits(48.0f), bits(372.0f), s, colour, ONE); }
static void help2(uint32_t s, uint32_t colour) { text(0x46c50b, bits(48.0f), bits(412.0f), s, colour, ONE); }

static void values(uint32_t slot, float x)
{
    static const uint32_t label[6] = { 0x52cc6cu, 0x52ca5cu, 0x52ca54u, 0x52ca4cu, 0x52ca40u, 0x52cc64u };
    const float left = (float)((long double)x + 32.0f), right = (float)((long double)x + 112.0f);
    int32_t worn[4] = { 0, 0, 0, 0 };                /* what her equipment adds */
    float width = 0;
    char b[256];
    for (uint32_t k = 0; k != 5; k++) gc2(0x46bd48, 0x469c90u, W(slot + 0x3634 + 4 * k), P(worn));
    for (int32_t i = 0; i != 6; i++) {
        const uint32_t y = bits((long double)(32 * i) + 48.0f);
        text(0x46bda5, bits(left), y, label[i], ~0u, ONE);
        if (i == 0) gc4(0x46bde0, 0x4c238fu, P(b), 0x52cc58u, (uint32_t)ftol(F(0x9c48f44u)), W(slot + 12));
        else if (i == 5) gc3(0x46be53, 0x4c238fu, P(b), 0x52cc50u, W(slot + 32));
        else gc3(0x46be53, 0x4c238fu, P(b), 0x52cc54u, W(slot + 12 + 4 * (uint32_t)i) + (uint32_t)worn[i - 1]);
        width = (float)text(0x46be69, bits(right), y, P(b), ~0u, ONE);
    }
    texture(0x9e56718u);                             /* the coin after the money */
    float from[4] = { 400.0f, 192.0f, 464.0f, 240.0f }, to[4] = { (float)((long double)right - 6.0f + width), 212.0f, 32.0f, 24.0f };
    gc4(0x46bef1, 0x405980u, P(to), P(from), 0x9e56718u, ~0u);
    gc0(0x46bef9, 0x405e00u);
}
static void entries(uint32_t alpha, float slide)
{
    float gap = 40.0f;
    stage(1, 7);
    texture(0x9e56728u);
    if (ENTRY(CHOSEN) != 4) {                        /* the list closes up */
        if (PICKED <= 0) gap = (float)((640.0f - (long double)slide) * 0.0625f);
        else gap = PICKED <= 10 ? (float)(40.0f - (long double)PICKED * 4.0f) : 0.0f;
    }
    for (int pass = 0; pass != 2; pass++)            /* the chosen one last, on top */
        for (int32_t i = I(0x9e6f6f8u) - 1; i != -1; i--) {
            const int32_t chosen = CHOSEN;
            if ((i == chosen) != pass) continue;
            int32_t c = ENTRY(i);
            uint32_t glow = 0;
            long double x = 256.0f - (long double)(32 * (TICKS - i)), u, v;
            if (x < 0.0f) x = 0.0f;
            if (c < 6) { if (i != chosen) c += 6; u = 288.0f; v = (long double)(40 * c); }
            else { if (i != chosen) c += 3; u = 64.0f; v = (long double)(8 * (5 * c - 30)) + 272.0f; }
            if (i == chosen && PICKED < 15) glow = (uint32_t)ftol(x87_fsin((long double)PICKED * 0.20943952f) * 127.0f);
            const float v0 = (float)v;
            float from[4] = { (float)u, v0, (float)(u + 224.0f), (float)((long double)v0 + 40.0f) };
            const int32_t e = ENTRY(chosen);
            x = pass == 1 && (e == 7 || e == 3 || e == 6) ? x - (long double)slide * 0.6f + 420.0f : x + slide + 420.0f;
            float to[4] = { (float)x, (float)((long double)i * gap), 224.0f, 40.0f };
            gc4(0x46c104, 0x405980u, P(to), P(from), 0x9e56728u, grey(alpha, glow));
        }
    gc0(0x46c143, 0x405e00u);
    stage(1, 4);
}
static void help_lines(uint32_t slot, uint32_t white)
{
    const int32_t e = ENTRY(CHOSEN);
    char b[256];
    if (I(0x9e7bf14u) > 0) { help(0x46c183, 0x52cc44u, white); return; }   /* "Game Saved" */
    if (OPEN <= 0) {
        if (e == 4 && W(0x9b2741cu) == 1) { help(0x46c4b8, 0x52cb80u, white); return; }   /* "Cannot save here." */
        help(0x46c4e0, W(0x52c478u + 8 * (uint32_t)e), white);
        help2(W(0x52c47cu + 8 * (uint32_t)e), white);
        return;
    }
    if (e == 7) {
        const uint32_t m = 8 * W(0x9e88738u);
        help(0x46c1d5, W(0x52c3e4u + m), ~0u);
        help2(W(0x52c3e8u + m), ~0u);
    } else if (e == 3) help(0x46c213, W(0x52c464u + 4 * W(0x9e8873cu)), ~0u);
    else if (W(0x9e88784u) == 1) {
        if (e == 6 && W(0x9e88788u) == 1) {          /* a fish: its name, the longest one caught */
            const uint32_t n = W(0x52c1bcu + 4 * (3 * (W(0x9e88790u) + W(0x9e88794u)) + W(0x9e8878cu)));
            const int32_t length = I(slot + 0x3cc8 + 4 * n);
            if (length == 0) return;
            centred(0x46c297, 372.0f, 0x5109dcu + 820 * n, ~0u, 0x3f89d89eu);
            gc4(0x46c2cd, 0x4c238fu, P(b), 0x52cc34u, (uint32_t)(length / 10), (uint32_t)(length % 10));
            centred(0x46c2eb, 412.0f, P(b), ~0u, 0x3f89d89eu);
            return;
        }
        const uint32_t row = W(0x9e88734u), item = e == 6 ? W(0x9e889d8u + 8 * row) : W(0x9e7bf18u + 4 * row);
        if (item == ~0u) {
            if (e == 6) help(0x46c330, 0x52cc20u, ~0u);   /* "Arrange your items." */
            else help(0x46c34e, 0x52cc08u, ~0u);     /* "Remove all equipment." */
            return;
        }
        help(0x46c381, 0x9e8bcc4u + 596 * item, ~0u);
        help2(0x9e8bdc4u + 596 * item, ~0u);
    } else {
        const int32_t place = I(0x9e88730u);
        const uint32_t item = W(slot + 0x3634 + 4 * (uint32_t)place);
        if (place >= *(const int16_t *)(uintptr_t)(slot + 0x24)) { help(0x46c3ca, 0x52cbf8u, ~0u); return; }   /* "Cannot equip." */
        if (item == ~0u) return;
        help(0x46c406, 0x9e8bcc4u + 596 * item, ~0u);
        text(0x46c425, bits(48.0f), bits(412.0f), 0x9e8bdc4u + 596 * item, ~0u, ONE);
        if (W(slot + 0x4298 + 4 * W(0x9e88730u)) == 0) return;
        gc2(0x46c44e, 0x4c238fu, P(b), 0x52cbccu);
        gc2(0x46c45d, 0x4c238fu, P(b), 0x52cb94u);   /* "Cannot change equipment until .." over the line before */
        centred(0x46c47e, 440.0f, P(b), 0xffff3737u, 0x3f4ccccdu);
    }
}
static void question(void)
{
    if (I(0x9e8872cu) <= 0) return;
    const long double open = (long double)I(0x9e8872cu) * 0.125f;
    const float k = (float)open;
    const uint32_t colour = (uint32_t)ftol(open * 255.0f) << 24 | 0xffffffu, what = W(0x9e7bf0cu);
    texture(0x9e56758u);
    float from[4] = { 0.0f, 0.0f, 512.0f, 128.0f };
    float to[4] = { (float)(320.0f - (long double)k * 256.0f), (float)(224.0f - (long double)k * 64.0f), (float)((long double)k * 512.0f), (float)((long double)k * 128.0f) };
    gc4(0x46c5cb, 0x405980u, P(to), P(from), 0x9e56758u, ~0u);
    gc0(0x46c5d3, 0x405e00u);
    centred(0x46c630, 192.0f, what == 1 ? 0x52cb5cu : what == 2 ? 0x52cb34u : 0x52cb08u, colour, ONE);
    text(0x46c64d, bits(136.0f), bits(232.0f), 0x52cae4u, colour, ONE);
    texture(0x9e56718u);                             /* the hand */
    long double s = x87_fsin((long double)TICKS * 0.1f) * 8.0f;
    if (s < 0.0f) s = -s;
    float f[4] = { 352.0f, 192.0f, 392.0f, 232.0f }, t[4] = { (float)((long double)F(0x9e6f6f0u) - s), F(0x9e6f6f4u), 40.0f, 40.0f };
    gc4(0x46c6e9, 0x405980u, P(t), P(f), 0x9e56718u, colour);
    gc0(0x46c6f1, 0x405e00u);
}

/* FUN_0046ba50 */
void pause_menu_draw(void)
{
    const uint32_t slot = SLOT;
    gc0(0x46ba7b, 0x47d2e0u);
    const int32_t alpha = 16 * TICKS > 255 ? 255 : 16 * TICKS, shade = 255 - 16 * OPEN < 192 ? 192 : 255 - 16 * OPEN;
    int32_t late = 16 * (TICKS - 8);
    if (late < 0) late = 0; else if (late > 255) late = 255;
    const uint32_t white = (uint32_t)alpha << 24 | 0xffffffu;
    texture(0x9e56738u);
    float f1[4] = { 0.0f, 0.0f, 480.0f, 480.0f }, t1[4] = { 16.0f, 0.0f, 480.0f, 480.0f };
    gc4(0x46bb50, 0x405980u, P(t1), P(f1), 0x9e56738u, grey((uint32_t)late, (uint32_t)shade));
    gc0(0x46bb58, 0x405e00u);
    texture(0x9e56718u);
    float f2[4] = { 0.0f, 352.0f, 640.0f, 480.0f }, t2[4] = { 0.0f, 344.0f, 640.0f, 136.0f };
    gc4(0x46bbd2, 0x405980u, P(t2), P(f2), 0x9e56718u, white);
    gc0(0x46bbda, 0x405e00u);
    if (OPEN > 0) {
        const int32_t e = ENTRY(CHOSEN);
        if (e == 7) gc0(0x46bbf9, 0x46a9b0u);
        else if (e == 3) gc0(0x46bc05, 0x46ac10u);
        else if (e == 6) { gc0(0x46bc11, 0x46ae90u); gc0(0x46bc16, 0x46b230u); }
        else gc0(0x46bc1d, 0x469da0u);
    }
    float slide = (float)((long double)OPEN * 64.0f), x = (float)((long double)(32 * TICKS) - 256.0f);
    if (slide > 640.0f) slide = 640.0f;
    if (x > 0.0f) x = 0.0f;
    texture(0x9e56728u);
    x = (float)((long double)x + slide);
    float f3[4] = { 0.0f, 0.0f, 256.0f, 256.0f }, t3[4] = { x, 24.0f, 256.0f, 256.0f };
    gc4(0x46bce4, 0x405980u, P(t3), P(f3), 0x9e56728u, white);
    gc0(0x46bcec, 0x405e00u);
    values(slot, x);
    entries((uint32_t)alpha, slide);
    help_lines(slot, white);
    question();
    const int32_t t = I(slot + 8);                   /* play time, 60 a second */
    int32_t hours = t / 216000;
    char b[256];
    if (hours > 999) hours = 999;
    gc5(0x46c76b, 0x4c238fu, P(b), hours >= 100 ? 0x52cac8u : 0x52caa8u, (uint32_t)hours, (uint32_t)(t / 3600 % 60), (uint32_t)(t / 60 % 60));
    text(0x46c789, bits(456.0f), bits(322.0f), P(b), ~0u, 0x3f4ccccdu);
}
