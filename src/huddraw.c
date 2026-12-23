/* huddraw.c — src/huddraw.h. Names: leads. */
#include "huddraw.h"
#include "com.h"
#include "gate.h"
#include "x87.h"

#define B(a) (*(uint8_t *)(uintptr_t)(a))
#define I(a) (*(int32_t *)(uintptr_t)(a))
#define W(a) (*(uint32_t *)(uintptr_t)(a))
#define F(a) (*(float *)(uintptr_t)(a))
#define P(x) ((uint32_t)(uintptr_t)(x))
#define DEVICE ((void *)(uintptr_t)W(0x9e6f69cu))
#define HER_X F(0x9c48d90u)
#define HER_Y F(0x9c48d94u)
#define HER_Z F(0x9c48d98u)
#define HER_HP F(0x9c48f44u)
#define DOING I(0x9c48ed0u)                          /* 15 .. 18: fishing */
#define SINCE I(0x9c48ed4u)
#define CLOCK I(0x9b273acu)
#define ACTOR(i) (0x57fd30u + 2848u * (uint32_t)(i))
#define KINDS(k) (0x5249f8u + 100u * (k))
/* the textures' records */
#define BANNER 0x9e4f1a8u
#define PANEL 0x9e55a18u
#define RESULT 0x9e566f8u
#define PLAIN 0x9e0d828u
#define STONES 0x9e566a8u
#define CATCH 0x9e56bd8u
#define CALLS 0x9e56be8u
#define MAP_TEX 0x9e567c8u
#define OVER 0x9e55a08u

typedef long double ld;
typedef struct seen { float x, y; int32_t depth, pad[5]; } seen;

static uint32_t bits(ld v) { float f = (float)v; uint32_t u; __builtin_memcpy(&u, &f, 4); return u; }
static int32_t ftol(ld v) { return (int32_t)(int64_t)v; }
static void texture(uint32_t t) { void *d = DEVICE; COM_FN(com_fn3, d, 0xf4)(d, 0, W(t)); }
static void state(uint32_t s, uint32_t v) { void *d = DEVICE; COM_FN(com_fn3, d, 0xc8)(d, s, v); }
static void stage(uint32_t s, uint32_t v) { void *d = DEVICE; COM_FN(com_fn4, d, 0xfc)(d, 0, s, v); }
static void blend(uint32_t from, uint32_t to) { state(19, from); state(20, to); }
static void flush(uint32_t site) { gc0(site, 0x405e00u); }
/* a piece of a texture (two corners) at x, y, so wide and high, on a screen of 640 x 480 */
static void quad(uint32_t site, uint32_t tex, float u0, float v0, float u1, float v1, float x, float y, float w, float h, uint32_t colour)
{
    float to[4] = { x, y, w, h }, from[4] = { u0, v0, u1, v1 };
    gc4(site, 0x405980u, P(to), P(from), tex, colour);
}
#define FL(v) ((float)(v))
static int32_t on_screen(uint32_t site, uint32_t x, uint32_t y, uint32_t z, seen *at)
{
    gc4(site, 0x478c80u, x, y, z, P(at));
    return at->depth < 0;
}
static uint32_t faded(int32_t a) { return (uint32_t)a << 24 | 0xffffffu; }
static uint32_t grey(uint32_t a, uint32_t v) { return ((a << 8 | v) << 8 | v) << 8 | v; }
static uint32_t glow(void) { return (uint32_t)ftol((x87_fsin((ld)CLOCK * 0.20000000298023224f) + 1.0f) * 16.0f); }
static int32_t under(int32_t v, int32_t most) { return v > most ? most : v; }
static int32_t digit(char c) { return c == '/' ? 10 : c - '0'; }

static void floor_banner(void)                       /* the Survival Dungeon's floor and its number */
{
    const int32_t t = I(0x9b272c0u);
    int32_t a = 255;
    char b[256];
    if (t >= 120) { a = 1215 - 8 * t; if (a < 0) a = 0; }
    const uint32_t c = faded(a);
    texture(BANNER);
    quad(0x407b95, BANNER, 673.0f, 1.0f, 703.0f, 31.0f, 0.0f, 0.0f, 640.0f, 480.0f, c);
    quad(0x407bea, BANNER, 224.0f, 0.0f, 640.0f, 64.0f, 112.0f, 224.0f, 416.0f, 64.0f, c);
    const int32_t n = I(0x9b272bcu) + 1;
    int32_t x = n >= 10 ? 176 : 200;
    quad(0x407c60, BANNER, 0.0f, 0.0f, 200.0f, 64.0f, FL(x), 176.0f, 200.0f, 64.0f, c);
    x += 200;
    gc3(0x407c7a, 0x4c238fu, P(b), 0x4df5c4u, (uint32_t)n);   /* "%d" */
    for (int32_t i = 0; i != 3; i++, x += 48) {
        if (b[i] == 0) { flush(0x40a73f); return; }
        const int32_t u = (b[i] - '0') * 64;
        quad(0x407d05, BANNER, FL(u + 16), 64.0f, FL(u + 68), 128.0f, FL(x), 176.0f, 48.0f, 64.0f, c);
    }
    flush(0x407d17);
}
static void name_banner(void)                        /* the place's name, or the lord's (it comes near) */
{
    const int32_t t = I(0x57cdf0u), all = I(0x57cdf4u);
    int32_t a = under(4 * t, 255);
    float wide = 1.0f, high = 1.0f;
    if (t >= all - 64) a += (all - t) * 4 - 256;
    if (a < 0) a = 0;
    if (I(0x57cdf8u) == 1) {
        wide = high = FL(2.0f - (ld)t * 0.02500000037252903f);
        if (wide < 1.0f) wide = 1.0f;
        if (high < 1.0f) high = 1.0f;
        if (t >= all - 64) high = FL((ld)high - (ld)(t - all + 64) * 0.015625f);
    }
    texture(BANNER);
    quad(0x407e80, BANNER, 0.0f, 0.0f, 640.0f, 128.0f, FL(320.0f - (ld)wide * 320.0f), FL(224.0f - (ld)high * 64.0f), FL((ld)wide * 640.0f), FL((ld)high * 128.0f), faded(a));
    flush(0x407e88);
}
static void result_banner(int32_t g)
{
    texture(RESULT);
    for (int32_t i = 0; i != 8; i++) {               /* with its trail */
        const int32_t t = g - i;
        if (t < 0 || (i != 0 && t > 70) || t > 80) continue;
        ld k = 4.0f - (ld)t * 0.0625f * 3.0f;
        if (k < 1.0f) k = 1.0f;
        float high = FL(k);
        if (t > 70) { const ld e = (ld)(t - 70) * 0.10000000149011612f; k += e; high = FL((ld)high - e); }
        quad(0x407fba, RESULT, 0.0f, 0.0f, 320.0f, 40.0f, FL(320.0f - k * 160.0f), FL(200.0f - (ld)high * 20.0f), FL(k * 320.0f), FL((ld)high * 40.0f), faded(under(4 * t, 255)));
    }
    flush(0x407fd4);
    stage(1, 7);
    if (I(0x9b273f0u) != 0 && g > 80) {
        quad(0x408095, RESULT, 0.0f, 64.0f, 360.0f, 104.0f, 140.0f, 160.0f, 360.0f, 40.0f, grey((uint32_t)under(8 * g - 640, 255), glow()));
        flush(0x40809d);
    }
    stage(1, 4);
}
static float bars(void)                              /* the black bars while a scene plays: how far in */
{
    if (I(0x9b2728cu) != 0 || I(0x9b273a4u) != -1 || I(0x9b27298u) != 0 || I(0x9b27290u) != 0 || I(0x9b27294u) != 0 || I(0x9b2729cu) != 0 || I(0x9b272a4u) != 0) {
        const ld v = (ld)F(0x9b272a0u) + 0.10000000149011612f;
        F(0x9b272a0u) = v > 1.0f ? 1.0f : FL(v);
    } else {
        const ld v = (ld)F(0x9b272a0u) - 0.10000000149011612f;
        F(0x9b272a0u) = v < 0.0f ? 0.0f : FL(v);
    }
    const float in = F(0x9b272a0u);
    if (!(in < -0.10000000149011612f) && !(in > 0.10000000149011612f)) return 0.0f;
    if (in > 0.0f) {
        const float h = FL((ld)in * 32.0f);
        texture(PLAIN);
        quad(0x40820b, PLAIN, 0.0f, 0.0f, 7.0f, 7.0f, 0.0f, 0.0f, 640.0f, h, 0xff000000u);
        quad(0x40826a, PLAIN, 0.0f, 0.0f, 7.0f, 7.0f, 0.0f, FL(480.0f - (ld)h), 640.0f, h, 0xff000000u);
        flush(0x408272);
    }
    return in;
}
static void aim(void)                                /* the two turning rings on the one she aims at, by its element */
{
    static const float us[5] = { 256.0f, 256.0f, 384.0f, 384.0f, 256.0f }, vs[5] = { 0.0f, 64.0f, 64.0f, 0.0f, 128.0f };
    if (I(0x9c48ee0u) < 0) return;
    const uint32_t e = ACTOR(I(0x9c48ee0u)), kind = KINDS(W(e + 0x420));
    seen at;
    if (!on_screen(0x4082d5, W(e + 0x3e0), W(e + 0x3e4), W(e + 0x3e8), &at)) return;
    I(0x57cdfcu)++;
    for (int32_t i = 0; i != 2; i++) {
        const int32_t el = I(e + 0xa88) != -1 ? I(e + 0xa88) : I(kind + 0x20);
        const ld u = el >= 0 && el <= 4 ? us[el] : 0.0f, v = el >= 0 && el <= 4 ? vs[el] : 0.0f;
        const float to[4] = { at.x, at.y, 32.0f, FL((ld)I(0x57cdfcu) * (i == 0 ? 0.05000000074505806f : -0.05000000074505806f)) };
        const float from[4] = { FL((u + (i == 0 ? 1.0f : 65.0f)) * 0.001953125f), FL((v + 1.0f) * 0.001953125f), FL((u + (i == 0 ? 63.0f : 127.0f)) * 0.001953125f), FL((v + 63.0f) * 0.001953125f) };
        gc3(0x40849b, 0x407160u, P(to), P(from), ~0u);
    }
}
static void sign(uint32_t add, uint32_t done, const seen *at, int32_t n)   /* "!": it springs up over eight ticks */
{
    float wide = 64.0f;
    ld high = 64.0f, up = 0.0f;
    if (n < 8) {
        const float part = FL((ld)n * 0.125f);
        const ld s = x87_fsin((ld)n * 0.39269909262657166f);
        const float s_ = FL(s);
        high = (s + part) * 64.0f;
        wide = FL((2.0f - (ld)s_ - part) * 64.0f);
        up = (ld)s_ * 32.0f;
    }
    quad(add, PANEL, 384.0f, 128.0f, 448.0f, 192.0f, FL((ld)at->x - (ld)wide * 0.5f), FL((ld)at->y - high * 0.5f - up), wide, FL(high), ~0u);
    flush(done);
}
static void signs(void)
{
    seen at;
    if (I(0x9c48ec8u) != 0 && on_screen(0x4084dc, W(0x9c48d90u), bits((ld)HER_Y + 4.0f), W(0x9c48d98u), &at)) sign(0x4085bf, 0x4085c7, &at, I(0x9c48ec8u));
    for (int32_t i = 0; i != 128; i++) {
        const uint32_t e = ACTOR(i);
        if (I(e + 0x424) != 1 || I(e + 0xaa4) > 0 || I(e + 0xa84) == 0) continue;
        const uint32_t k = KINDS(W(e + 0x420));
        if (on_screen(0x40863a, W(e + 0x3ec), bits((ld)F(k + 0x2c) * F(k + 0x24) * 1.600000023841858f + F(e + 0x3f0)), W(e + 0x3f4), &at)) sign(0x40871c, 0x408724, &at, I(e + 0xa84));
    }
}
static void stones(float in)                         /* the row of six; the first goes up while she casts */
{
    texture(STONES);
    for (int32_t i = 0; i != 6; i++) {
        const int32_t k = I(0x9c48dc4u + 4 * (uint32_t)i), c = I(0x9c48e0cu);
        if (k == -1) continue;
        const int32_t size = i == 0 && c < 4 ? 48 + 4 * c : 48;
        const ld shift = c >= 4 && c < 9 ? 40.0f - (ld)(c - 4) * 10.0f : 0.0f, v = (ld)k * 64.0f;
        quad(0x408841, STONES, 0.0f, FL(v), 64.5f, FL(v + 64.5f), FL((ld)(40 * i) + shift + 40.0f - size / 2), FL((ld)in * 128.0f + (448 - size / 2)), FL(size), FL(size), ~0u);
    }
    flush(0x408853);
}
static void gauges(void)
{
    seen at;
    for (int32_t i = 0; i != 128; i++) {
        const uint32_t e = ACTOR(i);
        if (I(e + 0x424) != 1 || I(e + 0xaa4) > 0 || I(e + 0x43c) == 0) continue;
        if (!on_screen(0x4088b1, W(e + 0x3ec), W(e + 0x3f0), W(e + 0x3f4), &at)) continue;
        float full = F(e + 0x42c);
        ld hp = F(e + 0x428);
        if (full > 300.0f) { hp = hp * (300.0f / (ld)full); full = 300.0f; }
        gc4(0x408927, 0x407830u, bits(at.x), bits(at.y), bits(full), hp > 300.0f ? 0x43960000u : bits(hp));
    }
}
static uint32_t beat(int32_t t) { const uint32_t v = (uint32_t)ftol(x87_fsin((ld)t * 0.10471975803375244f) * 200.0f); return ((v | 0xffffff00u) << 8 | v) << 8 | v; }
static uint32_t shown_grey(uint32_t v) { return ((v | 0xffffff00u) << 8 | v) << 8 | v; }
static void line_gauge(void)                         /* fishing: the line's strain, the keys to press */
{
    const float zone = FL((ld)I(0x9c48d68u) * 3.5999999046325684f);
    quad(0x4089b5, PANEL, 0.0f, 432.0f, 32.0f, 464.0f, 92.0f, 384.0f, 32.0f, 32.0f, ~0u);
    quad(0x408a0b, PANEL, 64.0f, 432.0f, 96.0f, 464.0f, 124.0f, 384.0f, 362.8f, 32.0f, ~0u);
    quad(0x408a61, PANEL, 64.0f, 432.0f, 127.0f, 464.0f, 486.8f, 384.0f, 63.0f, 32.0f, ~0u);
    const ld far_ = I(0x9c48d58u) > 0 ? (ld)I(0x9c48d58u) : (ld)F(0x9c48d50u);
    quad(0x408ad3, PANEL, 136.0f, 432.0f, 152.0f, 464.0f, 176.0f, 384.0f, FL(far_ * 3.5999999046325684f), 32.0f, ~0u);
    quad(0x408b38, PANEL, 136.0f, 432.0f, 152.0f, 464.0f, FL(173.0f - (ld)zone * 0.5f), 384.0f, zone, 32.0f, 0xffff3737u);
    quad(0x408b8e, PANEL, 45.0f, 432.0f, 52.0f, 464.0f, 169.0f, 384.0f, 8.0f, 32.0f, ~0u);
    gc4(0x408bb3, 0x407830u, 0x43a00000u, 0x43980000u, bits(I(0x9c48d7cu)), bits(I(0x9c48d80u)));
    flush(0x408bbb);
    stage(1, 7);
    quad(0x408c5c, PANEL, 10.0f, 464.0f, 18.0f, 496.0f, FL((ld)F(0x9c48d50u) * 3.5999999046325684f + 169.79998779296875f), 384.0f, 8.0f, 32.0f, beat(I(0x9c48d60u)));
    if (I(0x9c48d58u) > 0)
        quad(0x408cfa, PANEL, 10.0f, 464.0f, 18.0f, 496.0f, FL((ld)I(0x9c48d58u) * 3.5999999046325684f + 169.79998779296875f), 384.0f, 8.0f, 32.0f, beat(I(0x9c48d5cu)));
    const uint32_t v = (uint32_t)ftol((x87_fsin((ld)SINCE * 0.4000000059604645f) + 1.0f) * 16.0f);
    quad(0x408d9d, PANEL, 32.0f, 464.0f, 96.0f, 512.0f, 126.0f, 416.0f, 64.0f, 48.0f, I(0x9c48d58u) != 0 && I(0x9c48d6cu) < 2 ? shown_grey(v) : 0x80000000u);
    quad(0x408e16, PANEL, 96.0f, 464.0f, 160.0f, 512.0f, 520.8f, 416.0f, 64.0f, 48.0f, I(0x9c48d58u) == 0 ? shown_grey(v) : 0x80000000u);
    flush(0x408e1e);
}
static void fish_size(void)
{
    blend(5, 6);
    texture(CATCH);
    quad(0x408ec5, CATCH, 0.0f, 0.0f, 256.0f, 48.0f, 224.0f, 424.0f, 256.0f, 48.0f, 0xff000000u);
    if (I(0x9c48d78u) == 0) quad(0x408fdd, CATCH, 64.0f, 48.0f, 112.0f, 96.0f, 400.0f, 424.0f, 48.0f, 48.0f, 0xff000000u);
    else if (I(0x9c48d78u) == 1) quad(0x408fdd, CATCH, 30.0f, 48.0f, 64.0f, 96.0f, 408.0f, 424.0f, 34.0f, 48.0f, 0xff000000u);
    else quad(0x408fdd, CATCH, 0.0f, 48.0f, 30.0f, 96.0f, 410.0f, 424.0f, 30.0f, 48.0f, 0xff000000u);
    flush(0x408fe5);
}
static void fishing_calls(void)
{
    if (DOING != 15 && DOING != 17 && DOING != 18) return;
    texture(CALLS);
    blend(2, 2);
    stage(1, 4);
    if (DOING == 15)
        for (int32_t i = 0; i != 8; i++) {
            const int32_t t = SINCE - i;
            if (t < 0 || (i != 0 && t > 70) || t > 80) continue;
            ld k = 4.0f - (ld)t * 0.0625f * 3.0f;
            if (k < 1.0f) { k = 1.0f; if (i != 0) continue; }
            float high = FL(k);
            if (t > 70) { const ld e = (ld)(t - 70) * 0.10000000149011612f; k += e; high = FL((ld)high - e); }
            quad(0x409160, CALLS, 0.0f, 0.0f, 256.0f, 48.0f, FL(320.0f - k * 128.0f), FL(200.0f - (ld)high * 24.0f), FL(k * 256.0f), FL((ld)high * 48.0f), shown_grey((uint32_t)under(8 * t, 255)));
        }
    else {
        const int32_t t = SINCE;
        ld k = 2.0f - (ld)t * 0.05000000074505806f;
        if (k < 1.0f) k = 1.0f;
        int32_t a = under(32 * t, 255);
        if (t > 48) a += (48 - t) * 4;
        if (a > 0) quad(0x4092cc, CALLS, 0.0f, 48.0f, 256.0f, 96.0f, FL(320.0f - k * 128.0f), FL(192.0f - k * 24.0f), FL(k * 256.0f), FL(k * 48.0f), shown_grey((uint32_t)a));
    }
    flush(0x4092d8);
}
static void number(uint32_t r)                       /* one of the numbers that spring off what is hit */
{
    const int32_t left = I(r + 12), all = I(r + 16), n = I(r + 20), kind = I(r + 24), since = all - left;
    char b[256];
    seen at;
    if (left <= 0 || !on_screen(0x40934c, W(r), W(r + 4), W(r + 8), &at)) return;
    gc3(0x40936e, 0x4c238fu, P(b), 0x4df5c0u, (uint32_t)n);
    const uint32_t a = (uint32_t)(since > all - 16 ? left * 16 - 1 : 255) << 24;
    uint32_t c = a | 0x7f7f7fu;
    float size = 1.0f;
#define RISEN ((ld)(left / 4) + at.y - 16.0f)
    if (kind == 4) c = a | 0x9b3f9bu;
    if (kind != 5) at.x = FL((ld)at.x - 18.0f);
    if (kind == 3) {
        c = a | 0xc3e9fbu;
        const float y = FL(RISEN);
        at.x = FL((ld)at.x + 16.0f);
        quad(0x40945c, PANEL, 40.0f, 400.0f, 120.0f, 432.0f, FL((ld)at.x - 72.0f), y, 80.0f, 32.0f, c);
        quad(0x4094b1, PANEL, 120.0f, 400.0f, 136.0f, 432.0f, at.x, y, 16.0f, 32.0f, c);
        if (n > 99) at.x = FL((ld)at.x + 12.0f);
    }
    if (kind == 1) {
        c = a | 0x37a5ffu;
        const float y = FL(RISEN);
        quad(0x409555, PANEL, 0.0f, 400.0f, 40.0f, 432.0f, FL((ld)at.x - 32.0f), y, 40.0f, 32.0f, c);
        quad(0x4095aa, PANEL, 120.0f, 400.0f, 136.0f, 432.0f, at.x, y, 16.0f, 32.0f, c);
        if (n > 99) at.x = FL((ld)at.x + 12.0f);
    }
    if (kind == 5) {
        const ld s = 5.0f - (ld)since * 0.5f;
        size = s < 2.0f ? 2.0f : FL(s);
        c = a | 0xbf1f1fu;
    }
    if (kind == 2) { at.x = FL((ld)at.x - 8.0f); c = a | 0xffcd37u; }
    if (kind == 5) at.x = FL((ld)at.x - (ld)size * (n < 10 ? 8.0f : 24.0f));
    for (int32_t i = 0; i != 3; i++) {
        if (b[i] == ' ') { at.x = FL((ld)at.x + 12.0f); continue; }
        ld y = at.y;
        if (kind == 5) y = (ld)at.y - (ld)size * 16.0f;
        else if (kind == 1 || kind == 2 || kind == 3) y = RISEN;
        else {
            const int32_t t = 56 + 2 * i - left;     /* each digit hops after the one before */
            if (t > 0 && t < 16) y = (ld)at.y - x87_fsin((ld)t * 0.19634954631328583f) * 32.0f;
        }
        const ld u = digit(b[i]) * 18;
        quad(0x409758, PANEL, FL(u + 0.5f), 352.0f, FL(u + 17.5f), 383.5f, at.x, FL(y), FL((ld)size * 17.0f), FL((ld)size * 31.5f), c);
        at.x = FL((ld)size * 12.0f + at.x);
    }
    if (kind == 2) quad(0x4097ef, PANEL, 136.0f, 400.0f, 152.0f, 432.0f, at.x, FL(RISEN), 16.0f, 32.0f, c);
}
static void her_life(uint32_t s, float up)
{
    float full = FL((ld)I(s + 12) + I(s + 12)), hp = FL((ld)HER_HP + HER_HP);
    const int32_t low = !((ld)full * 0.20000000298023224f < hp);
    char b[256];
    if (full > 200.0f) { hp = FL(200.0f / (ld)full * hp); full = 200.0f; }
    texture(PANEL);
    const float half = FL((ld)full * 0.5f), y = FL(20.0f - (ld)up);
    const ld left = 536.0f - (ld)half;
    const float left_ = FL(left);
    quad(0x409950, PANEL, 80.0f, 192.0f, 88.0f, 204.0f, FL(left - 2.0f), y, 8.0f, 12.0f, ~0u);
    quad(0x4099b8, PANEL, 88.0f, 192.0f, 96.0f, 204.0f, FL((ld)half + 536.0f - 8.0f + 1.0f), y, 8.0f, 12.0f, ~0u);
    if (full > 16.0f) quad(0x409a2e, PANEL, 82.0f, 192.0f, 90.0f, 204.0f, FL((ld)left_ + 2.0f), y, FL((ld)full - 4.0f), 12.0f, ~0u);
    quad(0x409a8d, PANEL, 80.0f, 205.0f, 90.0f, 213.0f, left_, FL(22.0f - (ld)up), hp, 8.0f, ~0u);
    uint32_t c = ~0u;
    if (low) {
        const uint32_t v = (uint32_t)ftol(x87_fsin((ld)I(0x9c48edcu) * 0.19634954631328583f) * -32.0f);
        c = (0xffdf0000u - (v << 16)) | (64 - v) << 8 | (64 - v) | 0xff000000u;
    }
    gc4(0x409aef, 0x4c238fu, P(b), 0x4df5b8u, (uint32_t)ftol(HER_HP), W(s + 12));   /* "%3d/%3d" */
    const float top = -up;
    quad(0x409b4a, PANEL, 0.0f, 400.0f, 40.0f, 432.0f, 456.0f, top, 40.0f, 32.0f, c);
    for (int32_t i = 0; i != 7; i++) {
        if (b[i] == ' ') continue;
        const int32_t u = digit(b[i]) * 18;
        quad(0x409be5, PANEL, FL((ld)u + 1.0f), 352.0f, FL(u + 17), 384.0f, FL((ld)(16 * i) + 536.0f - 48.0f), top, 16.0f, 32.0f, c);
    }
    flush(0x409bfe);
    gc3(0x409c1a, 0x4072a0u, 440, (uint32_t)ftol(32.0f - (ld)up), ~0u);
}
static void practice_time(float up)
{
    const int32_t t = I(0x9b272b4u);
    const float y = FL(4.0f - (ld)up);
    char b[256];
    gc5(0x409cc4, 0x4c238fu, P(b), 0x4df5a8u, (uint32_t)(t / 3600 % 60), (uint32_t)(t / 60 % 60), (uint32_t)(t * 99 / 60 % 99));   /* "%02d/%02d/%02d" */
    for (int32_t i = 0; i != 8; i++) {
        if (b[i] == ' ') continue;
        const int32_t d = digit(b[i]);
        quad(0x409d58, PANEL, FL((d + 5) * 32), 224.0f, FL((d + 6) * 32), 256.0f, FL((ld)(20 * i) + 224.0f), y, 32.0f, 32.0f, ~0u);
    }
    flush(0x409d74);
}
static void caught(float up)                         /* the fish's length; a record */
{
    const int32_t n = I(0x9c48d88u);
    const float y = FL((ld)up + 384.0f);
    float x = 270.0f;
    char b[256];
    gc4(0x409dd6, 0x4c238fu, P(b), 0x4df5a0u, (uint32_t)(n / 10), (uint32_t)(n % 10));   /* "%3d.%d" */
    for (int32_t i = 0; i != 5; i++) {
        if (b[i] == ' ') continue;
        if (b[i] == '.') { quad(0x409eb3, PANEL, 448.0f, 192.0f, 479.0f, 223.0f, FL((ld)x - 4.0f), y, 31.0f, 31.0f, ~0u); x = FL((ld)x + 12.0f); }
        else {
            const int32_t d = b[i] - '0';
            quad(0x409eb3, PANEL, FL((d + 4) * 32), 192.0f, FL(d * 32 + 159), 223.0f, x, y, 31.0f, 31.0f, ~0u);
            x = FL((ld)x + 20.0f);
        }
    }
    quad(0x409f1c, PANEL, 480.0f, 192.0f, 511.0f, 223.0f, FL((ld)x + 8.0f), y, 31.0f, 31.0f, ~0u);
    flush(0x409f24);
    if (I(0x9c48d8cu) == 0) return;
    texture(RESULT);
    stage(1, 7);
    if (SINCE > 60) {
        const uint32_t c = grey((uint32_t)under(8 * (SINCE - 60), 255), glow());
        quad(0x40a003, RESULT, 0.0f, 64.0f, 238.0f, 104.0f, 188.0f, 408.0f, 238.0f, 40.0f, c);
        quad(0x40a058, RESULT, 334.0f, 64.0f, 360.0f, 104.0f, 426.0f, 408.0f, 26.0f, 40.0f, c);
        flush(0x40a060);
    }
    stage(1, 4);
}
static int32_t on_map(uint32_t x, uint32_t z, float *mx, float *mz)
{
    *mx = FL(80.0f - (ld)F(x) * 0.5f + (ld)HER_X * 0.5f);
    *mz = FL(80.0f - (ld)F(z) * 0.5f + (ld)HER_Z * 0.5f);
    return !(*mx < 8.0f) && !(*mz < 8.0f) && !(*mx > 144.0f) && !(*mz > 144.0f);
}
static void map(uint32_t s, float in)
{
    const float up = FL((ld)in * 160.0f);
    stage(17, 1); stage(16, 1);
    texture(PANEL);
    quad(0x40a11a, PANEL, 0.0f, 0.0f, 192.0f, 192.0f, -16.0f, FL(-16.0f - (ld)up), 192.0f, 192.0f, ~0u);
    flush(0x40a122);
    stage(17, 2); stage(16, 2);
    texture(MAP_TEX);
    const ld u = 192.0f - (ld)HER_X * 0.5f - 8.0f, v = 192.0f - (ld)HER_Z * 0.5f - 8.0f;
    const float v_ = FL(v);
    float from[4] = { FL(u), v_, FL(u + 144.0f), FL((ld)v_ + 144.0f) };                  /* kept: a wall of another kind takes the piece before */
    quad(0x40a1f6, MAP_TEX, from[0], from[1], from[2], from[3], 8.0f, FL(8.0f - (ld)up), 144.0f, 144.0f, 0x7fffffffu);
    flush(0x40a1fe);
    if (I(0x9b275bcu) != 0 || B(s + 0x379c) != 0) {
        texture(PLAIN);
        for (int32_t y = 0; y != 144; y += 4) {
            for (int32_t x = 0; x != 144; x += 4) {
                const int32_t i = ftol((ld)x - (ld)HER_X * 0.5f + 256.0f - 72.0f), j = ftol((ld)y - (ld)HER_Z * 0.5f + 256.0f - 72.0f);
                if (j < 0 || j > 511 || i < 0 || i > 511) continue;
                const uint8_t what = B(0x9e0f1a8u + (uint32_t)(512 * j + i));
                if (what == 0) continue;
                if (what <= 3) { from[0] = FL(40 - 8 * what); from[1] = 0.0f; from[2] = FL(48 - 8 * what); from[3] = 8.0f; }
                quad(0x40a36a, PLAIN, from[0], from[1], from[2], from[3], FL(x + 8), FL(y + 8), 3.0f, 3.0f, 0x7fffffffu);
            }
            flush(0x40a385);
        }
    }
    texture(PANEL);
    static const uint32_t arrow[4] = { 0x3ec08000u, 0x3a800000u, 0x3ecf8000u, 0x3cf80000u };
    const float at[4] = { 80.0f, FL(80.0f - (ld)up), 4.0f, F(0x9c48ee4u) };
    gc3(0x40a403, 0x407160u, P(at), P(arrow), ~0u);
    float mx, mz;
    for (int32_t i = 0; i != 128; i++) {
        const uint32_t e = ACTOR(i);
        if (I(e + 0x424) != 1 || I(e + 0x420) == 12 || I(e + 0x420) == 24 || I(e + 0x420) == 25) continue;
        if (on_map(e + 0x3ec, e + 0x3f4, &mx, &mz)) quad(0x40a51c, PANEL, 192.0f, 16.0f, 200.0f, 24.0f, mx, FL((ld)mz - up), 3.0f, 3.0f, 0x7fff0000u);
    }
    for (uint32_t i = 0; i != 100; i++) {            /* chests */
        const uint32_t o = 0x9ce3728u + 668u * i;
        if (I(o + 0x88) != 8) continue;
        int32_t a = 127 - ftol(x87_fsin((ld)CLOCK * 0.10000000149011612f) * -32.0f);
        if (I(o + 0x264) == 1 || I(o + 0x264) == 3) continue;
        if (I(o + 0x264) == 2) a = 95;
        if (on_map(o + 12, o + 20, &mx, &mz)) quad(0x40a67a, PANEL, 192.0f, 16.0f, 200.0f, 24.0f, mx, FL((ld)mz - up), 3.0f, 3.0f, (uint32_t)a << 24 | 0xffffu);
    }
    flush(0x40a694);
}

/* FUN_004079f0 */
void hud_draw(void)
{
    const uint32_t s = 0x9c3c368u + 17068u * W(0x9b272acu);
    gc0(0x407a1c, 0x478910u);
    if (I(0x52764cu) == 0) return;
    gc0(0x407a2e, 0x47d2e0u);
    if (I(0x9b2741cu) != 0 && I(0x9b27398u) < 800) { /* the game's opening title */
        const int32_t t = I(0x9b27398u);
        if (t < 240) return;
        texture(BANNER);
        quad(0x40a737, BANNER, 0.0f, 0.0f, 640.0f, 128.0f, 0.0f, 160.0f, 640.0f, 128.0f, faded(under(4 * t - 960, 255)));
        flush(0x40a73f);
        return;
    }
    if (I(0x9b272b8u) != 0 && I(0x9b272c0u) < 160 && I(0x9b272c0u) >= 0) { floor_banner(); return; }
    if (I(0x57cdf0u) > 0) name_banner();
    if (I(0x9b273ecu) != 0) result_banner(I(0x9b273ecu));
    const float in = bars(), up = FL((ld)in * 128.0f);
    texture(PANEL);
    aim();
    signs();
    stones(in);
    texture(PANEL);
    gauges();
    if (DOING == 15 || DOING == 18) line_gauge();
    if (DOING == 15 || DOING == 18) fish_size();
    fishing_calls();
    texture(PANEL);
    blend(5, 6);
    stage(1, 8);
    for (uint32_t i = 0; i != 32; i++) number(0x9c3be38u + 28 * i);
    flush(0x409806);
    stage(1, 4);
    if (I(0x9b272a8u) == 0 || I(0x9b272a8u) == 1) return;
    her_life(s, up);
    texture(PANEL);
    if (I(0x9b272b0u) == 1) practice_time(up);
    if (DOING == 16 && SINCE >= 60) caught(up);
    map(s, in);
    if (I(0x9b273e8u) <= 0) return;
    const ld y = (ld)(2 * I(0x9b273e8u)) - 120.0f;   /* GAME OVER comes down */
    texture(OVER);
    quad(0x40a737, OVER, 0.0f, 0.0f, 512.0f, 128.0f, 64.0f, y > 96.0f ? 96.0f : FL(y), 512.0f, 128.0f, ~0u);
    flush(0x40a73f);
}
