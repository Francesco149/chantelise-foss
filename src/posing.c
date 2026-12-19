/* posing.c — src/posing.h. Names: leads. */
#include "posing.h"
#include "com.h"
#include "gate.h"
#include "pacer.h"
#include <string.h>

#define I(a) (*(int32_t *)(uintptr_t)(a))
#define W(a) (*(uint32_t *)(uintptr_t)(a))
#define F(a) (*(float *)(uintptr_t)(a))
#define P(x) ((uint32_t)(uintptr_t)(x))
#define OBJ(x) ((void *)(uintptr_t)(x))
#define ACTOR W(0x539d58u)
#define CHILD(f) W((f) + 0x134)
#define NEXT(f) W((f) + 0x130)
#define NOW(f) ((f) + 0xc4)                          /* the frame's matrix */

static uint32_t bits(long double v) { float f = (float)v; uint32_t u; __builtin_memcpy(&u, &f, 4); return u; }
static int32_t set_transform(uint32_t dev, uint32_t which, uint32_t m) { return (int32_t)COM_FN(com_fn3, OBJ(dev), 0x94)(OBJ(dev), which, m); }

/* FUN_00405290 */
void pose_actor(uint32_t actor) { ACTOR = actor; }

/* FUN_00404570 */
uint32_t model_pose(uint32_t self, uint32_t from, uint32_t to, uint32_t t)
{
    char b[256];
    int32_t i = 0;
    W(0x539d48u)++;
    if (W(self + 0x204) == 0) return 0;
    for (uint32_t part = W(W(self + 0x204) + 8); part != 0; part = W(part + 0x128)) {
        const uint32_t k = 4 * (uint32_t)i, first = W(self + 0x200);   /* the keys' ticks: 4800 a second; an earlier key wraps (unsigned) */
        F(W(self + 0x204) + k + 0x1c) = (float)((long double)(uint32_t)(W(from + k) - first) * 4.800000190734863f);
        const uint32_t t2 = bits((long double)(uint32_t)(W(to + k) - first) * 4.800000190734863f);
        gct3(0x40461a, 0x401a30u, part, W(W(self + 0x204) + k + 0x1c), t2, t);
        if (++i > 99) i = 99;
    }
    gc3(0x404644, 0x4c238fu, P(b), 0x4df040u, (uint32_t)i);
    dbg_text_put(5, 2, b);
    return 0;
}

/* FUN_004046e0 */
uint32_t frame_cleared(uint32_t frame)
{
    W(frame + 0x104) = 0;
    W(0x539d4cu) = 0;
    for (uint32_t c = CHILD(frame); c != 0; c = NEXT(c)) {
        const uint32_t r = gct0(0x404701, 0x4046e0u, c);
        if ((int32_t)r < 0) return r;
    }
    return 0;
}

/* FUN_00404680 */
uint32_t frame_matrices(uint32_t frame, uint32_t parent)
{
    const uint32_t m = NOW(frame);
    memcpy(OBJ(m), OBJ(parent), 64);
    gc3(0x40469f, 0x4806e0u, m, frame + 4, m);
    gc3(0x4046aa, 0x4806e0u, m, m, frame + 0x44);
    for (uint32_t c = CHILD(frame); c != 0; c = NEXT(c)) {
        const uint32_t r = gct1(0x4046bc, 0x404680u, c, m);
        if ((int32_t)r < 0) return r;
    }
    return 0;
}

/* FUN_004052a0 */
uint32_t model_place(uint32_t self, int32_t first)
{
    float one[16] = { 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1 };
    char b[256];
    if (W(self + 0x204) == 0) return 0;
    const uint32_t root = W(W(self + 0x204) + 4);
    uint32_t r;
    memcpy(OBJ(root + 4), OBJ(self + 0x224), 64);    /* its turn, its place */
    memcpy(OBJ(root + 0x44), OBJ(self + 0x264), 64);
    if ((int32_t)(r = (uint32_t)set_transform(W(self + 0x108), 2, 0x9e6dc7cu)) < 0) return r;
    if ((int32_t)(r = gct0(0x40538c, 0x4046e0u, W(W(self + 0x204) + 4))) < 0) return r;
    if ((int32_t)(r = gct1(0x4053a7, 0x404680u, W(W(self + 0x204) + 4), P(one))) < 0) return r;
    for (uint32_t k = 0; k != 10; k++) {
        gc3(0x4053cd, 0x4c238fu, P(b), 0x4df05cu, (uint32_t)first + k + 1);   /* "point_%02d" */
        uint32_t f = gct1(0x4053e3, 0x4021b0u, W(W(self + 0x204) + 4), P(b));
        if (f == 0 || ACTOR == 0) {
            if (k != 9) continue;
            gc2(0x405410, 0x4c238fu, P(b), 0x4df050u);                        /* "bone1_body" */
            f = gct1(0x405426, 0x4021b0u, W(W(self + 0x204) + 4), P(b));
            if (f == 0 || ACTOR == 0) continue;
        }
        W(ACTOR + 0x6c4 + 12 * k) = W(f + 0xf4);
        W(ACTOR + 0x6c8 + 12 * k) = W(f + 0xf8);
        W(ACTOR + 0x6cc + 12 * k) = W(f + 0xfc);
        memcpy(OBJ(ACTOR + 0x73c + 64 * k), OBJ(NOW(f)), 64);
        gc4(0x4054c9, 0x42ebd0u, W(f + 0xf4), W(f + 0xf8), W(f + 0xfc), ACTOR + 0x444 + 64 * k);   /* the ground under it */
    }
    return 0;
}

/* FUN_004051f0 */
uint32_t parts_show(uint32_t self, uint32_t frame, uint32_t faces)
{
    const uint32_t dev = W(self + 0x108);
    uint32_t r;
    W(0x539d50u)++;
    if (W(frame) != 0 && (int32_t)(r = (uint32_t)set_transform(dev, 256, NOW(frame))) < 0) return r;
    for (uint32_t m = W(frame); m != 0; m = W(m + 0x18)) {
        if ((int32_t)(r = gct1(0x40523b, 0x405160u, self, m)) < 0) return r;
        void *mesh = OBJ(W(m));
        const uint32_t n = COM_FN(com_fn1, mesh, 0x10)(mesh);                 /* ID3DXBaseMesh::GetNumFaces */
        W(faces) += n;
    }
    for (uint32_t c = CHILD(frame); c != 0; c = NEXT(c)) {
        const uint32_t a[2] = { c, faces };
        if ((int32_t)(r = g_gate.call(0x405267, 0x4051f0u, self, 2, a)) < 0) return r;
    }
    return 0;
}

/* FUN_004054f0 */
uint32_t model_show(uint32_t self)
{
    uint32_t faces = 0;
    if (W(self + 0x204) == 0) return 0;
    W(0x539d50u) = 0;
    const uint32_t a[2] = { W(W(self + 0x204) + 4), P(&faces) }, r = g_gate.call(0x40551c, 0x4051f0u, self, 2, a);
    return (int32_t)r < 0 ? r : 0;
}
