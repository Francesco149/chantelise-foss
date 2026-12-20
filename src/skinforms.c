/* skinforms.c — src/skinforms.h */
#include "skinforms.h"
#include "com.h"
#include "gate.h"

#define P(x) ((uint32_t)(uintptr_t)(x))
#define W(a) (*(uint32_t *)(uintptr_t)(a))
#define OBJ(a) ((void *)(uintptr_t)(a))
#define OUT_OF_MEMORY 0x8007000eu
typedef uint32_t (COM_STDCALL *com_fn8)(void *, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t);
typedef uint32_t (COM_STDCALL *com_fn9)(void *, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t);

#define MESH OBJ(W(mesh))                            /* ID3DXMesh */
#define SKIN OBJ(W(mesh + 0x20))                     /* ID3DXSkinInfo */
#define DEVICE OBJ(W(self + 0x108))
static int failed(uint32_t r) { return (int32_t)r < 0; }
static uint32_t ask(void *o, uint32_t method) { return COM_FN(com_fn1, o, method)(o); }
static uint32_t bones(uint32_t mesh) { return ask(SKIN, 0x44); }
static uint32_t format(uint32_t mesh) { return ask(MESH, 0x18); }       /* GetFVF */
/* its weights a vertex, from the format's position bits */
static uint32_t weights(uint32_t mesh, uint32_t more)
{
    if ((format(mesh) & 14) == 2) return 1;
    return (((format(mesh) & 14) - 3) >> 1) + more;
}
static uint32_t cloned(uint32_t self, uint32_t mesh, uint32_t options, uint32_t fvf)
{
    uint32_t made = 0;
    void *m = MESH;
    const uint32_t r = COM_FN(com_fn5, m, 0x28)(m, ask(m, 0x20) | options, fvf, W(self + 0x108), P(&made));
    if (failed(r)) return r;
    ask(MESH, 8);
    W(mesh) = made;
    return r;
}
static uint32_t to_indexed(uint32_t mesh, uint32_t flags)
{
    void *s = SKIN;
    return COM_FN(com_fn10, s, 0x64)(s, flags, W(mesh + 0x38), W(mesh + 0x4c), 0, mesh + 12, mesh + 0x44, 0, 0, mesh);
}

/* FUN_00403a80 */
uint32_t skin_blended(uint32_t self, uint32_t mesh)
{
    void *s = SKIN;
    const uint32_t r = COM_FN(com_fn9, s, 0x60)(s, 0x4000220u, W(mesh + 0x38), 0, mesh + 12, mesh + 0x44, 0, 0, mesh);
    if (failed(r)) return r;
    W(mesh + 0x40) = weights(mesh, 1);
    if (W(self + 0x1d4) > 2) { W(mesh + 0x14) = W(mesh + 12); return r; }
    const uint32_t combos = ask(OBJ(W(mesh + 0x44)), 12), n = W(mesh + 12);
    uint32_t i = 0;                                  /* the first that needs more matrices than the card blends */
    for (W(mesh + 0x14) = 0; i < n; W(mesh + 0x14) = ++i) {
        uint32_t used = 0;
        for (uint32_t k = 0; k < W(mesh + 0x40); k++) used += W(W(combos + 24 * i + 20) + 4 * k) != ~0u;
        if (W(self + 0x1d4) < used) break;
    }
    return i < n ? cloned(self, mesh, 0x18000, format(mesh)) : r;
}
static uint32_t told(uint32_t site, uint32_t what, uint32_t r)
{
    const uint32_t a[4] = { 0, what, 0x4df020u, 0 };  /* "error" */
    gcn(site, W(0x4d1238u), 4, a);
    return r;
}
/* FUN_00403bb0 */
uint32_t skin_shader(uint32_t self, uint32_t mesh)
{
    W(mesh + 0x4c) = bones(mesh) > 28 ? 28 : bones(mesh);
    const int software = W(self + 0x1f0) < 0xfffe0101u;   /* vertex shaders below 1.1 */
    W(mesh + 0x50) = (uint32_t)software;
    const uint32_t r = to_indexed(mesh, software ? 0x4000110u : 0x4000220u);
    if (failed(r)) return told(0x403c35, 0x4df02cu, r);   /* "20" */
    W(mesh + 0x40) = weights(mesh, 0);
    const uint32_t fvf = (format(mesh) & 14) | 0x1150;
    if (fvf == format(mesh)) return r;
    const uint32_t c = cloned(self, mesh, 0, fvf);
    return failed(c) ? told(0x403cd5, 0x4df028u, c) : c;  /* "21" */
}
/* FUN_00403cf0 */
uint32_t skin_indexed(uint32_t self, uint32_t mesh)
{
    uint32_t most = mesh;
    void *s = SKIN;
    uint32_t r = COM_FN(com_fn2, s, 0x5c)(s, P(&most));   /* GetMaxFaceInfluences */
    if (failed(r)) return r;
    if (most >= 12) most = 12;
    const uint32_t room = W(self + 0x1d8) + 1;
    const int software = room < most;
    if (software) W(mesh + 0x4c) = bones(mesh) > 256 ? 256 : bones(mesh);
    else W(mesh + 0x4c) = room < bones(mesh) ? room : bones(mesh);
    W(mesh + 0x50) = (uint32_t)software;
    r = to_indexed(mesh, software ? 0x4000110u : 0x4000220u);
    if (!failed(r)) W(mesh + 0x40) = weights(mesh, 0);
    return r;
}
/* FUN_00403e00 */
uint32_t skin_software(uint32_t self, uint32_t mesh)
{
    void *o = SKIN;
    uint32_t r = COM_FN(com_fn8, o, 0x68)(o, 0x440, 0, W(mesh + 0x38), 0, 0, 0, mesh);
    if (failed(r)) return r;
    o = MESH;
    r = COM_FN(com_fn3, o, 0x48)(o, 0, mesh + 12);   /* GetAttributeTable: how many */
    if (failed(r)) return r;
    gc1(0x403e46, 0x4c20ecu, W(mesh + 0x24));
    const uint32_t table = W(mesh + 0x24) = gc1(0x403e54, 0x4c2132u, 20 * W(mesh + 12));
    if (table == 0) return OUT_OF_MEMORY;
    o = MESH;
    r = COM_FN(com_fn3, o, 0x48)(o, table, 0);
    if (failed(r)) return r;
    o = SKIN;
    r = COM_FN(com_fn2, o, 0x5c)(o, mesh + 0x40);
    if (failed(r)) return r;
    uint32_t room = gc1(0x403e9f, 0x4c2132u, (W(self + 0x208) << 6) + 16);
    if (room != 0) {                                 /* to 16, how far in the byte before */
        const uint8_t off = (uint8_t)(16 - (room & 15));
        room += off;
        *(uint8_t *)(uintptr_t)(room - 1) = off;
    }
    W(self + 0x2e4) = room;
    return room != 0 ? r : OUT_OF_MEMORY;
}

static void state(uint32_t dev, uint32_t s, uint32_t v) { COM_FN(com_fn3, OBJ(dev), 0xc8)(OBJ(dev), s, v); }
static uint32_t subset(uint32_t dev, uint32_t mesh, uint32_t attribute, uint32_t i)
{
    COM_FN(com_fn2, OBJ(dev), 0xa8)(OBJ(dev), W(mesh + 4) + 68 * attribute);                   /* SetMaterial */
    COM_FN(com_fn3, OBJ(dev), 0xf4)(OBJ(dev), 0, W(W(mesh + 8) + 4 * attribute));              /* SetTexture */
    void *m = MESH;
    return COM_FN(com_fn2, m, 12)(m, i);
}
/* FUN_00404e40 */
uint32_t draw_indexed(uint32_t self, uint32_t mesh)
{
    const uint32_t dev = W(self + 0x108);
    if (W(mesh + 0x50) != 0) state(dev, 153, 1);     /* SOFTWAREVERTEXPROCESSING */
    state(dev, 151, W(mesh + 0x40) == 1 ? 256 : W(mesh + 0x40) - 1);   /* VERTEXBLEND: none = 0WEIGHTS */
    if (W(mesh + 0x40) != 0) state(dev, 167, 1);     /* INDEXEDVERTEXBLENDENABLE */
    uint32_t combo = ask(OBJ(W(mesh + 0x44)), 12);
    for (uint32_t i = 0; i < W(mesh + 12); i++, combo += 24) {
        for (uint32_t k = 0; k < W(mesh + 0x4c); k++) {
            const uint32_t bone = W(W(combo + 20) + 4 * k);
            if (bone == ~0u) continue;
            COM_FN(com_fn3, OBJ(dev), 0x94)(OBJ(dev), 256 + k, W(W(mesh + 0x28) + 4 * bone));
            COM_FN(com_fn3, OBJ(dev), 0x9c)(OBJ(dev), 256 + k, W(mesh + 0x34) + 64 * bone);
        }
        const uint32_t r = subset(dev, mesh, W(combo), i);
        if (failed(r)) return r;
    }
    state(dev, 167, 0);
    state(dev, 151, 0);
    if (W(mesh + 0x50) != 0) state(dev, 153, 0);
    return 0;
}
/* FUN_00404fd0 */
uint32_t draw_software(uint32_t self, uint32_t mesh)
{
    const uint32_t n = bones(mesh);
    for (uint32_t i = 0; i < n; i++) gc3(0x40500c, 0x4806e0u, W(self + 0x2e4) + 64 * i, W(mesh + 0x34) + 64 * i, W(W(mesh + 0x28) + 4 * i));
    const float one[16] = { 1.0f, 0, 0, 0, 0, 1.0f, 0, 0, 0, 0, 1.0f, 0, 0, 0, 0, 1.0f };
    void *o = DEVICE;
    uint32_t r = COM_FN(com_fn3, o, 0x94)(o, 256, P(one));
    if (failed(r)) return r;
    o = SKIN;
    r = COM_FN(com_fn4, o, 0x6c)(o, W(self + 0x2e4), 0, W(mesh));   /* UpdateSkinnedMesh */
    if (failed(r)) return r;
    for (uint32_t i = 0; i < W(mesh + 12); i++) {
        const uint32_t attribute = W(W(mesh + 0x24) + 20 * i);
        r = subset(W(self + 0x108), mesh, attribute, attribute);
        if (failed(r)) return r;
    }
    return 0;
}

/* FUN_00457c20 */
void reset_457c20(void) { W(0x9dbe7b0u) = 0; W(0x9dbe7b4u) = 0; W(0x9dbe7b8u) = 0x440ac000u; }   /* .. 555.0 */
/* FUN_0040b3a0 */
uint32_t game_window(void) { return W(0x9e6f65cu); }
/* FUN_0040b550 */
void movie_free(void)
{
    static const uint32_t k_all[5] = { 0x57cf30u, 0x57cf2cu, 0x57cf28u, 0x57cf24u, 0x57cf20u };   /* event, audio, window, control, graph */
    if (W(0x57cf24u) != 0) ask(OBJ(W(0x57cf24u)), 0x24);    /* Stop */
    if (W(0x57cf28u) != 0) { void *w = OBJ(W(0x57cf28u)); COM_FN(com_fn2, w, 0x4c)(w, 0); }   /* put_Visible */
    for (int i = 0; i != 5; i++) if (W(k_all[i]) != 0) { ask(OBJ(W(k_all[i])), 8); W(k_all[i]) = 0; }
}
/* FUN_00406130 */
void font_free(uint32_t self)
{
    if (W(self + 4) == 0) return;
    ask(OBJ(W(self + 4)), 8);
    W(self + 4) = 0;
}
