/* xfile.c — src/xfile.h */
#include "xfile.h"
#include "gate.h"
#include "com.h"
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
