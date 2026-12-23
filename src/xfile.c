/* xfile.c — src/xfile.h */
#include "xfile.h"
#include "gate.h"
#include "com.h"
#include "sysapi.h"
#include "event.h"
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
    gcn(0x40442b, 0x481733u, 5, a);                  /* D3DXMatrixPerspectiveFovRH (lead), stdcall */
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

/* ---- the .x file's objects (batch 14) ---- */
#define E_ARG ((int32_t)0x80070057)
#define P(x) ((uint32_t)(uintptr_t)(x))
/* d3dxof objects: GetName 0xc, GetData 0x14 (a reference: Resolve), GetType 0x18, GetNextObject 0x1c */
static int32_t xo2(uint32_t o, uint32_t off, void *a) { return (int32_t)COM_FN(com_fn2, OBJ(o), off)(OBJ(o), P(a)); }
static int32_t xo3(uint32_t o, uint32_t off, uint32_t a, void *b) { return (int32_t)COM_FN(com_fn3, OBJ(o), off)(OBJ(o), a, P(b)); }
static int32_t xo_data(uint32_t o, uint32_t *size, uint32_t *data) { return (int32_t)COM_FN(com_fn4, OBJ(o), 0x14)(OBJ(o), 0, P(size), P(data)); }
static void drop(uint32_t *o) { if (*o != 0) { com_release(OBJ(*o)); *o = 0; } }
static int is_type(uint32_t guid, uint32_t type) { return memcmp(OBJ(guid), OBJ(type), 16) == 0; }
#define T_MESH 0x4d5d44u                             /* the exe's template GUIDs (names by what is done with them: leads) */
#define T_FRAME 0x4d5d34u
#define T_MATRIX 0x4d5d24u
#define T_ANIM 0x4d5d14u
#define T_ANIMSET 0x4d5d04u
#define T_KEYS 0x4d5cf4u
#define I_DATA 0x4d5cd4u
#define I_REF 0x4d5cc4u
static int32_t scold(uint32_t text, int32_t r) { g_sys.MessageBoxA(0, (const char *)OBJ(text), (const char *)OBJ(0x4defe8u), 0x10); return r; }
static uint32_t frame_new(uint32_t site) { uint32_t f = gc1(site, OP_NEW, 0x140); return f != 0 ? frame_init(f) : 0; }

/* FUN_00402230 */
uint32_t frame_add_child(uint32_t f, uint32_t child)
{
    uint32_t first = U32(f + 0x134);
    if (first == 0) U32(f + 0x134) = child;
    else { U32(child + 0x130) = U32(first + 0x130); U32(first + 0x130) = child; }
    return child;
}

/* FUN_004027c0 */
uint32_t tree_find(uint32_t t, uint32_t name)
{
    uint32_t root = U32(t + 4);
    return root != 0 ? gct1(0x4027d1, 0x4021b0u, root, name) : 0;
}

/* FUN_00402bf0 */
int32_t xobj_parse(uint32_t f, uint32_t ob, uint32_t t, uint32_t opt, uint32_t m)
{
    uint32_t type = 0, kid = 0, data = 0, len = 0, a[4] = { ob, t, opt, m };
    int32_t r = xo2(ob, 0x18, &type);
    if (r < 0) return scold(0x4defdcu, r);
    if (is_type(T_MESH, type)) {
        uint32_t g[3] = { ob, opt, m };
        r = (int32_t)g_gate.call(0x402c52, 0x402ed0u, f, 3, g);
        return r < 0 ? scold(0x4defd0u, r) : r;
    }
    if (is_type(T_MATRIX, type)) {
        r = xo_data(ob, &len, &data);
        if (r < 0) return scold(0x4defc4u, r);
        memcpy(OBJ(f + 4), OBJ(data), 64); memcpy(OBJ(f + 0x84), OBJ(data), 64);
        return r;
    }
    if (is_type(T_ANIMSET, type)) { g_gate.call(0x402d00, 0x4033b0u, f, 4, a); return r; }   /* their failures are dropped (quirk) */
    if (is_type(T_ANIM, type)) { g_gate.call(0x402d30, 0x403540u, f, 4, a); return r; }
    if (!is_type(T_FRAME, type)) return r;
    uint32_t n = frame_new(0x402d55);
    if (n == 0) return E_OOM;
    r = xo3(ob, 0xc, 0, &len);
    if (r < 0) return scold(0x4defb8u, r);
    if (len != 0) {
        uint32_t p = gc1(0x402da8, OP_NEW, len);
        U32(n + 0x13c) = p;
        if (p == 0) return scold(0x4defacu, E_OOM);
        r = xo3(ob, 0xc, p, &len);
        if (r < 0) return scold(0x4defa0u, r);
    }
    frame_add_child(f, n);
    data = 0;
    while (xo2(ob, 0x1c, &kid) >= 0) {
        r = xo3(kid, 0, I_DATA, &data);
        if (r >= 0) {
            uint32_t g[4] = { data, t, opt, m };
            r = (int32_t)g_gate.call(0x402e46, 0x402bf0u, n, 4, g);
            if (r < 0) { scold(0x4def94u, r); break; }
            drop(&data);
        }
        drop(&kid);
    }
    drop(&data); drop(&kid);
    return r;
}

/* FUN_004033b0 */
int32_t xobj_animset(uint32_t f, uint32_t ob, uint32_t t, uint32_t opt, uint32_t m)
{
    uint32_t kid = 0, data = 0, len = 0, type = 0, n = frame_new(0x4033c8);
    if (n == 0) return E_OOM;
    frame_add_child(f, n);
    U8(n + 0x138) = 1;
    int32_t r = xo3(ob, 0xc, 0, &len);
    if (r < 0) return r;
    if (len != 0) {
        uint32_t p = gc1(0x40341d, OP_NEW, len);
        U32(n + 0x13c) = p;
        if (p == 0) return E_OOM;
        r = xo3(ob, 0xc, p, &len);
        if (r < 0) return r;
    }
    while (xo2(ob, 0x1c, &kid) >= 0) {
        r = xo3(kid, 0, I_DATA, &data);
        if (r >= 0) {
            r = xo2(data, 0x18, &type);
            if (r < 0) break;
            if (is_type(T_ANIM, type)) {
                uint32_t g[4] = { data, t, opt, m };
                r = (int32_t)g_gate.call(0x4034ba, 0x403540u, n, 4, g);
                if (r < 0) break;
            }
            drop(&data);
        }
        drop(&kid);
    }
    drop(&data); drop(&kid);
    return r;
}

/* one key list: from a (time, count, values) row per key to (time, values) -> 0, < 0 */
static int32_t keys_take(uint32_t n, uint32_t p)
{
    static const struct { uint16_t at, size, step; uint8_t vals; } K[5] = { { 0x110, 20, 0x18, 4 }, { 0x118, 16, 0x14, 3 }, { 0x108, 16, 0x14, 3 }, { 0, 0, 0, 0 }, { 0x120, 68, 0x48, 16 } };
    static const uint32_t site[5] = { 0x40379b, 0x403836, 0x4038d2, 0, 0x403973 };
    uint32_t kind = U32(p), count = U32(p + 4);
    if (kind > 4 || kind == 3 || U32(n + K[kind].at) != 0) return E_ARG;
    uint32_t to = gc1(site[kind], OP_NEW, count * K[kind].size);
    U32(n + K[kind].at) = to;
    if (to == 0) return E_OOM;
    U32(n + K[kind].at + 4) = count;
    p += 8;
    for (uint32_t i = 0; i != count; i++, p += K[kind].step, to += K[kind].size) {
        U32(to) = U32(p);
        for (uint32_t k = 0; k != K[kind].vals; k++) U32(to + 4 + 4 * k) = U32(p + 8 + 4 * (kind == 0 ? (k + 1) & 3 : k));   /* w x y z -> x y z w */
    }
    return 0;
}

/* FUN_00403540 */
int32_t xobj_anim(uint32_t f, uint32_t ob, uint32_t t, uint32_t opt, uint32_t m)
{
    uint32_t kid = 0, data = 0, ref = 0, len = 0, type = 0, p = 0, n = frame_new(0x40355e);
    int32_t r = 0;
    if (n == 0) return E_OOM;
    frame_add_child(f, n);
    gct1(0x40358f, 0x4027a0u, t, n);
    U8(n + 0x138) = 1;
    while (xo2(ob, 0x1c, &kid) >= 0) {
        if (xo3(kid, 0, I_REF, &ref) >= 0) {         /* the frame it moves, by reference */
            r = xo2(ref, 0x14, &data);
            if (r >= 0) {
                r = xo2(data, 0x18, &type);
                if (r < 0) break;
                if (is_type(T_FRAME, type)) {
                    if (U32(n + 0x12c) != 0) { r = E_ARG; break; }
                    r = xo3(data, 0xc, 0, &len);
                    if (r < 0) break;
                    if (len == 0) { r = E_ARG; break; }
                    uint32_t name = P(__builtin_alloca((len + 3) & ~3u));
                    r = xo3(data, 0xc, name, &len);
                    if (r < 0) break;
                    U32(n + 0x12c) = gct1(0x403670, 0x4027c0u, t, name);
                    if (U32(n + 0x12c) == 0) { r = E_ARG; break; }
                }
                drop(&data);
            }
            drop(&ref);
        } else {
            r = xo3(kid, 0, I_DATA, &data);
            if (r >= 0) {
                r = xo2(data, 0x18, &type);
                if (r < 0) break;
                if (is_type(T_FRAME, type)) {
                    uint32_t g[4] = { data, t, opt, m };
                    r = (int32_t)g_gate.call(0x40370f, 0x402bf0u, n, 4, g);
                    if (r < 0) break;
                } else if (is_type(T_KEYS, type)) {  /* (0x4d5ce4, the options, is skipped like any other) */
                    r = xo_data(data, &len, &p);
                    if (r < 0) break;
                    int32_t k = keys_take(n, p);
                    if (k < 0) { r = k; break; }
                }
                drop(&data);
            }
        }
        drop(&kid);
    }
    drop(&data); drop(&kid); drop(&ref);
    return r;
}

/* the vertices of a frame's meshes in world space, (0, 0, 0) ones skipped; ID3DXMesh: GetNumVertices 0x14, GetFVF 0x18, Lock / UnlockVertexBuffer 0x38 0x3c */
typedef struct walk { uint32_t mul, size, xform; } walk;
static int32_t frame_vertices(uint32_t f, uint32_t parent, float *mat, const walk *w, void (*each)(const float *v, void *u), void *u)
{
    gc3(w->mul, 0x4806e0u, P(mat), f + 4, parent);   /* D3DXMatrixMultiply (lead) */
    int32_t r = 0;
    for (uint32_t i = U32(f); i != 0; i = U32(i + 0x18)) {
        void *o = OBJ(U32(i));
        uint32_t v = 0, step = gc1(w->size, 0x483536u, COM_FN(com_fn1, o, 0x18)(o));   /* D3DXGetFVFVertexSize (lead) */
        o = OBJ(U32(i));
        uint32_t count = COM_FN(com_fn1, o, 0x14)(o);
        r = (int32_t)COM_FN(com_fn3, o, 0x38)(o, 0, P(&v));
        if (r < 0) { if (v != 0) COM_FN(com_fn1, o, 0x3c)(o); return r; }
        for (uint32_t k = 0, at = v; k != count; k++, at += step) {
            const float *q = OBJ(at);
            if (!(q[0] < 0.0 || q[0] > 0.0 || q[1] < 0.0 || q[1] > 0.0 || q[2] < 0.0 || q[2] > 0.0)) continue;
            float out[3];
            gc3(w->xform, 0x4800e7u, P(out), at, P(mat));   /* D3DXVec3TransformCoord (lead) */
            each(out, u);
        }
        o = OBJ(U32(i));
        COM_FN(com_fn1, o, 0x3c)(o);
    }
    return r;
}
typedef struct vsum { float *sum; uint32_t n; } vsum;
static void add_vertex(const float *v, void *u) { vsum *s = u; s->n++; for (int k = 0; k != 3; k++) s->sum[k] = (float)((long double)v[k] + s->sum[k]); }
/* FUN_00402280 */
int32_t frame_sum(uint32_t f, uint32_t parent, uint32_t sum, uint32_t n)
{
    static const walk w = { 0x4022a5, 0x4022c1, 0x402342 };
    float mat[16];
    vsum s = { OBJ(sum), 0 };
    int32_t r = frame_vertices(f, parent, mat, &w, add_vertex, &s);
    if (r < 0) return r;
    U32(n) += s.n;
    for (uint32_t c = U32(f + 0x134); c != 0; c = U32(c + 0x130)) {
        r = (int32_t)gct3(0x4023ba, 0x402280u, c, P(mat), sum, n);
        if (r < 0) break;
    }
    return r;
}
typedef struct vfar { const float *from; float d2; } vfar;
static void far_vertex(const float *v, void *u)
{
    vfar *s = u;
    float x = (float)((long double)v[0] - s->from[0]), y = (float)((long double)v[1] - s->from[1]);
    long double zl = (long double)v[2] - s->from[2];
    float z = (float)zl;
    long double d = zl * z + (long double)y * y + (long double)x * x;
    if (d > s->d2) s->d2 = (float)d;
}
/* FUN_004023f0 */
int32_t frame_farthest(uint32_t f, uint32_t parent, uint32_t from, uint32_t d2)
{
    static const walk w = { 0x402411, 0x402434, 0x4024a6 };
    float mat[16];
    vfar s = { OBJ(from), F32(d2) };
    int32_t r = frame_vertices(f, parent, mat, &w, far_vertex, &s);
    if (r < 0) return r;
    F32(d2) = s.d2;
    for (uint32_t c = U32(f + 0x134); c != 0; c = U32(c + 0x130)) {
        r = (int32_t)gct3(0x402548, 0x4023f0u, c, P(mat), from, d2);
        if (r < 0) break;
    }
    return r;
}

/* ---- meshes and their textures (batch 15) ---- */
#define C_MALLOC 0x4c22adu
#define C_FREE 0x4c2140u
#define C_FOPEN 0x4c2341u
#define C_FREAD 0x4c21c5u
#define C_FCLOSE 0x4c216fu
#define S_RB 0x4deff8u
RETAIL_STATIC(0x539d34, const int32_t, s_539d34, );
RETAIL_STATIC(0x9e6f65c, uint32_t, s_wnd, );
RETAIL_STATIC(0x9e6f69c, uint32_t, s_dev, );
RETAIL_STATIC(0x9b27260, const uint32_t, s_tex_format, );
RETAIL_STATIC(0x9b277cc, const int32_t, s_tex_quality, );   /* > 0: textures are loaded smaller */
RETAIL_STATIC(0x52a3d4, const int32_t, s_tex_div, [8]);     /* ... by this (size: not RE'd) */
static int32_t grumble(uint32_t text, int32_t r) { g_sys.MessageBoxA(0, (const char *)OBJ(text), (const char *)OBJ(0x4df020u), 0); return r; }
static uint32_t com0(uint32_t o, uint32_t off) { return COM_FN(com_fn1, OBJ(o), off)(OBJ(o)); }

/* FUN_004016c0 */
uint32_t mesh_init(uint32_t i) { for (uint32_t o = 0; o != 0x54; o += 4) U32(i + o) = o == 0x48 ? 4 : 0; return i; }
/* FUN_00402270 */
uint32_t frame_add_mesh(uint32_t f, uint32_t i) { U32(i + 0x18) = U32(f); U32(f) = i; return i; }
/* FUN_004027a0 */
uint32_t tree_add_anim(uint32_t t, uint32_t f) { U32(f + 0x128) = U32(t + 8); U32(t + 8) = f; return f; }

/* FUN_004021b0: itself, then its children, then its siblings */
uint32_t frame_find(uint32_t f, uint32_t name)
{
    uint32_t own = U32(f + 0x13c), r;
    if (own != 0 && strcmp(OBJ(own), OBJ(name)) == 0) return f;
    if (U32(f + 0x134) != 0 && (r = gct1(0x40220b, 0x4021b0u, U32(f + 0x134), name)) != 0) return r;
    return U32(f + 0x130) != 0 ? gct1(0x40221f, 0x4021b0u, U32(f + 0x130), name) : 0;
}

/* FUN_00403ef0: the skinned mesh in the form the model asks for (+0x210) */
int32_t mesh_skin(uint32_t m, uint32_t i)
{
    static const uint32_t to[4][3] = { { 0x403f89, 0x403a80, 0x4df03c }, { 0x403fc1, 0x403cf0, 0x4df034 }, { 0x403fdd, 0x403e00, 0x4df030 }, { 0x403fa5, 0x403bb0, 0x4df038 } };
    uint32_t o = 0;
    com0(U32(i + 0x20), 0xc);
    int32_t r = xo2(U32(i + 0x20), 0x20, &o);
    if (r < 0) grumble(0x4deff4u, r);
    else {
        if (U32(i) != 0) { com_release(OBJ(U32(i))); U32(i) = 0; }
        uint32_t p = U32(m + 0x2e4), kind = U32(m + 0x210);
        if (p != 0) gc1(0x403f5c, OP_DELETE, p - U8(p - 1));
        U32(i) = 0;
        U32(m + 0x2e4) = 0;
        if (kind <= 3) {
            r = (int32_t)gct1(to[kind][0], to[kind][1], m, i);
            if (r < 0) grumble(to[kind][2], r);
        }
        if (r >= 0) U32(i + 0x48) = U32(m + 0x210);
    }
    if (o != 0) com_release(OBJ(o));
    return r;
}

/* FUN_0045e4b0: the texture file `name` (loose, else from the archive) -> *rec */
void texture_load(uint32_t rec, const char *name)
{
    char text[256];
    uint32_t b = gc1(0x45e4bc, C_MALLOC, 0x800000), size, w = ~0u, h = ~0u;
    if (b == 0) {
        gc2(0x45e4d4, 0x4c238fu, P(text), 0x50fd38u);
        g_sys.MessageBoxA(s_wnd, text, name, 0);
        return;
    }
    uint32_t f = gc2(0x45e50d, C_FOPEN, P(name), S_RB), free_at = 0x45e63d, make_at = 0x45e636;
    if (f == 0) {
        size = gc2(0x45e521, 0x430070u, P(name), b);
        if (size == 0) {
            g_sys.wsprintfA(text, (const char *)OBJ(0x52a93cu), name);
            g_sys.MessageBoxA(s_wnd, text, (const char *)OBJ(0x50fd50u), 0);
            gc1(0x45e559, C_FREE, b);
            return;
        }
        free_at = 0x45e59f; make_at = 0x45e599;
    } else {
        size = gc1(0x45e5b3, 0x42fd40u, f);
        gc4(0x45e5bf, C_FREAD, b, 1, size, f);
        gc1(0x45e5c5, C_FCLOSE, f);
        w = h = 0;
        if (s_tex_quality > 0) {                     /* the header's size, divided: .t*: TGA, all else BMP */
            int i = 0;
            while (i != 256 && name[i] != '.') i++;
            uint32_t at = b + (i != 256 && (name[i + 1] == 't' || name[i + 1] == 'T') ? 0xc : 0x12);
            int32_t d = s_tex_div[s_tex_quality];
            w = (uint32_t)((U8(at) | U8(at + 1) << 8) / d);
            at += at == b + 0xc ? 2 : 4;
            h = (uint32_t)((U8(at) | U8(at + 1) << 8) / d);
        }
    }
    uint32_t a[15] = { s_dev, b, size, w, h, s_tex_format, 0, 0, 1, ~0u, ~0u, 0xff00ff00u, 0, 0, rec };
    gcn(make_at, 0x49459bu, 15, a);                  /* D3DXCreateTextureFromFileInMemoryEx (lead): green is transparent */
    gc1(free_at, C_FREE, b);
}

/* FUN_00402ed0: a mesh object -> a record on the frame: the (skinned) mesh, its materials and textures */
int32_t mesh_load(uint32_t f, uint32_t ob, uint32_t opt, uint32_t m)
{
    uint32_t adj = 0, mats = 0, len = 0, p, n;
    int32_t r;
    uint32_t i = gc1(0x402eea, OP_NEW, 0x54);
    if (i == 0) return grumble(0x4df01cu, E_OOM);
    mesh_init(i);
    r = xo3(ob, 0xc, 0, &len);
    if (r < 0) { grumble(0x4df018u, r); goto fail; }
    if (len != 0) {
        p = gc1(0x402f55, OP_NEW, len);
        U32(i + 0x1c) = p;
        if (p == 0) { r = grumble(0x4df014u, E_OOM); goto fail; }
        r = xo3(ob, 0xc, p, &len);
        if (r < 0) { grumble(0x4df010u, r); goto fail; }
    }
    uint32_t a[9] = { ob, opt, U32(m + 0x108), P(&adj), P(&mats), i + 0x10, i + 0x2c, i + 0x30, i + 0x20 };
    r = (int32_t)gcn(0x402fd3, 0x4929b6u, 9, a);     /* D3DXLoadSkinMeshFromXof (lead) */
    if (r == (int32_t)0x88760b5a) { r = 0; goto fail; }   /* an empty mesh: no record, no error */
    if (r < 0) { grumble(0x4df00cu, r); goto fail; }
    uint32_t bytes = 12 * com0(U32(i + 0x20), 0xc), from = com0(adj, 0xc);
    p = gc1(0x40301e, OP_NEW, bytes);
    U32(i + 0x38) = p;
    if (p == 0) { r = grumble(0x4df008u, E_OOM); goto fail; }
    memcpy(OBJ(p), OBJ(from), bytes);
    if (com0(U32(i + 0x20), 0x44) == 0) {            /* no bones: the plain mesh */
        uint32_t s = U32(i + 0x20);
        COM_FN(com_fn2, OBJ(s), 0x48)(OBJ(s), i);
        com_release(OBJ(U32(i + 0x20)));
        U32(i + 0x20) = 0;
        U32(i + 0xc) = U32(i + 0x10);
    } else {
        uint32_t most = U32(m + 0x208);
        n = com0(U32(i + 0x20), 0x44);
        U32(m + 0x208) = n > most ? com0(U32(i + 0x20), 0x44) : U32(m + 0x208);
        p = gc1(0x4030a5, OP_NEW, 4 * com0(U32(i + 0x20), 0x44));
        U32(i + 0x28) = p;
        if (p == 0) goto fail;                       /* r is still a success (quirk) */
        U32(i + 0x34) = com0(U32(i + 0x30), 0xc);
        r = (int32_t)gct1(0x4030c3, 0x403ef0u, m, i);
        if (r < 0) { grumble(0x4df004u, r); goto fail; }
    }
    n = U32(i + 0x10);
    if (mats != 0 && n != 0) {
        U32(i + 4) = gc1(0x40316c, OP_NEW, 68 * n);
        U32(i + 8) = gc1(0x40317b, OP_NEW, 4 * U32(i + 0x10));
        if (U32(i + 4) == 0 || U32(i + 8) == 0) { r = grumble(0x4deff4u, E_OOM); goto fail; }
        from = com0(mats, 0xc);
        for (uint32_t k = 0; k < U32(i + 0x10); k++, from += 72) {   /* D3DXMATERIAL: the material, its texture's name */
            uint32_t to = U32(i + 4) + 68 * k, tex = U32(i + 8) + 4 * k;
            memcpy(OBJ(to), OBJ(from), 68);
            if (U32(m + 0x2e8) != 0) { U32(to) = U32(to + 4) = U32(to + 8) = 0; U32(to + 0x10) = U32(to + 0x14) = U32(to + 0x18) = 0x3f800000u; }
            U32(tex) = 0;
            if (U32(from + 68) == 0) continue;
            char name[512];
            strcpy(name, s_model_dir); strcat(name, OBJ(U32(from + 68)));
            if (s_539d34 > 0) {                      /* reads 40 bytes of it and drops them (quirk) */
                uint32_t h = gc2(0x403267, C_FOPEN, P(name), S_RB), q = gc1(0x403270, C_MALLOC, 40);
                gc4(0x40327d, C_FREAD, q, 1, 40, h);
                gc1(0x403283, C_FCLOSE, h);
                gc1(0x403289, C_FREE, q);
            }
            gc2(0x4032a0, 0x45e4b0u, tex, P(name));
            r = 1;
        }
    } else {                                         /* one black material without a texture */
        p = gc1(0x4032fb, OP_NEW, 68);
        U32(i + 4) = p;
        if (p == 0) { r = grumble(0x4deff0u, E_OOM); goto fail; }
        memset(OBJ(p), 0, 68);
        p = gc1(0x403373, OP_NEW, 4);
        U32(i + 8) = p;
        if (p == 0) { r = grumble(0x4defecu, E_OOM); goto fail; }
        U32(p) = 0;
    }
    frame_add_mesh(f, i);
    goto done;
fail:
    gct0(0x4030ea, 0x401710u, i); gc1(0x4030f0, OP_DELETE, i);
done:
    if (adj != 0) com_release(OBJ(adj));
    if (mats != 0) com_release(OBJ(mats));
    return r;
}

/* ---- a map's mesh (batch 16) ---- */
#define N_TEX (*(int32_t *)OBJ(0x9e55748u))          /* the map textures loaded so far: names 0x9e4f348 (256 each), handles 0x9e4f1b8, a byte per flag below */
static int has(const char *s, uint32_t what, uint32_t n) { return str_prefix(s, (const char *)OBJ(what), (int32_t)n) != 0; }

/* FUN_0045efa0: rec = mesh, texture numbers, materials, adjacency, count, the box's low and high corner; -> 1, 0: not found */
int32_t map_mesh_load(uint32_t *rec, const char *path)
{
    char *dir = OBJ(0x9e56ac8u);
    uint32_t mats = 0, mesh, vb, pv;
    int32_t n, i;
    uint32_t a[7] = { P(path), 0x220, s_dev, P(rec + 3), P(&mats), P(&n), P(&mesh) };
    if ((int32_t)gcn(0x45efdd, 0x492e98u, 7, a) < 0) {   /* D3DXLoadMeshFromX (lead) */
        g_sys.MessageBoxA(s_wnd, path, (const char *)OBJ(0x52aa90u), 0);
        return 0;
    }
    for (i = 0; i != 256; i++) if ((dir[i] = path[i]) == '.') break;
    for (; i != 0; i--) if (dir[i] == '/') { dir[i + 1] = 0; break; }
    rec[0] = mesh;
    const uint8_t *m = OBJ(com0(mats, 0xc));
    rec[1] = gc1(0x45f063, OP_NEW, 4 * (uint32_t)n);
    rec[2] = gc1(0x45f07a, OP_NEW, 68 * (uint32_t)n);
    rec[4] = (uint32_t)n;
    for (i = 0; i < n; i++) U32(rec[1] + 4 * (uint32_t)i) = ~0u;
    for (i = 0; i < n; i++, m += 72) {
        uint32_t to = rec[2] + 68 * (uint32_t)i;
        memcpy(OBJ(to), m, 68);
        memcpy(OBJ(to + 16), OBJ(to), 16);           /* ambient = diffuse */
        const char *name = OBJ(*(const uint32_t *)(const void *)(m + 68));
        if (name == 0) continue;
        /* what its name says: water.., hikari.. (light), .t(ga), and tags anywhere in it */
        uint8_t water = (uint8_t)has(name, 0x52aa88u, 5), light = (uint8_t)has(name, 0x52aa80u, 6), tga = 0, f1 = 0, f2 = 0, u = 0, v = 0;
        for (int k = 0; k != 256 && name[k] != 0; k++) {
            const char *s = name + k;
            if (has(s, 0x52aa78u, 2)) tga = 1;
            if (has(s, 0x52aa74u, 2)) f1 = 1;
            if (has(s, 0x52aa70u, 2)) f2 = 1;
            for (uint32_t q = 0; q != 4; q++) if (has(s, 0x52aa6cu - 4 * q, 3)) u = (uint8_t)q;
            for (uint32_t q = 0; q != 4; q++) if (has(s, 0x52aa5cu - 4 * q, 3)) v = (uint8_t)q;
        }
        int32_t at = 0;
        while (at != N_TEX && str_prefix(name, OBJ(0x9e4f348u + 256 * (uint32_t)at), (int32_t)strlen(name)) != 1) at++;
        U32(rec[1] + 4 * (uint32_t)i) = (uint32_t)at;
        if (at != N_TEX) continue;
        char file[512];
        uint32_t t = (uint32_t)N_TEX;
        strcpy(OBJ(0x9e4f348u + 256 * t), name);
        strcpy(file, dir); strcat(file, name);
        gc2(0x45f35f, 0x45e4b0u, 0x9e4f1b8u + 4 * t, P(file));
        t = (uint32_t)N_TEX;
        U8(0x9e55814u + t) = tga; U8(0x9e557b0u + t) = light; U8(0x9e5574cu + t) = water; U8(0x9e55878u + t) = f1; U8(0x9e558dcu + t) = f2;
        U8(0x9e55940u + t) = u; U8(0x9e559a4u + t) = v;
        if (++N_TEX >= 100) grumble(0x52aa38u, 0);
    }
    if (mats != 0) com_release(OBJ(mats));
    COM_FN(com_fn2, OBJ(mesh), 0x30)(OBJ(mesh), P(&vb));   /* GetVertexBuffer, Lock */
    COM_FN(com_fn5, OBJ(vb), 0x2c)(OBJ(vb), 0, 0, P(&pv), 0);
    uint32_t fvf = com0(mesh, 0x18), b[5] = { pv, com0(mesh, 0x14), fvf, P(rec + 5), P(rec + 8) };
    gcn(0x45f47c, 0x48557du, 5, b);                  /* D3DXComputeBoundingSphere: centre, radius */
    com0(vb, 0x30);
    com_release(OBJ(vb));
    if (com0(rec[0], 0x18) != 0x152) {               /* to position, normal, colour, one texture */
        uint32_t to = 0, opt = com0(rec[0], 0x20);
        COM_FN(com_fn5, OBJ(rec[0]), 0x28)(OBJ(rec[0]), opt, 0x152, s_dev, P(&to));   /* CloneMeshFVF */
        com_release(OBJ(rec[0]));
        rec[0] = to;
    }
    return 1;
}
