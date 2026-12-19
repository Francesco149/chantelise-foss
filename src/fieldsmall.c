/* fieldsmall.c — src/fieldsmall.h. Names: leads. */
#include "fieldsmall.h"
#include "com.h"
#include "gate.h"

#define I(a) (*(int32_t *)(uintptr_t)(a))
#define W(a) (*(uint32_t *)(uintptr_t)(a))
#define F(a) (*(float *)(uintptr_t)(a))
#define P(x) ((uint32_t)(uintptr_t)(x))
#define OBJ(x) ((void *)(uintptr_t)(x))
#define HER 0x9c48d90u
#define PANEL 0x9e55a18u                             /* a texture record */
typedef uint32_t (COM_STDCALL *com_fn6)(void *, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t);

static uint32_t bits(long double v) { float f = (float)v; uint32_t u; __builtin_memcpy(&u, &f, 4); return u; }

#define DEVICE OBJ(W(self + 0x108))
static void render_state(uint32_t self, uint32_t s, uint32_t v) { void *d = DEVICE; COM_FN(com_fn3, d, 0xc8)(d, s, v); }
static void constant(uint32_t self, uint32_t at, uint32_t v, uint32_t n) { void *d = DEVICE; COM_FN(com_fn4, d, 0x13c)(d, at, v, n); }   /* SetVertexShaderConstant */

/* one combination of bones: their matrices, its material, its triangles */
static uint32_t combo_drawn(uint32_t self, uint32_t mesh, uint32_t combo, uint32_t *c0)
{
    const uint32_t mat = W(mesh + 4) + 68 * W(combo);
    float m[16], lit[4];
    void *d;
    for (uint32_t k = 0; k < W(mesh + 0x4c); k++) {
        const uint32_t bone = W(W(combo + 20) + 4 * k);
        if (bone == ~0u) continue;
        gc3(0x404c22, 0x4806e0u, P(m), W(mesh + 0x34) + 64 * bone, W(W(mesh + 0x28) + 4 * bone));
        gc3(0x404c36, 0x4809a9u, P(m), P(m), 0x9e6dc7cu);   /* D3DXMatrixMultiplyTranspose: into the view */
        constant(self, 9 + 3 * k, P(m), 3);
    }
    for (uint32_t i = 0; i != 4; i++) {              /* a quarter of the ambient colour (not of its alpha) and the glow */
        const float ambient = i == 3 ? F(mat + 28) : (float)((long double)F(mat + 16 + 4 * i) * 0.25f);
        lit[i] = (float)((long double)ambient + F(mat + 48 + 4 * i));
    }
    if (I(self + 0x2e8) == 0 && I(0x9dbe5b8u) != 0)  /* the pass's own light instead, kept in the material */
        for (uint32_t i = 0; i != 16; i += 4) { W(mat + i) = W(0x9c3c304u + i); W(mat + 16 + i) = W(0x9c3c324u + i); }
    constant(self, 8, mat, 1);
    constant(self, 7, P(lit), 1);
    c0[1] = W(mat + 64);
    constant(self, 0, P(c0), 1);
    if (I(0x539d3cu) == 0) { d = DEVICE; COM_FN(com_fn3, d, 0xf4)(d, 0, W(W(mesh + 8) + 4 * W(combo))); }
    else I(0x539d3cu) = 0;                           /* the caller bound its own */
    d = DEVICE;
    return COM_FN(com_fn6, d, 0x11c)(d, 4, W(combo + 12), W(combo + 16), 3 * W(combo + 4), W(combo + 8));   /* DrawIndexedPrimitive */
}

/* FUN_00404ae0 */
uint32_t mesh_shaded(uint32_t self, uint32_t mesh)
{
    uint32_t c0[4] = { 0x3f800000u, 0, 0, 0x443f40a4u }, vertices, indices, r;   /* 765.01: three indices a vertex in a colour */
    void *o = OBJ(W(mesh)), *d;
    if (W(mesh + 0x50) != 0) render_state(self, 153, 1);   /* D3DRS_SOFTWAREVERTEXPROCESSING */
    COM_FN(com_fn2, o, 0x30)(o, P(&vertices));
    o = OBJ(W(mesh)); COM_FN(com_fn2, o, 0x34)(o, P(&indices));
    o = OBJ(W(mesh));
    const uint32_t size = gc1(0x404b5b, 0x483536u, COM_FN(com_fn1, o, 0x18)(o));   /* D3DXGetFVFVertexSize */
    d = DEVICE;
    if ((int32_t)(r = COM_FN(com_fn4, d, 0x14c)(d, 0, vertices, size)) < 0) return r;
    d = DEVICE;
    if ((int32_t)(r = COM_FN(com_fn3, d, 0x154)(d, indices, 0)) < 0) return r;
    com_release(OBJ(vertices)); com_release(OBJ(indices));
    d = DEVICE;
    if ((int32_t)(r = COM_FN(com_fn2, d, 0x130)(d, W(self + 0x210 + 4 * W(mesh + 0x40)))) < 0) return r;
    void *buffer = OBJ(W(mesh + 0x44));
    const uint32_t combos = COM_FN(com_fn1, buffer, 0xc)(buffer);
    for (uint32_t i = 0; i < W(mesh + 12); i++) if ((int32_t)(r = combo_drawn(self, mesh, combos + 24 * i, c0)) < 0) return r;
    if (W(mesh + 0x50) != 0) render_state(self, 153, 0);
    return 0;
}

#define MAP_KIND W(0x9c5b01cu + 6968u * W(0x9b272dcu))
#define TALK I(0x539c0cu)
static void say(uint32_t site, uint32_t line) { gc2(site, 0x46ec70u, line, 180); }
/* FUN_004013d0 */
void map_talk_tick(void)
{
    if (MAP_KIND == 8 && ++TALK == 18000) { TALK = 0; say(0x401416, 0xd0); }
    if (MAP_KIND == 23) {
        if (++TALK == 10800) say(0x40145a, 0x112);
        if (TALK == 14400) { TALK = 0; say(0x401487, 0x113); }
    }
    if (MAP_KIND == 30 && ++TALK == 18000) { TALK = 0; say(0x4014d5, 0xe6); }
    if (MAP_KIND == 38) {
        if (++TALK == 3600) say(0x401516, 0xee);
        if (TALK == 10800) say(0x401534, 0xef);
    }
}

typedef struct box { float x, y, w, h; } box;
static void quad(uint32_t site, box to, box from) { gc4(site, 0x405980u, P(&to), P(&from), PANEL, ~0u); }
/* FUN_00407830 */
void gauge_frame_draw(float x, float y, float w, float filled)
{
    const float half = (float)((long double)w * 0.5f);
    const long double left = (long double)x - half;
    const float lf = (float)left;
    quad(0x4078a0, (box){ (float)(left - 2.0f), y, 8.0f, 6.0f }, (box){ 0.0f, 192.0f, 8.0f, 198.0f });
    quad(0x407906, (box){ (float)((long double)half + x - 9.0f + 2.0f), y, 9.0f, 6.0f }, (box){ 24.0f, 192.0f, 33.0f, 198.0f });
    if (w > 12.0f) quad(0x40797c, (box){ (float)((long double)lf + 4.0f), y, (float)((long double)w - 8.0f), 6.0f }, (box){ 8.0f, 192.0f, 24.0f, 198.0f });
    quad(0x4079db, (box){ lf, (float)((long double)y + 1.0f), filled, 2.0f }, (box){ 48.0f, 192.0f, 64.0f, 196.0f });
}

/* FUN_0046eab0 */
int32_t actor_sighted(uint32_t e, float *off, int32_t anywhere)
{
    const uint32_t row = 0x5249f8u + 100u * W(e + 0x420);
    struct { float x, y; int32_t depth; float w; } at;
    float hit[24] = { 0 }, how_far = 0.0f;           /* the wall between them is looked for, and not asked about */
    if (I(e + 0xaa4) > 0) return 0;
    if ((F(e + 0x440) < -70.0f || (long double)F(e + 0x3f0) - F(HER + 4) < -10.0f) && I(row) != 1) return 0;
    if (I(e + 0xab4) != 0 || I(e + 0xabc) != 0) return 0;
    gc4(0x46eb44, 0x478c80u, W(e + 0x3ec), W(e + 0x3f0), W(e + 0x3f4), P(&at));
    if (anywhere == 0 && (at.depth >= 0 || at.x < 0.0f || at.x > 640.0f)) return 0;
    const uint32_t a[8] = { W(HER), bits((long double)F(HER + 4) + 2.0f), W(HER + 8), bits((long double)F(e + 0x3ec) - F(HER)),
                            bits((long double)F(row + 0x2c) * F(row + 0x24) * 0.5f + F(e + 0x3f0) - ((long double)F(HER + 4) + 1.0f)),
                            bits((long double)F(e + 0x3f4) - F(HER + 8)), P(&how_far), P(hit) };
    gcn(0x46ec3a, 0x42f110u, 8, a);
    *off = (float)((long double)at.x - 320.0f);
    return 1;
}

/* FUN_0046ecc0 */
uint32_t spell_line(void)
{
    static const struct { uint16_t n; uint32_t text; } k_line[] = {
        { 0, 0x52cfa4 }, { 1, 0x52cf80 }, { 2, 0x52cf78 }, { 3, 0x529834 }, { 4, 0x52cf70 }, { 5, 0x52cf68 }, { 6, 0x52ce28 }, { 7, 0x52cf5c },
        { 8, 0x52ce54 }, { 9, 0x52cf50 }, { 10, 0x52ce18 }, { 11, 0x52cf40 }, { 12, 0x52cf30 }, { 13, 0x52cf28 }, { 14, 0x52ce00 }, { 15, 0x52cf20 },
        { 16, 0x52cf14 }, { 17, 0x52cf00 }, { 18, 0x52ce08 }, { 19, 0x52cef4 }, { 20, 0x52cdf4 }, { 21, 0x52cedc }, { 22, 0x52ced4 }, { 23, 0x52cec4 },
        { 24, 0x52cddc }, { 25, 0x52cea0 }, { 26, 0x52ce94 }, { 27, 0x52ce84 }, { 28, 0x52cdb8 }, { 29, 0x52ce78 }, { 30, 0x52cd9c }, { 31, 0x52ce70 },
        { 32, 0x52cd7c }, { 33, 0x52ce64 }, { 34, 0x52cd60 }, { 35, 0x52ce5c }, { 36, 0x529834 }, { 37, 0x52ce54 }, { 38, 0x52ce48 }, { 39, 0x52ce38 },
        { 40, 0x52ce28 }, { 41, 0x52ce18 }, { 42, 0x52ce08 }, { 43, 0x52ce00 }, { 44, 0x52cdf4 }, { 45, 0x52cde8 }, { 46, 0x52cddc }, { 47, 0x52cdd4 },
        { 48, 0x52cdb8 }, { 49, 0x52cd9c }, { 50, 0x52cd7c }, { 51, 0x52cd60 }, { 202, 0x0 }, { 203, 0x0 }, { 204, 0x52d360 }, { 206, 0x52d318 },
        { 207, 0x0 }, { 208, 0x52d2d4 }, { 212, 0x52d298 }, { 214, 0x52d260 }, { 215, 0x52d20c }, { 223, 0x52d1e8 }, { 230, 0x52d0e0 }, { 238, 0x52d0b4 },
        { 239, 0x52d098 }, { 243, 0x52d044 }, { 244, 0x52cfe4 }, { 246, 0x0 }, { 247, 0x52cfac }, { 273, 0x52d1b8 }, { 274, 0x52d15c }, { 275, 0x52d11c }
    };
    const int32_t n = I(0x9b27370u);
    if (n >= 60 && n < 200) return 0x510bdcu + 820u * (uint32_t)(n - 60);   /* an item's own */
    for (uint32_t i = 0; i != sizeof k_line / sizeof *k_line; i++) if (k_line[i].n == n) return k_line[i].text;
    return 0x52cd38u;
}

static float least(uint32_t a, uint32_t b) { const float x = F(a), y = F(b); return y > x ? x : y; }
static float most(uint32_t a, uint32_t b) { const float x = F(a), y = F(b); return y < x ? x : y; }
static int apart(uint32_t a, uint32_t b) { return least(a, a + 8) > most(b, b + 8) || least(a + 4, a + 12) > most(b + 4, b + 12); }
/* FUN_0042fb10 */
int32_t segments_cross(const uint32_t *a, const uint32_t *b)
{
    if (apart(P(a), P(b)) || apart(P(b), P(a))) return 0;
    const uint32_t ab[8] = { a[0], a[1], a[2], a[3], b[0], b[1], b[2], b[3] }, ba[8] = { b[0], b[1], b[2], b[3], a[0], a[1], a[2], a[3] };
    return gcn(0x42fc2e, 0x42fc80u, 8, ab) != 0 && gcn(0x42fc64, 0x42fc80u, 8, ba) != 0;
}
