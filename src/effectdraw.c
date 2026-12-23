/* effectdraw.c — src/effectdraw.h. Names: leads. The shapes are the tables effect_quads_fill (src/effectquads.c) lays out;
 * a kind writes its tint (and its cell of the sheet) into the shared corners before it draws, and what it wrote stays. */
#include "effectdraw.h"
#include "com.h"
#include "effectpass.h"
#include "fielddraw.h"
#include "gate.h"
#include "shadows.h"
#include "x87.h"

#define B(a) (*(uint8_t *)(uintptr_t)(a))
#define I(a) (*(int32_t *)(uintptr_t)(a))
#define W(a) (*(uint32_t *)(uintptr_t)(a))
#define F(a) (*(float *)(uintptr_t)(a))
#define P(x) ((uint32_t)(uintptr_t)(x))
#define DEV ((void *)(uintptr_t)W(0x9e6f69cu))
#define VIEW 0x9b27724u                              /* turns a quad to the camera */
#define CAMERA 0x9e6dcfcu
#define SWAY F(0x9e6dd7cu)                           /* the camera's heading */
#define SHOTS I(0x57fd04u)
#define EFFECTS I(0x57fd00u)
#define SHOT(i) (0x9cb0008u + 276u * (uint32_t)(i))
#define EFFECT(i) (0x9d2e598u + 144u * (uint32_t)(i))
#define CELL 0x57f220u                               /* the quad whose corners each kind rewrites */
#define SHEET(n) (0x57e7a0u + 96u * (uint32_t)(n))
#define SPARKS W(0x9e56668u)                         /* textures */
#define GLOWS W(0x9e56688u)
#define CLOUDS W(0x9e566b8u)
#define PIECES W(0x9e56bc8u)
#define PIECES_2 W(0x9e56658u)
#define DOING I(0x9c48ed0u)
#define STONE I(0x9c48ddcu)
#define AXIS_X 0x4810c1u
#define AXIS_Y 0x48115du
#define AXIS_Z 0x4811fau
#define QUARTER 0x3fc90fdbu                          /* pi / 2 */
#define MINUS_QUARTER 0xbfc90fdbu
#define U(v) ((float)((ld)(v) * 0.00390625f))        /* a texel of a 256 sheet */
#define SITES(...) ((const uint32_t[]){ __VA_ARGS__ })

typedef long double ld;

static uint32_t bits(ld v) { float f = (float)v; uint32_t u; __builtin_memcpy(&u, &f, 4); return u; }
static int32_t ftol(ld v) { return (int32_t)(int64_t)v; }
static void state(uint32_t s, uint32_t v) { void *d = DEV; COM_FN(com_fn3, d, 0xc8)(d, s, v); }
static void stage(uint32_t t, uint32_t v) { void *d = DEV; COM_FN(com_fn4, d, 0xfc)(d, 0, t, v); }
static void light_on(uint32_t on) { void *d = DEV; COM_FN(com_fn3, d, 0xb8)(d, 0, on); }
static void placed(float *at) { void *d = DEV; COM_FN(com_fn3, d, 0x94)(d, 256, P(at)); }
static void strip(uint32_t v, uint32_t n) { void *d = DEV; COM_FN(com_fn5, d, 0x120)(d, 5, n, v, 24); }
static void drawn(uint32_t quad, float *at) { placed(at); strip(quad, 2); }

static void times(uint32_t site, float *at, float *by) { gc3(site, 0x4806e0u, P(at), P(by), P(at)); }   /* at = by * at */
static void faced(uint32_t site, float *at) { gc3(site, 0x4806e0u, P(at), VIEW, P(at)); }
static void moved(uint32_t site, float *at, uint32_t x, uint32_t y, uint32_t z) { gc4(site, 0x481043u, P(at), x, y, z); }
static void moved_to(uint32_t site, float *at, uint32_t p) { moved(site, at, W(p), W(p + 4), W(p + 8)); }
static void shifted(uint32_t s1, uint32_t s2, float *at, uint32_t x, uint32_t y, uint32_t z)
{
    float k[16];
    moved(s1, k, x, y, z);
    times(s2, at, k);
}
static void scaled(uint32_t s1, uint32_t s2, float *at, float x, float y, float z)
{
    float k[16];
    gc4(s1, 0x480fb3u, P(k), bits(x), bits(y), bits(z));
    times(s2, at, k);
}
static void turned(uint32_t s1, uint32_t axis, uint32_t s2, float *at, uint32_t angle)
{
    float r[16];
    gc2(s1, axis, P(r), angle);
    times(s2, at, r);
}
/* at p, as big as s */
static void put(const uint32_t s[3], float *at, uint32_t p, float size)
{
    moved_to(s[0], at, p);
    scaled(s[1], s[2], at, size, size, size);
}
static void put_faced(const uint32_t s[4], float *at, uint32_t p, float size) { put(s, at, p, size); faced(s[3], at); }
static void put_spun(const uint32_t s[6], float *at, uint32_t p, float size, uint32_t angle)
{
    put_faced(s, at, p, size);
    turned(s[4], AXIS_Z, s[5], at, angle);
}
/* from `eye` towards `to`, its flat side to the camera as seen from `seen` */
static void aimed(const uint32_t s[2], float *at, uint32_t eye, const float *to, const float *seen)
{
    float up[3];
    for (int k = 0; k != 3; k++) up[k] = (float)((ld)F(CAMERA + 4 * (uint32_t)k) - seen[k]);
    gc4(s[0], 0x4815ebu, P(at), eye, P(to), P(up));
    gc3(s[1], 0x480bf2u, P(at), 0, P(at));
}
static void ahead(uint32_t p, float *from, float *to)   /* the place at p and the one its course (p + 12) leads to */
{
    for (int k = 0; k != 3; k++) {
        from[k] = F(p + 4 * (uint32_t)k);
        to[k] = (float)((ld)F(p + 12 + 4 * (uint32_t)k) + F(p + 4 * (uint32_t)k));
    }
}
/* a flash along an effect's course */
static void beam(const uint32_t s[6], float *at, uint32_t e, float wide, float tall)
{
    float from[3], to[3], k[16], r[16];
    ahead(e, from, to);
    aimed(s, at, P(from), to, from);
    gc4(s[2], 0x480fb3u, P(k), bits(wide), bits(tall), bits((ld)tall + tall));
    gc2(s[3], AXIS_X, P(r), QUARTER);
    times(s[4], at, r);
    times(s[5], at, k);
}

static uint32_t tint(int32_t r, int32_t g, int32_t b) { return (((uint32_t)r | 0xffffff00u) << 8 | (uint32_t)g) << 8 | (uint32_t)b; }
static uint32_t grey(int32_t v) { return tint(v, v, v); }
static void coloured(uint32_t v, int32_t corners, uint32_t c) { for (int32_t k = 0; k != corners; k++) W(v + 12 + 24 * (uint32_t)k) = c; }
static void picture(float u0, float v0, float u1, float v1)
{
    F(CELL + 16) = u0; F(CELL + 20) = v0; F(CELL + 40) = u0; F(CELL + 44) = v1;
    F(CELL + 64) = u1; F(CELL + 68) = v0; F(CELL + 88) = u1; F(CELL + 92) = v1;
}
static void small(float u, float v) { picture(U(u + 0.5), U(v + 0.5), U(u + 31.5), U(v + 31.5)); }      /* 32 x 32 */
static void tall_cell(int32_t n, double v) { picture(U(32 * n + 0.5), U(v + 0.5), U(32 * n + 31.5), U(v + 63.5)); }   /* 32 x 64 */
/* picture n of a sheet of four across, 64 x 64 */
static void large(int32_t n, double in, double right)
{
    const int32_t x = n % 4 * 64, y = n / 4 * 64;
    picture(U(x + in), U(y + in), U(x + right), U(y + 63.5));
}
static int32_t under(int32_t v, int32_t most) { return v > most ? most : v; }
static int32_t fades(int32_t v, int32_t t, int32_t from, int32_t by) { return t > from ? v + (from - t) * by : v; }

/* ---- the shots and effects that are solid ---- */
static void solids(void)
{
    float at[16];
    for (int32_t i = 0; i != SHOTS; i++) {
        const uint32_t s = SHOT(i);
        const int32_t kind = I(s);
        if (kind != 11 && kind != 58 && kind != 71) continue;
        const float z = (float)((ld)F(s + 0xfc) * 0.08f);
        moved_to(0x41118f, at, s + 0x58);
        scaled(0x4111ac, 0x4111c9, at, (float)-(ld)z, z, z);
        turned(0x4111df, AXIS_Y, 0x4111fc, at, bits(-(ld)F(s + 0x8c)));
        turned(0x411218, AXIS_X, 0x411235, at, bits(-(ld)F(s + 0x88) - 1.5707963705062866f));
        if (I(s) != 11 && I(s) != 58) {
            turned(0x411251, AXIS_Y, 0x41126e, at, 0);
            scaled(0x41128a, 0x411314, at, 0.5f, 1.5f, 0.5f);
        } else {
            turned(0x4112be, AXIS_Y, 0x4112db, at, bits((ld)I(s + 0x94) * 0.1f));
            scaled(0x4112f7, 0x411314, at, 1.0f, 1.5f, 1.0f);
        }
        placed(at);
        mesh_draw(0x9e0cdd0u);
    }
    for (int32_t i = 0; i != EFFECTS; i++) {
        const uint32_t e = EFFECT(i);
        if (I(e + 0x30) != 26) continue;
        const ld grown = (ld)I(e + 0x34) * 0.05f;
        const float z = grown > 0.2f ? 0.2f : (float)grown;
        moved_to(0x4113b2, at, e);
        scaled(0x4113cf, 0x4113ec, at, (float)-(ld)z, z, z);
        turned(0x411402, AXIS_Y, 0x41141f, at, bits(-(ld)F(e + 0x1c)));
        turned(0x411435, AXIS_X, 0x411452, at, bits(-(ld)F(e + 0x18)));
        placed(at);
        mesh_draw(0x9e0cdd0u);
    }
}

/* ---- the trail of a sword ---- */
/* where point x, y of the arc is: in front of the fighter (turned by `axis`), at the shot */
static void arc_place(const uint32_t s[14], float *at, float *arc, uint32_t shot, int32_t way, float x, float y)
{
    float r[16];
    moved(s[0], arc, 0, 0, 0);
    turned(s[1], AXIS_Y, s[2], arc, W(shot + 0x8c));
    turned(s[3], AXIS_X, s[4], arc, 0x3ec104fbu);
    if (way >= 0) {
        gc2(s[5 + way], AXIS_Z, P(r), way == 0 || way == 3 ? MINUS_QUARTER : QUARTER);
        times(s[9], arc, r);
    }
    shifted(s[10], s[11], arc, 0, bits(x), bits(y));
    shifted(s[12], s[13], at, bits(arc[12]), bits(arc[13]), bits(arc[14]));
}
static int32_t weapon_way(int32_t kind, int32_t left, int32_t right, uint32_t who)   /* the slash from the left or right, mirrored for weapons 5 .. 7 */
{
    if (kind != left && kind != right) return -1;
    const int32_t w = I(W(who) + 0x18), odd = w >= 5 && w <= 7;
    return kind == left ? (odd ? 0 : 1) : (odd ? 2 : 3);
}
static void trails(int32_t look)
{
    float at[16], arc[16];
    for (int32_t i = 0; i != SHOTS; i++) {
        const uint32_t s = SHOT(i);
        const int32_t kind = I(s);
        if (kind != 2 && kind != 3 && kind != 4 && kind != 22 && kind != 69 && kind != 66) continue;
        const float thick = (float)((ld)F(s + 0xfc) * 0.0018f), steps = B(0x9c48f1bu) ? 30.0f : 100.0f;
        const float pace = (float)((ld)steps * 0.1f), tail = (float)((ld)I(s + 0x94) * pace - (ld)steps * 0.5f), half = (float)((ld)steps * 0.5f);
        int32_t all = 1, nth = 0;
        for (int32_t k = 0; (ld)k != steps; k++) if (!((ld)k < tail) && !((ld)k > (ld)I(s + 0x94) * pace)) all++;
        for (int32_t k = 0; (ld)k != steps; k++) {
            float p = (float)k;
            const ld head = (ld)I(s + 0x94) * pace;
            if (head - half > p || p > head) continue;
            nth++;
            moved_to(0x41175b, at, s + 0x58);
            float size = (float)((((ld)nth / all + 0.2f) * thick) * 1.8f);
            const ld last = (ld)steps * 0.25f, most = (ld)steps * 0.75f;
            if (p > most) size = (float)((last - (p - most)) / last * size);
            const float span = (float)((ld)steps - 1.0f);
            float angle = (float)((ld)p / span * 5.654866695404053f - 1.5707963705062866f);
            const int wide = I(W(s + 0x10) + 0x364) != 0;
            if (kind == 4 || kind == 22 || kind == 69 || kind == 66) angle = (float)((ld)p * 4.084070205688477f / span - 1.8849557638168335f);
            p = (float)(x87_fsin(angle) * (wide ? 3.5f : 2.5f) - 1.0f);
            float x = (float)(x87_fcos(angle) * 2.3f);
            if (wide) x = (float)(x87_fcos(angle) * 3.3f);
            arc_place(SITES(0x411868, 0x41187f, 0x41189c, 0x4118ae, 0x4118cb, 0x4118f4, 0x411923, 0x41195b, 0x411987, 0x4119a4, 0x4119bd, 0x4119da, 0x4119ff, 0x411a16),
                at, arc, s, weapon_way(kind, 2, 3, s + 0x10), x, p);
            scaled(0x411a2a, 0x411a41, at, size, size, size);
            faced(0x411a55, at);
            turned(0x411a72, AXIS_Z, 0x411a89, at, bits((ld)I(s + 0x94) * 0.2f));
            placed(at);
            if (!B(0x9c48f1bu) && !B(0x9c48f1cu)) {
                const uint32_t q = 0x57f340u + 96u * (uint32_t)look;
                coloured(q, 4, 0xffffffffu);
                strip(q, 2);
            } else {
                int32_t n = I(s + 0x94) - nth;
                n = n < 0 ? 0 : under(n, 7);
                small((float)(32 * n), B(0x9c48f1cu) ? 192.0f : 224.0f);
                coloured(CELL, 4, 0xffffffffu);
                strip(CELL, 2);
            }
        }
    }
    if (B(0x9c48f1cu) || B(0x9c48f1bu)) bound_texture(CLOUDS);
    for (int32_t i = 0; i != SHOTS; i++) {           /* the same for enemies' */
        const uint32_t s = SHOT(i);
        const int32_t kind = I(s);
        if (kind != 51 && kind != 52 && kind != 53) continue;
        const float thick = (float)((ld)F(s + 0xfc) * 0.0018f), tail = (float)((ld)I(s + 0x94) * 10.0f - 50.0f);
        int32_t all = 1, nth = 0;
        for (int32_t k = 0; k != 100; k++) if (!((ld)k < tail) && !((ld)k > (ld)I(s + 0x94) * 10.0f)) all++;
        for (int32_t k = 0; k != 100; k++) {
            const float p = (float)k;
            const ld head = (ld)I(s + 0x94) * 10.0f;
            if (head - 50.0f > p || p > head) continue;
            nth++;
            moved_to(0x411d2a, at, s + 0x58);
            float size = (float)((((ld)nth / all + 0.2f) * thick) * 1.8f);
            if (p > 75.0f) size = (float)((25.0f - ((ld)p - 75.0f)) * size * 0.04f);
            ld angle = (ld)p * 0.010101010091602802f * 5.654866695404053f - 1.5707963705062866f;
            if (kind == 53) angle = (ld)p * 4.084070205688477f * 0.010101010091602802f - 1.8849557638168335f;
            const float y = (float)(x87_fsin(angle) * 2.5f - 1.0f), x = (float)(x87_fcos(angle) * 2.3f);
            arc_place(SITES(0x411dde, 0x411df5, 0x411e12, 0x411e24, 0x411e41, 0x411e6a, 0x411e99, 0x411ed1, 0x411efd, 0x411f1a, 0x411f33, 0x411f50, 0x411f75, 0x411f8c),
                at, arc, s, weapon_way(kind, 51, 52, s + 0x14), x, y);
            scaled(0x411fa0, 0x411fb7, at, size, size, size);
            faced(0x411fcb, at);
            turned(0x411fe8, AXIS_Z, 0x411fff, at, bits((ld)I(s + 0x94) * 0.2f));
            placed(at);
            coloured(0x57f340u, 4, 0xffffffffu);
            strip(0x57f340u, 2);
        }
    }
}

/* ---- shots that are one quad ---- */
static void shot_quad(uint32_t s)
{
    float at[16];
    const int32_t kind = I(s), t = I(s + 0x94);
    const ld size = F(s + 0xfc);
    const uint32_t p = s + 0x58;
    uint32_t q = CELL;
    if (kind == 0 || kind == 5) return;
    if (kind == 30 || kind == 36 || kind == 42) {
        const float z = (float)(size * 0.004f);
        put_spun(SITES(0x412990, 0x4129a4, 0x4129bb, 0x4129cf, 0x4129e3, 0x4129fa), at, p, z, W(s + 0x90));
        coloured(CELL, 4, grey(fades(under(t << 4, 255), t, kind == 42 ? 224 : 128, 8)));
        if (kind == 36) picture(U(224.5), U(32.5), U(255.5), U(63.5)); else picture(U(160.5), U(32.5), U(191.5), U(63.5));
    } else if (kind == 39) {                         /* crossed */
        const float z = (float)(size * 0.012f);
        int32_t c = fades(under(t << 4, 255), t, 10, 32);
        if (c < 0) c = 0;
        coloured(CELL, 4, grey(c));
        picture(U(96.5), U(223.5), U(159.5), U(192.5));
        for (int32_t k = 0; k != 2; k++) {
            put(SITES(0x4121c2, 0x4121d2, 0x4121e9), at, p, z);
            turned(0x4121fd, AXIS_Y, 0x412214, at, W(s + 0x8c));
            turned(0x412235, AXIS_Z, 0x41224c, at, bits((ld)k * 1.5707963705062866f - 0.7853981852531433f));
            turned(0x41225e, AXIS_X, 0x412275, at, QUARTER);
            drawn(CELL, at);
        }
        return;
    } else if (kind == 41) {
        const float z = (float)(size * 0.012f);
        int32_t c = fades(under(t << 4, 255), t, 300, 32);
        if (c < 0) c = 0;
        coloured(CELL, 4, grey(c));
        picture(U(96.5), U(223.5), U(159.5), U(192.5));
        moved_to(0x41238e, at, p);
        turned(0x4123a2, AXIS_Y, 0x4123b9, at, W(s + 0x8c));
        scaled(0x4123da, 0x4123f1, at, (float)((ld)z * 0.5f), z, z);
        turned(0x412403, AXIS_X, 0x41241a, at, QUARTER);
    } else if (kind == 20 || kind == 29 || kind == 47 || kind == 48) {
        const float z = (float)(size * 0.004f);
        put_spun(SITES(0x412803, 0x412817, 0x41282e, 0x412842, 0x412856, 0x41286d), at, p, z, W(s + 0x90));
        const int32_t n = under(t / 3, 4), c = fades(under(t << 4, 255), t, kind == 20 ? 48 : 224, 8);
        coloured(CELL, 4, kind == 20 ? tint(c, c / 4, c / 4) : tint(c / 4, c, c / 4));
        small((float)(32 * n), 32.0f);
    } else if (kind == 14) {
        const float z = (float)(size * 0.002f);
        put(SITES(0x412477, 0x41248b, 0x4124a2), at, p, z);
        turned(0x4124b6, AXIS_Y, 0x4124cd, at, W(s + 0x8c));
        turned(0x4124e1, AXIS_X, 0x4124f8, at, W(s + 0x88));
        coloured(CELL, 4, grey(t > 112 ? 3839 - (t << 5) : 255));
        picture(U(0.5), U(192.5), U(63.5), U(255.5));
    } else if (kind == 18 || kind == 55) {
        float z = (float)(size * 0.002f);
        if (kind == 18) z = (float)((ld)z + z);
        put_faced(SITES(0x412759, 0x41276d, 0x412784, 0x412798), at, p, z);
        q = SHEET(0);
        coloured(q, 4, 0xffffffffu);
    } else if (kind == 1 || kind == 40) {
        const float z = (float)(size * 0.002f);
        put_spun(SITES(0x4125db, 0x4125ef, 0x412606, 0x41261a, 0x41262e, 0x412645), at, p, z, W(s + 0x90));
        coloured(CELL, 4, 0xff7f7f7fu);
        small((float)(32 * under(t / 3 % 4, 7)), 0.0f);
    } else return;
    drawn(q, at);
}

/* ---- effects under the rest ---- */
/* how much of an effect that ends (kinds 65, 114: from 30; the other: from 230) is left */
static float ending(int32_t kind, int32_t t)
{
    if (kind == 98) return 1.0f;
    const int32_t from = kind == 65 || kind == 114 ? 30 : 230;
    return t <= from ? 1.0f : (float)(1.0f - (ld)(t - from) * 0.05f);
}
static void rings(uint32_t e)                        /* two rings on the ground, half a beat apart */
{
    float at[16];
    picture(U(192.5), U(128.5), U(255.5), U(191.5));
    const float left = ending(I(e + 0x30), I(e + 0x34));
    for (int32_t k = 0; k != 2; k++) {
        const int32_t t = I(e + 0x34) - (k == 0 ? 14 : 0);
        if (t < 0) continue;
        const int32_t beat = t % 28, a = ftol((ld)(beat > 16 ? (28 - beat) << 3 : 96) * left);
        if (a <= 0) continue;
        const float z = (float)(((ld)beat * 0.0005f + 0.0015f) * F(e + 0x38));
        moved(0x412f44, at, W(e), bits((ld)F(e + 4) + 0.2f), W(e + 8));
        scaled(0x412f58, 0x412f6f, at, z, z, z);
        turned(0x412f81, AXIS_X, 0x412f98, at, QUARTER);
        const int32_t hue = I(e + 0x3c);
        coloured(CELL, 4, hue == 0 ? tint(a / 4, a, a / 4) : hue == 1 ? tint(a, a, a / 4) : hue == 2 ? tint(a, a / 2, a / 4) : tint(a / 2, a / 2, a));
        drawn(CELL, at);
    }
}
static void under_quad(uint32_t e)
{
    float at[16];
    const int32_t kind = I(e + 0x30), t = I(e + 0x34);
    const ld size = F(e + 0x38);
    if (kind == 79 || kind == 88) {
        const float z = (float)(size * 0.001f);
        put_faced(SITES(0x4132d0, 0x4132e4, 0x4132fb, 0x41330f), at, e, z);
        if (kind == 88) shifted(0x413340, 0x413357, at, bits(x87_fsin(F(e + 0x1c)) * 1000.0f), 0, bits(x87_fcos(F(e + 0x1c)) * 1000.0f));
        int32_t c = under(t << 4, 255);
        if (t >= I(e + 0x44) - 8 && (c += (I(e + 0x44) - t) * 8 - 64) <= 0) return;
        coloured(0x57d8a0u, 4, grey(c));
        drawn(0x57d8a0u, at);
    } else if (kind == 90) {
        if (t < 0) return;
        const float tall = (float)(size * 0.02f), z = (float)((ld)tall * 0.4f);
        moved_to(0x412b95, at, e);
        scaled(0x412bc4, 0x412bdb, at, z, (float)((ld)tall * -4.0f), z);
        faced(0x412bef, at);
        turned(0x412c03, AXIS_Z, 0x412c1a, at, W(e + 0x20));
        int32_t c = fades(under(t << 4, 255), t, 32, 16);
        if (c < 0) c = 0;
        picture(U(64.5), U(192.5), U(95.5), U(255.5));
        coloured(CELL, 4, grey(c));
        drawn(CELL, at);
    } else if (kind == 86) {
        const float z = (float)(size * 0.0005f);
        put_faced(SITES(0x412d1b, 0x412d2f, 0x412d46, 0x412d5a), at, e, z);
        shifted(0x412d80, 0x412d97, at, bits(x87_fsin((ld)t * 0.1f) * 300.0f), 0, 0);
        coloured(0x57f1c0u, 4, 0xffc8c8c8u);
        drawn(0x57f1c0u, at);
    } else if (kind == 66 || kind == 107) {
        const float z = kind == 107 ? (float)(((ld)t * 0.001f + 0.05f) * size) : (float)(((ld)t * 0.002f + 0.01f) * size);
        put(SITES(0x4130f5, 0x413109, 0x413120), at, e, z);
        int32_t c = 255;
        if (kind == 107) {
            turned(0x413139, AXIS_Z, 0x413150, at, W(e + 0x20));
            turned(0x413164, AXIS_X, 0x41317b, at, W(e + 0x18));
            turned(0x41318f, AXIS_Y, 0x4131cc, at, W(e + 0x1c));
            c = (t > 128 ? 1279 - 8 * t : 255) / 2;
        } else {
            turned(0x4131b5, AXIS_X, 0x4131cc, at, QUARTER);
            if (t > 8) c = 511 - (t << 5);
        }
        if (c < 0) return;
        coloured(CELL, 4, grey(c));
        picture(U(192.5), U(128.5), U(255.5), U(191.5));
        drawn(CELL, at);
    } else if (kind == 65 || kind == 97 || kind == 114 || kind == 98) rings(e);
}

/* ---- who is paralysed ---- */
static void paralysis_bolts(void)                    /* two bolts beside her, and beside each paralysed actor */
{
    float at[16];
    coloured(CELL, 4, 0xffffffffu);
    if (I(0x9c48f54u) != 0) {
        tall_cell(I(0x9c48edcu) / 4 % 6, 64);
        for (int32_t k = 0; k != 2; k++) {
            const ld side = ((ld)k * 4.0f - 2.0f) * 0.6f;
            moved(0x4134ed, at, bits(x87_fcos(SWAY) * side + F(0x9c48d90u)), bits((ld)F(0x9c48d94u) + 2.0f), bits(x87_fsin(SWAY) * side + F(0x9c48d98u)));
            scaled(0x413509, 0x413520, at, 0.002f, 0.004f, 0.002f);
            faced(0x413534, at);
            drawn(CELL, at);
        }
    }
    for (uint32_t a = 0x5807f4u; a != 0x5d97f4u; a += 2848) {
        if (I(a - 0x6a0) != 1 || I(a) == 0 || I(a - 0x20) > 0) continue;
        const uint32_t kind = 0x5249f8u + 100u * (uint32_t)I(a - 0x6a4);
        tall_cell(I(a - 0x730) / 4 % 6, 64);
        for (int32_t k = 0; k != 2; k++) {
            const ld side = ((ld)k * 4.0f - 2.0f) * F(kind + 0x24);
            moved(0x413685, at, bits(x87_fcos(SWAY) * side + F(a - 0x6d8)), bits((ld)F(kind + 0x2c) * F(kind + 0x24) + F(a - 0x6d4)), bits(x87_fsin(SWAY) * side + F(a - 0x6d0)));
            scaled(0x4136a1, 0x4136b8, at, 0.002f, 0.004f, 0.002f);
            faced(0x4136cc, at);
            drawn(CELL, at);
        }
    }
}

/* ---- flames, columns, sparks ---- */
static void spark_cell(uint32_t q, int32_t n)        /* a 32 x 64 spark, a texel and a half in */
{
    F(q + 20) = U(192.5); F(q + 44) = U(255.5); F(q + 68) = U(192.5); F(q + 92) = U(255.5);
    F(q + 16) = F(q + 40) = U(32 * n + 1.5);
    F(q + 64) = F(q + 88) = U(32 * n + 30.5);
}
static void flame(uint32_t e, int32_t i)
{
    float at[16];
    const int32_t kind = I(e + 0x30), t = I(e + 0x34), end = I(e + 0x44);
    const ld size = F(e + 0x38);
    if (kind == 18 || kind == 84) {
        const float z = (float)(size * 0.08f);
        bound_texture(SPARKS);
        put_faced(SITES(0x413780, 0x413794, 0x4137ab, 0x4137bf), at, e, z);
        int32_t c = under(t << 5, 155);
        if (kind == 84) c = fades(c, t, 100, 8);
        else if (end > 0) c += ftol((ld)end * 0.01666666753590107f * -155.0f);
        if (c < 0) return;
        placed(at);
        coloured(CELL, 4, grey(c));
        large((t / 4 + I(e + 0x40)) % 10, 1.0, 63.5);
        strip(CELL, 2);
    } else if (kind == 76) {
        const float tall = (float)(((ld)t * 0.001f + 0.1f) * size), wide = (float)((ld)tall * 0.5f);
        bound_texture(SPARKS);
        moved_to(0x413975, at, e);
        turned(0x413989, AXIS_Y, 0x4139a0, at, W(e + 0x1c));
        scaled(0x4139c6, 0x4139dd, at, wide, tall, wide);
        coloured(0x57d900u, 20, grey(fades(under(t << 5, 255), t, 24, 16)));
        placed(at);
        strip(0x57d900u, 18);
    } else if (kind == 85) {
        const float wide = (float)(size * 0.04f), tall = (float)(size * 0.3f);
        bound_texture(SPARKS);
        moved_to(0x413a99, at, e);
        turned(0x413ab3, AXIS_Y, 0x413aca, at, bits((ld)F(e + 0x1c) * 0.1f));
        scaled(0x413ae2, 0x413af9, at, wide, tall, wide);
        const uint32_t c = grey(fades(under(t << 5, 255), t, 128, 16));
        const int32_t slid = t % 16 * 4;
        for (uint32_t v = 0x57e5c0u; v != 0x57e7a0u; v += 48) {
            W(v + 12) = 0xff000000u; F(v + 20) = U(slid + 128.5);
            W(v + 36) = c; F(v + 44) = U(slid + 191.5);
        }
        placed(at);
        strip(0x57e5c0u, 18);
    } else if (kind == 75) {
        const float tall = (float)(((ld)t * 0.001f + 0.1f) * size), wide = (float)((ld)tall * 0.5f);
        moved_to(0x413bec, at, e);
        turned(0x413c00, AXIS_Y, 0x413c17, at, W(e + 0x1c));
        scaled(0x413c3d, 0x413c54, at, wide, tall, wide);
        bound_texture(SPARKS);
        const int32_t c = fades(under(t << 5, 255), t, end + 24, 16);
        coloured(0x57f760u, 20, tint(c, c / 2, c / 4));
        placed(at);
        strip(0x57f760u, 18);
    } else if (kind == 29 || kind == 95) {
        const float z = (float)(size * 0.015f);
        bound_texture(SPARKS);
        put_spun(SITES(0x413d33, 0x413d47, 0x413d5e, 0x413d72, 0x413d86, 0x413d9d), at, e, z, W(e + 0x20));
        int32_t c = 155;
        if (kind == 29 && end > 0) c -= ftol((ld)end * 0.01666666753590107f * 155.0f);
        coloured(CELL, 4, grey(c));
        tall_cell((t + i) / 3 % 6, 192);
        drawn(CELL, at);
    } else if (kind == 74) {
        float from[3], to[3], tall;
        int32_t c = 255;
        if (t < 0) return;
        tall = (float)((ld)t * 0.01f);
        if ((ld)t * 0.01f > 0.015f) tall = 0.015f;
        ld wide = 0.02f;
        if (t > 16 && !((wide = 0.02f - (ld)(t - 16) * 0.002f) > 0.0f)) return;
        const float w = (float)(wide * F(e + 0x38) * 0.714f);
        tall = (float)((ld)tall * F(e + 0x38) * 4.41f);
        if (t > 32 && (c = 767 - (t << 4)) < 0) return;
        bound_texture(SPARKS);
        ahead(e, from, to);
        aimed(SITES(0x413ff7, 0x414008), at, P(from), to, from);
        scaled(0x414029, 0x414040, at, w, tall, (float)((ld)tall + tall));
        placed(at);
        coloured(0x57f100u, 4, grey(c));
        spark_cell(0x57f100u, (t + 2 * i) / 3 % 6);
        drawn(0x57f100u, at);
    }
}
static void shot_flames(uint32_t s, int32_t i)
{
    float at[16], from[3], to[3];
    const int32_t kind = I(s), t = I(s + 0x94);
    if (kind == 73 || kind == 74) {                  /* a path of forty flames */
        bound_texture(SPARKS);
        for (int32_t k = 0; k != 40; k++) {
            const ld far = k;
            moved(0x4141e5, at, bits(x87_fsin(F(s + 0x8c)) * far * 1.5f + F(s + 0x58)), bits((ld)F(s + 0x5c) + 1.0f),
                bits((ld)F(s + 0x60) - x87_fcos(F(s + 0x8c)) * far * 1.5f));
            scaled(0x414224, 0x41423b, at, 0.008f, (float)(((ld)(3515 * k % 20) * 0.025f + 1.0f) * 0.008f), 0.008f);
            faced(0x41424f, at);
            const int32_t since = t - 2 * k;
            if (since <= 0) continue;
            int32_t c = under(since << 5, 155);
            if (since > 200) c += (100 - since) * 8;
            if (c < 0) continue;
            placed(at);
            coloured(CELL, 4, grey(c));
            large((since / 4 + I(s + 0x98) + 7 * k) % 10, 1.0, 63.5);
            strip(CELL, 2);
        }
    }
    if (kind == 70) {
        if (t < 60 || t > 90) return;
        bound_texture(SPARKS);
        ahead(s + 0x58, from, to);
        aimed(SITES(0x41447d, 0x41448e), at, s + 0x58, to, from);
        scaled(0x4144aa, 0x4144c1, at, 0.015f, 0.015f, 0.08f);
        turned(0x4144db, AXIS_Z, 0x4144f2, at, bits((ld)I(s + 0x98) * -0.7853981852531433f));
        coloured(0x57f100u, 4, 0xffffffffu);
        for (int32_t k = 0; k != 4; k += 2) {
            spark_cell(0x57f100u, (3 * i + k + t) / 3 % 6);
            F(0x57f114u) = F(0x57f144u) = U(193.5); F(0x57f12cu) = F(0x57f15cu) = U(254.5);
            drawn(0x57f100u, at);
        }
    } else if (kind == 19 || kind == 43) {
        bound_texture(SPARKS);
        ahead(s + 0x58, from, to);
        aimed(SITES(0x414698, 0x4146a9), at, s + 0x58, to, from);
        scaled(0x4146c5, 0x4146dc, at, 0.015f, 0.015f, 0.1f);
        turned(0x4146f6, AXIS_Z, 0x41470d, at, bits((ld)I(s + 0x98) * -0.7853981852531433f));
        coloured(0x57f100u, 4, 0xffffffffu);
        spark_cell(0x57f100u, (t + 2 * i) / 3 % 6);
        F(0x57f114u) = F(0x57f144u) = U(193.5); F(0x57f12cu) = F(0x57f15cu) = U(254.5);
        drawn(0x57f100u, at);
    }
}
static void puff(uint32_t e)                         /* 91 */
{
    float at[16];
    bound_texture(W(0x9e0d808u));
    const int32_t t = I(e + 0x34), look = I(e + 0x44);
    if (t <= 0) return;
    int32_t c = fades(under(t << 5, 255), t, 16, 16);
    if (c < 0) return;
    float z = (float)(((ld)t * 0.005f + 0.04f) * F(e + 0x38)), u = 0, v = 0;
    if (look == 1) { z = (float)((ld)z * 0.6f); c /= 2; u = v = 64; }
    else if (look == 2) { z = (float)((ld)z * 0.4f); c /= 2; v = 64; }
    put_faced(SITES(0x4148e5, 0x4148f9, 0x414910, 0x414924), at, e, z);
    coloured(CELL, 4, grey(c));
    picture(U(u + 0.5), U(v + 0.5), U(u + 63.5), U(v + 63.5));
    drawn(CELL, at);
}
static void blast(uint32_t e)                        /* 15, 106, 113 */
{
    float at[16];
    const int32_t t = I(e + 0x34), slow = I(e + 0x30) != 15, from = t < 0 ? 0 : t;
    float z = (float)(((ld)from * 0.001f + 0.01f) * F(e + 0x38));
    if (slow) z = (float)(((ld)from * 0.0001f + 0.04f) * F(e + 0x38));
    bound_texture(W(0x9e56918u));
    put_spun(SITES(0x414aa1, 0x414ab5, 0x414acc, 0x414ae0, 0x414af4, 0x414b0b), at, e, z, W(e + 0x20));
    int32_t c = 255, n = t;
    if (!slow) { if (t > 8) c = 511 - (t << 5); }
    else {
        n = t / 4 + 4;
        if (n < 4) n = 4;
        if (t > 96) c = 1023 - 8 * t;
    }
    n = n < 0 ? 0 : under(n, 15);
    placed(at);
    coloured(CELL, 4, grey(c));
    large(n, 0.5, 63.5);
    strip(CELL, 2);
}

/* ---- shots over them ---- */
static void fire_wall(uint32_t s)                    /* 35 */
{
    float at[16];
    const int32_t t = I(s + 0x94);
    const uint32_t p = s + 0x58;
    const ld grown = t > 32 ? (ld)(under(t, 136) - 32) * 0.0005f + 0.05f : 0.05f;
    const float z = (float)(grown * F(s + 0xfc));
    int32_t c = under(t << 4, 255);
    const int32_t end = ftol((ld)F(s + 0xb4) * 136.0f - 32.0f);
    if (t > end && (c += (end - t) * 8) < 0) return;
    coloured(0x57d028u, 20, grey(c));
    float open = (float)((ld)(320 - t) * 0.04f);
    if ((ld)(320 - t) * 0.04f < 3.0f) open = 3.0f;
    const float rise = (float)((ld)t * 0.1f / F(s + 0xb4) - 10.0f);
    for (int32_t k = 0; k != 10; k++) {
        const float angle = (float)((ld)I(s + 0x94) * 0.025f + (ld)k * 0.7853981852531433f);
        const ld high = (ld)(k % 3 * 4) + 25.0f;
        for (int32_t n = 0; n != 10; n++) {
            const uint32_t v = 0x57d028u + 48u * (uint32_t)n;
            const ld out = x87_fsin((ld)(2 * k + 10 * n + I(s + 0x94)) * 0.06283185631036758f) * 2.5f + 50.0f;
            const float f = (float)n;
            const ld by = (ld)n * open * 0.031415928155183792f;
            const float a = (float)(-0.40840703f - by);
            const ld b = 0.40840703f - by;
            F(v) = (float)(x87_fsin(a) * out); F(v + 8) = (float)(x87_fcos(a) * out);
            F(v + 24) = (float)(x87_fsin(b) * out); F(v + 32) = (float)(x87_fcos(b) * out);
            F(v + 4) = F(v + 28) = (float)(high * f);
        }
        moved(0x41547c, at, W(p), bits((ld)rise * F(s + 0xfc) + F(p + 4)), W(p + 8));
        turned(0x41548e, AXIS_Y, 0x4154a5, at, bits(angle));
        scaled(0x4154b5, 0x4154cc, at, z, z, z);
        placed(at);
        strip(0x57d028u, 18);
    }
    const float foot = (float)((ld)F(s + 0xfc) * 0.02f);
    moved(0x41553f, at, W(p), bits((ld)F(p + 4) + 0.2f), W(p + 8));
    scaled(0x415553, 0x41556a, at, foot, foot, foot);
    turned(0x41557c, AXIS_X, 0x415593, at, QUARTER);
    c = 255;
    const int32_t stop = ftol((ld)F(s + 0xb4) * 136.0f - 32.0f);
    if (I(s + 0x94) > stop && (c = (stop - I(s + 0x94)) * 8 + 255) < 0) return;
    coloured(SHEET(0), 4, grey(c));
    drawn(SHEET(0), at);
}
static void shot_glow(uint32_t s)
{
    float at[16];
    const int32_t kind = I(s), t = I(s + 0x94);
    const ld size = F(s + 0xfc);
    const uint32_t p = s + 0x58;
    if (kind == 44) {
        const float z = (float)(((ld)t * 0.0002f + 0.01f) * size);
        put_faced(SITES(0x414d34, 0x414d48, 0x414d5f, 0x414d73), at, p, z);
        const uint32_t q = SHEET(I(0x9b27350u) == 0 ? 3 : 1);
        coloured(q, 4, 0xffffffffu);
        drawn(q, at);
    } else if (kind == 49) {
        const float z = (float)(size * 0.03f);
        put_faced(SITES(0x414e0e, 0x414e22, 0x414e39, 0x414e4d), at, p, z);
        coloured(0x57eaa0u, 4, 0xffffffffu);
        drawn(0x57eaa0u, at);
    } else if (kind == 12 || kind == 57 || kind == 61 || kind == 46 || kind == 45 || kind == 72) {
        const float z = (float)(size * 0.005f);
        put_faced(SITES(0x4151fa, 0x41520e, 0x415225, 0x415239), at, p, z);
        coloured(0x57ea40u, 4, 0xffffffffu);
        drawn(0x57ea40u, at);
    } else if (kind == 70) {
        const float z = (float)(size * 0.02f);
        moved(0x414f0c, at, W(s + 0x70), bits((ld)F(s + 0x74) + 0.002f), W(s + 0x78));
        scaled(0x414f20, 0x414f37, at, z, z, z);
        turned(0x414f49, AXIS_X, 0x414f60, at, QUARTER);
        int32_t c = fades(under(4 * t, 128), t, 90, 8);
        if (c < 0) c = 0;
        coloured(0x57ea40u, 4, grey(c));
        drawn(0x57ea40u, at);
    } else if (kind == 10 || kind == 50) {           /* a ray: thin, then open, then thin again */
        float from[3], to[3];
        ld open = 0.1f;
        if (kind == 10) {
            if (t < 30) open = 0.001f;
            else if (t < 45) open = (ld)(t - 30) * 0.0012666665716096759f + 0.001f;
            else if (t < 60) open = 0.02f;
            else if (t < 75) open = 0.02f - (ld)(t - 60) * 0.0013333333190530539f;
        } else {
            if (t < 0) return;
            if (t < 60) open = 0.001f;
            else if (t < 90) open = (ld)(t - 60) * 0.0006333332858048379f + 0.001f;
            else if (t < 120) open = 0.02f;
            else if (t < 150) open = 0.02f - (ld)(t - 120) * 0.0006666666595265269f;
        }
        const float z = (float)(open * 0.1f);
        ahead(p, from, to);
        aimed(SITES(0x415164, 0x415175), at, p, to, to);
        scaled(0x41518d, 0x4151a4, at, z, z, 0.6f);
        drawn(0x57f160u, at);
    } else if (kind == 35) fire_wall(s);
}

/* ---- the effects by kind ---- */
/* the width a flash has left: a share that shrinks from tick `from` on; 0 or less = gone */
static ld thinner(ld first, int32_t t, int32_t from) { return t > from ? first - (ld)(t - from) * 0.001f : first; }

static void cones(uint32_t e)                        /* 65, 97, 114: four cones of light */
{
    float at[16];
    const float z = (float)((ld)F(e + 0x38) * 0.025f);
    moved_to(0x41586e, at, e);
    turned(0x415888, AXIS_Y, 0x41589f, at, bits((ld)I(e + 0x34) * 0.03f));
    scaled(0x4158b3, 0x4158ca, at, z, z, z);
    placed(at);
    const float left = ending(I(e + 0x30), I(e + 0x34));
    for (int32_t k = 0; k != 4; k++) {
        const int32_t t = I(e + 0x34) - (k < 2 ? 14 : 0);
        if (t < 0) continue;
        const int32_t beat = t % 28;
        const float grown = (float)((ld)beat * F(e + 0x38) * 0.08f);
        const int32_t a = ftol((ld)(beat > 16 ? (28 - beat) << 3 : 96) * left);
        if (a <= 0) continue;
        const ld high = (k & 1) == 0 ? (ld)grown * 160.0f : (ld)grown * 96.0f;
        const ld top = (k & 1) == 0 ? 64.0f : (ld)grown * 64.0f + 96.0f, foot = (k & 1) == 0 ? 64.0f : 96.0f;
        for (int32_t n = 0; n != 10; n++) {
            const uint32_t v = 0x57dae0u + 48u * (uint32_t)n;
            const float angle = (float)((ld)n * 0.6981317400932312f);
            const ld sine = x87_fsin(angle), cosine = x87_fcos(angle);
            const float fs = (float)sine, fc = (float)cosine;
            F(v) = (float)(sine * top); F(v + 4) = (float)high; F(v + 8) = (float)(cosine * top);
            F(v + 24) = (float)(fs * foot); F(v + 28) = 0.0f; F(v + 32) = (float)(fc * foot);
            const int32_t hue = I(e + 0x3c);
            W(v + 12) = W(v + 36) = hue == 0 ? tint(a / 2, a, a / 2) : hue == 1 ? grey(a) : hue == 2 ? tint(a, a / 2, a / 2) : tint(a / 2, a / 2, a);
        }
        strip(0x57dae0u, 18);
    }
}
static void flash(uint32_t e, int32_t i)             /* 1 .. 3, 64, 82, 83, 93, 94, 102, 115, 119, 148 */
{
    float at[16], tall = 0.015f;
    const int32_t kind = I(e + 0x30), t = I(e + 0x34);
    if (t < 0) return;
    ld left = 0.02f;
    if (kind == 93) left = thinner(left, t, 16);
    else if (kind == 94) {
        left = 0.1f;
        if (t > 8) { left = 0.1f - (ld)(t - 8) * 0.01f; tall = (float)((ld)(t - 8) * 0.01f + 0.015f); }
    } else left = thinner(left, t, 8);
    if (!(left > 0.0f)) return;
    float wide = (float)(left * F(e + 0x38) * 0.294f);
    tall = (float)((ld)tall * F(e + 0x38) * 6.93f);
    if (kind == 64) { wide = (float)((ld)wide * 1.5f); tall = (float)((ld)tall * 0.8f); }
    if (kind == 102) wide = (float)((ld)wide * 0.125f);
    if (kind == 115) { wide = (float)((ld)wide * 0.125f); tall = (float)((ld)tall * 0.5f); }
    int32_t c = 255;
    if (kind == 83) { tall = (float)((ld)tall * 3.0f); c = fades(under(t << 5, 255), t, 16, 32); }
    else if (kind == 93) c = under(t << 4, 255);
    else if (t > 8) c = 511 - (t << 5);
    if (c < 0) return;
    beam(SITES(0x418be4, 0x418bf5, 0x418c16, 0x418c28, 0x418c3f, 0x418c56), at, e, wide, tall);
    placed(at);
    const uint32_t q = kind == 1 || kind == 102 ? SHEET(2) : kind == 119 || kind == 148 ? 0x57e560u : kind == 94 ? SHEET(i & 1 ? 4 : 0)
        : kind == 83 || kind == 115 ? SHEET(0) : kind == 82 || kind == 2 || kind == 64 ? 0x57d208u : kind == 93 ? 0x57d3e8u : 0x57d268u;
    coloured(q, 4, grey(c));
    strip(q, 2);
}
/* turned as the effect is: about z, y, x */
static void posed(const uint32_t s[6], float *at, uint32_t e)
{
    turned(s[0], AXIS_Z, s[1], at, W(e + 0x20));
    turned(s[2], AXIS_Y, s[3], at, W(e + 0x1c));
    turned(s[4], AXIS_X, s[5], at, W(e + 0x18));
}
static void charge(uint32_t e)                       /* 33: the disc of a spell that is being held */
{
    float at[16];
    const int32_t t = I(e + 0x34), held = I(0x9b27360u), shot = I(e + 0x44);
    const ld size = F(e + 0x38);
    float z = (float)(((ld)I(0x9c48e04u) * 0.00075f + 0.002f) * size);
    if (shot != -1) z = (float)(((ld)I(SHOT(shot) + 0x94) * 0.0002f + 0.005f) * size);
    else if (held > 0) z = (float)(((ld)under(held, 60) * 0.00005f + 0.002f) * size);
    moved_to(0x416a96, at, e);
    posed(SITES(0x416aaa, 0x416ac1, 0x416ad5, 0x416aec, 0x416b00, 0x416b17), at, e);
    shifted(0x416b39, 0x416b50, at, W(e + 12), W(e + 16), W(e + 20));
    scaled(0x416b64, 0x416b7b, at, z, z, z);
    const int32_t c = fades(under(t << 5, 255), t, 24, 32), stone = STONE;
    if (held > 0 || shot != -1 || stone == 1) coloured(0x57cf38u, 10, grey(c));
    else if (stone == 0) coloured(0x57cf38u, 10, tint(c / 2, c, c / 2));
    else if (stone == 2) coloured(0x57cf38u, 10, tint(c, c / 2, c / 2));
    else if (stone == 3) coloured(0x57cf38u, 10, tint(c / 2, c / 2, c));
    placed(at);
    strip(0x57cf38u, 8);
}
static void charge_glow(uint32_t e)                  /* 32 */
{
    float at[16];
    const int32_t held = I(0x9b27360u), stone = STONE;
    const ld size = F(e + 0x38);
    float z = (float)(((ld)I(0x9c48e04u) * 0.00075f + 0.002f) * size);
    if (I(0x9b27358u) == 3) z = (float)(size * 0.008f);
    else if (held > 0) z = (float)(((ld)under(held, 60) * 0.00005f + 0.002f) * size);
    put_spun(SITES(0x416d7c, 0x416d90, 0x416da7, 0x416dbb, 0x416dcf, 0x416de6), at, e, z, W(e + 0x20));
    int32_t c = 255, n = 5;
    if (I(0x9b27358u) == 3) { c = 155; n = 3; }
    else if (held > 0) n = I(0x9b27350u) != 0 ? 1 : 3;
    else if (stone == 0) n = 3;
    else if (stone == 1) n = 6;
    else if (stone == 3) n = 2;
    coloured(SHEET(n), 4, grey(c));
    drawn(SHEET(n), at);
}
static void stones_light(uint32_t e)                 /* 110: the light on the twelve stones */
{
    static const float k_off[4][2] = { { -0.25f, 0.25f }, { 0.25f, 0.15f }, { -0.25f, -0.15f }, { 0.2f, -0.25f } };
    float at[16];
    const float z = (float)((ld)F(e + 0x38) * 0.001f);
    const int32_t from = I(e + 0x34);
    coloured(SHEET(3), 4, grey(from > 100 ? (116 - from) << 3 : 128));
    for (int32_t k = 0; k != 12; k++) {
        const int32_t t = I(e + 0x34);
        moved(0x416feb, at, bits(x87_fsin((ld)(10 * k + t) * 0.05f) * 0.4f + (ld)k_off[k % 4][0] * 0.5f + F(e)),
            bits(x87_fcos((ld)(30 * k + t) * 0.03f) * 0.4f + (ld)k_off[k % 4][1] * 0.5f + F(e + 4)), bits((ld)F(e + 8) + 0.5f));
        scaled(0x416ffb, 0x417012, at, z, z, z);
        faced(0x417026, at);
        drawn(SHEET(3), at);
    }
}
static void blade_ring(uint32_t e)                   /* 30, 46: eight blades round a point */
{
    float at[16];
    const int32_t wide = I(e + 0x30) == 46, t = I(e + 0x34);
    const float z = (float)((ld)F(e + 0x38) * 0.1f), x = (float)((ld)z * 0.4f);
    int32_t c = 255;
    if (wide) { if (t > 16) c = 383 - 8 * t; } else if (t > 8) c = 511 - (t << 5);
    if (c < 0) return;
    coloured(0x57e500u, 4, grey(c));
    for (int32_t k = 0; k != 8; k++) {
        const ld turn = (ld)k * 0.7853981852531433f;
        const float angle = (float)turn;
        const ld sine = x87_fsin(angle), cosine = x87_fcos(turn), now = I(e + 0x34);
        if (wide) {
            moved(0x417715, at, bits(sine * F(e + 0x38) * 22.0f + F(e)), bits(now * 0.01f + ((ld)F(e + 4) - 0.5f)), bits(cosine * F(e + 0x38) * 22.0f + F(e + 8)));
            turned(0x417727, AXIS_Y, 0x41773e, at, bits(angle));
            scaled(0x417768, 0x41777f, at, x, (float)(x87_fsin(now * 0.05609986931085587f) * 0.03f + 0.005f), z);
        } else {
            moved(0x4175a2, at, bits(sine + sine + F(e)), bits(now * 0.1f + ((ld)F(e + 4) - 0.5f)), bits(cosine + cosine + F(e + 8)));
            turned(0x4175b4, AXIS_Y, 0x4175cb, at, bits(angle));
            scaled(0x4175ed, 0x417604, at, x, (float)(now * 0.001f + 0.005f), z);
        }
        drawn(0x57e500u, at);
    }
}
static void blade_row(uint32_t e)                    /* 47, 48: nine bars that swing */
{
    float at[16];
    const int32_t side = I(0x9b2741cu), t = I(e + 0x44);
    if ((side == 1 || side == 2) && I(0x9b27398u) <= 900) return;
    const float z = (float)((ld)F(e + 0x38) * 0.12f), x = (float)((ld)z * 0.8f);
    float burst = 1.0f;
    const int32_t c = 2 * (t > 32 ? 2 * (96 - t) : 128) / 3;
    if (t > 32) burst = (float)(x87_fsin((ld)(t - 32) * 0.07363107800483704f) + 1.0f);
    coloured(0x57d840u, 4, I(e + 0x30) == 47 ? grey(c) : tint(c / 4, c, c));
    for (int32_t k = 0; k != 9; k++) {
        const uint32_t angle = W(e + 0x1c);
        moved_to(0x417d5e, at, e);
        turned(0x417d70, AXIS_Y, 0x417d87, at, angle);
        shifted(0x417db2, 0x417dc9, at, bits(((ld)k + k - 8.0f) * z * 100.0f), 0, 0);
        ld swing = x87_fsin((ld)(I(e + 0x34) + 8 * k) * 0.05609986931085587f) * 0.03f;
        if (swing < 0.0f) swing = -swing;
        scaled(0x417e17, 0x417e2e, at, x, (float)((swing * 0.4f + 0.02f) * burst), z);
        drawn(0x57d840u, at);
    }
}
static void glow(uint32_t e)                         /* 31, 100, 101, 104, 108, 109 */
{
    float at[16];
    const int32_t kind = I(e + 0x30), t = I(e + 0x34);
    const ld size = F(e + 0x38);
    float z = (float)(size * 0.005f);
    int32_t c = 127, larger = 0;
    if (kind == 100) z = (float)((ld)z * 1.5f);
    if (kind == 101) { c = t > 16 ? 767 - (t << 5) : 255; larger = 1; }
    else if (kind == 108) {
        ld grown = (ld)t * 0.03333333507180214f;
        if (!(grown < 1.0f)) grown = 1.0f;
        const float now = (float)t;
        z = (float)(grown * 0.005f * F(e + 0x38) + x87_fsin((ld)now * 0.2f) * 0.0012f);
        if (t > 150) c = under(2 * t - 173, 255);
    } else if (kind == 109) {
        const int32_t end = I(e + 0x44);
        c = 4 * t > 128 ? 127 : 4 * t;
        if (t > end - 32) c += (end - t) * 4 - 128;
        c /= 2;
    } else if (kind == 104) c = fades(under(8 * t, 255), t, 40, 32);
    else {
        if (t > 0) c = 127 - 4 * t;
        if (I(0x9b273ccu) == 2) { c += c; larger = 1; }
    }
    if (larger) z = (float)((ld)z * 3.0f);
    put_spun(SITES(0x418387, 0x41839b, 0x4183b2, 0x4183c6, 0x4183da, 0x4183f1), at, e, z, W(e + 0x20));
    placed(at);
    const uint32_t q = SHEET(kind == 109 ? 6 : kind == 31 || kind == 108 ? 3 : kind == 104 ? 4 : 1);
    coloured(q, 4, grey(c));
    strip(q, 2);
}
static void wave(uint32_t e)                         /* 51, 77, 81, 87 */
{
    float at[16];
    const int32_t kind = I(e + 0x30), t = I(e + 0x34);
    const ld size = F(e + 0x38), grown = (ld)t * 0.0015f;
    const float z = kind == 81 ? (float)((grown + 0.05f) * size) : (float)((grown + 0.002f) * size), x = (float)(size * 0.03f);
    moved_to(0x4184cd, at, e);
    posed(SITES(0x4184e1, 0x4184f8, 0x41850c, 0x418523, 0x418537, 0x41854e), at, e);
    scaled(0x418566, 0x41857d, at, x, z, z);
    int32_t c = under(t << 4, 255);
    if (kind == 87) c = fades(c, t, 128, 8);
    else if (kind == 81) c = fades(c, t, 24, 32) / 2;
    else c = fades(c, t, 32, 16);
    coloured(0x57fb20u, 20, kind == 51 || kind == 81 ? grey(c) : kind == 87 ? tint(c / 8, c / 8, c / 4) : tint(c, c / 3, c / 3));
    placed(at);
    strip(0x57fb20u, 18);
}
static void effect_quad(uint32_t e, int32_t i)
{
    float at[16];
    const int32_t kind = I(e + 0x30), t = I(e + 0x34);
    const ld size = F(e + 0x38);
    int32_t c = 255;
    switch (kind) {
    case 0: return;
    case 49: {
        if (t < 0) return;
        const ld left = thinner(0.02f, t, 8);
        if (!(left > 0.0f)) return;
        const float wide = (float)(left * size * 0.294f), tall = (float)(size * 0.06929999589920044f);
        if (t > 8 && (c = 511 - (t << 5)) < 0) return;
        beam(SITES(0x415767, 0x415778, 0x415799, 0x4157ab, 0x4157c2, 0x4157d9), at, e, wide, tall);
        placed(at);
        coloured(0x57e560u, 4, grey(c));
        strip(0x57e560u, 2);
        return;
    }
    case 65: case 97: case 114: cones(e); return;
    case 1: case 94: case 2: case 3: case 82: case 64: case 83: case 93: case 102: case 115: case 119: case 148: flash(e, i); return;
    case 105: {
        const ld left = thinner(0.02f, t, 96);
        if (!(left > 0.0f)) return;
        const float wide = (float)(left * size * 0.08400000631809235f), tall = (float)(size * 0.10394999384880066f);
        if (t > 96 && (c = 1023 - 8 * t) < 0) return;
        beam(SITES(0x415c98, 0x415ca9, 0x415cca, 0x415cdc, 0x415cf3, 0x415d0a), at, e, wide, tall);
        placed(at);
        coloured(SHEET(0), 4, grey(c));
        strip(SHEET(0), 2);
        return;
    }
    case 99: case 120: case 149: {
        if (t < 0) return;
        const ld left = thinner(kind == 149 ? 0.08f : 0.02f, t, 8);
        if (!(left > 0.0f)) return;
        const float wide = (float)(left * size * 0.294f), tall = (float)((kind == 149 ? (ld)0.03f : (ld)0.015f) * size * 6.93f);
        if (t > 8 && (c = 511 - (t << 5)) < 0) return;
        beam(SITES(0x4188dd, 0x4188ee, 0x41890f, 0x418921, 0x418938, 0x41894f), at, e, wide, tall);
        placed(at);
        const uint32_t q = SHEET(kind == 120 ? 6 : 2);
        coloured(q, 4, grey(c));
        strip(q, 2);
        return;
    }
    case 67: {
        const ld left = thinner(0.02f, t, 8);
        if (!(left > 0.0f)) return;
        const float wide = (float)(left * size * 0.294f), tall = (float)(size * 0.04724999517202377f);
        if (t > 8 && (c = 511 - (t << 5)) < 0) return;
        moved_to(0x415e0b, at, e);
        turned(0x415e1f, AXIS_Y, 0x415e36, at, W(e + 0x1c));
        scaled(0x415e4e, 0x415e65, at, wide, tall, wide);
        placed(at);
        coloured(0x57d268u, 4, grey(c));
        strip(0x57d268u, 2);
        return;
    }
    case 54: case 78: {
        float z = (float)(size * (kind == 78 ? 0.002f : 0.003f));
        const int32_t end = I(e + 0x40);
        if (t > end - 8) {
            z = (float)((ld)(end - t) * z * 0.125f);
            if ((c = ((end - t) << 5) - 1) < 0) return;
        }
        put_faced(SITES(0x41871f, 0x418733, 0x41874a, 0x41875e), at, e, z);
        placed(at);
        coloured(SHEET(0), 4, grey(c));
        strip(SHEET(0), 2);
        return;
    }
    case 63: {
        const float z = (float)(size * 0.0005f);
        put_faced(SITES(0x415efb, 0x415f0f, 0x415f26, 0x415f3a), at, e, z);
        shifted(0x415f60, 0x415f77, at, bits(x87_fsin((ld)t * 0.1f) * 300.0f), 0, 0);
        coloured(SHEET(5), 4, 0xffc8c8c8u);
        drawn(SHEET(5), at);
        return;
    }
    case 53: {
        const ld left = thinner(0.02f, t, 16);
        if (!(left > 0.0f)) return;
        const float wide = (float)(left * size * 0.154f), tall = (float)(size * 0.10394999384880066f);
        if (t > 32 && (c = 767 - (t << 4)) < 0) return;
        beam(SITES(0x4160cb, 0x4160dc, 0x4160fd, 0x41610f, 0x416126, 0x41613d), at, e, wide, tall);
        placed(at);
        coloured(SHEET(2), 4, grey(c));
        strip(SHEET(2), 2);
        return;
    }
    case 52:
        if (t < 0 || (c = under(t << 5, 255)) < 0) return;
        put_faced(SITES(0x4161d9, 0x4161f5, 0x41620c, 0x416220), at, e, 0.0025f);
        coloured(SHEET(2), 4, grey(c));
        drawn(SHEET(2), at);
        return;
    case 44: {
        if (t < 0) return;
        const ld left = thinner(0.03f, t, 8);
        if (!(left > 0.0f)) return;
        const float wide = (float)(left * size * 0.0294f), tall = (float)(size * 0.010394998826086521f);
        if (t > 8 && (c = 511 - (t << 5)) < 0) return;
        beam(SITES(0x416371, 0x416382, 0x4163a3, 0x4163b5, 0x4163cc, 0x4163e3), at, e, wide, tall);
        placed(at);
        coloured(SHEET(2), 4, grey(c));
        strip(SHEET(2), 2);
        return;
    }
    case 41: {
        float from[3], to[3], k[16];
        const float z = (float)(size * 0.01f);
        gc4(0x416456, 0x480fb3u, P(k), bits(size * 0.002f), bits(z), bits(z));
        if (t > 8 && (c = 511 - (t << 5)) < 0) return;
        coloured(0x57f9a0u, 4, grey(c));
        ahead(e, from, to);
        aimed(SITES(0x41652d, 0x416544), at, P(from), to, from);
        times(0x41655e, at, k);
        drawn(0x57f9a0u, at);
        return;
    }
    case 50: {
        const float z = (float)(size * 0.05f);
        moved_to(0x4165c2, at, e);
        posed(SITES(0x4165d6, 0x4165ed, 0x416601, 0x416618, 0x41662c, 0x416643), at, e);
        scaled(0x416657, 0x41666e, at, z, z, z);
        coloured(0x57fb20u, 20, grey(fades(under(t << 4, 255), t, 48, 16)));
        placed(at);
        strip(0x57fb20u, 18);
        return;
    }
    case 61: {
        if (t < 0) return;
        const float tall = (float)(size * 0.025f), wide = (float)((1.0f - x87_fcos((ld)I(e + 0x44) * 0.07853981852531433f)) * 0.04f + size * 0.01f);
        moved_to(0x416749, at, e);
        turned(0x41675d, AXIS_Z, 0x416774, at, W(e + 0x20));
        turned(0x416788, AXIS_Y, 0x41679f, at, W(e + 0x1c));
        scaled(0x4167b7, 0x4167ce, at, wide, tall, wide);
        c = under(t << 4, 95);
        coloured(0x57dea0u, 20, tint(2 * c / 3, 2 * c / 3, c));
        placed(at);
        strip(0x57dea0u, 18);
        return;
    }
    case 62: {
        const float z = (float)((ld)(48 - t) * 0.002f + size * 0.015f), x = (float)(size * 0.05f);
        moved_to(0x4168a2, at, e);
        turned(0x4168b6, AXIS_Y, 0x4168cd, at, W(e + 0x1c));
        turned(0x4168e1, AXIS_Z, 0x4168f8, at, W(e + 0x20));
        turned(0x41690c, AXIS_X, 0x416923, at, W(e + 0x18));
        scaled(0x41693b, 0x416952, at, x, z, z);
        c = fades(under(8 * t, 128), t, 32, 8);
        coloured(0x57fb20u, 20, tint(2 * c / 3, 2 * c / 3, c));
        placed(at);
        strip(0x57fb20u, 18);
        return;
    }
    case 51: case 81: case 77: case 87: wave(e); return;
    case 33: charge(e); return;
    case 32: charge_glow(e); return;
    case 110: stones_light(e); return;
    case 31: case 100: case 109: case 101: case 104: case 108: glow(e); return;
    case 35: {
        const float z = (float)(size * 0.1f);
        put(SITES(0x4170d8, 0x4170ec, 0x417103), at, e, z);
        turned(0x417115, AXIS_X, 0x41712c, at, QUARTER);
        coloured(SHEET(2), 4, grey(fades(under(t << 4, 255), t, 32, 16)));
        drawn(SHEET(2), at);
        return;
    }
    case 34: case 60: {
        if (t < 0) return;
        const float z = (float)(x87_fsin((ld)t * (kind == 34 ? 0.09817477315664291f : 0.1308996975421906f)) * (size * 0.02f));
        put_spun(SITES(0x41816a, 0x41817e, 0x418195, 0x4181a9, 0x4181bd, 0x4181d4), at, e, z, W(e + 0x20));
        coloured(0x57f280u, 4, 0xffffffffu);
        drawn(0x57f280u, at);
        return;
    }
    case 45: {
        if (t < 0) return;
        const float z = (float)(x87_fsin((ld)t * 0.09817477315664291f) * (size * 0.01f));
        put_spun(SITES(0x417205, 0x417219, 0x417230, 0x417244, 0x417258, 0x41726f), at, e, z, W(e + 0x20));
        coloured(0x57f2e0u, 4, 0xffffffffu);
        drawn(0x57f2e0u, at);
        return;
    }
    case 5: case 92: case 111: case 10: case 11: case 12: {
        const float z = (float)(((ld)t * 0.001f + 0.01f) * size);
        put_spun(SITES(0x417e9d, 0x417eb1, 0x417ec8, 0x417edc, 0x417ef0, 0x417f07), at, e, z, W(e + 0x20));
        c = (t > 16 ? 511 - (t << 4) : 255) / 2;
        placed(at);
        uint32_t q = CELL;
        if (kind == 10 || kind == 11 || kind == 12) q = SHEET(kind == 10 ? 2 : kind == 11 ? 3 : 0);
        else small((float)(32 * under(t / 2, 7)), kind == 111 ? 192.0f : 224.0f);
        coloured(q, 4, grey(c));
        strip(q, 2);
        return;
    }
    case 25: {
        const float z = (float)(((ld)t * 0.001f + 0.04f) * size);
        put_faced(SITES(0x417324, 0x417338, 0x41734f, 0x417363), at, e, z);
        if (t > 8 && (c = 511 - (t << 5)) < 0) return;
        coloured(0x57f940u, 4, tint(c / 4, c / 3, c));
        drawn(0x57f940u, at);
        return;
    }
    case 68: {
        const float z = (float)(((ld)t * 0.008f + 0.01f) * size);
        put_faced(SITES(0x417422, 0x417436, 0x41744d, 0x417461), at, e, z);
        if ((c = fades(under(t << 4, 128), t, 32, 16)) < 0) return;
        coloured(0x57f940u, 4, grey(c));
        drawn(0x57f940u, at);
        return;
    }
    case 30: case 46: blade_ring(e); return;
    case 47: case 48: blade_row(e); return;
    case 28: {
        const float z = (float)(size * 0.01f);
        put_spun(SITES(0x417800, 0x417814, 0x41782b, 0x41783f, 0x417853, 0x41786a), at, e, z, W(e + 0x20));
        if ((c = (16 - t) * 8) < 0) return;
        coloured(CELL, 4, grey(c));
        small((float)(32 * under(t / 2, 7)), 192.0f);
        drawn(CELL, at);
        return;
    }
    case 4: case 112: {
        const float z = (float)(size * 0.01f);
        put_faced(SITES(0x417b5b, 0x417b6f, 0x417b86, 0x417b9a), at, e, z);
        c = kind == 112 ? (t > 16 ? (32 - t) * 8 : 128) : (16 - t) * 8;
        if (c < 0) return;
        coloured(SHEET(kind == 112 ? 2 : 0), 4, grey(c));
        drawn(SHEET(kind == 112 ? 2 : 0), at);
        return;
    }
    case 19: case 20: {                              /* a light that breathes: facing, or flat on the ground */
        const float z = (float)(size * 0.01f);
        if (kind == 19) put_faced(SITES(0x417971, 0x417985, 0x41799c, 0x4179b0), at, e, z);
        else {
            put(SITES(0x417a60, 0x417a74, 0x417a8b), at, e, z);
            turned(0x417a9d, AXIS_X, 0x417ab4, at, QUARTER);
        }
        const int32_t end = I(e + 0x44);
        c = ftol(x87_fsin((ld)t * 0.1f) * 32.0f + 128.0f);
        if (end > 0) c = ftol((ld)(60 - end) * 0.01666666753590107f * c);
        coloured(SHEET(5), 4, grey(c));
        drawn(SHEET(5), at);
        return;
    }
    default: return;
    }
}

/* ---- rings of signs, smoke, what rises from her ---- */
static void circle(uint32_t e)                       /* 36 */
{
    float at[16];
    const int32_t t = I(e + 0x34);
    bound_texture(W(0x9e6e030u));
    const ld size = t < 32 ? (ld)t * 0.0005f * F(e + 0x38) : t > 192 ? (ld)(t - 160) * 0.0005f * F(e + 0x38) : (ld)F(e + 0x38) * 0.016f;
    const float z = (float)size;
    put(SITES(0x418f6f, 0x418f83, 0x418f9a), at, e, z);
    turned(0x418fb3, AXIS_Y, 0x418fca, at, bits((ld)I(e + 0x34) * 0.05f));
    quad_shade(0x57e080u, grey(I(e + 0x34) > 240 ? 4095 - (I(e + 0x34) << 4) : 255));
    drawn(0x57e080u, at);
}
static void smoke(uint32_t e)                        /* 17, 16, 145 */
{
    float at[16];
    const int32_t kind = I(e + 0x30), t = I(e + 0x34);
    int32_t c = 255;
    if (kind == 17) {
        const float z = (float)((ld)F(e + 12) * F(e + 0x38) * 0.1f);
        bound_texture(W(0x9e568f8u));
        put(SITES(0x41909e, 0x4190b2, 0x4190c9), at, e, z);
        if (t > 16 && (c = 383 - 8 * t) < 0) return;
        const uint32_t q = 0x57efe0u + 96u * W(0x9b273d0u);
        coloured(q, 4, grey(c / 3));
        drawn(q, at);
    } else if (kind == 16 || kind == 145) {
        const float z = (float)(((ld)t * 0.00125f + 0.01f) * F(e + 0x38) * 0.5f);
        bound_texture(W(0x9e568f8u));
        put_spun(SITES(0x4191ad, 0x4191c1, 0x4191d8, 0x4191ec, 0x419200, 0x419217), at, e, z, W(e + 0x20));
        if (t > 16) c = 767 - (t << 5);
        if (I(e + 0x3c) == 0) c /= 2;
        coloured(CELL, 4, grey(c));
        const int32_t u = (kind == 145 ? I(0x9b273d0u) : 0) * 64, v = under(t / 8, 3) * 64;
        picture(U(u + 0.5), U(v + 0.5), U(u + 63.5), U(v + 63.5));
        drawn(CELL, at);
    }
}
static void aura(uint32_t e)                         /* 36 again: four wisps round it; 6 .. 9: one */
{
    float at[16];
    const int32_t kind = I(e + 0x30), t = I(e + 0x34);
    if (kind == 36) {
        if (t < 32) return;
        bound_texture(W(0x9e56928u));
        float z = (float)((ld)F(e + 0x38) * 0.003f);
        if (t < 64) z = (float)((ld)(t - 32) * F(e + 0x38) * 0.00009375000081490725f);
        coloured(CELL, 4, 0xff7f5f30u);
        large(t / 4 % 10, 1.0, 63.0);
        for (int32_t k = 0; k != 4; k++) {
            const int32_t now = I(e + 0x34);
            const float angle = (float)((ld)now * 0.05f + (ld)k * 1.5707963705062866f + 0.7853981852531433f);
            const ld out = now > 192 ? (ld)(now - 160) * 0.1f * F(e + 0x38) : (ld)F(e + 0x38) * 3.2f;
            moved(0x41954e, at, bits(x87_fsin(angle) * out + F(e)), bits((ld)F(e + 4) + 1.0f), bits(x87_fcos(angle) * out + F(e + 8)));
            scaled(0x41955e, 0x419575, at, z, z, z);
            faced(0x419589, at);
            drawn(CELL, at);
        }
    } else if (kind >= 6 && kind <= 9) {
        static const uint32_t k_hue[4] = { 0xff305f30u, 0xff7f5f30u, 0xff7f3030u, 0xff30307fu };
        const float z = (float)((ld)F(e + 0x38) * 0.02f);
        bound_texture(W(0x9e56928u));
        moved(0x41961e, at, W(e), bits((ld)F(e + 4) + 0.2f), W(e + 8));
        scaled(0x419632, 0x419649, at, z, z, z);
        faced(0x41965d, at);
        coloured(CELL, 4, k_hue[kind - 6]);
        large(t / 4 % 10, 1.0, 63.5);
        drawn(CELL, at);
    }
}
static void fire_wall_eye(uint32_t s)
{
    float at[16];
    const float z = (float)((ld)F(s + 0xfc) * 0.03f);
    bound_texture(GLOWS);
    moved(0x41993a, at, W(s + 0x58), bits((ld)F(s + 0x5c) + 1.0f), W(s + 0x60));
    scaled(0x41994e, 0x419965, at, z, z, z);
    faced(0x419979, at);
    const int32_t end = ftol((ld)F(s + 0xb4) * 136.0f - 16.0f), t = I(s + 0x94);
    int32_t c = 32;
    if (t > end && (c = 2 * (end - t) + 32) < 0) return;
    coloured(SHEET(5), 4, grey(c));
    drawn(SHEET(5), at);
}

/* ---- pieces of a dying enemy; the sheets have also leaves, balls and glue ---- */
static void popped(const uint32_t s[7], float *at, uint32_t e, uint32_t sheet)
{
    float k[16];
    const float z = (float)(((ld)I(e + 0x44) * 0.0002f + 0.001f) * F(e + 0x38));
    bound_texture(sheet);
    moved_to(s[0], at, e);
    if (F(e + 0x18) > 0.5f) gc4(s[1], 0x480fb3u, P(k), bits(z), bits(z), bits(z));   /* not mirrored */
    else gc4(s[2], 0x480fb3u, P(k), bits(-(ld)z), bits(z), bits(z));
    times(s[3], at, k);
    faced(s[4], at);
    turned(s[5], AXIS_Z, s[6], at, W(e + 0x20));
    placed(at);
    coloured(CELL, 4, grey(I(e + 0x34) > 24 ? 1023 - (I(e + 0x34) << 5) : 255));
}
static void piece(uint32_t e, int32_t i)
{
    float at[16];
    const int32_t kind = I(e + 0x30);
    int32_t u = 160, v = 0;
    switch (kind) {
    case 37: break;
    case 38: v = 96; u += i % 3 * 32; break;
    case 39: v = 64; u += i % 3 * 32; break;
    case 40: v = 32; u += i & 1 ? 0 : 32; break;
    case 55: v = 128; break;
    case 56: v = 128; u = 192; break;
    case 57: v = 128; u = 224; break;
    case 58: u = 192; break;
    case 70: v = 160; u += i % 3 * 32; break;
    case 71: v = 192; u += i % 3 * 32; break;
    case 72: v = 224; u += i % 3 * 32; break;
    case 73: v = 32; u = 224; break;
    default: return;
    }
    popped(SITES(0x419e18, 0x419e3c, 0x419e6d, 0x419e8a, 0x419ea4, 0x419eb8, 0x419ed5), at, e, PIECES);
    small((float)u, (float)v);
    strip(CELL, 2);
}
static void piece_2(uint32_t e, int32_t i)           /* 122 .. 144 but 133 */
{
    /* the cell, and over how many it alternates */
    static const struct { uint8_t u, v, of; } k_cell[23] = {
        { 0, 64, 2 }, { 96, 128, 2 }, { 0, 128, 2 }, { 0, 96, 2 }, { 0, 192, 2 }, { 0, 160, 2 }, { 0, 96, 2 }, { 0, 224, 2 },
        { 64, 32, 1 }, { 64, 64, 1 }, { 64, 96, 1 }, { 160, 0, 1 }, { 96, 160, 1 }, { 128, 160, 1 }, { 64, 0, 1 }, { 64, 128, 1 },
        { 64, 160, 1 }, { 64, 192, 1 }, { 96, 0, 2 }, { 96, 32, 2 }, { 96, 64, 2 }, { 160, 96, 3 }, { 96, 192, 3 } };
    float at[16];
    const int32_t n = I(e + 0x30) - 122;
    if (n < 0 || n > 22 || n == 11) return;
    popped(SITES(0x41a271, 0x41a295, 0x41a2c6, 0x41a2e3, 0x41a2fd, 0x41a311, 0x41a32e), at, e, PIECES_2);
    small((float)(k_cell[n].u + i % k_cell[n].of * 32), (float)k_cell[n].v);
    strip(CELL, 2);
}

/* ---- her line, while she fishes ---- */
static void fishing_line(void)
{
    const int32_t doing = DOING, since = I(0x9c48ed4u);
    float at[16];
    if (doing == 12 ? since <= 0 : doing == 16 ? since >= 60 : doing != 13 && doing != 14 && doing != 15 && doing != 17 && doing != 18) return;
    state(20, 6);
    for (uint32_t p = 0x9c48c50u; p != 0x9c48cbcu; p += 12) {
        bound_texture(GLOWS);
        const float from[3] = { F(p), F(p + 4), F(p + 8) }, to[3] = { F(p + 12), F(p + 16), F(p + 20) };
        const float dx = (float)((ld)to[0] - from[0]), dy = (float)((ld)to[1] - from[1]), dz = (float)((ld)to[2] - from[2]);
        aimed(SITES(0x41a7e5, 0x41a7f6), at, P(from), to, from);
        scaled(0x41a835, 0x41a84c, at, 0.00005f, 0.00005f, (float)(x87_fsqrt((ld)dz * dz + (ld)dy * dy + (ld)dx * dx) * 0.0039f));
        drawn(0x57fa60u, at);
    }
    state(20, 4);
}

/* ---- dust and the last lights ---- */
static void dust(uint32_t e)                         /* 14, 43, 27, 59, 89, 103, 118 */
{
    float at[16];
    const int32_t kind = I(e + 0x30), t = I(e + 0x34);
    bound_texture(CLOUDS);
    const ld grown = kind == 103 ? (ld)t * 0.00015f : (ld)t * 0.0008f;
    const float z = (float)((grown + 0.02f) * F(e + 0x38) * 0.8f);
    put_spun(SITES(0x41a958, 0x41a96c, 0x41a989, 0x41a9a3, 0x41a9b7, 0x41a9d4), at, e, z, W(e + 0x20));
    int32_t c = fades(kind == 89 ? under(t << 3, 127) : 128, t, 16, 8);
    if (kind == 103) c = t > 112 ? (128 - t) << 3 : 128;
    uint32_t hue = grey(c);
    if (kind == 59) hue = tint(c, 0, c);
    else if (kind == 118) hue = tint(c, c / 8, 0);
    else if (kind == 89) hue = tint(3 * c / 2, 3 * c / 2, 2 * c);
    else if (kind == 43) {                           /* the map's own colour */
        const uint32_t map = W(0x9c5af10u);
        hue = tint(I(map + 0x1a9c) * c / 255, I(map + 0x1aa0) * c / 255, I(map + 0x1aa4) * c / 255);
    }
    coloured(CELL, 4, hue);
    small((float)(32 * under(t / 3, 4)), 32.0f);
    drawn(CELL, at);
}
static void black_smoke(uint32_t e)                  /* 13 */
{
    float at[16];
    const int32_t t = I(e + 0x34);
    const float z = (float)(((ld)t * 0.00125f + 0.01f) * F(e + 0x38));
    bound_texture(CLOUDS);
    put_spun(SITES(0x41acdd, 0x41acf1, 0x41ad0e, 0x41ad28, 0x41ad3c, 0x41ad59), at, e, z, W(e + 0x20));
    const int32_t c = (t > 24 ? 639 - (t << 4) : 255) / 4;
    coloured(CELL, 4, grey(c));
    small((float)(32 * under(t / 3, 4)), 32.0f);
    drawn(CELL, at);
}

/* FUN_00410f10 */
void effects_draw(void)
{
    float at[16];
    state(28, 0); state(27, 1);
    stage(17, 2); stage(16, 2); stage(1, 7); stage(4, 4);
    state(141, 0); state(19, 2); state(20, 2); state(139, 0xff101010u); state(22, 3);
    light_on(1);
    state(137, 1); state(7, 1); state(14, 0); state(9, 2);
    {
        const int32_t clock = ++I(0x57fd0cu);
        union { uint32_t w[26]; float f[26]; } light = { { 0 } };    /* D3DLIGHT8: directional, dim, its direction swings */
        light.w[0] = 3;
        light.f[1] = light.f[2] = light.f[3] = 0.2f;
        light.f[16] = (float)x87_fsin((ld)clock * 0.3f);
        light.f[17] = (float)x87_fsin((ld)clock * 0.1f);
        light.f[18] = (float)x87_fcos((ld)clock * 0.2f);
        light_on(1);
        state(137, 1);
        void *d = DEV;
        COM_FN(com_fn3, d, 0xb0)(d, 0, P(&light));
    }
    solids();
    stage(1, 4);
    state(7, 1); state(14, 0); state(19, 2); state(20, 2);
    light_on(0);
    state(137, 0); state(22, 1);
    { void *d = DEV; COM_FN(com_fn2, d, 0x130)(d, 322); }
    /* the trail's look: by the charm she wears, plain while she casts */
    const int poison = B(0x9c48f19u) != 0, paralysis = B(0x9c48f1au) != 0;   /* the Poison, the Paralysis Crystal */
    int32_t look = poison ? 2 : 0;
    if (B(0x9c48f1eu)) look = 2;
    if (paralysis) look = 5;
    if (DOING == 27) look = 0;
    if (I(0x9c48eecu) != 0) look = 1;
    else if (poison || paralysis || DOING == 27) { state(19, 1); state(20, 4); }
    bound_texture(B(0x9c48f1cu) || B(0x9c48f1bu) ? GLOWS : CLOUDS);
    trails(look);
    state(19, 2); state(20, 2);
    for (int32_t i = 0; i != SHOTS; i++) shot_quad(SHOT(i));
    for (int32_t i = 0; i != EFFECTS; i++) under_quad(EFFECT(i));
    paralysis_bolts();
    for (int32_t i = 0; i != EFFECTS; i++) flame(EFFECT(i), i);
    for (int32_t i = 0; i != SHOTS; i++) shot_flames(SHOT(i), i);
    for (int32_t i = 0; i != EFFECTS; i++) if (I(EFFECT(i) + 0x30) == 91) puff(EFFECT(i));
    for (int32_t i = 0; i != EFFECTS; i++) {
        const int32_t kind = I(EFFECT(i) + 0x30);
        if (kind == 15 || kind == 106 || kind == 113) blast(EFFECT(i));
    }
    gc5(0x414cb1, 0x481733u, 0x9e6dcbcu, bits((ld)F(0x9e6dd80u) * 0.01745329238474369f), 0x3faaaaabu, 0x3f800000u, 0x43fa0000u);   /* sees as far as 500 */
    { void *d = DEV; COM_FN(com_fn3, d, 0x94)(d, 3, 0x9e6dcbcu); }
    bound_texture(GLOWS);
    for (int32_t i = 0; i != SHOTS; i++) shot_glow(SHOT(i));
    for (int32_t i = 0; i != EFFECTS; i++) effect_quad(EFFECT(i), i);
    for (int32_t i = 0; i != EFFECTS; i++) if (I(EFFECT(i) + 0x30) == 36) circle(EFFECT(i));
    for (int32_t i = 0; i != EFFECTS; i++) smoke(EFFECT(i));
    state(7, 1); stage(1, 6);
    for (int32_t i = 0; i != EFFECTS; i++) aura(EFFECT(i));
    state(7, 0); state(14, 0);
    for (int32_t i = 0; i != EFFECTS; i++) {
        const uint32_t e = EFFECT(i);
        if (I(e + 0x30) != 42) continue;
        const float z = (float)((ld)F(e + 0x38) * 0.2f);
        bound_texture(GLOWS);
        put_faced(SITES(0x41981e, 0x419832, 0x419849, 0x41985d), at, e, z);
        coloured(SHEET(5), 4, grey(I(e + 0x34) > 4 ? (8 - I(e + 0x34)) * 2 : 8));
        drawn(SHEET(5), at);
    }
    for (int32_t i = 0; i != SHOTS; i++) if (I(SHOT(i)) == 35) fire_wall_eye(SHOT(i));
    state(19, 1); state(20, 4);
    for (int32_t i = 0; i != EFFECTS; i++) {
        const uint32_t e = EFFECT(i);
        if (I(e + 0x30) != 117) continue;
        const float z = (float)((ld)F(e + 0x38) * 0.005f);
        put_faced(SITES(0x419a76, 0x419a8a, 0x419aa7, 0x419ac1), at, e, z);
        placed(at);
        coloured(SHEET(0), 4, 0xffffffffu);
        strip(SHEET(0), 2);
    }
    state(7, 0); state(14, 0);
    for (int32_t i = 0; i != EFFECTS; i++) {
        const uint32_t e = EFFECT(i);
        if (I(e + 0x30) != 146) continue;
        const float z = (float)((ld)F(e + 0x38) * 0.015f);
        bound_texture(SPARKS);
        put_spun(SITES(0x419b98, 0x419bac, 0x419bc9, 0x419be3, 0x419bf7, 0x419c14), at, e, z, W(e + 0x20));
        coloured(CELL, 4, 0xff323232u);
        tall_cell((I(e + 0x34) + i) / 3 % 6, 192);
        drawn(CELL, at);
    }
    state(7, 1); state(14, 0); state(27, 1); state(24, 0); state(19, 5); state(20, 4);
    stage(1, 4);
    for (int32_t i = 0; i != EFFECTS; i++) piece(EFFECT(i), i);
    for (int32_t i = 0; i != EFFECTS; i++) piece_2(EFFECT(i), i);
    fishing_line();
    for (int32_t i = 0; i != EFFECTS; i++) {
        const int32_t kind = I(EFFECT(i) + 0x30);
        if (kind == 14 || kind == 43 || kind == 27 || kind == 59 || kind == 89 || kind == 103 || kind == 118) dust(EFFECT(i));
    }
    state(19, 1);
    for (int32_t i = 0; i != EFFECTS; i++) if (I(EFFECT(i) + 0x30) == 13) black_smoke(EFFECT(i));
    state(7, 0); state(14, 0); state(19, 2); state(20, 2);
    for (int32_t i = 0; i != EFFECTS; i++) {
        const uint32_t e = EFFECT(i);
        if (I(e + 0x30) != 69) continue;
        const int32_t t = I(e + 0x34);
        const float z = (float)((ld)F(e + 0x38) * 0.005f);
        bound_texture(GLOWS);
        put_spun(SITES(0x41af07, 0x41af1b, 0x41af32, 0x41af46, 0x41af5a, 0x41af71), at, e, z, W(e + 0x20));
        placed(at);
        coloured(SHEET(3), 4, grey(fades(under(4 * t, 128), t, 64, 2)));
        strip(SHEET(3), 2);
    }
}
