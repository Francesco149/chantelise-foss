/* xfile.c — src/xfile.h */
#include "xfile.h"
#include "gate.h"
#include "com.h"
#include "sysapi.h"
#include "x87.h"
#include "retail_data.h"
#include <string.h>

#define U32(a) (*(uint32_t *)(uintptr_t)(a))
#define U8(a) (*(uint8_t *)(uintptr_t)(a))
#define OP_DELETE 0x4c20ecu

/* FUN_00405530 */
uint32_t model_free(uint32_t m)
{
    gct0(0x405533, 0x405550u, m);
    gct0(0x40553a, 0x405570u, m);
    return 0;
}

/* FUN_00405550 */
uint32_t model_release_meshes(uint32_t m)
{
    uint32_t t = U32(m + 0x204);
    if (t != 0) gct0(0x40555d, 0x4055c0u, U32(t + 4));
    return 0;
}

/* FUN_00405570 */
uint32_t model_free_tree(uint32_t m)
{
    uint32_t t = U32(m + 0x204);
    if (t != 0) {
        gct0(0x405580, 0x402770u, t);
        gc1(0x405586, OP_DELETE, t);
    }
    U32(m + 0x204) = 0;
    uint32_t p = U32(m + 0x2e4);   /* not cleared after the delete */
    if (p != 0) gc1(0x4055aa, OP_DELETE, p - U8(p - 1));   /* the alignment shift is the byte before the block */
    return 0;
}

/* FUN_004055c0: the child by recursion, the sibling chain by looping */
uint32_t frame_release_meshes(uint32_t f)
{
    for (;;) {
        for (uint32_t i = U32(f); i != 0; i = U32(i + 0x18)) {
            if (U32(i + 0x20) == 0) continue;
            uint32_t o = U32(i);
            if (o != 0) {
                com_release((void *)(uintptr_t)o);
                U32(i) = 0;
            }
            U32(i + 0x48) = 4;
        }
        uint32_t child = U32(f + 0x134);
        if (child != 0) gct0(0x4055fd, 0x4055c0u, child);
        f = U32(f + 0x130);
        if (f == 0) return 0;
    }
}

/* FUN_00402770 */
uint32_t tree_free(uint32_t t)
{
    uint32_t root = U32(t + 4);
    if (root != 0) {
        gct0(0x40277d, 0x401950u, root);
        gc1(0x402783, OP_DELETE, root);
    }
    return gc1(0x40278e, OP_DELETE, U32(t));
}

static void del_field(uint32_t site, uint32_t at)
{
    uint32_t p = U32(at);
    if (p != 0) { gc1(site, OP_DELETE, p); U32(at) = 0; }
}
static void release_field(uint32_t at)
{
    uint32_t o = U32(at);
    if (o != 0) { com_release((void *)(uintptr_t)o); U32(at) = 0; }
}

/* FUN_00401710 */
void mesh_free(uint32_t m)
{
    del_field(0x40171e, m + 4);
    if (U32(m + 8) != 0)
        for (uint32_t i = 0; i < U32(m + 0x10); i++) release_field(U32(m + 8) + 4 * i);
    del_field(0x401761, m + 8);
    release_field(m); release_field(m + 0x20); release_field(m + 0x2c); release_field(m + 0x30); release_field(m + 0x44);
    del_field(0x4017c2, m + 0x28); del_field(0x4017d5, m + 0x24); del_field(0x4017e8, m + 0x1c); del_field(0x4017fb, m + 0x38);
    uint32_t next = U32(m + 0x18);
    if (next != 0) {
        gct0(0x40180f, 0x401710u, next);
        gc1(0x401815, OP_DELETE, next);
    }
}

/* FUN_00401950 */
void frame_free(uint32_t f)
{
    del_field(0x401961, f + 0x13c);
    uint32_t p = U32(f);
    if (p != 0) { gct0(0x401978, 0x401710u, p); gc1(0x40197e, OP_DELETE, p); }
    p = U32(f + 0x134);
    if (p != 0) { gct0(0x401992, 0x401950u, p); gc1(0x401998, OP_DELETE, p); }
    p = U32(f + 0x130);
    if (p != 0) { gct0(0x4019ac, 0x401950u, p); gc1(0x4019b2, OP_DELETE, p); }
    del_field(0x4019c6, f + 0x108); del_field(0x4019df, f + 0x110); del_field(0x4019f8, f + 0x118); del_field(0x401a11, f + 0x120);
}

RETAIL_STATIC(0x539c28, char, s_model_dir, [257]);

/* FUN_00404330 */
int32_t model_load(uint32_t m, const char *path, uint32_t a, uint32_t b)
{
    U32(m + 0x2ec) = b;
    gct0(0x404340, 0x4040a0u, m);
    strcpy((char *)(uintptr_t)(m + 4), path);
    int i = 0;
    for (; i != 256; i++) {
        s_model_dir[i] = path[i];
        if (path[i] == '.') break;
    }
    for (; i != 0; i--)
        if (s_model_dir[i] == '/') { s_model_dir[i + 1] = 0; break; }
    uint32_t dev = U32(m + 0x108);
    U32(m + 0x2e8) = a;
    int32_t r = (int32_t)gct1(0x4043ba, 0x402820u, m, dev);
    if (r < 0) return r;
    r = (int32_t)gct1(0x4043cc, 0x404480u, m, U32(m + 0x108));
    return r < 0 ? r : 0;
}

RETAIL_STATIC(0x9e6dd80, float, s_fov, );            /* degrees */

/* FUN_004043f0 */
void model_projection(uint32_t m)
{
    if (U32(m + 0x204) == 0) return;
    float mat[16], fov = (float)((long double)s_fov * 0.017453292f);
    uint32_t a[5] = { (uint32_t)(uintptr_t)mat, 0, 0x3faaaaabu, 0x3f800000u, 0x47435000u };   /* 4 / 3, 1, 50000 */
    memcpy(&a[1], &fov, 4);
    gcn(0x40442b, 0x481733u, 5, a);                  /* D3DXMatrixPerspectiveFovLH (lead), stdcall */
    void *dev = (void *)(uintptr_t)U32(m + 0x108);
    if ((int32_t)COM_FN(com_fn3, dev, 0x94)(dev, 3, a[0]) < 0) return;   /* SetTransform(D3DTS_PROJECTION) */
    gc2(0x404454, 0x480929u, a[0], a[0]);            /* D3DXMatrixTranspose (lead) */
    COM_FN(com_fn4, dev, 0x13c)(dev, 2, a[0], 4);    /* SetVertexShaderConstant */
}

/* FUN_00404480 */
uint32_t model_render_state(uint32_t m, uint32_t d)
{
    static const uint16_t rs[10][2] = { { 26, 1 }, { 7, 1 }, { 29, 0 }, { 143, 1 }, { 141, 0 }, { 27, 1 }, { 15, 1 }, { 0, 4 }, { 19, 5 }, { 20, 6 } };
    void *dev = (void *)(uintptr_t)d;
    for (int i = 0; i < 10; i++) {
        if (i == 7) COM_FN(com_fn4, dev, 0xfc)(dev, 0, 4, 4);   /* SetTextureStageState(0, ALPHAOP, MODULATE) */
        else COM_FN(com_fn3, dev, 0xc8)(dev, rs[i][0], rs[i][1]);   /* SetRenderState */
    }
    if (U32(m + 0x204) != 0) gct0(0x404521, 0x4043f0u, m);
    float c[4] = { 0.0f, 0.0f, 1.0f, 0.0f };
    COM_FN(com_fn4, dev, 0x13c)(dev, 1, (uint32_t)(uintptr_t)c, 1);
    return 0;
}

/* ---- loading (batch 13) ---- */
#define OP_NEW 0x4c2132u
#define F32(a) (*(float *)(uintptr_t)(a))
#define E_OOM ((int32_t)0x8007000e)
static uint32_t fneg(uint32_t at) { float f = -F32(at); uint32_t u; memcpy(&u, &f, 4); return u; }
static void identity(uint32_t m) { for (uint32_t i = 0; i != 16; i++) U32(m + 4 * i) = i % 5 == 0 ? 0x3f800000u : 0; }
/* the loader's message boxes: Japanese texts of the exe, title "error2" */
static void complain(uint32_t text) { g_sys.MessageBoxA(0, (const char *)(uintptr_t)text, (const char *)(uintptr_t)0x4def8cu, 0); }

/* FUN_004040a0 */
int32_t model_shaders(uint32_t m)
{
    /* position, weights of n bones, indices, normal, texture: the stream of each skinning width */
    static const uint32_t d0[7] = { 0x20000000u, 0x40020000u, 0x40040002u, 0x40020003u, 0x40040004u, 0x40010005u, ~0u };
    static const uint32_t d1[8] = { 0x20000000u, 0x40020000u, 0x40000001u, 0x40040002u, 0x40020003u, 0x40040004u, 0x40010005u, ~0u };
    static const uint32_t d2[8] = { 0x20000000u, 0x40020000u, 0x40010001u, 0x40040002u, 0x40020003u, 0x40040004u, 0x40010005u, ~0u };
    static const uint32_t d3[8] = { 0x20000000u, 0x40020000u, 0x40020001u, 0x40040002u, 0x40020003u, 0x40040004u, 0x40010005u, ~0u };
    static const uint32_t *const decl[4] = { d0, d1, d2, d3 };
    static const uint32_t text[8] = { 0x4d1280u, 0x4d1790u, 0x4d1f2cu, 0x4d2830u, 0x4d329cu, 0x4d37acu, 0x4d3f48u, 0x4d484cu };   /* the exe's shaders */
    static const uint32_t size[4] = { 1294, 1946, 2306, 2666 };
    int soft = U32(m + 0x1f0) < 0xfffe0101u;         /* the caps' VertexShaderVersion below 1.1 */
    for (uint32_t b = 0; b < 4; b++) {
        uint32_t k = b + 4 * U32(m + 0x2ec), code = 0;
        uint32_t a[6] = { text[k], size[k & 3], 0, 0, (uint32_t)(uintptr_t)&code, 0 };
        int32_t r = (int32_t)gcn(0x4042b2, 0x493190u, 6, a);   /* D3DXAssembleShader (lead) */
        if (r < 0) return r;
        void *dev = (void *)(uintptr_t)U32(m + 0x108), *c = (void *)(uintptr_t)code;
        uint32_t fn = COM_FN(com_fn1, c, 0xc)(c);
        r = (int32_t)COM_FN(com_fn5, dev, 0x12c)(dev, (uint32_t)(uintptr_t)decl[k & 3], fn, m + 0x214 + 4 * b, soft ? 0x10 : 0);   /* CreateVertexShader */
        if (r < 0) return r;                         /* the code buffer is not released (quirk) */
        com_release(c);
    }
    return 0;
}

/* FUN_00402750 */
uint32_t tree_init(uint32_t t)
{
    for (uint32_t i = 0; i != 6; i++) U32(t + 4 * i) = 0;
    U32(t + 0x18) = 0x3f800000u;
    return t;
}

/* FUN_00401820 */
uint32_t frame_init(uint32_t f)
{
    U32(f) = 0;
    identity(f + 4); identity(f + 0x44); identity(f + 0x84);
    for (uint32_t o = 0x108; o != 0x138; o += 4) U32(f + o) = 0;
    U8(f + 0x138) = 0;
    U32(f + 0x13c) = 0;
    return f;
}

/* FUN_00402b60 */
int32_t frame_bind_bones(uint32_t f, uint32_t tree)
{
    for (uint32_t i = U32(f); i != 0; i = U32(i + 0x18)) {
        if (U32(i + 0x20) == 0) continue;
        void *names = (void *)(uintptr_t)U32(i + 0x2c);
        uint32_t p = COM_FN(com_fn1, names, 0xc)(names);
        for (uint32_t k = 0;; k++) {
            void *skin = (void *)(uintptr_t)U32(i + 0x20);
            if (k >= COM_FN(com_fn1, skin, 0x44)(skin)) break;
            uint32_t r = gct1(0x402b9a, 0x4027c0u, tree, U32(p + 4 * k));   /* the frame of that name */
            U32(U32(i + 0x28) + 4 * k) = r + 0xc4;
        }
    }
    for (uint32_t c = U32(f + 0x134); c != 0; c = U32(c + 0x130)) {
        int32_t r = (int32_t)gct1(0x402bd1, 0x402b60u, c, tree);
        if (r < 0) return r;
    }
    return 0;
}

/* FUN_00405620 */
uint32_t model_drop_tree(uint32_t m)
{
    uint32_t t = U32(m + 0x204);
    if (t != 0) { gct0(0x405630, 0x402770u, t); gc1(0x405636, OP_DELETE, t); U32(m + 0x204) = 0; }
    return 0;
}

/* FUN_00402580 */
int32_t tree_bounds(uint32_t t)
{
    float mat[16], sum[3] = { 0.0f, 0.0f, 0.0f }, r2 = 0.0f;
    uint32_t n = 0, am = (uint32_t)(uintptr_t)mat, as = (uint32_t)(uintptr_t)sum;
    identity(am);
    int32_t r = (int32_t)gct3(0x402640, 0x402280u, U32(t + 4), am, as, (uint32_t)(uintptr_t)&n);   /* adds up every vertex */
    if (r < 0) return r;
    if (n != 0) {
        long double k = 1.0f / (long double)(int64_t)(uint64_t)n;
        identity(am);
        for (int i = 0; i != 3; i++) sum[i] = (float)(sum[i] * k);
        r = (int32_t)gct3(0x402721, 0x4023f0u, U32(t + 4), am, as, (uint32_t)(uintptr_t)&r2);      /* the farthest from the centre */
        if (r < 0) return r;
    }
    F32(t + 0x18) = (float)x87_fsqrt(r2);
    for (uint32_t i = 0; i != 3; i++) memcpy((void *)(uintptr_t)(t + 0xc + 4 * i), &sum[i], 4);
    return r;
}

/* FUN_00402820 */
int32_t model_open(uint32_t m, uint32_t dev)         /* dev: not read */
{
    uint32_t path = m + 4, dx = 0, en = 0, ob = 0, root;
    int32_t r;
    if (path == 0) return (int32_t)0x80070057;
    uint32_t t = gc1(0x402855, OP_NEW, 0x1ac);
    if (t != 0) tree_init(t);
    root = U32(t + 4);
    if (root != 0) { gct0(0x402878, 0x401950u, root); gc1(0x40287e, OP_DELETE, root); }
    U32(t + 8) = 0;
    root = gc1(0x40288e, OP_NEW, 0x140);
    if (root != 0) frame_init(root);
    U32(t + 4) = root;
    uint32_t len = (uint32_t)strlen((const char *)(uintptr_t)path);
    if (root == 0) { r = E_OOM; complain(0x4def80u); goto out; }
    if ((int32_t)len < 2) { r = (int32_t)0x80004005; complain(0x4def68u); goto out; }
    r = (int32_t)gc1(0x4028fc, 0x4c2096u, (uint32_t)(uintptr_t)&dx);   /* DirectXFileCreate */
    if (r < 0) { complain(0x4def58u); goto out; }
#define OBJ(x) ((void *)(uintptr_t)(x))
    r = (int32_t)COM_FN(com_fn3, OBJ(dx), 0x14)(OBJ(dx), 0x4de188u, 0xcce);   /* RegisterTemplates */
    if (r < 0) { complain(0x4def38u); goto out; }
    r = (int32_t)COM_FN(com_fn4, OBJ(dx), 0xc)(OBJ(dx), path, 0, (uint32_t)(uintptr_t)&en);   /* CreateEnumObject */
    if (r < 0) { complain(0x4def1cu); goto out; }
    while ((int32_t)COM_FN(com_fn2, OBJ(en), 0xc)(OBJ(en), (uint32_t)(uintptr_t)&ob) >= 0) {   /* GetNextDataObject */
        uint32_t a[4] = { ob, t, 0, m };
        r = (int32_t)g_gate.call(0x4029a3, 0x402bf0u, U32(t + 4), 4, a);
        if (ob != 0) { com_release(OBJ(ob)); ob = 0; }
        if (r < 0) { complain(0x4deed0u); goto out; }
    }
    r = (int32_t)gct1(0x4029d7, 0x402b60u, U32(t + 4), t);
    if (r < 0) { complain(0x4def04u); goto out; }
    gc1(0x402a13, OP_DELETE, U32(t));
    uint32_t name = gc1(0x402a1a, OP_NEW, len + 1);
    U32(t) = name;
    if (name == 0) { r = E_OOM; complain(0x4deec4u); goto out; }
    memcpy(OBJ(name), OBJ(path), len + 1);
    gct0(0x402a60, 0x405620u, m);
    U32(m + 0x204) = t;
    r = (int32_t)gct0(0x402a6d, 0x402580u, t);
    if (r < 0) complain(0x4dee94u);                      /* m keeps the tree deleted below (quirk) */
    else {
        gct0(0x402a90, 0x4043f0u, m);
        for (uint32_t o = 0x1c; o != 0x1ac; o += 4) U32(U32(m + 0x204) + o) = 0;
        root = U32(U32(m + 0x204) + 4);              /* the root frame: centred on the bounds */
        gc4(0x402ada, 0x481043u, root + 4, fneg(t + 0xc), fneg(t + 0x10), fneg(t + 0x14));   /* D3DXMatrixTranslation (lead) */
        root = U32(U32(m + 0x204) + 4);
        memcpy(OBJ(root + 0x84), OBJ(root + 4), 64);
    }
out:
    if (ob != 0) com_release(OBJ(ob));
    if (en != 0) com_release(OBJ(en));
    if (dx != 0) com_release(OBJ(dx));
    if (r < 0 && t != 0) { gct0(0x402b3b, 0x402770u, t); gc1(0x402b41, OP_DELETE, t); }
    return r;
}
