/* teller.c — src/teller.h */
#include "teller.h"
#include "com.h"
#include "gate.h"

#define I(a) (*(int32_t *)(uintptr_t)(a))
#define W(a) (*(uint32_t *)(uintptr_t)(a))
#define F(a) (*(float *)(uintptr_t)(a))
#define B(a) (*(uint8_t *)(uintptr_t)(a))
#define P(x) ((uint32_t)(uintptr_t)(x))
#define DEV ((void *)(uintptr_t)W(0x9e6f69cu))       /* IDirect3DDevice8 */
#define SLOT (0x9c3c368u + 17068u * W(0x9b272acu))

static uint32_t bits(long double v) { float f = (float)v; uint32_t u; __builtin_memcpy(&u, &f, 4); return u; }
static void texture(uint32_t rec) { void *d = DEV; COM_FN(com_fn3, d, 0xf4)(d, 0, W(rec)); }

/* FUN_004072a0 */
void equip_box_draw(int32_t x, int32_t y, int32_t chosen)
{
    static const struct { int32_t shift, inset; float u, v, low, w; } box[4] = {   /* 2, 3, 4 places; else 5 */
        { 32, 10, 368.0f, 256.0f, 319.0f, 143.0f }, { 0, 6, 312.0f, 320.0f, 383.0f, 199.0f },
        { -56, 4, 256.0f, 384.0f, 447.0f, 255.0f }, { -122, 12, 192.0f, 448.0f, 511.0f, 319.0f } };
    const uint32_t slot = SLOT;
#define PLACES (*(int16_t *)(uintptr_t)(slot + 0x24))
    int32_t set = I(0x9b275c4u);                     /* a debug override (lead); -1: none */
    if (set != -1) {
        if (set > 5) I(0x9b275c4u) = set = 5;
        else if (set < 2) I(0x9b275c4u) = set = 2;
        PLACES = (int16_t)set;
    }
    const int n = PLACES >= 2 && PLACES <= 4 ? PLACES - 2 : 3;
    const int32_t left = x + box[n].shift;
    const float top = (float)(y + 8), row = (float)y;
    texture(0x9e55a18u);
    float from[4] = { box[n].u, box[n].v, 511.0f, box[n].low }, to[4] = { (float)left, top, box[n].w, 63.0f };
    gc4(0x407477, 0x405980u, P(to), P(from), 0x9e55a18u, ~0u);
    for (int32_t i = 0; i != PLACES; i++) {
        float f[4] = { 448.0f, 128.0f, 511.0f, 175.0f }, t[4] = { (float)(left + box[n].inset + 58 * i), row, 63.0f, 47.0f };
        gc4(0x407537, 0x405980u, P(t), P(f), 0x9e55a18u, chosen == -1 || i == chosen ? ~0u : 0xffe1e1e1u);
    }
    gc0(0x407553, 0x405e00u);
    texture(0x9e567d8u);
    for (int32_t i = 0; i != PLACES; i++) {
        const int32_t item = I(slot + 0x3634 + 4 * (uint32_t)i);
        if (item == -1) continue;
        const long double u = (long double)(item % 8) * 32.0f;
        const float v = (float)((long double)(item / 8) * 32.0f);
        float f[4] = { (float)u, v, (float)(u + 32.0f), (float)((long double)v + 32.0f) };
        float t[4] = { (float)(left + box[n].inset + 16 + 58 * i), top, 32.0f, 32.0f };
        gc4(0x407634, 0x405980u, P(t), P(f), 0x9e567d8u, W(slot + 0x4298 + 4 * (uint32_t)i) != 0 ? 0xff7f7f7fu : ~0u);   /* locked: dark */
    }
    gc0(0x407657, 0x405e00u);
}

/* FUN_00477800 */
void map_teller_tick(void)
{
#define KEYS W(0x9e6d7fcu)
#define SAYS W(0x9ab1f14u)                           /* 0 the greeting, 1 the price, 2 too weak, 3 the hint */
#define MAP W(0x9e88928u)
#define HINT W(0x9e8892cu)
#define LIST I(0x9e88930u)                           /* the map's hints: 1 opening or open, 2 closing */
#define SLID I(0x9e88934u)
#define ASKING W(0x9e88920u)
#define LEAVING W(0x9e88924u)
#define COST I(0x52d4bcu + 136 * MAP + 16 * HINT)
#define BOUGHT B(slot + 0x41e8 + 8 * MAP + HINT)
#define MAX_HP I(slot + 12)
    const uint32_t slot = SLOT;
    if (LEAVING != 0) {
        if (gc0(0x477832, 0x458830u) != 0) { W(0x9b27284u) = 1; gc2(0x47784c, 0x458790u, 0, 17); }
    } else if (ASKING != 0) {
        const uint32_t answer = gc1(0x477866, 0x479930u, 0);
        if (answer == 1) { SAYS = 3; BOUGHT = 1; MAX_HP -= COST; }
        else if (answer == 0) { ASKING = 0; gc2(0x4778e9, 0x4307b0u, bits(112.0f), bits((long double)(int32_t)(32 * HINT) + 104.0f)); }
    } else if (LIST > 0) {
        int closed = 0;
        if (LIST == 1) { if (SLID < 8) SLID++; }
        else if (--SLID == 0) { LIST = 0; closed = 1; }
        if (!closed && SLID == 8) {
            if (KEYS & 0x10) {
                if (BOUGHT == 0) {
                    if (MAX_HP <= COST) SAYS = 2;
                    else {
                        char b[256];
                        gc1(0x47798d, 0x47b710u, 323);
                        ASKING = 1;
                        gc4(0x4779ca, 0x4c238fu, P(b), 0x52de90u, (uint32_t)MAX_HP, (uint32_t)(MAX_HP - COST));
                        gc1(0x4779d4, 0x4798f0u, P(b));
                    }
                }
            } else if (KEYS & 0x20) {
                gc1(0x4779ea, 0x47b710u, 317);
                LIST = 2;
                const uint32_t at = 8 * MAP;         /* the hand back to the map's place */
                gc2(0x477a2b, 0x4307b0u, bits(((long double)F(0x52d3d4u + at) - 16.0f) * 0.69999999f), bits(((long double)F(0x52d3d8u + at) + 28.0f) * 0.69999999f));
            } else {
                gc0(0x477a38, 0x477030u);
                I(0x9ab1f3cu) = COST;
                if (W(0x9ab1f38u) != HINT) { W(0x9ab1f38u) = HINT; SAYS = BOUGHT != 0 ? 3 : 1; }
            }
        }
    } else if (F(0x9e8891cu) > 10.0f) {
        SAYS = 0;
        if (KEYS & 0x20) { LEAVING = 1; gc2(0x477abd, 0x458680u, 0, 17); }
        else if (KEYS & 0x10) {
            W(0x9ab1f38u) = ~0u; HINT = 0; LIST = 1;
            gc2(0x477aef, 0x4307b0u, bits(112.0f), bits(104.0f));
            gc1(0x477af9, 0x47b710u, 323);
        } else gc1(0x477b05, 0x477260u, 1);
    }
    gc0(0x477b0d, 0x430770u);
    F(0x9e8891cu) = (float)((long double)F(0x9e8891cu) + 1.0f);
    W(0x9ab1f34u) = MAP; W(0x9ab1f20u) = HINT;
}
