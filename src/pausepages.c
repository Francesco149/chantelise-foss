/* pausepages.c — src/pausepages.h. Names: leads. */
#include "pausepages.h"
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
#define TOP_ROW W(0x9e8871cu + 4 * W(0x9e88784u))    /* of the open page */
#define SCROLL I(0x9e88794u)
#define ONE 0x3f800000u

static uint32_t bits(long double v) { float f = (float)v; uint32_t u; __builtin_memcpy(&u, &f, 4); return u; }
static void texture(uint32_t rec) { void *d = DEV; COM_FN(com_fn3, d, 0xf4)(d, 0, W(rec)); }
static void text(uint32_t site, float x, long double y, uint32_t s)
{
    const uint32_t a[5] = { bits(x), bits(y), s, ~0u, ONE };
    g_gate.callf(site, 0x466d00u, 5, a);             /* the width in st0: dropped */
}
/* a page comes in from the left, 64 a tick */
static float slide(void)
{
    const float x = (float)((long double)I(0x9e8877cu) * 64.0f - 640.0f);
    return x > 0.0f ? 0.0f : x;
}
static void hand(uint32_t add, uint32_t flush, float x)
{
    texture(0x9e56718u);
    long double s = x87_fsin((long double)I(0x9e88774u) * 0.1f) * 8.0f;
    if (s < 0.0f) s = -s;
    float from[4] = { 352.0f, 192.0f, 392.0f, 232.0f };
    float to[4] = { (float)((long double)F(0x9e6f6f0u) + x - 30.0f - s), (float)((long double)F(0x9e6f6f4u) - 8.0f), 40.0f, 40.0f };
    gc4(add, 0x405980u, P(to), P(from), 0x9e56718u, ~0u);
    gc0(flush, 0x405e00u);
}

/* FUN_0046a9b0 */
void magic_page_draw(void)
{
    const float x = slide();
    gc4(0x46a9ff, 0x46b690u, bits((long double)x + 200.0f), bits(190.0f), bits(300.0f), bits(240.0f));
    texture(0x9e56748u);
    for (uint32_t r = 0; r != 8; r++)                /* up to four stones a spell */
        for (uint32_t c = 0; c != 4; c++) {
            const int32_t n = I(0x52c27cu + 4 * (4 * (TOP_ROW + r) + c));
            if (n == -1) continue;
            float from[4] = { 0.0f, (float)((long double)n * 64.0f), 64.0f, (float)(((long double)n + 1.0f) * 64.0f) };
            float to[4] = { (float)((long double)(int32_t)(28 * c) + x + 64.0f), (float)(int32_t)(64 + 32 * r), 32.0f, 32.0f };
            gc4(0x46aabd, 0x405980u, P(to), P(from), 0x9e56748u, ~0u);
        }
    gc0(0x46aaea, 0x405e00u);
    const float names = (float)((long double)x + 176.0f);
    for (uint32_t i = 0; i != 8; i++) text(0x46ab36, names, (long double)(int32_t)(32 * i) + 68.0f, W(0x52c37cu + 4 * (TOP_ROW + i)));
    hand(0x46abf7, 0x46abfc, x);
}
/* FUN_0046ac10 */
void options_page_draw(void)
{
    const float x = slide();
    char b[256];
    gc4(0x46ac60, 0x46b690u, bits((long double)x + 200.0f), bits(190.0f), bits(350.0f), bits(240.0f));
    const float names = (float)((long double)x + 56.0f);
    for (uint32_t i = 0; i != 5; i++) text(0x46aca0, names, (long double)(int32_t)(40 * i) + 96.0f, W(0x52c3bcu + 4 * i));
    const float at = (float)((long double)x + 304.0f);
    gc3(0x46acd1, 0x4c238fu, P(b), 0x4df5c4u, W(0x9c5a94cu)); text(0x46acfa, at, 96.0f, P(b));
    gc3(0x46ad12, 0x4c238fu, P(b), 0x4df5c4u, W(0x9c5a948u)); text(0x46ad29, at, 136.0f, P(b));
    gc3(0x46ad44, 0x4c238fu, P(b), 0x4df5c4u, W(0x9c5a950u)); text(0x46ad5b, at, 176.0f, P(b));
    gc3(0x46ad7a, 0x4c238fu, P(b), 0x4df5c8u, W(0x52c3d0u + 4 * W(0x9c5a958u))); text(0x46ad91, at, 216.0f, P(b));
    gc3(0x46adb3, 0x4c238fu, P(b), 0x4df5c8u, W(0x52c3dcu + 4 * W(0x9c5a954u))); text(0x46adca, at, 256.0f, P(b));
    hand(0x46ae79, 0x46ae7e, x);
}
/* FUN_0046ae90 */
void fish_page_draw(void)
{
#define FISH 0x5109a8u                               /* 820 bytes an item: +0x28 how far off the middle, +0x2c its turn in degrees */
    const uint32_t slot = SLOT;
    char b[256];
    texture(0x9e56718u);
    const float x = slide();
    for (int32_t r = 0; r != 3; r++)                 /* the last row has one place */
        for (int32_t c = 0; c != 3; c++) {
            if (r + SCROLL == 15 && c != 0) continue;
            float from[4] = { 640.0f, 320.0f, 746.0f, 426.0f };
            float to[4] = { (float)((long double)(106 * c) + x + 316.0f), (float)(32 + 96 * r), 106.0f, 106.0f };
            gc4(0x46af7b, 0x405980u, P(to), P(from), 0x9e56718u, ~0u);
        }
    gc0(0x46afaa, 0x405e00u);
    for (int32_t r = 0; r != 3; r++)
        for (int32_t c = 0; c != 3; c++) {
            const int32_t row = r + SCROLL, y = 96 * r;
            const uint32_t n = W(0x52c1bcu + 4 * (uint32_t)(3 * row + c)), rec = 0x9e56d70u + 16 * n, f = FISH + 820 * n;
            if ((row == 15 && c != 0) || (B(slot + 0x379d) == 0 && W(slot + 0x3cc8 + 4 * n) == 0)) continue;   /* never caught */
            const float cx = (float)(106 * c);
            texture(rec);
            if (I(f + 0x2c) == 0) {
                float from[4] = { 0.0f, 0.0f, 128.0f, 128.0f };
                float to[4] = { (float)((long double)I(f + 0x28) + cx + x + 329.0f), (float)(y + 45), 80.0f, 80.0f };
                gc4(0x46b0a0, 0x405980u, P(to), P(from), rec, ~0u);
                gc0(0x46b0a8, 0x405e00u);
            } else {
                const long double turn = (long double)I(f + 0x2c) * 0.017453292f;
                const uint32_t uv[4] = { 0, 0, ONE, ONE };
                const float at[4] = { (float)(x87_fcos(turn) * I(f + 0x28) + cx + x + 369.0f), (float)((long double)y - x87_fsin(turn) * I(f + 0x28) + 85.0f), 40.0f, (float)turn };
                gc3(0x46b132, 0x407160u, P(at), P(uv), ~0u);
            }
            const uint32_t mid = bits((long double)cx + x + 369.0f);
            const float fy = (float)y;
            gc3(0x46b159, 0x4c238fu, P(b), 0x52ca88u, (uint32_t)(3 * row + c + 1));   /* "NO.%2d" */
            gc5(0x46b19a, 0x467550u, mid, bits((long double)fy + 45.0f), P(b), ~0u, 0x3f09d89eu);
            gc3(0x46b1b5, 0x4c238fu, P(b), 0x4df5c0u, W(slot + 0x3e58 + 4 * n));
            gc5(0x46b1d8, 0x467550u, mid, bits((long double)fy + 109.0f), P(b), ~0u, 0x3f09d89eu);
        }
    gc0(0x46b21b, 0x405e00u);
}
