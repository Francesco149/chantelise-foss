/* mapload.c — src/mapload.h */
#include "mapload.h"
#include "ground.h"
#include "gate.h"
#include "sysapi.h"
#include "crt.h"
#include "retail_data.h"
#include <string.h>

#define W(a) (*(uint32_t *)(uintptr_t)(a))
#define B(a) (*(uint8_t *)(uintptr_t)(a))
#define P(x) ((uint32_t)(uintptr_t)(x))
RETAIL_STATIC(0x9b272dc, const int32_t, s_map_cur, );
RETAIL_STATIC(0x9b272ac, const int32_t, s_slot, );
RETAIL_STATIC(0x9b272b8, const int32_t, s_dungeon, );
RETAIL_STATIC(0x9b272bc, const int32_t, s_floor, );
RETAIL_STATIC(0x9e6f65c, uint32_t, s_wnd, );
#define MAP_KIND W(0x9c5b01cu + 6968u * (uint32_t)s_map_cur)
#define SLOT (0x9c3c368u + 17068u * (uint32_t)s_slot)

/* FUN_0042e040 */
void meshes_reset(void) { for (uint32_t a = 0x9a6fb7cu; a != 0x9aa1b7cu; a += 20) W(a) = 0; W(0x9aa1b70u) = 0; }

/* FUN_0042df80 */
void chars_used(int32_t *used)
{
    for (uint32_t i = 0; i != 100; i++) {            /* the map's 100 placements, 40 bytes each */
        uint32_t p = 0x4dff50u + 40 * (i + 100 * (uint32_t)s_map_cur);
        if (W(p) == ~0u) return;
        uint32_t k = 0x5249f8u + 100 * W(p + 16);
        if (W(k) == 0) used[W(k + 4)] = 1;
    }
}

/* FUN_004604f0 */
void floor_mask(const char *path)
{
    uint32_t f = gc2(0x460501, 0x4c2341u, P(path), 0x4deff8u), size, b;
    if (f != 0) {
        size = gc1(0x460510, 0x42fd40u, f);
        b = gc1(0x460518, 0x4c22adu, size);
        gc4(0x460528, 0x4c21c5u, b, 1, size, f);
        gc1(0x46052e, 0x4c216fu, f);
    } else {
        b = gc1(0x46053d, 0x4c22adu, 0x180070);
        size = gc2(0x460548, 0x430070u, P(path), b);
    }
    if (size == 0) { g_sys.MessageBoxA(s_wnd, path, (const char *)(uintptr_t)0x52afacu, 0); return; }
    uint32_t w = B(b + 18) | (uint32_t)B(b + 19) << 8 | (uint32_t)B(b + 20) << 16 | (uint32_t)B(b + 21) << 24;
    uint32_t h = B(b + 22) | (uint32_t)B(b + 23) << 8 | ((uint32_t)B(b + 25) << 6 | B(b + 24)) << 18;   /* the high half is shifted 2 too far (quirk) */
    uint8_t *to = (uint8_t *)(uintptr_t)0x9e0f1a8u;
    memset(to, 0, 0x40000);
    uint32_t row = b + 56 + (3 * h - 3) * w;         /* the picture is stored bottom row first; rows are not padded */
    for (; h != 0; h--, row -= 3 * w, to += 512)
        for (uint32_t x = 0, at = row; x != w; x++, at += 3) {
            uint32_t r = B(at), g = B(at - 1), bl = B(at - 2);
            if (r == 0 && g == 255 && bl == 0) to[x] = 1;
            else if (r == 0 && g == 0 && bl == 255) to[x] = 2;
            else if (r == 255 && g == 0 && bl == 0) to[x] = 3;
        }
    gc1(0x460671, 0x4c2140u, b);
}

/* FUN_004465a0 */
int32_t object_place(const uint32_t *at, const uint32_t *size, uint32_t yaw, int32_t kind)
{
    static const uint8_t floats[] = { 5, 6, 9, 10, 18, 19, 11, 12, 13, 15, 16, 17, 20, 21 };   /* these stay at their own height */
    int32_t n = 0;
    uint32_t o = 0x9ce3728u;
    for (; W(o + 0x88) != ~0u; o += 668) if (++n == 100) return 0;
    W(o + 0x88) = (uint32_t)kind;
    W(o + 0x260) = W(0x527110u + 36 * (uint32_t)kind);
    for (uint32_t i = 0; i != 3; i++) W(o + 4 * i) = at[i];
    W(o + 0x8c) = 0; W(o + 0x78) = 0; W(o + 0x34) = 0;
    const float *p = (const float *)(uintptr_t)o;
    ground_at(p[0], p[1], p[2], (ground_hit *)(uintptr_t)(o + 0x28));
    if (memchr(floats, kind & 255, sizeof floats) == 0 || (uint32_t)kind > 255) W(o + 4) = W(o + 0x34);
    for (uint32_t i = 0; i != 3; i++) { W(o + 0xc + 4 * i) = W(o + 4 * i); W(o + 0x7c + 4 * i) = size[i]; }
    W(o + 0x6c) = yaw; W(o + 0x70) = 0; W(o + 0x74) = 0;
    uint32_t state = 0, count = 0;
    if (kind == 7 && B(SLOT + 0x36d4u + (uint32_t)s_map_cur) != 0) { state = 2; count = 1496; }   /* opened before, in this save */
    W(o + 0x264) = state; W(o + 0x268) = count;
    for (uint32_t i = 0; i != 100; i++) W(o + 0xd0 + 4 * i) = count;
    for (uint32_t i = 0; i != 10; i++) W(o + 0x26c + 4 * i) = ~0u;
    return n;
}

/* ---- the files a map kind adds ---- */
typedef struct need { uint8_t kind, when; uint32_t site, rec, path; } need;   /* rec >= 0x9e69d30: an actor's model, else a mesh */
enum { ALWAYS, PLAIN, DEEP, W0, W1, W2 };            /* DEEP: the dungeon but for floors 9 and 29; W0..2: the wyvern's three looks */
static const need s_needs[] = {
    { 0, ALWAYS, 0x460d0f, 0x9c5ac9c, 0x52b42c }, { 0, ALWAYS, 0x460d20, 0x9c5acc0, 0x52b414 },
    { 3, ALWAYS, 0x460e72, 0x9c5ace4, 0x52b278 }, { 3, ALWAYS, 0x460e83, 0x9c5ad08, 0x52b24c },
    { 13, ALWAYS, 0x460e72, 0x9c5ace4, 0x52b278 }, { 13, ALWAYS, 0x460e83, 0x9c5ad08, 0x52b24c },
    { 8, DEEP, 0x460b26, 0x9e69d30, 0x52b630 }, { 8, DEEP, 0x460b38, 0x9e6a020, 0x52b614 }, { 8, DEEP, 0x460b4a, 0x9e6a310, 0x52b5f8 },
    { 8, DEEP, 0x460b5b, 0x9e56bf8, 0x52b5d4 }, { 8, DEEP, 0x460b6c, 0x9e56c1c, 0x52b5d4 },
    { 8, PLAIN, 0x460b86, 0x9e69d30, 0x52b5b8 }, { 8, PLAIN, 0x460b98, 0x9e6a020, 0x52b59c }, { 8, PLAIN, 0x460baa, 0x9e6a310, 0x52b580 },
    { 8, PLAIN, 0x460bbb, 0x9e56bf8, 0x52b560 }, { 8, PLAIN, 0x460bcc, 0x9e56c1c, 0x52b560 },
    { 9, ALWAYS, 0x460f73, 0x9e6a600, 0x52b540 },
    { 10, ALWAYS, 0x460f73, 0x9e6b1c0, 0x52b524 }, { 26, ALWAYS, 0x460f73, 0x9e6b1c0, 0x52b524 }, { 43, ALWAYS, 0x460f73, 0x9e6b1c0, 0x52b524 },
    { 15, DEEP, 0x460f73, 0x9e6b4b0, 0x52b494 }, { 15, PLAIN, 0x460f73, 0x9e6b4b0, 0x52b480 },
    { 19, ALWAYS, 0x460d39, 0x9c5ad2c, 0x52b3f4 }, { 22, ALWAYS, 0x460d52, 0x9c5ad98, 0x52b3d4 },
    { 23, DEEP, 0x460f73, 0x9e6b7a0, 0x52b464 }, { 23, PLAIN, 0x460f73, 0x9e6b7a0, 0x52b448 },
    { 28, ALWAYS, 0x460d6b, 0x9c5ad50, 0x52b3b8 }, { 28, ALWAYS, 0x460d7c, 0x9c5ad74, 0x52b39c }, { 29, ALWAYS, 0x460f01, 0x9c5ade0, 0x52b19c },
    { 31, W0, 0x460e3d, 0x9e6ba90, 0x52b2d8 }, { 31, W0, 0x460e4f, 0x9e6bd80, 0x52b2bc }, { 31, W0, 0x460f73, 0x9e6c070, 0x52b2a0 },
    { 31, W1, 0x460e07, 0x9e6ba90, 0x52b32c }, { 31, W1, 0x460e19, 0x9e6bd80, 0x52b310 }, { 31, W1, 0x460f73, 0x9e6c070, 0x52b2f4 },
    { 31, W2, 0x460dd1, 0x9e6ba90, 0x52b380 }, { 31, W2, 0x460de3, 0x9e6bd80, 0x52b364 }, { 31, W2, 0x460f73, 0x9e6c070, 0x52b348 },
    { 35, ALWAYS, 0x460e9c, 0x9c5ad98, 0x52b22c },
    { 36, ALWAYS, 0x460eb5, 0x9c5ace4, 0x52b210 }, { 36, ALWAYS, 0x460ec6, 0x9c5ad08, 0x52b1f4 },
    { 36, ALWAYS, 0x460ed7, 0x9c5ad2c, 0x52b1d8 }, { 36, ALWAYS, 0x460ee8, 0x9c5ad50, 0x52b1b8 },
    { 38, ALWAYS, 0x460f17, 0x9c5adbc, 0x52b17c }, { 38, ALWAYS, 0x460f28, 0x9c5ade0, 0x52b160 },
    { 38, ALWAYS, 0x460f3d, 0x9e6c360, 0x52b148 }, { 38, ALWAYS, 0x460f4f, 0x9e6c650, 0x52b130 },
    { 38, ALWAYS, 0x460f61, 0x9e6c940, 0x52b118 }, { 38, ALWAYS, 0x460f73, 0x9e6cc30, 0x52b100 },
    { 39, ALWAYS, 0x460f3d, 0x9e6c360, 0x52b148 }, { 39, ALWAYS, 0x460f4f, 0x9e6c650, 0x52b130 },
    { 39, ALWAYS, 0x460f61, 0x9e6c940, 0x52b118 }, { 39, ALWAYS, 0x460f73, 0x9e6cc30, 0x52b100 },
};
static const uint32_t s_lat[5] = { 0x52b50c, 0x52b4f4, 0x52b4dc, 0x52b4c4, 0x52b4ac };
static const struct { uint8_t kind; uint32_t path; } s_titles[] = {
    { 2, 0x52b0b4 }, { 8, 0x52b054 }, { 10, 0x52b0a0 }, { 15, 0x52b040 }, { 18, 0x52b08c }, { 23, 0x52b02c },
    { 26, 0x52b078 }, { 31, 0x52b018 }, { 34, 0x52b064 }, { 37, 0x52b004 }, { 38, 0x52afec }, { 39, 0x52afec }, { 47, 0x52afdc },
};
static void picture(uint32_t site, uint32_t mode, uint32_t to, uint32_t path, uint32_t w, uint32_t h) { gc5(site, 0x45e2e0u, mode, to, path, w, h); }

/* FUN_00460750 */
void map_load(void)
{
    const uint32_t map = 0x9c5af18u + 6968u * (uint32_t)s_map_cur, slot = SLOT, skin = W(map + 0x1ae0) != 0;
    char *name = g_gate.buf(0x460750u), *name2 = name + 0x100;   /* retail's two 256-byte buffers; the first doubles as the list of characters */
    W(0x9c5af10u) = map;
    picture(0x4607c6, 11, 0x9e567c8u, map + 0x1714, 512, 512);
    gc0(0x4607ce, 0x42e040u);
    if (W(map + 0x1a2c) != 0) {
        uint32_t k = 0;
        do {
            gc3(0x4607f4, 0x45efa0u, 0x9c5a960u + 36 * k, map + 0x314 + 256 * k, k);   /* (the third argument is not read) */
            gc2(0x4607fb, 0x45e6d0u, map + 0x314 + 256 * k, k);
        } while (++k != W(map + 0x1a2c));
    }
    if (W(map + 0x108) != 0 && W(0x9b277c0u) == 0) gc3(0x460841, 0x45efa0u, 0x9c5ac0cu, map + 4, ~0u);
    if (W(map + 0x30c) != 0) {
        gc2(0x46085c, 0x460000u, map + 0x10c, 0);
        if (W(map + 0x30c) == 2) {
            uint32_t first = W(0x9c5af04u);
            gc2(0x460882, 0x460000u, map + 0x20c, 1);
            W(0x9c5af08u) = W(0x9c5af04u); W(0x9c5af04u) = first;
        }
    } else {
        float len = *(const float *)(uintptr_t)(map + 0x1a34);
        W(0x9c5af04u) = (uint32_t)(int32_t)(int64_t)len * (!(len >= 500.0f) ? 200u : !(len >= 5000.0f) ? 100u : 10u);
    }
    gc1(0x46090a, 0x4604f0u, map + 0x1814);
    /* the sisters' pictures, when their costumes changed */
    int elma = W(0x9b2734cu) != B(slot + 0x37af), chante = W(0x9b27350u) != B(slot + 0x37ae);
    W(0x9b2734cu) = B(slot + 0x37af); W(0x9b27350u) = B(slot + 0x37ae);
    for (uint32_t i = 0; i != 3; i++) {
        if (!(i == 0 ? elma : chante)) continue;
        uint32_t to = 0x9e0d1b8u + 16 * i, size = 0x9b27820u + 20568 * i;
        gc1(i == 0 ? 0x460975 : 0x46099c, 0x45e260u, W(to));
        gc3(0x4609c8, 0x4c238fu, P(name), 0x52abc4u, W(i == 0 ? 0x9b2734cu : 0x9b27350u) != 0 ? i + 41 : i);
        picture(0x460a01, 1, to, P(name), W(size), W(size + 4));
        gc4(0x460a1e, 0x4c238fu, P(name), 0x52abbcu, W(size), W(size + 4));
    }
    memset(name, 0, 220);
    gc1(0x460a42, 0x42df80u, P(name));
    for (uint32_t k = 3; k != 55; k++) {
        uint32_t size = 0x9b27820u + 20568 * k;
        if (((const uint32_t *)(const void *)name)[k] == 0) continue;
        gc3(0x460a78, 0x4c238fu, P(name2), 0x52abc4u, k);
        picture(0x460a8f, 11, 0x9e0d1b8u + 16 * k, P(name2), W(size), W(size + 4));
        gc4(0x460aa8, 0x4c238fu, P(name2), 0x52abbcu, W(size), W(size + 4));
    }
    const uint32_t kind = MAP_KIND;
    const int deep = s_dungeon != 0 && s_floor != 9 && s_floor != 29;
    uint32_t look = 0;
    if (kind == 31) { look = deep ? (s_floor != 39) + 1u : 0; W(0x9e6d7f0u) = look; }
    for (unsigned i = 0; i != sizeof s_needs / sizeof *s_needs; i++) {
        const need *q = &s_needs[i];
        if (q->kind != kind || (q->when == PLAIN && deep) || (q->when == DEEP && !deep) || (q->when >= W0 && q->when - W0 != (int)look)) continue;
        if (q->rec >= 0x9e69d30u) gct3(q->site, 0x404330u, q->rec, q->path, 0, skin);
        else gc3(q->site, 0x45efa0u, q->rec, q->path, ~0u);
    }
    if (kind == 47) {
        uint32_t n = 0;
        if (s_dungeon != 0) { n = (uint32_t)crt_rand() % 3u + 1; if (s_floor == 49) n = 4; }
        gct3(0x460f73, 0x404330u, 0x9e6aed0u, s_lat[n], 0, skin);
    }
    uint32_t title = 0x52afc8;
    for (unsigned i = 0; i != sizeof s_titles / sizeof *s_titles; i++) if (s_titles[i].kind == MAP_KIND) title = s_titles[i].path;
    if (s_dungeon != 0) title = 0x52b0c8;
    if (W(0x9b2741cu) == 2) title = 0x52b0dc;
    if (W(0x9b2741cu) == 1) title = 0x52b0f0;
    picture(0x4610f6, 11, 0x9e4f1a8u, title, 1024, 128);
}
