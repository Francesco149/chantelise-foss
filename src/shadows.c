/* shadows.c — src/shadows.h. Names: leads. */
#include "shadows.h"
#include "com.h"
#include "gate.h"

#define I(a) (*(int32_t *)(uintptr_t)(a))
#define W(a) (*(uint32_t *)(uintptr_t)(a))
#define F(a) (*(float *)(uintptr_t)(a))
#define P(x) ((uint32_t)(uintptr_t)(x))
#define DEV ((void *)(uintptr_t)W(0x9e6f69cu))       /* IDirect3DDevice8 */
#define BLOB 0x57f0a0u                               /* a flat quad */
#define RING 0x57e0e0u

static uint32_t bits(long double v) { float f = (float)v; uint32_t u; __builtin_memcpy(&u, &f, 4); return u; }
static int32_t ftol(long double v) { return (int32_t)(int64_t)v; }
static void texture(uint32_t t) { void *d = DEV; COM_FN(com_fn3, d, 0xf4)(d, 0, t); }
static void state(uint32_t s, uint32_t v) { void *d = DEV; COM_FN(com_fn3, d, 0xc8)(d, s, v); }
static void stage(uint32_t t, uint32_t v) { void *d = DEV; COM_FN(com_fn4, d, 0xfc)(d, 0, t, v); }
static void shader(uint32_t fvf) { void *d = DEV; COM_FN(com_fn2, d, 0x130)(d, fvf); }
static void light_on(uint32_t on) { void *d = DEV; COM_FN(com_fn3, d, 0xb8)(d, 0, on); }
static void times(uint32_t site, float *m, float *by) { gc3(site, 0x4806e0u, P(m), P(by), P(m)); }   /* m = by * m */

/* FUN_0040b880 */
void quad_shade(uint32_t quad, uint32_t colour) { for (uint32_t k = 0; k != 4; k++) W(quad + 12 + 24 * k) = colour; }

static void drawn(uint32_t quad, float *at, int32_t n)
{
    const uint32_t u = (uint32_t)n;
    void *d;
    quad_shade(quad, ((u | 0xffffff00u) << 8 | u) << 8 | u);
    if (quad == RING) quad_shade(0x57e140u, ((u | 0xffffff00u) << 8 | u) << 8 | u);
    d = DEV; COM_FN(com_fn3, d, 0x94)(d, 256, P(at));
    d = DEV; COM_FN(com_fn5, d, 0x120)(d, 5, 2, quad, 24);
}
/* lying at x, y, z, s big; s1 .. s3: its calls' sites */
static void laid(uint32_t s1, uint32_t s2, uint32_t s3, float *at, uint32_t x, uint32_t y, uint32_t z, float s)
{
    float k[16];
    gc4(s1, 0x481043u, P(at), x, y, z);
    gc4(s2, 0x480fb3u, P(k), bits(-(long double)s), bits(s), bits(s));
    times(s3, at, k);
}
/* leaned along the ground's normal */
static void leaned(uint32_t s1, uint32_t s2, uint32_t s3, float *at, uint32_t normal)
{
    static const float k_up[3] = { 0.0f, 0.2f, 0.0f }, k_ref[4] = { 0.0f, 1.0f, 0.0f, 0.0f };
    const float up[3] = { k_up[0], k_up[1], k_up[2] }, ref[4] = { k_ref[0], k_ref[1], k_ref[2], k_ref[3] };
    const float n[3] = { -F(normal), F(normal + 4), -F(normal + 8) };
    float axis[4], turn[16];
    gc3(s1, 0x482282u, P(axis), P(up), P(n));
    gc3(s2, 0x4817d4u, P(turn), P(ref), P(axis));
    times(s3, at, turn);
}
static int steep(uint32_t ny) { const long double v = F(ny); return (v < 0.0f ? -v : v) < 0.7f; }
static int32_t clamp(int32_t n, int32_t lo, int32_t hi) { return n < lo ? lo : n > hi ? hi : n; }
static uint32_t above(uint32_t y, float by) { return bits((long double)F(y) + by); }
/* smaller the higher it hangs */
static long double spread(long double h, float lo) { const long double s = 0.046f - h * 0.002f; return s > 0.045f ? 0.045f : s < lo ? lo : s; }
static long double near_spread(long double h, float over) { const long double s = 0.038f - h * 0.0015f; return s > over ? 0.038f : s < 0.025f ? 0.025f : s; }

static void of_party(void)
{
    float at[16];
    for (int32_t i = 0; i != I(0x9b27388u); i++) {
        const uint32_t p = 0x9c48c14u + 10868u * (uint32_t)i;
        if (W(p) == 0xc2c80000u || steep(p + 0x220)) continue;                        /* -100: no ground */
        const long double h = (long double)F(p + 0x180) - F(p);
        const int32_t n = clamp(ftol(h * 5.0f), 0, 255);
        /* retail places it twice before this, each time overwritten */
        laid(0x434e25, 0x434e42, 0x434e59, at, W(p + 0x17c), above(p, 0.08f), W(p + 0x184), (float)(near_spread(h, 0.038f) * 0.16f));
        leaned(0x434ea7, 0x434ec1, 0x434ed8, at, p + 0x21c);
        if (F(p + 0x194) > 0.0f && F(p + 0x198) > 0.0f) drawn(BLOB, at, n);
    }
    for (uint32_t q = 0x9c492fcu; q != 0x9c4b994u; q += 988) {
        if (I(q - 0x398) == -1 || F(0x9c48c10u) == -100.0f || steep(q + 8)) continue;
        const long double h = (long double)F(q - 0x390) - F(q);
        const int32_t n = clamp(ftol(h * 5.0f), 0, 255);
        laid(0x435042, 0x43505f, 0x435076, at, W(q - 0x394), above(q, 0.02f), W(q - 0x38c), (float)(near_spread(h, 0.045f) * 0.26f));
        leaned(0x4350bb, 0x4350d5, 0x4350ec, at, q + 4);
        drawn(BLOB, at, n);
    }
}

static void of_actor(uint32_t q)
{
    float at[16];
    const int32_t on = I(q + 0x5ac), kind = I(q);
    if (I(q + 4) == 0 || I(q + 0x684) > 0) return;
    if (steep(on == -1 ? q + 0x5b4 : 0x580704u + 2848u * (uint32_t)on)) return;
    const uint32_t row = 0x5249f8u + 100u * (uint32_t)kind;
    if (I(row) == 1 && kind >= 4 && kind <= 6) {     /* by its parts: 4 two of them, 5 and 6 one each */
        const uint32_t from = kind == 5 ? 0 : kind == 6 ? 1 : 2, to = kind == 5 ? 1 : kind == 6 ? 2 : 4;
        for (uint32_t k = from; k != to; k++) {
            const uint32_t a = q + 0x30 + 64 * k, b = q + 0x2ac + 12 * k;
            const long double h = (long double)F(b - 4) - F(a);
            const int32_t n = clamp(ftol(h * 5.0f), 0, 55);
            laid(0x4352f0, 0x43530d, 0x435324, at, W(b - 8), above(a, 0.08f), W(b), (float)(spread(h, 0.035f) * F(row + 0x24) * F(row + 0x34)));
            drawn(BLOB, at, n);
        }
    } else if (kind == 34) {                         /* seven of its parts */
        for (uint32_t t = 0x52747cu; t != 0x527498u; t += 4) {
            const int32_t part = I(t);
            const int big = part == 6 || part == 7;
            const long double grow = big ? 0.6f : part == 4 ? 1.0f : 0.3f;
            const uint32_t a = q + 0x30 + 64 * (uint32_t)part, b = q + 0x2a4 + 12 * (uint32_t)part;
            const int32_t n = clamp((big ? 50 : part == 4 ? 0 : 80) - ftol(((long double)F(b + 4) - F(a)) * -5.0f), 0, 255);
            const long double s = spread((long double)F(q - 0x30) - F(q - 0x44), 0.025f);
            laid(0x4354a8, 0x4354c5, 0x4354dc, at, W(b), above(a, 0.08f), W(b + 8), (float)(grow * F(row + 0x24) * s * F(row + 0x34)));
            leaned(0x43552d, 0x43554a, 0x435561, at, q + 0x5b0);
            drawn(BLOB, at, n);
        }
    } else {
        if (!(F(row + 0x34) > 0.0f) || F(q + 0x20) < -75.0f) return;
        const long double h = (long double)F(q - 0x30) - F(q - 0x44);
        int32_t n = ftol(h * 5.0f);
        if (F(q + 0x20) < -70.0f) n += ftol(((long double)F(q + 0x20) + 70.0f) * -50.0f);
        laid(0x4356a5, 0x4356c2, 0x4356d9, at, W(q - 0x34), above(q - 0x44, 0.08f), W(q - 0x2c), (float)(spread(h, 0.025f) * F(row + 0x24) * F(row + 0x34)));
        leaned(0x43572a, 0x435747, 0x43575e, at, q + 0x5b0);
        drawn(BLOB, at, clamp(n, 0, 255));
    }
}

static void of_things(void)
{
    float at[16], m[16];
    for (int32_t i = 0; i != I(0x57fd04u); i++) {    /* shots of kind 38 */
        const uint32_t q = 0x9cb002cu + 276u * (uint32_t)i;
        if (I(q - 0x24) != 38 || steep(q - 8)) continue;
        const long double h = (long double)F(q + 0x38) - F(q);
        laid(0x4358c0, 0x4358dd, 0x4358f4, at, W(q + 0x34), above(q, 0.2f), W(q + 0x3c), (float)(spread(h, 0.025f) * 0.8f));
        leaned(0x43593c, 0x435959, 0x435970, at, q - 0xc);
        drawn(BLOB, at, clamp(16 - ftol(h * -8.0f), 32, 255));
    }
    for (int32_t i = 0; i != I(0x57fd00u); i++) {    /* effects of kind 80: a long one that fades */
        const uint32_t q = 0x9d2e5c8u + 144u * (uint32_t)i;
        if (I(q) != 80) continue;
        laid(0x435a08, 0x435a25, 0x435a3c, at, W(q - 0x30), above(q - 0x2c, 0.08f), W(q - 0x28), (float)((long double)F(q + 8) * 0.0015f));
        leaned(0x435a84, 0x435aa1, 0x435ab8, at, q + 0x20);
        gc2(0x435ace, 0x48115du, P(m), bits(-(long double)F(q - 0x14))); times(0x435ae5, at, m);
        gc4(0x435b01, 0x480fb3u, P(m), bits(1.0f), bits(1.0f), bits(1.5f)); times(0x435b18, at, m);
        const int32_t n = I(q + 4) > 80 ? I(q + 4) - 20 : 60;
        if (n <= 255) drawn(BLOB, at, n);
    }
    for (uint32_t q = 0x9ce37b0u; q != 0x9cf3ca0u; q += 668) {   /* the map's objects */
        const int32_t id = I(q), now = I(q + 0x1dc);
        if (id == -1 || now == 3) continue;
        const uint32_t row = 0x527108u + 36u * (uint32_t)id;
        if (((id == 4 || id == 14) && I(0x9b277bcu) != 0 && now == 1) || !(F(row + 0x14) > 0.0f)) continue;
        laid(0x435c3a, 0x435c57, 0x435c6e, at, W(q - 0x88), above(q - 0x84, 0.08f), W(q - 0x80), (float)((long double)F(q - 0xc) * F(row + 0x14) * 0.046f));
        leaned(0x435cb6, 0x435cd3, 0x435cea, at, q - 0x60);
        drawn(BLOB, at, 50);
    }
    for (int32_t i = 0; i != I(0x57fd08u); i++) {    /* drops */
        const uint32_t q = 0x9cd280cu + 128u * (uint32_t)i;
        if (I(q + 0x24) == -1 || steep(q + 0x40)) continue;
        const long double h = (long double)F(q) - F(q + 0x20);
        laid(0x435e1a, 0x435e37, 0x435e4e, at, W(q - 4), above(q + 0x20, 0.08f), W(q + 4), (float)(spread(h, 0.025f) * 0.04f));
        leaned(0x435e96, 0x435eb3, 0x435eca, at, q + 0x3c);
        drawn(BLOB, at, clamp(ftol(h * 5.0f), 0, 255));
    }
}

static void ring(void)
{
    const int32_t t = I(0x9c48e10u);
    float at[16], m[16];
    if (t <= 1) return;
    texture(W(0x9e6e030u));
    const uint32_t s = bits((long double)t * 0.00075f);
    const float bright = t > 16 ? (float)((long double)(32 - t) * 15.9375f) : 255.0f;
    gc4(0x436007, 0x481043u, P(at), W(0x9c48d90u), above(0x9c48d94u, 0.12f), W(0x9c48d98u));
    gc4(0x43601b, 0x480fb3u, P(m), s, s, s); times(0x436038, at, m);
    gc2(0x436057, 0x48115du, P(m), bits(-(long double)F(0x9e6dd7cu) - 3.9269909858703613f)); times(0x436074, at, m);
    drawn(RING, at, ftol(bright));
}

/* FUN_00434af0 */
void shadows_draw(void)
{
    texture(W(0x9e56698u));
    shader(0x142);
    state(23, 4); state(143, 1); state(27, 1); state(24, 0); state(22, 1);
    stage(17, 2); stage(16, 2);
    state(28, 0);
    light_on(0); state(137, 0);
    state(19, 5);
    stage(1, 7); stage(4, 4);
    state(7, 1); state(14, 0);
    state(19, 1); state(20, 3);                      /* ZERO, SRCCOLOR: destination x source, darkens */
    if (I(0x9b273a8u) == 0) of_party();
    for (uint32_t q = 0x580150u; q != 0x5d9150u; q += 2848) of_actor(q);
    of_things();
    state(19, 2); state(20, 2);
    state(7, 0); state(14, 0);
    shader(0x142);
    stage(1, 4);
    ring();
}
