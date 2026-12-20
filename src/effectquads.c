/* effectquads.c — src/effectquads.h. Names: leads. */
#include "effectquads.h"
#include "gate.h"
#include "x87.h"
#include <stdint.h>

typedef struct vert { float x, y, z; uint32_t colour; float u, v; } vert;               /* 24 bytes */
#define V(a) ((vert *)(uintptr_t)(a))
#define TEXEL 0.00390625f                            /* of a 256-texel sheet */

/* a quad's four corners: (x0, a0) (x0, a1) (x1, a0) (x1, a1); a: its height, or its depth when it lies flat; texels */
static void quad(uint32_t at, int32_t flat, float x0, float a0, float x1, float a1, float u0, float v0, float u1, float v1, uint32_t colour)
{
    vert *q = V(at);
    for (uint32_t i = 0; i != 4; i++) {
        const float a = i & 1 ? a1 : a0;
        q[i].x = i & 2 ? x1 : x0;
        q[i].y = flat ? 0.0f : a;
        q[i].z = flat ? a : 0.0f;
        q[i].colour = colour;
        q[i].u = (float)((long double)(i & 2 ? u1 : u0) * TEXEL);
        q[i].v = (float)((long double)(i & 1 ? v1 : v0) * TEXEL);
    }
}
static void up(uint32_t at, float u0, float v0, float u1, float v1) { quad(at, 0, -256.0f, 256.0f, 256.0f, -256.0f, u0, v0, u1, v1, ~0u); }
static void lying(uint32_t at, float u0, float v0, float u1, float v1) { quad(at, 1, -256.0f, 256.0f, 256.0f, -256.0f, u0, v0, u1, v1, ~0u); }
static void set(vert *p, float x, float y, float z, uint32_t colour, float u, float v)
{
    p->x = x; p->y = y; p->z = z; p->colour = colour; p->u = u; p->v = v;
}
static float texel(long double t) { return (float)(t * TEXEL); }

/* ten pairs round a circle, 40 degrees apart: from y0 to y1 */
static void ring(uint32_t at, float y0, float y1, float per, float first, float v0, float v1, int32_t mirrored)
{
    for (int32_t i = 0; i != 10; i++) {
        const long double a = (long double)i * 0.6981317400932312f;
        const float x = (float)(x87_fsin(a) * 128.0f), z = (float)(x87_fcos(a) * 128.0f);
        const float u = mirrored && i > 5 ? texel((long double)(5 - i) * 15.75f + 255.5f) : texel((long double)i * per + first);
        set(V(at) + 2 * i, x, y0, z, ~0u, u, texel(v0));
        set(V(at) + 2 * i + 1, x, y1, z, ~0u, u, texel(v1));
    }
}
static void strips(void)
{
    for (int32_t i = 0; i != 5; i++) {               /* an arch */
        float y = (float)(x87_fsin((long double)i * 0.7853981852531433f) * 128.0f + 256.0f), z = (float)(512.0f - (long double)(256 * i));
        const float v = texel((long double)i * 31.75f + 0.5f);
        y = (float)((long double)y * 0.5f); z = (float)((long double)z * 0.5f);
        set(V(0x57cf38u) + 2 * i, -64.0f, y, z, ~0u, texel(192.5f), v);
        set(V(0x57cf38u) + 2 * i + 1, 64.0f, y, z, ~0u, texel(223.5f), v);
    }
    for (int32_t i = 0; i != 10; i++) {              /* a cone */
        const long double a = (long double)i * 0.6981317400932312f;
        const float x = (float)(x87_fsin(a) * 128.0f), z = (float)(x87_fcos(a) * 128.0f), u = texel((long double)i * 5.333333492279053f + 72.5f);
        set(V(0x57f760u) + 2 * i, x, 64.0f, z, ~0u, u, texel(13.0f));
        set(V(0x57f760u) + 2 * i + 1, (float)((long double)x * 0.6000000238418579f), 0.0f, (float)((long double)z * 0.6000000238418579f), ~0u, u, texel(63.0f));
    }
    ring(0x57d900u, 64.0f, 0.0f, 7.0f, 192.5f, 128.5f, 191.5f, 0);
    ring(0x57e5c0u, 64.0f, 0.0f, 12.600000381469727f, 192.5f, 128.5f, 191.5f, 1);
    ring(0x57dea0u, -32.0f, 32.0f, 7.0f, 64.5f, 0.5f, 31.5f, 0);
    for (int32_t i = 0; i != 10; i++) {              /* a band over her, a straight one */
        const long double a = (long double)i * 0.27488934993743896f;
        const float y = (float)(x87_fsin(a) * 128.0f), z = (float)(x87_fcos(a) * 128.0f), v = texel((long double)i * 14.11111068725586f + 0.5f);
        set(V(0x57fb20u) + 2 * i, -32.0f, y, z, ~0u, texel(128.5f), v);
        set(V(0x57fb20u) + 2 * i + 1, 32.0f, y, z, ~0u, texel(191.5f), v);
        const float high = (float)((long double)i * 20.0f), down = texel((long double)(9 - i) * 6.666666507720947f + 65.5f);
        set(V(0x57d028u) + 2 * i, -16.0f, high, 0.0f, ~0u, texel(224.5f), down);
        set(V(0x57d028u) + 2 * i + 1, 16.0f, high, 0.0f, ~0u, texel(255.5f), down);
    }
    for (int32_t i = 0; i != 10; i++) {              /* a wide grey skirt */
        const long double a = (long double)i * 0.6981317400932312f, s = x87_fsin(a), c = x87_fcos(a);
        const float s_ = (float)s, u = texel((long double)(i & 1) * 56.5f + 68.5f);
        set(V(0x57dae0u) + 2 * i, (float)(s * 160.0f), 96.0f, (float)(c * 160.0f), 0xff696969u, u, texel(64.5f));
        set(V(0x57dae0u) + 2 * i + 1, (float)((long double)s_ * 96.0f), 0.0f, (float)(c * 96.0f), 0xff696969u, u, texel(95.5f));
    }
}

/* FUN_0040b8a0 */
void effect_quads_fill(void)
{
    strips();
    for (uint32_t i = 0; i != 5; i++) up(0x57d208u + 96 * i, 32.0f * i + 0.5f, 64.5f, 32.0f * i + 31.5f, 127.5f);
    quad(0x57d3e8u, 0, -256.0f, 0.0f, 256.0f, -512.0f, 0.5f, 120.5f, 31.5f, 64.5f, ~0u);
    up(0x57e560u, 192.5f, 0.5f, 223.5f, 127.5f);
    lying(0x57f9a0u, 224.5f, 0.5f, 255.5f, 64.5f);
    quad(0x57fa60u, 1, -256.0f, -256.0f, 256.0f, 0.0f, 224.5f, 160.5f, 239.5f, 168.5f, 0x20ffffffu);
    quad(0x57f160u, 1, -256.0f, -256.0f, 256.0f, 0.0f, 224.5f, 8.5f, 255.5f, 55.5f, ~0u);
    quad(0x57f100u, 1, -256.0f, -256.0f, 256.0f, 0.0f, 224.5f, 96.5f, 255.5f, 159.5f, ~0u);
    for (uint32_t i = 0; i != 16; i++) {
        const float u = 32.0f * (i & 7), v = 32.0f * (i >> 3);
        up(0x57e7a0u + 96 * i, u + 0.5f, v + 128.5f, u + 31.5f, v + 159.5f);
    }
    up(0x57d8a0u, 192.5f, 32.5f, 223.5f, 63.5f);
    for (uint32_t i = 0; i != 8; i++) up(0x57f340u + 96 * i, 32.0f * i + 0.5f, 160.5f, 32.0f * i + 31.5f, 191.5f);
    up(0x57f940u, 0.5f, 0.5f, 63.5f, 63.5f);
    up(0x57f1c0u, 160.5f, 32.5f, 191.5f, 63.5f);
    for (uint32_t i = 0; i != 2; i++) up(0x57f280u + 96 * i, 32.0f * i + 64.5f, 32.5f, 32.0f * i + 92.5f, 63.5f);
    up(0x57e500u, 64.5f, 64.5f, 127.5f, 127.5f);
    quad(0x57d840u, 0, -256.0f, 288.0f, 256.0f, 0.0f, 64.5f, 64.5f, 127.5f, 95.5f, ~0u);
    up(0x57f220u, 0.5f, 64.5f, 31.5f, 95.5f);
    quad(0x57fac0u, 0, -32.0f, 60.0f, 32.0f, -4.0f, 0.5f, 64.5f, 31.5f, 95.5f, ~0u);
    for (uint32_t i = 0; i != 2; i++) quad(0x57efe0u + 96 * i, 1, -256.0f, -256.0f, 256.0f, 256.0f, 64.0f * i + 0.5f, 192.5f, 64.0f * i + 63.5f, 255.5f, ~0u);
    quad(0x57f640u, 1, -128.0f, -256.0f, 128.0f, 256.0f, 64.5f, 0.5f, 95.5f, 63.5f, ~0u);
    quad(0x57f6a0u, 1, -128.0f, -192.0f, 128.0f, 192.0f, 96.5f, 0.5f, 127.5f, 47.5f, ~0u);
    quad(0x57f700u, 1, -128.0f, -128.0f, 128.0f, 128.0f, 128.5f, 0.5f, 159.5f, 31.5f, ~0u);
    for (uint32_t i = 0; i != 4; i++) {
        const float u = 128.0f * (i & 1), v = 112.0f * (i >> 1);
        lying(0x57e380u + 96 * i, u + 0.5f, v + 0.5f, u + 127.5f, v + 111.5f);
    }
    for (uint32_t i = 0; i != 8; i++) {              /* of a sheet of 128: twice the texels */
        const float u = 128.0f * (i & 1), v = 128.0f * (i >> 1);
        lying(0x57e080u + 96 * i, 2.0f * (u + 0.5f), 2.0f * (v + 0.5f), 2.0f * (u + 127.5f), 2.0f * (v + 127.5f));
    }
    lying(0x57fa00u, 448.5f, 480.5f, 479.5f, 511.5f);
    lying(0x57f0a0u, 0.5f, 0.5f, 63.5f, 63.5f);
    for (uint32_t i = 0; i != 6; i++) lying(0x57eda0u + 96 * i, 32.0f * i + 0.5f, 224.5f, 32.0f * i + 31.5f, 255.5f);
}
