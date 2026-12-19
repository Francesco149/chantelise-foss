/* sundraw.c — src/sundraw.h. Names: leads. */
#include "sundraw.h"
#include "com.h"
#include "gate.h"
#include "pacer.h"
#include "x87.h"
#include <string.h>

#define I(a) (*(int32_t *)(uintptr_t)(a))
#define W(a) (*(uint32_t *)(uintptr_t)(a))
#define F(a) (*(float *)(uintptr_t)(a))
#define P(x) ((uint32_t)(uintptr_t)(x))
#define DEV ((void *)(uintptr_t)W(0x9e6f69cu))       /* IDirect3DDevice8 */
#define MAP W(0x9c5af10u)
#define SUN_TEXTURE 0x9e0d808u
#define SUN_X 0x4df3b0u
#define SUN_Y 0x4df3b4u
#define TO_X F(0x57cdbcu)                            /* from the sun to the screen's middle: a unit vector and the distance */
#define TO_Y F(0x57cdc0u)
#define AWAY F(0x57cdc8u)
#define GLARE F(0x57cdccu)                           /* 1 in the middle .. 0 at 448 pixels */
#define SHINE F(0x9b27464u)                          /* how much of it is not hidden */

static int32_t ftol(long double v) { return (int32_t)(int64_t)v; }
static void texture(uint32_t t) { void *d = DEV; COM_FN(com_fn3, d, 0xf4)(d, 0, t); }
static void state(uint32_t s, uint32_t v) { void *d = DEV; COM_FN(com_fn3, d, 0xc8)(d, s, v); }
static void stage(uint32_t t, uint32_t v) { void *d = DEV; COM_FN(com_fn4, d, 0xfc)(d, 0, t, v); }
static void shader(uint32_t fvf) { void *d = DEV; COM_FN(com_fn2, d, 0x130)(d, fvf); }
static void added(void) { state(27, 1); state(19, 5); state(20, 6); state(19, 2); state(20, 2); }

/* FUN_00478a70 */
void view_set(const uint32_t *projection, const uint32_t *view)
{
    memcpy((void *)(uintptr_t)0x9e88938u, projection, 64);
    memcpy((void *)(uintptr_t)0x9e88978u, view, 64);
    F(0x9e889c8u) = 1.0f; F(0x9e889ccu) = 1.0f;
    W(0x9e889c0u) = 0x43a00000u; W(0x9e889c4u) = 0x43700000u;   /* 320, 240 */
    F(0x9e889b8u) = (float)((long double)F(0x9e88938u) * 320.0f / F(0x9e88964u));
    F(0x9e889bcu) = (float)((long double)F(0x9e8894cu) * -240.0f / F(0x9e88964u));
}

/* FUN_00478910 */
void view_kept(void)
{
    uint32_t p[16], v[16];
    memcpy(p, (const void *)(uintptr_t)0x9e6dcbcu, 64);
    memcpy(v, (const void *)(uintptr_t)0x9e6dc7cu, 64);
    view_set(p, v);
}

/* FUN_00478d00 */
void view_scale(uint32_t projection)
{
    const float one[3] = { 1.0f, 1.0f, 1.0f };
    uint32_t viewport[6];                            /* asked for, not used */
    float t[4];
    void *d = DEV;
    COM_FN(com_fn2, d, 0xa4)(d, P(viewport));
    gc3(0x478d3d, 0x480049u, P(t), P(one), projection);   /* D3DXVec3Transform (lead) */
    F(0x9e889d0u) = (float)((long double)t[0] * 320.0f);
    F(0x9e889d4u) = (float)((long double)t[1] * 240.0f);
}

/* FUN_00478d70 */
void projected(uint32_t out, uint32_t v, uint32_t view)
{
    float t[3];
    gc1(0x478d78, 0x478d00u, 0x9e6dcbcu);
    gc3(0x478d8f, 0x4800e7u, P(t), v, view);         /* D3DXVec3TransformCoord */
    F(out) = (float)(320.0f - (long double)F(0x9e889d0u) * t[0] / t[2]);
    F(out + 8) = t[2];
    F(out + 4) = (float)((long double)F(0x9e889d4u) * t[1] / t[2] + 240.0f);
}

/* FUN_00478c80 */
int32_t on_screen(uint32_t x, uint32_t y, uint32_t z, uint32_t out)
{
    const uint32_t v[3] = { x, y, z };
    float at[3];
    gc3(0x478cab, 0x478d70u, P(at), P(v), 0x9e6dc7cu);
    F(out) = at[0]; F(out + 4) = at[1];
    I(out + 8) = ftol(at[2]);
    return 1;
}

typedef struct spot { float x, y; int32_t depth; } spot;
static void sun_at(uint32_t site, spot *o) { const uint32_t m = MAP; gc4(site, 0x478c80u, W(m + 0x1a7c), W(m + 0x1a80), W(m + 0x1a84), P(o)); }
static void quad(uint32_t site, float *to, const float *from, uint32_t colour) { gc4(site, 0x405980u, P(to), P(from), SUN_TEXTURE, colour); }

/* the sun and how near the middle it is; 0: nothing to draw */
static int sun_placed(uint32_t kind, const spot *o, float *to, float *from)
{
    F(SUN_Y) = o->y; F(SUN_X) = o->x;
    TO_X = (float)(320.0f - (long double)o->x);
    TO_Y = (float)(240.0f - (long double)o->y);
    if (TO_X != 0.0f || TO_Y != 0.0f) {
        const long double away = x87_fsqrt((long double)TO_X * TO_X + (long double)TO_Y * TO_Y);
        TO_X = (float)(TO_X / away);
        TO_Y = (float)(TO_Y / away);
        AWAY = (float)away;
        const long double g = 1.0f - away * 0.0022321429569274187f;
        GLARE = (float)g;
        if (g < 0.0f) { GLARE = 0.0f; return 0; }
    }
    if (!(GLARE > 0.0f)) return 0;
    const long double v = (long double)SHINE * GLARE;
    const float vf = (float)v;
    const long double size = kind == 2 ? (long double)vf + vf + 96.0f : v * 20.0f + 8.0f, half = size * 0.5f;
    if (kind == 1) { from[0] = 0.0f; from[1] = 0.0f; from[2] = 64.0f; from[3] = 64.0f; }
    else { from[0] = 128.0f; from[1] = 128.0f; from[2] = 256.0f; from[3] = 256.0f; }
    to[0] = (float)(o->x - half); to[1] = (float)(o->y - half);
    to[2] = (float)size; to[3] = (float)size;
    return 1;
}

/* FUN_00406ca0 */
void sun_draw(void)
{
    spot o;
    float to[4], from[4] = { 0.0f, 128.0f, 128.0f, 256.0f };
    gc0(0x406ca3, 0x478910u);
    shader(0x142);
    state(28, 0);
    texture(W(SUN_TEXTURE));
    added();
    const uint32_t m = MAP;
    if (I(m + 0x1a8c) != 0) {                        /* plain: no glare worked out */
        sun_at(0x406d74, &o);
        if (o.depth >= 0) GLARE = 0.0f;
        else {
            F(SUN_X) = o.x; F(SUN_Y) = o.y;
            to[0] = (float)((long double)o.x - 64.0f); to[1] = (float)((long double)o.y - 64.0f);
            to[2] = 128.0f; to[3] = 128.0f;
            quad(0x406fdc, to, from, ~0u);
            gc0(0x406fe4, 0x405e00u);
        }
    } else if (I(m + 0x1a88) != 0) {
        sun_at(0x406e28, &o);
        if (o.depth >= 0) GLARE = 0.0f;
        else if (sun_placed(W(MAP + 0x1a88), &o, to, from)) quad(0x406fdc, to, from, ~0u);
        gc0(0x406fe4, 0x405e00u);
    }
    state(19, 5); state(20, 6);
}

/* FUN_004069f0 */
void flare_draw(void)
{
    char b[256];
    float to[4], from[4];
    shader(0x142);
    state(28, 0);
    added();
    gc3(0x406a86, 0x4c238fu, P(b), 0x4df598u, W(0x9b27460u));   /* "SUN:%4d" */
    dbg_text_put(30, 7, b);
    if (!(SHINE > 0.0f) || !(GLARE > 0.0f) || I(MAP + 0x1a88) == 0) return;
    texture(W(SUN_TEXTURE));
    const long double s = (long double)SHINE * GLARE * 0.125f;
    const int32_t a = ftol(s * 128.0f);
    const float scale = (float)((s + 1.0f) * 0.5f);
    const uint32_t u = (uint32_t)a, colour = ((u | 0xffffff00u) << 8 | u) << 8 | u;
    for (uint32_t i = 0; i != 14; i++) {
        const uint32_t pic = 0x4df3b8u + 16 * W(0x4df488u + 4 * i);
        const float along = F(0x4df418u + 4 * i);
        from[0] = (float)I(pic); from[1] = (float)I(pic + 4);
        from[2] = (float)(I(pic) + I(pic + 8) - 1); from[3] = (float)(I(pic + 12) + I(pic + 4) - 1);
        const long double size = (long double)scale * F(0x4df450u + 4 * i), half = size * 0.5f;
        to[0] = (float)((long double)AWAY * along * TO_X + F(SUN_X) - half);
        to[1] = (float)((long double)TO_Y * along * AWAY + F(SUN_Y) - half);
        to[2] = (float)size; to[3] = (float)size;
        quad(0x406bff, to, from, colour);
    }
    gc0(0x406c13, 0x405e00u);
    gc0(0x406c18, 0x47d2e0u);
    stage(1, 7);
    to[0] = 0.0f; to[1] = 0.0f; to[2] = 640.0f; to[3] = 480.0f;
    quad(0x406c70, to, from, (uint32_t)(a / 2) << 24 | 0xffffffu);   /* with the last spot's picture */
    gc0(0x406c78, 0x405e00u);
    stage(1, 4);
}
