/* overlay.c — src/overlay.h */
#include "overlay.h"
#include "com.h"
#include "gate.h"
#include "x87.h"
#include "retail_data.h"

#define I(a) (*(int32_t *)(uintptr_t)(a))
#define W(a) (*(uint32_t *)(uintptr_t)(a))
#define F(a) (*(float *)(uintptr_t)(a))
#define B(a) (*(uint8_t *)(uintptr_t)(a))
#define P(x) ((uint32_t)(uintptr_t)(x))
#define DEV ((void *)(uintptr_t)W(0x9e6f69cu))
#define VERTS W(0x57c98cu)                           /* vertices waiting at 0x539d88, 32 bytes each */
#define WINFONT (B(0x9b277b0u) & 1)                  /* fontmode2: all text in a Windows font */
#define SYSTEM_TEX 0x9e55a18u                        /* bmp/pc_gage.tga */
typedef uint32_t (COM_STDCALL *com_fn7)(void *, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t);
typedef struct rect { float x, y, w, h; } rect;      /* on the screen: place and size; in a texture: left, top, right, bottom */

static uint32_t bits(long double v) { float f = (float)v; uint32_t u; __builtin_memcpy(&u, &f, 4); return u; }
static int32_t ftol(long double v) { return (int32_t)(int64_t)v; }
static void texture(uint32_t rec) { void *d = DEV; COM_FN(com_fn3, d, 0xf4)(d, 0, W(rec)); }
static void state(uint32_t s, uint32_t v) { void *d = DEV; COM_FN(com_fn3, d, 0xc8)(d, s, v); }
static void stage(uint32_t t, uint32_t v) { void *d = DEV; COM_FN(com_fn4, d, 0xfc)(d, 0, t, v); }
static void clear(uint32_t what, uint32_t colour) { void *d = DEV; COM_FN(com_fn7, d, 0x90)(d, 0, 0, what, colour, 0x3f800000u, 0); }
/* the quad routines scale `to` to the screen in place (found by the shadow, 2026-12-19): each call gets its own two copies */
static void quad_by(uint32_t site, uint32_t fn, uint32_t tex, const rect *to, const rect *from, uint32_t colour)
{
    rect t = *to, f = *from;
    gc4(site, fn, P(&t), P(&f), tex, colour);
}
static void quad(uint32_t add, uint32_t flush, uint32_t tex, const rect *to, const rect *from, uint32_t colour)
{
    quad_by(add, 0x405980u, tex, to, from, colour);
    gc0(flush, 0x405e00u);
}

/* FUN_00458cb0 */
void loading_draw(void)
{
    if (W(0x9dc0fe0u) == 0 && W(0x9dc0fe8u) == 0) {
        I(0x9dc1004u) -= 32;
        if (I(0x9dc1004u) < 0) I(0x9dc1004u) = 0;
        return;
    }
    state(27, 1); state(19, 5); state(20, 6);        /* D3DRS_ALPHABLENDENABLE, SRCBLEND, DESTBLEND */
    stage(17, 2); stage(16, 2);                      /* D3DTSS_MINFILTER, MAGFILTER: linear */
    texture(0x9e56678u);
    const rect to = { 512.0f, 400.0f, 128.0f, 64.0f }, from = { 64.0f, 0.0f, 192.0f, 64.0f };
    quad(0x458dac, 0x458db1, 0x9e56678u, &to, &from, ~0u);
    long double a = (long double)F(0x9dc1008u) + 0.3f;
    F(0x9dc1008u) = (float)a;
    rect sign = { 496.0f, 440.0f, 32.0f, (float)a }, uv = { 0.00078125f, 0.003125f, 0.25f, 1.0f };
    gc3(0x458e10, 0x407160u, P(&sign), P(&uv), ~0u);
}

/* FUN_0040ade0 */
void magic_circle_draw(void)
{
    static const int32_t order[4] = { 0, 1, 3, 2 };
    if (W(0x57ce00u) != 0) W(0x57ce00u) = 0;
    else if (W(0x9c48e10u) == 0) return;
    gc0(0x40ae06, 0x4068d0u);
    texture(0x9e0f198u);
    W(0x57ce04u)++;
    void *d = DEV;
    COM_FN(com_fn2, d, 0x130)(d, 0x1c4);             /* SetVertexShader: XYZRHW, two colours, one texture */
    int32_t who = I(0x9c48ddcu);
    if (I(0x4df4f4u) != -1) { who = I(0x4df4f4u); I(0x4df4f4u) = -1; }
    const float reach = (float)x87_fsqrt(8192.0);
    const uint32_t rgb = 0x9b275c8u + 12u * (uint32_t)who;
    uint32_t n = VERTS;
    for (uint32_t i = 0; i != 5; i++) {
        for (uint32_t j = 0; j != 4; j++) {
            const int32_t t = I(0x57ce04u);
            const uint32_t uv = 0x4df4f8u + 32 * i + 8 * j, v = 0x539d88u + 32 * n;
            float r = reach;
            int32_t alpha = 255;
            long double a = (long double)order[j] * 1.5707964f;
            if (i <= 1) {                            /* grow and fade, half a turn of 180 ticks apart */
                const int32_t s = i == 1 ? t + 90 : t;
                a = (long double)s * 0.025f + a;
                long double k = (long double)(s % 180) * 0.0055555557f * 0.9f + 0.1f;
                r = (float)(k * r * 0.8f + 24.0f);
                if (k > 0.8f) alpha = ftol(255.0f - (k - 0.8f) * 1275.0f);
            } else r = (float)((long double)r * 0.8f);
            if (i == 2) a -= (long double)I(0x57ce04u) * 0.025f;
            else if (i == 4) a += (long double)I(0x57ce04u) * 0.025f;
            F(v) = (float)(-(x87_fsin(a) * r) + 64.0f);
            F(v + 4) = (float)(-(x87_fcos(a) * r) + 64.0f);
            F(v + 24) = (float)((long double)F(uv) * 0.00390625f);
            W(v + 16) = (((uint32_t)alpha << 8 | W(rgb)) << 8 | W(rgb + 4)) << 8 | W(rgb + 8);
            F(v + 28) = (float)((long double)F(uv + 4) * 0.00390625f);
            VERTS = ++n;
        }
        d = DEV;
        COM_FN(com_fn5, d, 0x120)(d, 5, n - 2, 0x539d88u, 32);   /* DrawPrimitiveUP: a strip */
        n = 0;
        VERTS = 0;
    }
    gc0(0x40b072, 0x406880u);
}

/* FUN_0040b0d0 */
void item_box_draw(void)
{
    const int32_t t = I(0x57ce0cu);
    if (t == 0) return;
    long double kl = (long double)t * 0.1f;
    const float k = kl >= 1.0f ? 1.0f : (float)kl;
    int32_t alpha = 25 * t > 255 ? 255 : 25 * t;
    long double xl = (long double)(32 * t) + 160.0f;
    float x = xl > 496.0f ? 496.0f : (float)xl;
    if (t > 100) { alpha += 12 * (100 - t); x = (float)((long double)(8 * t - 800) + x); }   /* leaves to the right */
    texture(SYSTEM_TEX);
    const uint32_t colour = (uint32_t)alpha << 24 | 0xffffffu;
    const float y = (float)(104.0f - (long double)k * 12.0f), h = (float)((long double)k * 24.0f);
    const rect to = { (float)((long double)x - 4.0f), y, 144.0f, h }, from = { 64.0f, 288.0f, 96.0f, (float)((long double)k * 32.0f + 288.0f) };
    quad(0x40b20b, 0x40b213, SYSTEM_TEX, &to, &from, colour);
    const uint32_t lx = bits((long double)x + 24.0f), ly = bits(104.0f - (long double)k * 8.0f);
    if (WINFONT) {
        gc0(0x40b221, 0x4063d0u);
        const uint32_t a[7] = { lx, ly, 0x9e8bc84u + 596u * W(0x57ce08u), 255, 255, 255, 0 };
        W(0x57cdd0u) = 0;
        gcn(0x40b279, 0x4060d0u, 7, a);
    } else {
        const uint32_t a[5] = { lx, ly, 0x9e8bc84u + 596u * W(0x57ce08u), colour, 0x3f0ccccdu };
        W(0x57cdd0u) = 0;
        g_gate.callf(0x40b2cb, 0x466d00u, 5, a);     /* its width in st0: dropped */
    }
    if (W(0x57cdd0u) != 0) return;
    texture(0x9e567d8u);                             /* bmp/itemicon_01.bmp: 8 a row */
    const int32_t item = I(0x57ce08u);
    long double col = (long double)(item % 8) * 32.0f;
    const float row = (float)((long double)(item / 8) * 32.0f);
    const rect at = { x, y, 24.0f, h }, icon = { (float)col, row, (float)(col + 32.0f), (float)((long double)row + 32.0f) };
    quad(0x40b388, 0x40b390, 0x9e567d8u, &at, &icon, colour);
}

#define LINES W(0x57cdc4u)
#define TEXT(i) (0x57c9a4u + 256u * (i))
#define SIZE F(0x4df4c0u)
#define SPEED I(0x9c5a958u)                          /* the option: 0..2 */
#define SHOWN I(0x57cdd8u)                           /* ticks since it opened */
#define CLOSES I(0x57c9a0u)
static void line_places(float pitch, float *top, float *step)
{
    const uint32_t n = LINES;
    *top = n == 1 ? 30.0f : n == 2 ? 12.0f : n == 3 ? 7.0f : 0.0f;
    *step = n == 2 ? 30.0f : n == 3 ? 22.0f : 20.0f;
    if (SIZE > 0.5f) *top = (float)(*top - ((long double)SIZE - 0.5f) * pitch * 0.5f);
}
static uint32_t line_y(uint32_t i, float y, float top, float step) { return bits((long double)(int32_t)i * step + y + 4.0f - 5.0f + top); }
static void clamp_speed(void) { if (SPEED < 0) SPEED = 0; else if (SPEED > 2) SPEED = 2; }
/* FUN_0040a800 */
void speech_draw(void)
{
    static const uint32_t hides[9] = { 0x9b27298u, 0x9b27290u, 0x9b27294u, 0x9b2729cu, 0x9b27404u, 0x9b273e8u, 0x9b273ecu, 0x9b2728cu, 0x9b273f8u };
    for (int i = 0; i != 9; i++) if (W(hides[i]) != 0) return;
    if (W(0x57cdd8u) == 0) return;
    long double kl = (long double)I(0x57cddcu) * 0.1f;
    const float x = F(0x57cda4u), y = F(0x57cda8u), k = kl > 1.0f ? 1.0f : (float)kl;
    float top, step;
    texture(SYSTEM_TEX);
    if (W(0x57cdd4u) == 0) {
        long double w = CLOSES > 0 ? (long double)(10 - CLOSES) * 0.1f : k;
        const int right = W(0x57cde0u) != 0;         /* whose side the tail is on (lead) */
        const rect to = { right ? (float)(x - w * 24.0f) : (float)((long double)x - 32.0f - w * 24.0f), (float)((long double)y - 12.0f), (float)(w * 280.0f), 96.0f };
        const rect from = { 0.0f, right ? 352.0f : 256.0f, 280.0f, right ? 256.0f : 352.0f };
        if (right) { quad_by(0x40a967, 0x4058d0u, SYSTEM_TEX, &to, &from, ~0u); gc0(0x40aa42, 0x405e00u); }
        else quad(0x40aa3a, 0x40aa42, SYSTEM_TEX, &to, &from, ~0u);
    } else {
        const rect to = { (float)((long double)x - 8.0f), (float)((long double)y - 8.0f), (float)((long double)k * 180.0f), 48.0f };
        const rect from = { 64.0f, 320.0f, 96.0f, 352.0f };
        quad(0x40aa3a, 0x40aa42, SYSTEM_TEX, &to, &from, 0x9bffffffu);
    }
    const float pitch = LINES == 4 ? 40.0f : 44.0f;
    if (WINFONT) {                                   /* every other frame */
        gc0(0x40aa76, 0x4063d0u);
        W(0x57cdd0u) = 0;
        if (W(0x57cdecu) == 1) W(0x57cdecu) = 0;
        else { W(0x57cdecu) = 1; W(0x57cdd0u) = 1; }
        if (SHOWN > 10) {
            texture(0x9e6e02cu);
            line_places(pitch, &top, &step);
            if (LINES != 0) {
                uint32_t i = 0;
                do {
                    clamp_speed();
                    const uint32_t a[7] = { bits((long double)x - 8.0f), line_y(i, y, top, step), TEXT(i), 255, 255, 255, 0 };
                    W(0x57cdacu + 4 * i) = gcn(0x40abc7, 0x4060d0u, 7, a);
                } while (++i != LINES);
                gc0(0x40abec, 0x405e00u);
                return;
            }
        }
    } else if (SHOWN > 10) {
        const int32_t t = SHOWN - 10;
        texture(0x9e6e02cu);
        const int32_t alpha = 255 - CLOSES * 64;
        if (alpha > 0) {
            line_places(pitch, &top, &step);
            clamp_speed();
            const float own = F(0x57cde8u);          /* this box's own speed; 0: the option's */
            float left = (float)((long double)t * (own > 0.0f || own < 0.0f ? own : F(0x4df4dcu + 4u * (uint32_t)SPEED)) * 0.03125f);
            if (LINES != 0) {
                uint32_t i = 0;
                do {                                 /* letter by letter: a line gives back how many it took */
                    const uint32_t a[6] = { bits((long double)x - 8.0f), line_y(i, y, top, step), TEXT(i), (uint32_t)alpha << 24 | 0xffffffu, bits((long double)SIZE * 1.5f), (uint32_t)ftol(left) };
                    long double rest = (long double)left - (int32_t)gcn(0x40ad75, 0x40a750u, 6, a);
                    left = (float)rest;
                    if (!(rest > 0.0f)) break;
                } while (++i != LINES);
            }
        }
    }
    gc0(0x40adae, 0x405e00u);
}

#define ROLL I(0x57fd10u)
/* in over 8 ticks, out over 32 */
static int32_t line_alpha(int32_t from, int32_t to)
{
    int32_t a = (ROLL - from) * 32;
    if (a > 255) a = 255;
    if (ROLL > to - 64) { a += (to - ROLL) * 8 - 512; if (a < 0) a = 0; }
    return a;
}
/* FUN_0041b280 */
void staff_draw(void)
{
    clear(1, 0xff000000u);
    gc0(0x41b2a6, 0x47d2e0u);
    texture(0x9e0de78u);
    const rect all = { 0.0f, 0.0f, 640.0f, 480.0f };
    uint32_t c = 0xff000000u;
    if (ROLL < 6240) { const int32_t g = ROLL > 255 ? 255 : ROLL; c = (((uint32_t)g | 0xffffff00u) << 8 | (uint32_t)g) << 8 | (uint32_t)g; }
    quad(0x41b343, 0x41b34e, 0x9e0de78u, &all, &all, c);
    for (int32_t i = 0; i != 11; i++) {              /* a picture each 545 ticks */
        const int32_t t = ROLL - 545 * i - 120;
        const uint32_t tex = 0x9e56938u + 16u * (uint32_t)i;
        if (t < 0 || t >= 545) continue;
        texture(tex);
        int32_t a = 2 * t > 255 ? 255 : 2 * t;
        if (t > 418) a += 2 * (418 - t);
        const rect to = { 64.0f, 80.0f, 512.0f, 400.0f }, from = { 0.0f, 0.0f, 512.0f, 400.0f };
        quad(0x41b401, 0x41b409, tex, &to, &from, (uint32_t)a << 24 | 0xffffffu);
    }
    if (ROLL < 6240)
        for (uint32_t r = 0x4df5ccu; r != 0x4df82cu; r += 16) {   /* 38 names: texture, its row, x, line */
            const int32_t t = ROLL > 5860 ? 5860 : ROLL;
            const uint32_t tex = 0x9e56938u + 16u * (W(r) + 15);
            texture(tex);
            const int32_t v = 48 * I(r + 4);
            const rect from = { 0.0f, (float)v, 512.0f, (float)(v + 48) };
            const rect to = { (float)(I(r + 8) + 64), (float)(480.0f - (long double)t * 0.845f + 32 * I(r + 12)), 512.0f, 48.0f };
            quad(0x41b4f9, 0x41b501, tex, &to, &from, ~0u);
        }
    if (ROLL > I(0x4df82cu) && ROLL < I(0x4df860u)) {
        texture(0x9e0f178u);
        const rect to = { 0.0f, 416.0f, 640.0f, 64.0f }, from = { 0.0f, 0.0f, 640.0f, 64.0f };
        quad(0x41b5d0, 0x41b5d8, 0x9e0f178u, &to, &from, (uint32_t)line_alpha(I(0x4df82cu), I(0x4df860u)) << 24 | 0xffffffu);
    }
    for (uint32_t i = 0; i != 13; i++) {
        const uint32_t tex = 0x9e0f048u + 16 * i;
        const int32_t from_t = I(0x4df82cu + 4 * i), to_t = I(0x4df830u + 4 * i);
        if (ROLL <= from_t || ROLL >= to_t) continue;
        texture(tex);
        const rect to = { 0.0f, 432.0f, 640.0f, 48.0f }, from = { 0.0f, 0.0f, 640.0f, 48.0f };
        quad(0x41b694, 0x41b69c, tex, &to, &from, (uint32_t)line_alpha(from_t, to_t) << 24 | 0xffffffu);
    }
    const uint32_t b = P(g_gate.buf(0x41b280u));
    gc3(0x41b6d5, 0x4c238fu, b, 0x4df87cu, (uint32_t)(ROLL / 10));   /* "ENDCOUNT:%3d " */
    gc3(0x41b6e3, 0x457d20u, 20, 32, b);
    if (ROLL >= 6244) { gc0(0x41b6fa, 0x479a40u); gc0(0x41b6ff, 0x4307f0u); }
}

static void image(uint32_t site, uint32_t rec, uint32_t name, uint32_t w, uint32_t h) { gc5(site, 0x45e2e0u, 1, rec, name, w, h); }   /* read_asset */
/* FUN_0045f650 */
void shared_textures_load(void)
{
    static const struct { uint32_t site, rec, name; uint16_t w, h; } A[3] = { { 0x45f6ca, 0x9e0d828u, 0x52abfcu, 128, 128 }, { 0x45f6e2, 0x9e56908u, 0x52abecu, 256, 32 }, { 0x45f6fa, 0x9e56678u, 0x52abd8u, 256, 64 } };
    static const struct { uint32_t site, rec, name; uint16_t w, h; } T[14] = {
        { 0x45f773, 0x9e55a18u, 0x52abacu, 512, 512 }, { 0x45f78e, 0x9e0d808u, 0x52ab98u, 256, 256 }, { 0x45f7a9, 0x9e566d8u, 0x52ab88u, 256, 256 },
        { 0x45f7c4, 0x9e566a8u, 0x52ab74u, 512, 256 }, { 0x45f7e2, 0x9e56688u, 0x52ab64u, 256, 256 }, { 0x45f7fd, 0x9e566b8u, 0x52ab50u, 256, 256 },
        { 0x45f818, 0x9e56918u, 0x52ab3cu, 256, 256 }, { 0x45f833, 0x9e56668u, 0x52ab28u, 256, 256 }, { 0x45f851, 0x9e56928u, 0x52ab10u, 256, 256 },
        { 0x45f86c, 0x9e56bc8u, 0x52aafcu, 256, 256 }, { 0x45f887, 0x9e56658u, 0x52aaecu, 256, 256 }, { 0x45f8a2, 0x9e568f8u, 0x52aad8u, 256, 256 },
        { 0x45f8c0, 0x9e56698u, 0x52aac8u, 256, 256 }, { 0x45f8db, 0x9e567d8u, 0x52aab4u, 256, 512 } };
    const uint32_t b = P(g_gate.buf(0x45f650u));
    gc0(0x45f659, 0x464ec0u); gc0(0x45f65e, 0x45e190u);
    W(0x9e55a2cu) = 640; W(0x9e55a30u) = 480; W(0x9e566ecu) = 1280; W(0x9e566f0u) = 256; W(0x9e0de8cu) = 128; W(0x9e0de90u) = 128;
    image(0x45f6af, 0x9e56d60u, 0x52ac0cu, 64, 64);
    for (int i = 0; i != 3; i++) image(A[i].site, A[i].rec, A[i].name, A[i].w, A[i].h);
    for (uint32_t i = 0; i != 3; i++) {              /* bmp/chr/chr%02d.bmp, the sizes from their animation tables */
        const uint32_t size = 0x9b27820u + 20568u * i;
        gc3(0x45f719, 0x4c238fu, b, 0x52abc4u, i);
        image(0x45f72d, 0x9e0d1b8u + 16 * i, b, W(size), W(size + 4));
        gc4(0x45f743, 0x4c238fu, b, 0x52abbcu, W(size), W(size + 4));   /* "%d %d": nobody reads it */
    }
    for (int i = 0; i != 14; i++) image(T[i].site, T[i].rec, T[i].name, T[i].w, T[i].h);
    for (uint32_t i = 0; i != 48; i++) {             /* xfile/fish_model/%s */
        gc3(0x45f8f8, 0x4c238fu, b, 0x52aaa0u, 0x510adcu + 820 * i);
        image(0x45f90f, 0x9e56d70u + 16 * i, b, 128, 128);
    }
}
