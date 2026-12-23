/* framedraw.c — src/framedraw.h. Replace only: a shadow's second run would Present twice (rhost's clock ticks there). */
#include "framedraw.h"
#include "com.h"
#include "gate.h"
#include "sysapi.h"
#include "retail_data.h"

#define I(a) (*(int32_t *)(uintptr_t)(a))
#define W(a) (*(uint32_t *)(uintptr_t)(a))
#define DEV ((void *)(uintptr_t)W(0x9e6f69cu))       /* IDirect3DDevice8 */
#define DEPTH W(0x9e6f6c4u)
#define SCENE W(0x9b27284u)
#define LOADED I(0x9dc0fe0u)                         /* a scene or map loader ran since the last full tick */
#define PAUSE I(0x9dc1014u)                          /* the pause counter: 4..12 draw their own picture */
#define EVENT (W(0x9b2728cu) == 1)                   /* an event is running */
#define READY W(0x52a168u)
#define LOST 0x88760868u
#define NOT_RESET 0x88760869u
#define ONE 0x3f800000u
typedef uint32_t (COM_STDCALL *com_fn7)(void *, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t);

static void clear(uint32_t colour) { void *d = DEV; COM_FN(com_fn7, d, 0x90)(d, 0, 0, 3, colour, ONE, 0); }
static void state(uint32_t s, uint32_t v) { void *d = DEV; COM_FN(com_fn3, d, 0xc8)(d, s, v); }
static int pausing(void) { return PAUSE > 3 && PAUSE <= 12; }

/* the frame goes to a texture's surface; the back buffer kept in 0x9e6f6c0 */
static void to_texture(void)
{
    void *d = DEV;
    COM_FN(com_fn2, d, 0x80)(d, 0x9e6f6c0u);         /* GetRenderTarget */
    d = DEV;
    COM_FN(com_fn2, d, 0x84)(d, 0x9e6f6c4u);         /* GetDepthStencilSurface */
    d = DEV;
    W(0x9dc1020u) = 1;
    COM_FN(com_fn3, d, 0x7c)(d, W(0x9e6e010u + 4u * W(0x9dc1030u)), DEPTH);   /* SetRenderTarget */
    if (DEPTH != 0) { com_release((void *)(uintptr_t)DEPTH); DEPTH = 0; }
    clear(0xff000000u);
    d = DEV;
    COM_FN(com_fn3, d, 0x94)(d, 3, 0x9e6dcbcu);      /* SetTransform: the projection */
}
static void begin(void)
{
    W(0x57c98cu) = 0; W(0x9dc1020u) = 0;
    if (I(0x9dc1010u) > 0 || I(0x9dc100cu) == 2) { to_texture(); return; }
    if (PAUSE == 2) { if (W(0x9b277b4u) == 0) { to_texture(); return; } }
    else if (PAUSE >= 3 && PAUSE <= 12) return;
    if (SCENE != 1) clear(0xff17f0ffu);
    else if (LOADED != 0) clear(0xff000000u);
}

static uint32_t own_sky(uint32_t kind, uint32_t else_)
{
    switch (kind) {
    case 0: case 1: case 2: case 3: case 18: case 19: case 26: return 0xff8db1c9u;
    case 10: case 11: return 0xff234d69u;
    case 28: return 0xfffdb94bu;
    case 31: return 0xffc2dee9u;
    case 32: return 0xff0364c1u;
    case 34: return 0xff0e1e22u;
    case 41: return 0xff1d4262u;
    default: return else_;
    }
}
static void sky(void)                                /* the map's clear colour, some kinds their own */
{
    const uint32_t m = W(0x9c5af10u);
    if (m == 0) return;
    const uint32_t c = (((W(m + 0x1aa8) | 0xffffff00u) << 8 | (W(m + 0x1aac) & 0xff)) << 8) | (W(m + 0x1ab0) & 0xff);
    clear(own_sky(W(0x9c5b01cu + 6968u * W(0x9b272dcu)), c));
}
/* the field: camera, world, fades, and (not under an event) 0x40b0d0 */
static void field(uint32_t cam, uint32_t world, uint32_t tail, uint32_t last)
{
    gc0(cam, 0x4413c0u); gc0(world, 0x4079f0u); gc0(tail, 0x459960u);
    if (last != 0 && W(0x9b2728cu) == 0) gc0(last, 0x40b0d0u);
}
static int scene(void)                               /* -> 1: the fades are still to draw */
{
    switch (SCENE) {
    case 0:
        if (!EVENT) { gc0(0x45a3e0, 0x47d3e0u); break; }
        if (gc0(0x45a3c8, 0x45b260u) == 0) gc0(0x45a3d1, 0x41b280u);
        gc0(0x45a3d6, 0x45abf0u);
        break;
    case 1:
        sky();
        if (W(0x9b27290u) == 1) { field(0x45a4a5, 0x45a4ac, 0x45a4b1, 0x45a4be); gc0(0x45a4c3, 0x47a6d0u); return 0; }
        if (W(0x9b27294u) == 1) { field(0x45a4d2, 0x45a4d9, 0x45a4de, 0x45a4eb); gc0(0x45a4f0, 0x430af0u); return 0; }
        if (W(0x9b27298u) == 1) { field(0x45a4ff, 0x45a506, 0x45a50b, 0x45a518); gc0(0x45a51d, 0x430e30u); return 0; }
        if (W(0x9b2729cu) == 1) { field(0x45a56c, 0x45a573, 0x45a578, 0x45a585); gc0(0x45a58a, 0x477b50u); return 0; }
        if (EVENT) {
            const int shown = gc0(0x45a599, 0x45b260u) != 0;
            if (!shown) field(0x45a5a2, 0x45a5a9, 0x45a5ae, 0x45a5bb);
            gc0(0x45a5c0, 0x45abf0u);
            return shown;
        }
        field(0x45a5ca, 0x45a5d1, 0x45a5d6, 0);
        if (W(0x9b2728cu) == 0) { gc0(0x45a5e7, 0x40a800u); gc0(0x45a5ec, 0x40b0d0u); }
        return 0;
    case 3:
        if (!EVENT) { gc0(0x45a634, 0x41b280u); break; }
        if (gc0(0x45a61c, 0x45b260u) == 0) gc0(0x45a625, 0x41b280u);
        gc0(0x45a62a, 0x45abf0u);
        break;
    case 4: gc0(0x45a600, 0x4303e0u); break;
    case 5: gc0(0x45a62a, 0x45abf0u); break;
    case 6: gc0(0x45a4c3, 0x47a6d0u); break;
    case 7: gc0(0x45a63e, 0x4303e0u); break;
    case 8: gc0(0x45a5f6, 0x4788e0u); break;
    case 10: gc0(0x45a60a, 0x467be0u); break;
    case 11: gc0(0x45a51d, 0x430e30u); break;
    default: break;
    }
    return 1;
}

static void reload(uint32_t s)                       /* a scene's textures after a reset */
{
    static const struct { uint32_t site, fn; } L[12] = {
        { 0x45a74a, 0x45f950u }, { 0x45a743, 0x4612c0u }, { 0x45a751, 0x4303e0u }, { 0x45a780, 0x45fc30u }, { 0x45a75f, 0x45fbd0u }, { 0x45a78e, 0x45aa90u },
        { 0x45a76d, 0x4612c0u }, { 0x45a787, 0x45fb00u }, { 0x45a758, 0x45fb20u }, { 0, 0 }, { 0x45a766, 0x45f9d0u }, { 0x45a779, 0x45fdf0u } };
    for (int i = 0; s == 9;) { gc0(0x45a731, 0x45ff00u); s = W(0x9dc1024u); if (++i == 2) return; }   /* 9: the next scene's as well */
    if (s > 11) return;
    gc0(L[s].site, L[s].fn);
    if (s == 6) gc0(0x45a772, 0x45fd60u);
}
static void reset(void)
{
    void *d = DEV;
    if (COM_FN(com_fn1, d, 0xc)(d) != NOT_RESET) return;   /* TestCooperativeLevel */
    gc0(0x45a6ee, 0x4616f0u);
    d = DEV;
    if (COM_FN(com_fn2, d, 0x38)(d, 0x9e6dc48u) != 0) return;
    READY = 1;
    gc0(0x45a711, 0x479030u); gc0(0x45a716, 0x405e60u); gc0(0x45a71b, 0x45f650u);
    reload(SCENE);
    if (EVENT) gc0(0x45a79b, 0x45aa90u);
    if (W(0x9b27290u) == 1) gc0(0x45a7a8, 0x45fd60u);
    if (W(0x9b2729cu) == 1) gc0(0x45a7b5, 0x45fb20u);
}

static void draw(void)
{
    begin();
    state(22, 1);                                    /* D3DRS_CULLMODE */
    void *d = DEV;
    COM_FN(com_fn1, d, 0x88)(d);                     /* BeginScene */
    if (LOADED != 0 || pausing() || scene()) gc0(0x45a526, 0x459960u);
    if (pausing() && LOADED == 0) { if (W(0x9dc101cu) != 0) gc0(0x45a55a, 0x47e040u); else gc0(0x45a648, 0x46ba50u); }
    gc0(0x45a64d, 0x459790u); gc0(0x45a652, 0x458cb0u);
    if (SCENE == 1) gc0(0x45a65f, 0x40ade0u);
    state(22, 3);
    if (W(0x9dc0fc8u) != 0) gc0(0x45a67e, 0x457d60u);
    if (W(0x9b27628u) == 0) gc0(0x45a68b, 0x458320u);
    d = DEV;
    COM_FN(com_fn3, d, 0xf4)(d, 0, 0);               /* SetTexture */
    d = DEV;
    COM_FN(com_fn1, d, 0x8c)(d);                     /* EndScene */
    d = DEV;
    if (COM_FN(com_fn5, d, 0x3c)(d, 0, 0, 0, 0) == LOST) READY = 0;   /* Present */
}

/* FUN_0045a180 */
void frame_draw(void)
{
    if ((uint8_t)gc0(0x45a182, 0x40b5f0u) != 0) return;   /* a movie plays */
    if (READY != 0) draw();
    if (READY == 0) reset();
    W(0x9e6e024u)++;
    const uint32_t now = g_sys.timeGetTime(), n = W(0x9e6e024u), dt = now - W(0x9e6f664u);
    W(0x9e6d808u) = now;
    if (dt != 0) {
        const uint32_t was = W(0x9e6f668u);
        W(0x9e6f664u) = now; W(0x9e6f668u) = n;
        W(0x9e6f660u) = (n * 1000u - was * 1000u) / dt;
    }
    const uint32_t ds = now - W(0x9e6e020u);
    if (ds <= 1000) return;
    const uint32_t was = W(0x9e6d820u);
    W(0x9e6e020u) = now; W(0x9e6d820u) = n;
    W(0x9e6e01cu) = (n * 1000u - was * 1000u) / ds;
}
