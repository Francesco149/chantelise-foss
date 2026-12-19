/* shopdraw.c — src/shopdraw.h. Names: leads. */
#include "shopdraw.h"
#include "com.h"
#include "gate.h"
#include <stdint.h>
#include <string.h>

#define I(a) (*(int32_t *)(uintptr_t)(a))
#define W(a) (*(uint32_t *)(uintptr_t)(a))
#define F(a) (*(float *)(uintptr_t)(a))
#define B(a) (*(uint8_t *)(uintptr_t)(a))
#define P(x) ((uint32_t)(uintptr_t)(x))
#define DEV ((void *)(uintptr_t)W(0x9e6f69cu))       /* IDirect3DDevice8 */
#define SLOT (0x9c3c368u + 17068u * W(0x9b272acu))
#define TAB I(0x9e9e680u)                            /* 0 buy, 1 sell, 2 talk, 3 exit */
#define ROW(tab) I(0x9e8bb10u + 4 * (uint32_t)(tab))
#define TOP(tab) I(0x9e8bb08u + 4 * (uint32_t)(tab))
#define TICKS I(0x9e9e688u)
#define LEAVING I(0x9e9e684u)
#define WALKS_IN I(0x9e9e67cu)                       /* 1: she comes in from the right first */
#define GOODS(i) I(0x9e89108u + 4 * (uint32_t)(i))
#define BAG(i) I(0x9e889d8u + 8 * (uint32_t)(i))     /* item, count */
#define ITEM(i) (596u * (uint32_t)(i))
#define WINDOW 0x9e56958u                            /* bmp/shopwin.tga */
#define CHOSEN 0xffffff2du
#define MONEY 0xffffff37u
#define ONE 0x3f800000u

static uint32_t bits(long double v) { float f = (float)v; uint32_t u; __builtin_memcpy(&u, &f, 4); return u; }
static int32_t ftol(long double v) { return (int32_t)(int64_t)v; }
static void texture(uint32_t rec) { void *d = DEV; COM_FN(com_fn3, d, 0xf4)(d, 0, W(rec)); }
static void state(uint32_t s, uint32_t v) { void *d = DEV; COM_FN(com_fn3, d, 0xc8)(d, s, v); }
static void stage(uint32_t t, uint32_t v) { void *d = DEV; COM_FN(com_fn4, d, 0xfc)(d, 0, t, v); }
static float text(uint32_t site, long double x, long double y, uint32_t s, uint32_t colour)
{
    const uint32_t a[5] = { bits(x), bits(y), s, colour, ONE };
    return (float)g_gate.callf(site, 0x466d00u, 5, a);
}
static void quad(uint32_t site, uint32_t tex, float x, float y, float w, float h, float u0, float v0, float u1, float v1, uint32_t colour)
{
    float to[4] = { x, y, w, h }, from[4] = { u0, v0, u1, v1 };
    gc4(site, 0x405980u, P(to), P(from), tex, colour);
}
/* up to n letters of two bytes; how many there were */
static int32_t letters(char *to, uint32_t from, int32_t n)
{
    int32_t k = 0;
    memset(to, 0, 256);
    while (k != n) {
        if ((to[2 * k] = (char)B(from + 2 * (uint32_t)k)) == 0) break;
        if ((to[2 * k + 1] = (char)B(from + 2 * (uint32_t)k + 1)) == 0) break;
        k++;
    }
    return k;
}
static int32_t price(uint32_t slot, int32_t item)
{
    const int32_t full = I(0x9e8bc74u + ITEM(item));
    int32_t p = full;
    if (TAB == 1) {                                  /* half; 3 % less for each one she bought already, never under a twentieth */
        int32_t sold = I(slot + 0x342c + 4 * (uint32_t)item);
        if (full == -1) return -1;
        p = full / 2;
        if (sold > 0) {
            long double v = p;
            for (; sold != 0; sold--) v *= 0.97f;
            p = ftol(v);
            if (p < full / 20) p = full / 20;
        }
    } else for (int32_t n = I(slot + 0x322c + 4 * (uint32_t)item); n > 0; n--) p = (int32_t)(2u * (uint32_t)p);   /* double for each one bought */
    return p;
}
static void room(void)
{
    if (W(0x9e9e674u) == 0) {
        float x = 240.0f;
        texture(0x9e56938u);
        quad(0x47a772, 0x9e56938u, 0.0f, 0.0f, 640.0f, 480.0f, 0.0f, 0.0f, 640.0f, 480.0f, ~0u);
        gc0(0x47a77a, 0x405e00u);
        if (WALKS_IN == 1) { x = (float)(1280.0f - (long double)(10 * TICKS)); if (x < 240.0f) x = 240.0f; }
        const uint32_t aira = TICKS >= 60 && LEAVING == 0 ? 0x9e56948u : 0x9e56968u;
        texture(aira);
        quad(0x47a899, aira, x, -32.0f, 512.0f, 512.0f, 0.0f, 0.0f, 512.0f, 512.0f, ~0u);
    }
    gc0(0x47a8a5, 0x405e00u);
    texture(WINDOW);
    quad(0x47a912, WINDOW, 0.0f, 288.0f, 640.0f, 192.0f, 0.0f, 0.0f, 640.0f, 192.0f, ~0u);
    quad(0x47a968, WINDOW, 0.0f, 16.0f, 380.0f, 340.0f, 640.0f, 0.0f, 1020.0f, 340.0f, ~0u);
    quad(0x47a9d0, WINDOW, (float)(80 * TAB + 16), 32.0f, 80.0f, 32.0f, 0.0f, 192.0f, 320.0f, 224.0f, ~0u);
    if (TAB < 2) quad(0x47aa52, WINDOW, 24.0f, (float)(40 * (ROW(TAB) - TOP(TAB)) + 72), 320.0f, 32.0f, 0.0f, 192.0f, 320.0f, 224.0f, ~0u);
    gc0(0x47aa5a, 0x405e00u);
}
static void says(void)
{
    const int32_t line = I(0x52e868u);
    char b[256];
    if (F(0x9e9e690u) == 0.0f || line == -1) return;
    int32_t n = ftol(F(0x9e9e68cu));
    const uint32_t s = 0x52df80u + 28 * W(0x9e88de8u + 4 * (uint32_t)line);
    n -= letters(b, W(s), n);
    text(0x47ac39, 48.0f, 376.0f, P(b), ~0u);
    if (n <= 0) return;
    n -= letters(b, W(s + 4), n);
    text(0x47acad, 48.0f, 404.0f, P(b), ~0u);
    if (n <= 0) return;
    letters(b, W(s + 8), n);
    text(0x47ad1b, 48.0f, 432.0f, P(b), ~0u);
}
static void list(uint32_t slot)
{
    const int32_t count = TAB != 0 ? I(0x9e88dd8u) : I(0x9e9e670u);
    char b[256], cost[256];
    for (int32_t i = 0; i != 6; i++) {
        if (i >= count) continue;
        uint32_t colour = i == ROW(TAB) - TOP(TAB) ? CHOSEN : ~0u, name = P(b);
        const float y = (float)((long double)(40 * i) + 72.0f);
        int32_t item;
        if (TAB == 0) { item = GOODS(TOP(0) + i); name = 0x9e8bc84u + ITEM(item); }
        else {
            const uint32_t n = W(0x9e889dcu + 8 * (uint32_t)(TOP(TAB) + i));
            item = BAG(TOP(TAB) + i);
            if (I(0x9e8bc74u + ITEM(item)) == -1) colour = 0xffff3737u;   /* she does not buy it */
            if (n == 1) gc3(0x47adff, 0x4c238fu, P(b), 0x4df5c8u, 0x9e8bc84u + ITEM(item));
            else gc4(0x47ae1b, 0x4c238fu, P(b), 0x52ca90u, 0x9e8bc84u + ITEM(item), n);
        }
        text(0x47ae46, 56.0f, y, name, colour);
        const int32_t p = price(slot, item);
        if (p == -1) { text(0x47aedc, 256.0f, y, 0x530d94u, colour); continue; }   /* " ------" */
        gc3(0x47aef9, 0x4c238fu, P(cost), 0x530d90u, (uint32_t)p);
        const float w = text(0x47af12, 256.0f, y, P(cost), colour);
        texture(WINDOW);                             /* the coin */
        quad(0x47af96, WINDOW, (float)((long double)w + 250.0f), (float)(40 * i + 76), 32.0f, 24.0f, 0.0f, 240.0f, 64.0f, 288.0f, colour);
        gc0(0x47af9e, 0x405e00u);
    }
    if (LEAVING == 0 && TICKS >= 100 * WALKS_IN + 60 && ROW(TAB) < count) {
        const int32_t item = TAB != 0 ? BAG(ROW(TAB)) : GOODS(ROW(0));
        text(0x47b036, 48.0f, 380.0f, 0x9e8bcc4u + ITEM(item), ~0u);
        text(0x47b055, 48.0f, 420.0f, 0x9e8bdc4u + ITEM(item), ~0u);
    }
    /* retail works the six prices out once more here and drops them */
    texture(0x9e567d8u);
    for (int32_t i = 0; i != 6; i++) {
        if (i >= count) continue;
        const int32_t item = TAB != 0 ? BAG(TOP(TAB) + i) : GOODS(TOP(0) + i);
        const long double u = (long double)(item % 8) * 32.0f;
        const float v = (float)((long double)(item / 8) * 32.0f);
        quad(0x47b1d0, 0x9e567d8u, 16.0f, (float)(40 * i + 72), 32.0f, 32.0f, (float)u, v, (float)(u + 32.0f), (float)((long double)v + 32.0f), ~0u);
    }
    gc0(0x47b1ec, 0x405e00u);
}

/* FUN_0047a6d0 */
void shop_draw(void)
{
    const uint32_t slot = SLOT;
    char b[256];
    gc0(0x47a6f8, 0x47d2e0u);
    room();
    stage(1, 4);
    state(7, 0); state(14, 0); state(27, 1); state(19, 5); state(20, 6); state(24, 0);
    stage(17, 2); stage(16, 2);
    void *d = DEV;
    COM_FN(com_fn2, d, 0x130)(d, 0x142);             /* SetVertexShader: XYZ | DIFFUSE | TEX1 */
    state(28, 0);
    texture(0x9e6e02cu);
    for (int32_t i = 0; i != 4; i++) text(0x47ab7c, (long double)(80 * i) + 24.0f, 32.0f, W(0x52df60u + 4 * (uint32_t)i), i == TAB ? CHOSEN : ~0u);
    says();
    if (TAB < 2) list(slot);
    gc3(0x47b206, 0x4c238fu, P(b), 0x52cc54u, W(slot + 32));
    const float w = text(0x47b227, 216.0f, 312.0f, P(b), MONEY);
    texture(WINDOW);
    quad(0x47b2a4, WINDOW, (float)((long double)w + 216.0f), 316.0f, 32.0f, 24.0f, 0.0f, 240.0f, 64.0f, 288.0f, MONEY);
    gc0(0x47b2ac, 0x405e00u);
    gc0(0x47b2b1, 0x479a40u);
    gc0(0x47b2b6, 0x4307f0u);
}
