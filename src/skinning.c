/* skinning.c — src/skinning.h. Names: leads. */
#include "skinning.h"
#include "com.h"
#include "gate.h"
#include <string.h>

#define W(a) (*(uint32_t *)(uintptr_t)(a))
#define F(a) (*(float *)(uintptr_t)(a))
#define P(x) ((uint32_t)(uintptr_t)(x))
#define OBJ(x) ((void *)(uintptr_t)(x))

static uint32_t bits(float f) { uint32_t u; __builtin_memcpy(&u, &f, 4); return u; }
/* the CRT's _CIfmod (0x4c210a) on what it is given here (a float, a tick count): exact. Its exit keeps the result and a flag;
 * a track whose only key is at tick 0 divides by 0: not a number, errno = EDOM */
static long double fmod87(long double x, long double y)
{
    uint16_t sw;
    do __asm__ volatile("fprem\n\tfnstsw %1" : "+t"(x), "=a"(sw) : "u"(y) : "cc"); while (sw & 0x400);
    *(uint8_t *)(uintptr_t)0x9e9ff48u = 1;
    if (W(0x9e9fea8u) == 0) {
        *(double *)(uintptr_t)0x9e9ff40u = (double)x;
        if (y == 0.0f) W(0x9e9feb0u) = 33;
    }
    return x;
}

/* the two keys round t (ticks first in each key), and how far between them */
typedef struct pair { uint32_t lo, hi; } pair;
static pair round_about(uint32_t keys, uint32_t n, uint32_t stride, long double t)
{
    for (uint32_t i = 0; i < n; i++)
        if ((long double)W(keys + stride * i) > t) return (pair){ keys + stride * (i != 0 ? i - 1 : 0), keys + stride * i };
    return (pair){ keys, keys };                     /* past the last (retail: the first; for the matrix keys its stack) */
}
static long double part_of(pair k, long double t)
{
    const long double a = W(k.lo), d = (long double)W(k.hi) - a;
    return d == 0.0f ? 0.0f : (t - a) / d;
}
/* a vector track at t0 and t1, then between the two */
static void vector_at(uint32_t keys, uint32_t n, const float t[2], float by, float *out)
{
    const float last = (float)(long double)W(keys + 16 * n - 16);
    float v[2][3];
    for (int s = 0; s != 2; s++) {
        const long double at = fmod87(t[s], last);
        const pair k = round_about(keys, n, 16, at);
        const long double f = part_of(k, at);
        for (uint32_t c = 0; c != 3; c++) v[s][c] = (float)(((long double)F(k.hi + 4 + 4 * c) - F(k.lo + 4 + 4 * c)) * f + F(k.lo + 4 + 4 * c));
    }
    for (int c = 0; c != 3; c++) out[c] = (float)(((long double)v[1][c] - v[0][c]) * by + v[0][c]);
}
static void by(uint32_t site, float *m, float *t) { gc3(site, 0x4806e0u, P(m), P(m), P(t)); }   /* m = m * t */

/* FUN_00401a30 */
void part_pose(uint32_t part, float t0, float t1, float w)
{
    const float t[2] = { t0, t1 };
    float m[16] = { 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1 }, x[16], v[3];
    const uint32_t frame = W(part + 0x12c);
    int moved = 0;
    if (W(part + 0x120) != 0) {                      /* whole matrices: the nearer one */
        const uint32_t keys = W(part + 0x120), n = W(part + 0x124);
        const long double at = fmod87(t0, W(keys + 68 * n - 68));
        const pair k = round_about(keys, n, 68, at);
        memcpy(OBJ(frame + 4), OBJ((part_of(k, at) > 0.5 ? k.hi : k.lo) + 4), 64);
        return;
    }
    if (W(part + 0x118) != 0) {                      /* scale */
        vector_at(W(part + 0x118), W(part + 0x11c), t, w, v);
        gc4(0x401d97, 0x480fb3u, P(x), bits(v[0]), bits(v[1]), bits(v[2]));
        by(0x401db4, m, x);
        moved = 1;
    }
    if (W(part + 0x110) != 0) {                      /* turn: quaternions, w turned round */
        const uint32_t keys = W(part + 0x110), n = W(part + 0x114);
        float q[2][4], r[4];
        for (int s = 0; s != 2; s++) {
            const long double at = fmod87(t[s], W(keys + 20 * n - 20));
            const pair k = round_about(keys, n, 20, at);
            gc4(0x401ec9, 0x481edau, P(q[s]), k.lo + 4, k.hi + 4, bits((float)part_of(k, at)));   /* D3DXQuaternionSlerp */
            q[s][3] = -q[s][3];
        }
        gc4(0x401f0c, 0x481edau, P(r), P(q[0]), P(q[1]), bits(w));
        gc2(0x401f1e, 0x4813b1u, P(x), P(r));        /* D3DXMatrixRotationQuaternion (lead) */
        by(0x401f3b, m, x);
        moved = 1;
    }
    if (W(part + 0x108) != 0) {                      /* place */
        vector_at(W(part + 0x108), W(part + 0x10c), t, w, v);
        gc4(0x4020e0, 0x481043u, P(x), bits(v[0]), bits(v[1]), bits(v[2]));
        by(0x4020fd, m, x);
        moved = 1;
    } else {
        gc4(0x40212b, 0x481043u, P(x), W(frame + 0xb4), W(frame + 0xb8), W(frame + 0xbc));
        by(0x402148, m, x);
    }
    if (moved) memcpy(OBJ(frame + 4), m, 64);
}

#define DEVICE(self) OBJ(W((self) + 0x108))
static void render_state(uint32_t self, uint32_t s, uint32_t v) { void *d = DEVICE(self); COM_FN(com_fn3, d, 0xc8)(d, s, v); }
static void material(uint32_t self, uint32_t mesh, uint32_t i)
{
    void *d = DEVICE(self);
    COM_FN(com_fn2, d, 0xa8)(d, W(mesh + 4) + 68 * i);
    d = DEVICE(self);
    COM_FN(com_fn3, d, 0xf4)(d, 0, W(W(mesh + 8) + 4 * i));
}
static uint32_t subset(uint32_t mesh, uint32_t i) { void *o = OBJ(W(mesh)); return COM_FN(com_fn2, o, 0xc)(o, i); }

/* FUN_00404720 */
uint32_t mesh_plain(uint32_t self, uint32_t mesh)
{
    for (uint32_t i = 0; i < W(mesh + 12); i++) {
        material(self, mesh, i);
        const uint32_t r = subset(mesh, i);
        if ((int32_t)r < 0) return r;
    }
    return 0;
}

/* the combination's last bone in use */
static uint32_t last_bone(uint32_t mesh, uint32_t combo)
{
    uint32_t last = 0;
    for (uint32_t k = 0; k < W(mesh + 0x40); k++) if (W(W(combo + 20) + 4 * k) != ~0u) last = k;
    return last;
}
static uint32_t blended(uint32_t self, uint32_t mesh, uint32_t combo, uint32_t i, uint32_t last, uint32_t *bound)
{
    for (uint32_t k = 0; k < W(mesh + 0x40); k++) {
        const uint32_t bone = W(W(combo + 20) + 4 * k);
        if (bone == ~0u) continue;
        void *d = DEVICE(self);
        COM_FN(com_fn3, d, 0x94)(d, 256 + k, W(W(mesh + 0x28) + 4 * bone));
        d = DEVICE(self);
        COM_FN(com_fn3, d, 0x9c)(d, 256 + k, W(mesh + 0x34) + 64 * bone);   /* MultiplyTransform: from the mesh to the bone */
    }
    render_state(self, 151, last);                   /* D3DRS_VERTEXBLEND */
    if (*bound != W(combo) || *bound == ~0u) {
        material(self, mesh, W(combo));
        *bound = W(combo);
    }
    return subset(mesh, i);
}

/* FUN_00404790 */
uint32_t mesh_skinned(uint32_t self, uint32_t mesh)
{
    void *buffer = OBJ(W(mesh + 0x44));
    const uint32_t combos = COM_FN(com_fn1, buffer, 0xc)(buffer);   /* ID3DXBuffer::GetBufferPointer: D3DXBONECOMBINATIONs */
    uint32_t bound = ~0u, r;
    for (uint32_t i = 0; i < W(mesh + 12); i++) {
        const uint32_t last = last_bone(mesh, combos + 24 * i);
        if (W(self + 0x1d4) < last + 1) continue;    /* MaxVertexBlendMatrices */
        if ((int32_t)(r = blended(self, mesh, combos + 24 * i, i, last, &bound)) < 0) return r;
    }
    if (W(mesh + 20) < W(mesh + 12)) {               /* the rest in software */
        render_state(self, 153, 1);                  /* D3DRS_SOFTWAREVERTEXPROCESSING */
        bound = ~0u;
        for (uint32_t i = W(mesh + 20); i < W(mesh + 12); i++) {
            const uint32_t last = last_bone(mesh, combos + 24 * i);
            if (W(self + 0x1d4) >= last + 1) continue;
            if ((int32_t)(r = blended(self, mesh, combos + 24 * i, i, last, &bound)) < 0) return r;
        }
        render_state(self, 153, 0);
    }
    render_state(self, 151, 0);
    return 0;
}

/* FUN_00405160 */
uint32_t mesh_show(uint32_t self, uint32_t mesh)
{
    if (W(mesh + 0x20) == 0) return mesh_plain(self, mesh);
    if (W(self + 0x210) != W(mesh + 0x48)) gct1(0x40518a, 0x403ef0u, self, mesh);
    switch (W(self + 0x210)) {
    case 0: return mesh_skinned(self, mesh);
    case 3: return gct1(0x4051ae, 0x404ae0u, self, mesh);
    case 1: return gct1(0x4051c0, 0x404e40u, self, mesh);
    case 2: return gct1(0x4051d2, 0x404fd0u, self, mesh);
    default: return 0;
    }
}
