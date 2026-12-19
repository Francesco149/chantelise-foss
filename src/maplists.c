/* maplists.c — src/maplists.h. Names: leads. A place's row (16 bytes at 0x52d4a0 + 136 a place): its name, its number, -1: no time. */
#include "maplists.h"
#include "com.h"
#include "gate.h"
#include <stdint.h>

#define I(a) (*(int32_t *)(uintptr_t)(a))
#define W(a) (*(uint32_t *)(uintptr_t)(a))
#define B(a) (*(uint8_t *)(uintptr_t)(a))
#define P(x) ((uint32_t)(uintptr_t)(x))
#define DEV ((void *)(uintptr_t)W(0x9e6f69cu))       /* IDirect3DDevice8 */
#define SLOT (0x9c3c368u + 17068u * W(0x9b272acu))
#define JAPANESE (B(0x9b277b0u) & 1)                 /* the other text routine (lead) */
#define PLACE W(0x9e88928u)
#define CHOSEN I(0x9e8892cu)
#define SLID I(0x9e88934u)                           /* 0 .. 8: the list opens */
#define SMALL 0x3f09d89eu
#define MIDDLE 0x3f44ec4fu
#define CLEAR 0x52dea8u                              /* "Clear!" */

static uint32_t bits(long double v) { float f = (float)v; uint32_t u; __builtin_memcpy(&u, &f, 4); return u; }
static float real(uint32_t u) { float f; __builtin_memcpy(&f, &u, 4); return f; }
static void texture(uint32_t rec) { void *d = DEV; COM_FN(com_fn3, d, 0xf4)(d, 0, W(rec)); }
static void stage(uint32_t t, uint32_t v) { void *d = DEV; COM_FN(com_fn4, d, 0xfc)(d, 0, t, v); }
static void text(uint32_t site, uint32_t x, uint32_t y, uint32_t s, uint32_t colour)
{
    const uint32_t a[5] = { x, y, s, colour, MIDDLE };
    g_gate.callf(site, 0x466d00u, 5, a);             /* the width in st0: dropped */
}
static void centred(uint32_t site, long double x, long double y, uint32_t s, uint32_t colour, uint32_t scale)
{
    gc5(site, 0x467550u, bits(x), bits(y), s, colour, scale);
}
static void quad(uint32_t site, uint32_t tex, float x, float y, float w, float h, float u0, float v0, float u1, float v1, uint32_t colour)
{
    float to[4] = { x, y, w, h }, from[4] = { u0, v0, u1, v1 };
    gc4(site, 0x405980u, P(to), P(from), tex, colour);
}
/* ticks → minutes, seconds, 1/99 s; `most` minutes and over: all nines */
static void clock(int32_t t, int32_t most, int32_t *m, int32_t *s, int32_t *f)
{
    *f = (int32_t)(99u * (uint32_t)t) / 60 % 99; *s = t / 60 % 60; *m = t / 3600;
    if (*m >= most) { *m = most - 1; *s = 59; *f = 99; }
}

/* the fortune teller's: each stage's hint, its price, a mark when bought */
static void hints(uint32_t slot, float dx, float dy, uint32_t alpha)
{
    for (int32_t i = 0; i != I(0x52d530u + 136 * PLACE) - 1; i++) {
        const uint32_t row = 136 * PLACE + 16 * (uint32_t)i, white = alpha << 24 | 0xffffffu, colour = i == CHOSEN ? alpha << 24 | 0xffff37u : white;
        char b[256];
        if (i >= 1 && B(slot + 0x379f) == 0 && B(slot + 0x3a70 + W(0x52d4a4u + row)) == 0) continue;   /* the stage before: not seen */
        const long double down = (long double)(32 * i) + dy;
        const float mark = (float)down;
        const uint32_t y = bits(down + 120.0f), right = bits((long double)dx + 368.0f);
        text(0x47851b, bits((long double)dx + 192.0f), y, W(0x52d4b0u + row), colour);
        gc3(0x478543, 0x4c238fu, P(b), 0x4df5c0u, W(0x52d4bcu + row));
        text(0x47856a, right, y, P(b), colour);
        if (B(slot + 0x3738 + W(0x52d4b4u + row)) == 2) gc5(0x4785a3, 0x467550u, bits((long double)dx + 436.0f), y, CLEAR, colour, MIDDLE);
        texture(0x9e56938u);
        if (B(slot + 0x41e8 + 8 * PLACE + (uint32_t)i) == 0) continue;
        quad(0x478632, 0x9e56938u, real(right), (float)((long double)mark + 116.0f), 32.0f, 32.0f, 64.0f, 320.0f, 95.0f, 351.0f, white);
        gc0(0x47863a, 0x405e00u);
    }
}
/* the survival dungeon's ten best */
static void record(uint32_t slot, int32_t i, uint32_t colour)
{
    const int32_t t = I(slot + 0x4244 + 8 * (uint32_t)i);
    const float y = (float)(23 * i);
    int32_t m, s, f;
    char b[256];
    clock(t, 1000, &m, &s, &f);
    gc3(0x477f82, 0x4c238fu, P(b), 0x52df3cu, (uint32_t)i);
    text(0x477fb9, bits(224.0f), bits((long double)y + 124.0f), P(b), colour);
    if (t == 0) return;
    const uint32_t floor = W(slot + 0x4240 + 8 * (uint32_t)i);
    if (floor == 60) gc2(0x477fe5, 0x4c238fu, P(b), 0x52df30u);   /* "Domination" */
    else gc3(0x478006, 0x4c238fu, P(b), 0x52df24u, floor + 1);
    centred(0x47802c, 284.0f, (long double)y + 126.0f, P(b), colour, MIDDLE);
    gc5(0x478049, 0x4c238fu, P(b), 0x52df0cu, (uint32_t)m, (uint32_t)s, (uint32_t)f);
    centred(0x47806f, 376.0f, (long double)y + 132.0f, P(b), colour, SMALL);
}
static void best_time(uint32_t slot, uint32_t row, float down, uint32_t alpha)
{
    const uint32_t number = W(row + 4);
    const int32_t t = I(slot + 0x3b38 + 4 * number);
    const int clear = B(slot + 0x3738 + number) == 2;
    const float y = (float)((long double)down + 140.0f);
    int32_t m, s, f;
    char b[256];
    clock(t, 100, &m, &s, &f);
    if (JAPANESE) {                                  /* small pictures of the words and digits */
        texture(0x9e56988u);
        quad(0x4781e7, 0x9e56988u, 224.0f, y, 40.0f, 10.0f, 128.0f, 0.0f, 168.0f, 10.0f, ~0u);
        if (t == 0) gc2(0x478200, 0x4c238fu, P(b), 0x52df00u);   /* "--:--:--" */
        else gc5(0x47821a, 0x4c238fu, P(b), 0x52def0u, (uint32_t)m, (uint32_t)s, (uint32_t)f);
        for (int32_t k = 0; k != 8; k++) {
            const int8_t c = (int8_t)b[k];
            const int32_t n = c == '-' ? 11 : c == ':' ? 10 : c - '0';
            quad(0x4782b8, 0x9e56988u, (float)((long double)(8 * k) + 268.0f), y, 8.0f, 10.0f, (float)(8 * n), 0.0f, (float)(8 * n + 8), 10.0f, ~0u);
        }
        quad(0x478322, 0x9e56988u, 336.0f, y, 40.0f, 10.0f, 168.0f, 0.0f, 208.0f, 10.0f, ~0u);
        if (clear) quad(0x478390, 0x9e56988u, 380.0f, y, 32.0f, 10.0f, 96.0f, 0.0f, 128.0f, 10.0f, 0xffffff9bu);
        gc0(0x478398, 0x405e00u);
        return;
    }
    if (t == 0) gc2(0x4783b3, 0x4c238fu, P(b), 0x52ded4u);   /* "BestTime --:--:-- Treasure" */
    else gc5(0x4783cd, 0x4c238fu, P(b), 0x52deb0u, (uint32_t)m, (uint32_t)s, (uint32_t)f);
    centred(0x4783ff, 304.0f, y, P(b), alpha << 24 | 0xffffffu, SMALL);
    if (clear) centred(0x478437, 412.0f, y, CLEAR, alpha << 24 | 0xffff37u, SMALL);
}
static int stages(uint32_t slot, uint32_t alpha)
{
    const int32_t rows = PLACE == 8 ? 11 : I(0x52d530u + 136 * PLACE);   /* 8: the survival dungeon (lead) */
    if (rows == 0) return 0;
    for (int32_t i = 0; i != rows; i++) {
        const uint32_t colour = i == CHOSEN ? alpha << 24 | 0xffff37u : alpha << 24 | 0xffffffu, place = 136 * PLACE, row = 0x52d4a0u + place + 16 * (uint32_t)i;
        if (i == 0) { centred(0x477eb7, 320.0f, 120.0f, PLACE == 1 ? 0x52df4cu : 0x52df40u, colour, MIDDLE); continue; }   /* "Full Tutorial", "Story Mode" */
        if (PLACE == 8) { record(slot, i, colour); continue; }
        if (i >= 2 && B(slot + 0x379f) == 0 && B(slot + 0x3a70 + W(0x52d4b4u + place + 16 * (uint32_t)(i - 2))) == 0) continue;
        const float down = (float)(32 * i);
        centred(0x4780dc, 320.0f, (long double)down + 120.0f, W(row), colour, MIDDLE);
        if (I(row + 8) != -1) best_time(slot, row, down, alpha);
    }
    return 1;
}

/* FUN_00477b60 */
void map_list_draw(void)
{
    const uint32_t slot = SLOT;
    const int teller = W(0x9b27284u) == 11 || W(0x9b27298u) != 0;
    const float dx = teller ? -48.0f : 0.0f, dy = teller ? -32.0f : 0.0f;
    gc0(0x477b8c, 0x47d2e0u);
    if (SLID != 0) {
        const float open = (float)((long double)SLID * 0.125f);
        const long double middle = (long double)dx + 320.0f;
        texture(0x9e56938u);
        quad(0x477ce2, 0x9e56938u, (float)(middle - (teller ? 192.0f : 145.59999f)), (float)((long double)dy + 240.0f - (long double)open * 160.0f),
             teller ? 384.0f : real(0x43919999u), (float)((long double)open * 320.0f), 0.0f, 0.0f, teller ? 256.0f : 224.0f, 320.0f, ~0u);
        gc0(0x477cea, 0x405e00u);
        texture(0x9e56948u);                         /* the place's name plate */
        const int32_t plate = I(0x52d534u + 136 * PLACE);
        quad(0x477db3, 0x9e56948u, (float)((long double)(float)middle - 90.0f + 8.0f), (float)((long double)dy + 64.0f), 180.0f, 56.0f,
             0.0f, (float)(56 * plate), 180.0f, (float)(56 * (plate + 1)), (uint32_t)(int32_t)(int64_t)((long double)open * 255.0f) << 24 | 0xffffffu);
        gc0(0x477dbb, 0x405e00u);
        gc0(0x477dc0, 0x47d2e0u);
        stage(17, 2); stage(16, 2);
        const uint32_t alpha = 32 * SLID > 255 ? 255u : (uint32_t)(32 * SLID);
        texture(0x9e6e02cu);
        if (teller) hints(slot, dx, dy, alpha);
        else if (stages(slot, alpha)) { gc0(0x478454, 0x4307f0u); return; }
    }
    gc0(0x478674, 0x4307f0u);
}
