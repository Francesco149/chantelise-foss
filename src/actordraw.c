/* actordraw.c — src/actordraw.h. Names: leads. */
#include "actordraw.h"
#include "com.h"
#include "crt.h"
#include "fielddraw.h"
#include "gate.h"
#include "x87.h"
#include <string.h>

#define I(a) (*(int32_t *)(uintptr_t)(a))
#define W(a) (*(uint32_t *)(uintptr_t)(a))
#define F(a) (*(float *)(uintptr_t)(a))
#define P(x) ((uint32_t)(uintptr_t)(x))
#define DEV ((void *)(uintptr_t)W(0x9e6f69cu))       /* IDirect3DDevice8 */
#define MAP W(0x9c5af10u)

static uint32_t bits(long double v) { float f = (float)v; uint32_t u; __builtin_memcpy(&u, &f, 4); return u; }
static int32_t ftol(long double v) { return (int32_t)(int64_t)v; }
static void state(uint32_t s, uint32_t v) { void *d = DEV; COM_FN(com_fn3, d, 0xc8)(d, s, v); }
static void stage(uint32_t t, uint32_t v) { void *d = DEV; COM_FN(com_fn4, d, 0xfc)(d, 0, t, v); }
static void light(uint32_t l) { void *d = DEV; COM_FN(com_fn3, d, 0xb0)(d, 0, l); }
static void times(uint32_t site, float *m, float *by) { gc3(site, 0x4806e0u, P(m), P(by), P(m)); }   /* m = by * m */
static void turn_y(uint32_t s1, uint32_t s2, float *m, uint32_t e)
{
    float r[16];
    gc2(s1, 0x48115du, P(r), bits((long double)3.1415927410125732f - F(e + 0x41c)));
    times(s2, m, r);
}

/* FUN_00431ad0 */
void actor_model_draw(uint32_t e)
{
    const int32_t kind = I(e + 0x420);
    const uint32_t row = 0x5249f8u + 100u * (uint32_t)kind, own = I(MAP + 0x1ae0) != 0;
    I(0x4dee60u) = 2;
    if (I(e + 0x1c) != 0) map_blend(own ? 6 : 4);    /* hit: brighter */
    else if (own) map_blend(4);
    else { map_blend(1); state(137, 0); }
    const uint32_t map = MAP;
    if (I(map + 0x1a88) != 0) {                      /* a lamp: lit only while nothing stands between */
        uint32_t hit = 0;
        const uint32_t a[7] = { W(e + 0x3ec), W(e + 0x3f0), W(e + 0x3f4), bits((long double)F(map + 0x1a7c) - F(e + 0x3ec)),
                                bits((long double)F(map + 0x1a80) - F(e + 0x3f0)), bits((long double)F(map + 0x1a84) - F(e + 0x3f4)), P(&hit) };
        light(gcn(0x431bd4, 0x42f5d0u, 7, a) != 0 ? 0x9c3c220u : 0x9c3bdd0u);
    }
    const float size = (float)((long double)F(row + 0x3c) * F(row + 0x24) * 0.03999999910593033f);
    const uint32_t s = bits(size), ns = bits(-(long double)size);
    const int32_t alpha = I(e + 0x3d8), gb = kind == 62 ? 255 - 6 * I(e + 0xb1c) : 255;   /* 62: reddens */
    const int tinted = alpha != 255 || gb != 255;
    if (tinted) {
        state(60, (((uint32_t)alpha << 16 | (uint32_t)gb) | 0xff00u) << 8 | (uint32_t)gb);   /* D3DRS_TEXTUREFACTOR */
        stage(4, 4); stage(5, 2); stage(6, 3); stage(1, 4); stage(2, 2); stage(3, 3);
    }
    const uint32_t model = 752u * W(row + 4), self = 0x9e69d30u + model;
    const uint32_t pose[3] = { e + 0x70, e + 0x200, W(e + 0x28) };
    uint32_t part = 0;
    float m[16];
    if (kind != 5 && kind != 6) {
        const int still = kind == 4;
        if (!still) {                                /* retail gives kind 29 a colour by its state first: overwritten here */
            F(0x9c3c324u) = (crt_rand() & 1) == 0 ? 1.0f : 0.0f;
            F(0x9c3c328u) = 1.0f; F(0x9c3c32cu) = 0.0f;
        }
        gc4(still ? 0x431da6 : 0x431f50, 0x481043u, P(m), W(e + 0x3ec), W(e + 0x3f0), W(e + 0x3f4));
        memcpy((void *)(uintptr_t)(0x9e69f94u + model), m, 64);
        gc4(still ? 0x431dee : 0x431f98, 0x480fb3u, P(m), ns, s, s);
        if (still) turn_y(0x431e08, 0x431e1c, m, e); else turn_y(0x431fb2, 0x431fc6, m, e);
        memcpy((void *)(uintptr_t)(0x9e69f54u + model), m, 64);
        g_gate.call(still ? 0x432266 : 0x43201c, 0x404570u, self, 3, pose);
        gc1(still ? 0x43226c : 0x432022, 0x405290u, e);
        if (kind == 63 || kind == 70) part = 9;
        else if (kind == 64 || kind == 71) part = 14;
    } else {                                         /* a pair that swings round a point beside it */
        float t[16];
        const long double w = 1.0f - x87_fcos((long double)I(e + 0xa20) * 0.07853981852531433f);
        const float up = (float)w, out = (float)(w * 5.0f);
        gc4(0x4320a6, 0x481043u, P(m), bits((long double)out + F(e + 0x3ec)), bits((long double)up * 3.0f + F(e + 0x3f0)), W(e + 0x3f4));
        memcpy((void *)(uintptr_t)(0x9e69f94u + model), m, 64);
        gc4(0x4320ee, 0x480fb3u, P(m), ns, s, s);
        gc4(0x432124, 0x481043u, P(t), bits((long double)out / size), bits((long double)up * -3.0f / size), bits((long double)0.0f / size));
        times(0x432138, m, t);
        turn_y(0x432152, 0x432166, m, e);
        const uint32_t x = bits((long double)up * -0.3141592741012573f);
        if (kind == 6) {
            gc2(0x432189, 0x4810c1u, P(t), x); times(0x43219d, m, t);
            gc2(0x4321b5, 0x4811fau, P(t), bits((long double)up * -0.6283185482025146f));
        } else {
            gc2(0x4321d0, 0x4810c1u, P(t), x); times(0x4321e4, m, t);
            gc2(0x4321fc, 0x4811fau, P(t), bits((long double)up * 0.6283185482025146f));
        }
        times(0x432210, m, t);
        memcpy((void *)(uintptr_t)(0x9e69f54u + model), m, 64);
        g_gate.call(0x432266, 0x404570u, self, 3, pose);
        gc1(0x43226c, 0x405290u, e);
    }
    g_gate.call(0x43228a, 0x4052a0u, self, 1, &part);
    g_gate.call(0x4322a4, 0x4054f0u, self, 0, 0);
    if (I(e + 0x3d8) != 255) stage(4, 2);
    if (I(e + 0x3d8) != 255 || gb != 255) { stage(1, 8); stage(3, 2); stage(2, 0); }
}

#define V(r, c) F(0x9e88978u + 4 * (4 * (r) + (c)))  /* the view matrix */
static long double seen(uint32_t c, float x, float y, float z) { return (long double)V(0, c) * x + (long double)V(1, c) * y + (long double)V(2, c) * z + V(3, c); }

/* FUN_00478b10 */
int32_t in_sight(float x, float y, float z, float r)
{
    const long double front = seen(2, x, y, z) - r;
    const float d = (float)front;
    const int32_t depth = ftol(front);
    if (depth >= 0) return 0;
    const long double a = seen(0, x, y, z), ka = (long double)F(0x9e889c0u) * d;
    if (a > 0.0f ? ka > (a - r) * F(0x9e889b8u) : !(-ka >= (a + r) * F(0x9e889b8u))) return 1;
    const long double b = seen(1, x, y, z), kb = (long double)F(0x9e889c4u) * d;
    if (b > 0.0f ? !(-kb >= (b - r) * F(0x9e889bcu)) : kb > (b + r) * F(0x9e889bcu)) return 2;
    return depth;
}
