/* screens.c — src/screens.h. Names: leads. */
#include "screens.h"
#include "com.h"
#include "gate.h"

#define I(a) (*(int32_t *)(uintptr_t)(a))
#define W(a) (*(uint32_t *)(uintptr_t)(a))
#define F(a) (*(float *)(uintptr_t)(a))
#define B(a) (*(uint8_t *)(uintptr_t)(a))
#define P(x) ((uint32_t)(uintptr_t)(x))
#define DEV ((void *)(uintptr_t)W(0x9e6f69cu))       /* IDirect3DDevice8 */
#define SLOT (0x9c3c368u + 17068u * W(0x9b272acu))
#define KEYS W(0x9e6d7fcu)                           /* 0x10 / 0x20 buttons, 0x10000 right, 0x20000 left, 0x40000 up, 0x80000 down */
#define PAGE W(0x9e88784u)
#define CURSOR(p) I(0x9e88730u + 4 * (p))
#define TOP(p) I(0x9e8871cu + 4 * (p))               /* the first row shown */
#define SOUND 0x47b710u

static uint32_t bits(long double v) { float f = (float)v; uint32_t u; __builtin_memcpy(&u, &f, 4); return u; }
static float real(uint32_t u) { float f; __builtin_memcpy(&f, &u, 4); return f; }
static int32_t ftol(long double v) { return (int32_t)(int64_t)v; }
static void texture(uint32_t rec) { void *d = DEV; COM_FN(com_fn3, d, 0xf4)(d, 0, W(rec)); }
static void state(uint32_t s, uint32_t v) { void *d = DEV; COM_FN(com_fn3, d, 0xc8)(d, s, v); }
static void stage(uint32_t t, uint32_t v) { void *d = DEV; COM_FN(com_fn4, d, 0xfc)(d, 0, t, v); }

/* FUN_00459790 */
void fade_over_draw(void)
{
    state(28, 0); stage(16, 2); stage(17, 2);
    if (I(0x9b27430u) == 0) return;
    int32_t a = ftol(256.0f / (long double)(I(0x52a148u) - 2) * I(0x9b27430u));
    texture(0x9e0d828u);
    if (I(0x9b27434u) == -1) a = ftol(255.0f - 256.0f / (long double)(I(0x52a148u) - 2) * (I(0x9b27430u) - 2));   /* back in */
    if (a < 0) a = 0; else if (a >= 255) a = 255;
    state(27, 1); state(24, 0); state(19, 5); state(20, 6); stage(4, 4);
    float from[4] = { 9.0f, 1.0f, 15.0f, 7.0f }, to[4] = { 0.0f, 0.0f, 640.0f, 480.0f };
    if (W(0x9b27438u) != 0) { from[0] = 1.0f; from[2] = 7.0f; }   /* the font texture's other flat square */
    gc4(0x459940, 0x405980u, P(to), P(from), 0x9e0d828u, ((uint32_t)a << 24) | 0xffffffu);
    gc0(0x459948, 0x405e00u);
}
/* FUN_00458320 */
void counter_draw(void)
{
    if (W(0x52764cu) == 0) return;
    char b[256];
    texture(0x9e56908u);
    state(27, 1); state(19, 5); state(20, 6);
    stage(16, 1); stage(17, 1); stage(16, 2); stage(17, 2);
    float from[4] = { 0.0f, 0.0f, 23.0f, 12.0f }, to[4] = { 594.0f, 468.0f, 23.0f, 12.0f };
    gc4(0x458422, 0x405980u, P(to), P(from), 0x9e56908u, ~0u);
    gc3(0x458440, 0x4c238fu, P(b), 0x52a174u, W(0x9e6e01cu));
    int32_t x = 616;
    for (int i = 0; i != 2; i++) {
        if (b[i] == ' ') continue;
        const int32_t u = 18 * ((int8_t)b[i] - '0');
        float f[4] = { (float)(u + 33), 0.0f, (float)(u + 49), 32.0f }, t[4] = { (float)x, 462.0f, 10.0f, 20.0f };
        gc4(0x4584bc, 0x405980u, P(t), P(f), 0x9e56908u, ~0u);
        x += 8;
    }
    gc0(0x4584d9, 0x405e00u);
}
/* FUN_00478690 */
void worldmap_draw(uint32_t scale)
{
    const long double k = real(scale);
    const uint32_t slot = SLOT;
    gc0(0x4786b2, 0x47d2e0u);
    texture(0x9e0de78u);
    float from[4] = { 0.0f, 0.0f, 640.0f, 480.0f }, to[4] = { 0.0f, 0.0f, (float)(k * 640.0f), (float)(k * 480.0f) };
    gc4(0x47872b, 0x405980u, P(to), P(from), 0x9e0de78u, ~0u);
    gc0(0x478733, 0x405e00u);
    if (B(slot + 0x37b8) == 1) {
        texture(0x9e56958u);
        const float side = (float)(k * 128.0f);
        float f[4] = { 0.0f, 0.0f, 128.0f, 128.0f }, t[4] = { (float)(k * 256.0f), (float)(k * 16.0f), side, side };
        gc4(0x4787bb, 0x405980u, P(t), P(f), 0x9e56958u, ~0u);
        gc0(0x4787c3, 0x405e00u);
    }
    texture(0x9e56948u);
    const float w = (float)(k * 180.0f), h = (float)(k * 56.0f);
    for (int32_t i = 0; i != I(0x52d3d0u); i++) {    /* the places' name plates; the chosen one opaque */
        const uint32_t place = W(0x9e887acu + 4 * (uint32_t)i), at = 8 * place;   /* two tables: places 8 bytes apart, the rest 136 */
        const int32_t row = I(0x52d534u + 136 * place);
        float f[4] = { 0.0f, (float)(56 * row), 180.0f, (float)(56 * (row + 1)) };
        float t[4] = { (float)(k * F(0x52d3d4u + at)), (float)(k * F(0x52d3d8u + at)), w, h };
        gc4(0x4788b2, 0x405980u, P(t), P(f), 0x9e56948u, place == W(0x9e88928u) ? ~0u : 0x9bffffffu);
    }
    gc0(0x4788cd, 0x405e00u);
    gc0(0x4788d2, 0x477b60u);
}
static void hand_slide(void)
{
    if (W(0x9e8876cu) != 0 || !(F(0x9e7bf08u) > 0.0f)) return;
    F(0x9e7bf08u) = (float)((long double)F(0x9e7bf08u) - 1.0f);
    F(0x9e6f6f0u) = (float)((long double)F(0x9e6f6fcu) + F(0x9e6f6f0u));
    F(0x9e6f6f4u) = (float)((long double)F(0x9e6f704u) + F(0x9e6f6f4u));
}
static void cursor_step(uint32_t sound, uint32_t hand, int32_t by, int32_t last, int32_t height, float y, float x)
{
    gc1(sound, SOUND, 326);
    const uint32_t p = PAGE;
    const int32_t at = CURSOR(p) + by;
    CURSOR(p) = at;
    if (by < 0 ? at - TOP(p) < 0 : at - TOP(p) > last) TOP(p) += by;
    gc2(hand, 0x468af0u, bits(x), bits((long double)(height * (at - TOP(p))) + y));
}
/* FUN_00468e10 */
void magic_page_tick(void)
{
    const int16_t stones = *(const int16_t *)(uintptr_t)(SLOT + 0x26);    /* the stones she can load */
    PAGE = 2;
    if (KEYS & 0x20) {
        gc1(0x468e4b, SOUND, 317);
        W(0x9e88780u) = 0; W(0x9e88770u) = 0;
    } else {
        const int32_t rows = stones == 4 ? 16 : stones == 3 ? 12 : 8;
        if ((KEYS & 0x40000) && CURSOR(2) > 0) cursor_step(0x468ea2, 0x468ef4, -1, 7, 32, 68.0f, 64.0f);
        if ((KEYS & 0x80000) && CURSOR(PAGE) < rows - 1) cursor_step(0x468f1a, 0x468f6f, 1, 7, 32, 68.0f, 64.0f);
    }
    hand_slide();
}
/* FUN_00468b30 */
void options_page_tick(void)
{
    static const struct { uint32_t at; int32_t most; } option[5] = {
        { 0x9c5a94cu, 9 }, { 0x9c5a948u, 9 }, { 0x9c5a950u, 9 }, { 0x9c5a958u, 2 }, { 0x9c5a954u, 1 } };
    PAGE = 3;
    if (KEYS & 0x30) {
        gc1(0x468b4a, SOUND, 323);
        W(0x9e88780u) = 0; W(0x9e88770u) = 0;
        hand_slide();
        return;
    }
    if (KEYS & 0x20000) {
        const uint32_t row = W(0x9e8873cu), o = row < 4 ? row : 4;
        if (I(option[o].at) > 0) {
            I(option[o].at)--;
            if (o == 0) gc0(0x468b94, 0x47b720u);    /* the music's volume; the others: a sound */
            else gc1(0x468c02, SOUND, o == 2 ? 456 : 326);
        }
    }
    if (KEYS & 0x10000) {
        const uint32_t row = (uint32_t)CURSOR(PAGE), o = row < 4 ? row : 4;
        if (I(option[o].at) < option[o].most) {
            I(option[o].at)++;
            if (o == 0) gc0(0x468c3b, 0x47b720u);
            else gc1(0x468cad, SOUND, o == 2 ? 456 : 326);
        }
    }
    if ((KEYS & 0x40000) && CURSOR(PAGE) > 0) cursor_step(0x468cd4, 0x468d29, -1, 6, 40, 96.0f, 48.0f);
    if ((KEYS & 0x80000) && CURSOR(PAGE) < 4) cursor_step(0x468d4e, 0x468da4, 1, 6, 40, 96.0f, 48.0f);
    hand_slide();
}
static void hand_to(uint32_t site, float x, long double y) { gc2(site, 0x468af0u, bits(x), bits(y)); }
static int listed(int32_t item)                      /* kinds 0, 1, 20, 30 are not in the list */
{
    const uint32_t kind = W(0x9e8bc7cu + 596u * (uint32_t)item);
    return kind != 0 && kind != 1 && kind != 20 && kind != 30;
}
/* the bag in order of item number; what she wears keeps pointing at its item */
static void bag_sort(uint32_t slot)
{
#define BAG(i) (*(int8_t *)(uintptr_t)(slot + 0x2c + (uint32_t)(i)))
#define COUNT I(slot + 0x362c)
#define WORN(k) I(slot + 0x3634 + 4 * (k))           /* item */
#define WORN_ROW(k) I(slot + 0x3648 + 4 * (k))       /* its row in the list */
#define WORN_AT(k) I(slot + 0x365c + 4 * (k))        /* its place in the bag */
    if (COUNT <= 0) return;
    for (int32_t i = 0; i != COUNT - 1; i++) {
        if (BAG(i) == -1 || i == COUNT) continue;
        int32_t j = i;
        do {
            if (BAG(j) == -1 || BAG(j) >= BAG(i)) continue;
            for (uint32_t k = 0; k != 5; k++) if (WORN_AT(k) == i) WORN_AT(k) = j;
            const int8_t t = BAG(j);
            BAG(j) = BAG(i); BAG(i) = t;
        } while (++j != COUNT);
    }
    for (uint32_t k = 0; k != 5; k++) WORN_ROW(k) = -1;
    int32_t row = 0;
    for (int32_t i = 0; i != COUNT; i++) {
        for (uint32_t k = 0; k != 5; k++) {
            if (WORN_ROW(k) != -1 || WORN(k) != BAG(i)) continue;
            WORN_ROW(k) = row; WORN_AT(k) = i;
            break;
        }
        if (listed(BAG(i))) row++;
    }
    int32_t n = 1;
    W(0x9e7bf18u) = ~0u; I(0x9e88768u) = n;
    for (int32_t i = 0; i != COUNT; i++) {
        if (!listed(BAG(i))) continue;
        I(0x9e7bf18u + 4 * (uint32_t)n) = BAG(i); I(0x9e6f708u + 4 * (uint32_t)n) = i;
        I(0x9e88768u) = ++n;
    }
}
/* FUN_00468fd0 */
void item_page_tick(void)
{
#define IN_GRID W(0x9e88788u)                        /* the three columns on the right have the hand */
#define COL I(0x9e8878cu)
#define ROW I(0x9e88790u)
#define SCROLL I(0x9e88794u)
    const uint32_t slot = SLOT;
    PAGE = 1;
    if (IN_GRID == 1) {
        const int32_t c = COL, r = ROW, t = SCROLL;
        if (KEYS & 0x20) {
            gc1(0x46901b, SOUND, 317);
            W(0x9e88780u) = 0; W(0x9e88770u) = 0;
        } else {
            if (KEYS & 0x40000) { if (r > 0) ROW = r - 1; else if (t > 0) SCROLL = t - 1; }
            else if (KEYS & 0x80000) { if (r < 2) ROW = r + 1; else if (t < 13) SCROLL = t + 1; }
            else if (KEYS & 0x20000) {
                if (c == 0) {
                    IN_GRID = 0;
                    gc1(0x4690b8, SOUND, 326);
                    hand_to(0x4690ef, 48.0f, (long double)(40 * (CURSOR(PAGE) - TOP(PAGE))) + 60.0f);
                } else COL = (c + 2) % 3;
            } else if ((KEYS & 0x10000) && c < 2) COL = c + 1;
            if (c != COL || r != ROW || t != SCROLL) {
                hand_to(0x469178, (float)((long double)(106 * COL) + 320.0f), (long double)(96 * ROW) + 80.0f);
                gc1(0x469182, SOUND, 326);
            }
        }
    } else if (KEYS & 1) {
        IN_GRID = 1;
        hand_to(0x4691d9, (float)((long double)(106 * COL) + 320.0f), (long double)(96 * ROW) + 80.0f);
        gc1(0x4691e3, SOUND, 326);
    } else if (KEYS & 0x20) {
        gc1(0x4691f9, SOUND, 317);
        W(0x9e88780u) = 0; W(0x9e88770u) = 0;
    } else if (KEYS & 0x10) {
        gc1(0x46921f, SOUND, 323);
        bag_sort(slot);
        gc1(0x4693af, 0x478ee0u, 1);
    } else {
        const int32_t rows = I(0x9e88dd8u);
        if ((KEYS & 0x40000) && CURSOR(1) > 0) cursor_step(0x4693d9, 0x469430, -1, 6, 40, 60.0f, 48.0f);
        if ((KEYS & 0x80000) && CURSOR(PAGE) < rows - 1) cursor_step(0x469455, 0x4694ad, 1, 6, 40, 60.0f, 48.0f);
    }
    hand_slide();
}
/* FUN_004616f0 */
void screen_release(void)
{
    static const uint32_t site[13] = { 0x4616fd, 0x461704, 0x46170b, 0x461712, 0x461719, 0x461720, 0x461727, 0x46172e, 0x461735, 0x46173c, 0x461743, 0x46174a, 0x461751 };
    static const uint32_t held[6] = { 0x9e6e028u, 0x9e6e02cu, 0x9e6e030u, 0x9e6e010u, 0x9e6e014u, 0x9e6e018u };
    gc0(0x4616f1, 0x405ee0u);
    gc0(0x4616f6, 0x461640u);
    for (uint32_t i = 0; i != 13; i++) gc1(site[i], 0x45e2a0u, i + 1);   /* the texture groups */
    for (int i = 0; i != 6; i++) if (W(held[i]) != 0) { com_release((void *)(uintptr_t)W(held[i])); W(held[i]) = 0; }
}
