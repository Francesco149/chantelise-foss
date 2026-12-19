/* pausepages.c — src/pausepages.h. Names: leads. */
#include "pausepages.h"
#include "com.h"
#include "gate.h"
#include "x87.h"

#define I(a) (*(int32_t *)(uintptr_t)(a))
#define W(a) (*(uint32_t *)(uintptr_t)(a))
#define F(a) (*(float *)(uintptr_t)(a))
#define B(a) (*(uint8_t *)(uintptr_t)(a))
#define P(x) ((uint32_t)(uintptr_t)(x))
#define DEV ((void *)(uintptr_t)W(0x9e6f69cu))       /* IDirect3DDevice8 */
#define SLOT (0x9c3c368u + 17068u * W(0x9b272acu))
#define TOP_ROW W(0x9e8871cu + 4 * W(0x9e88784u))    /* of the open page */
#define SCROLL I(0x9e88794u)
#define ONE 0x3f800000u

static uint32_t bits(long double v) { float f = (float)v; uint32_t u; __builtin_memcpy(&u, &f, 4); return u; }
static void texture(uint32_t rec) { void *d = DEV; COM_FN(com_fn3, d, 0xf4)(d, 0, W(rec)); }
static void text(uint32_t site, float x, long double y, uint32_t s)
{
    const uint32_t a[5] = { bits(x), bits(y), s, ~0u, ONE };
    g_gate.callf(site, 0x466d00u, 5, a);             /* the width in st0: dropped */
}
/* a page comes in from the left, 64 a tick */
static float slide(void)
{
    const float x = (float)((long double)I(0x9e8877cu) * 64.0f - 640.0f);
    return x > 0.0f ? 0.0f : x;
}
static void hand(uint32_t add, uint32_t flush, float x)
{
    texture(0x9e56718u);
    long double s = x87_fsin((long double)I(0x9e88774u) * 0.1f) * 8.0f;
    if (s < 0.0f) s = -s;
    float from[4] = { 352.0f, 192.0f, 392.0f, 232.0f };
    float to[4] = { (float)((long double)F(0x9e6f6f0u) + x - 30.0f - s), (float)((long double)F(0x9e6f6f4u) - 8.0f), 40.0f, 40.0f };
    gc4(add, 0x405980u, P(to), P(from), 0x9e56718u, ~0u);
    gc0(flush, 0x405e00u);
}

/* FUN_0046a9b0 */
void magic_page_draw(void)
{
    const float x = slide();
    gc4(0x46a9ff, 0x46b690u, bits((long double)x + 200.0f), bits(190.0f), bits(300.0f), bits(240.0f));
    texture(0x9e56748u);
    for (uint32_t r = 0; r != 8; r++)                /* up to four stones a spell */
        for (uint32_t c = 0; c != 4; c++) {
            const int32_t n = I(0x52c27cu + 4 * (4 * (TOP_ROW + r) + c));
            if (n == -1) continue;
            float from[4] = { 0.0f, (float)((long double)n * 64.0f), 64.0f, (float)(((long double)n + 1.0f) * 64.0f) };
            float to[4] = { (float)((long double)(int32_t)(28 * c) + x + 64.0f), (float)(int32_t)(64 + 32 * r), 32.0f, 32.0f };
            gc4(0x46aabd, 0x405980u, P(to), P(from), 0x9e56748u, ~0u);
        }
    gc0(0x46aaea, 0x405e00u);
    const float names = (float)((long double)x + 176.0f);
    for (uint32_t i = 0; i != 8; i++) text(0x46ab36, names, (long double)(int32_t)(32 * i) + 68.0f, W(0x52c37cu + 4 * (TOP_ROW + i)));
    hand(0x46abf7, 0x46abfc, x);
}
/* FUN_0046ac10 */
void options_page_draw(void)
{
    const float x = slide();
    char b[256];
    gc4(0x46ac60, 0x46b690u, bits((long double)x + 200.0f), bits(190.0f), bits(350.0f), bits(240.0f));
    const float names = (float)((long double)x + 56.0f);
    for (uint32_t i = 0; i != 5; i++) text(0x46aca0, names, (long double)(int32_t)(40 * i) + 96.0f, W(0x52c3bcu + 4 * i));
    const float at = (float)((long double)x + 304.0f);
    gc3(0x46acd1, 0x4c238fu, P(b), 0x4df5c4u, W(0x9c5a94cu)); text(0x46acfa, at, 96.0f, P(b));
    gc3(0x46ad12, 0x4c238fu, P(b), 0x4df5c4u, W(0x9c5a948u)); text(0x46ad29, at, 136.0f, P(b));
    gc3(0x46ad44, 0x4c238fu, P(b), 0x4df5c4u, W(0x9c5a950u)); text(0x46ad5b, at, 176.0f, P(b));
    gc3(0x46ad7a, 0x4c238fu, P(b), 0x4df5c8u, W(0x52c3d0u + 4 * W(0x9c5a958u))); text(0x46ad91, at, 216.0f, P(b));
    gc3(0x46adb3, 0x4c238fu, P(b), 0x4df5c8u, W(0x52c3dcu + 4 * W(0x9c5a954u))); text(0x46adca, at, 256.0f, P(b));
    hand(0x46ae79, 0x46ae7e, x);
}
/* FUN_0046ae90 */
void fish_page_draw(void)
{
#define FISH 0x5109a8u                               /* 820 bytes an item: +0x28 how far off the middle, +0x2c its turn in degrees */
    const uint32_t slot = SLOT;
    char b[256];
    texture(0x9e56718u);
    const float x = slide();
    for (int32_t r = 0; r != 3; r++)                 /* the last row has one place */
        for (int32_t c = 0; c != 3; c++) {
            if (r + SCROLL == 15 && c != 0) continue;
            float from[4] = { 640.0f, 320.0f, 746.0f, 426.0f };
            float to[4] = { (float)((long double)(106 * c) + x + 316.0f), (float)(32 + 96 * r), 106.0f, 106.0f };
            gc4(0x46af7b, 0x405980u, P(to), P(from), 0x9e56718u, ~0u);
        }
    gc0(0x46afaa, 0x405e00u);
    for (int32_t r = 0; r != 3; r++)
        for (int32_t c = 0; c != 3; c++) {
            const int32_t row = r + SCROLL, y = 96 * r;
            const uint32_t n = W(0x52c1bcu + 4 * (uint32_t)(3 * row + c)), rec = 0x9e56d70u + 16 * n, f = FISH + 820 * n;
            if ((row == 15 && c != 0) || (B(slot + 0x379d) == 0 && W(slot + 0x3cc8 + 4 * n) == 0)) continue;   /* never caught */
            const float cx = (float)(106 * c);
            texture(rec);
            if (I(f + 0x2c) == 0) {
                float from[4] = { 0.0f, 0.0f, 128.0f, 128.0f };
                float to[4] = { (float)((long double)I(f + 0x28) + cx + x + 329.0f), (float)(y + 45), 80.0f, 80.0f };
                gc4(0x46b0a0, 0x405980u, P(to), P(from), rec, ~0u);
                gc0(0x46b0a8, 0x405e00u);
            } else {
                const long double turn = (long double)I(f + 0x2c) * 0.017453292f;
                const uint32_t uv[4] = { 0, 0, ONE, ONE };
                const float at[4] = { (float)(x87_fcos(turn) * I(f + 0x28) + cx + x + 369.0f), (float)((long double)y - x87_fsin(turn) * I(f + 0x28) + 85.0f), 40.0f, (float)turn };
                gc3(0x46b132, 0x407160u, P(at), P(uv), ~0u);
            }
            const uint32_t mid = bits((long double)cx + x + 369.0f);
            const float fy = (float)y;
            gc3(0x46b159, 0x4c238fu, P(b), 0x52ca88u, (uint32_t)(3 * row + c + 1));   /* "NO.%2d" */
            gc5(0x46b19a, 0x467550u, mid, bits((long double)fy + 45.0f), P(b), ~0u, 0x3f09d89eu);
            gc3(0x46b1b5, 0x4c238fu, P(b), 0x4df5c0u, W(slot + 0x3e58 + 4 * n));
            gc5(0x46b1d8, 0x467550u, mid, bits((long double)fy + 109.0f), P(b), ~0u, 0x3f09d89eu);
        }
    gc0(0x46b21b, 0x405e00u);
}

static int32_t ftol(long double v) { return (int32_t)(int64_t)v; }
static uint32_t grey(uint32_t a, uint32_t g) { return (((a << 8 | g) << 8) | g) << 8 | g; }
static void stage(uint32_t t, uint32_t v) { void *d = DEV; COM_FN(com_fn4, d, 0xfc)(d, 0, t, v); }
static void line(uint32_t site, long double x, long double y, uint32_t s, uint32_t colour)
{
    const uint32_t a[5] = { bits(x), bits(y), s, colour, ONE };
    g_gate.callf(site, 0x466d00u, 5, a);
}
static void sheet(uint32_t site, long double x, float y, float w, float h, float u, float v, uint32_t colour)
{
    float from[4] = { u, v, u + w, v + h }, to[4] = { (float)x, y, w, h };
    gc4(site, 0x405980u, P(to), P(from), 0x9e56718u, colour);
}
/* an item's picture, 8 a row, 32 px each */
static void icon(uint32_t site, int32_t item, long double x, int32_t y, uint32_t colour)
{
    const long double u = (long double)(item % 8) * 32.0f;
    const float v = (float)((long double)(item / 8) * 32.0f);
    float from[4] = { (float)u, v, (float)(u + 32.0f), (float)((long double)v + 32.0f) }, to[4] = { (float)x, (float)y, 32.0f, 32.0f };
    gc4(site, 0x405980u, P(to), P(from), 0x9e567d8u, colour);
}
/* the bar behind the chosen row; it flashes after a press: 0x9e8876c counts up to 0 (the list) or down to 0 (what she wears) */
static void bar(uint32_t site, long double x, int32_t y, float flash, int on)
{
    const int32_t t = I(0x9e8876cu);
    const uint32_t g = on ? (uint32_t)ftol(x87_fsin((long double)t * 0.3926991f) * flash) : 0;
    float from[4] = { 0.0f, 480.0f, 340.0f, 512.0f }, to[4] = { (float)x, (float)y, 256.0f, 32.0f };
    gc4(site, 0x405980u, P(to), P(from), 0x9e56718u, (((g | 0xffffff00u) << 8 | g) << 8) | g);
}
#define PAGE I(0x9e88784u)                           /* 0: the hand is on what she wears, 1: in the list */
#define SLOT_ROW I(0x9e88730u)
#define SLOT_TOP I(0x9e8871cu)
#define LIST_ROW I(0x9e88734u)
#define LIST_TOP I(0x9e88720u)
#define NAME(item) (0x9e8bc84u + 596u * (uint32_t)(item))
#define CHOSEN_ROW 0xffffff2du
#define DIM 0xffc0c0c0u
#define RED 0xffff3737u

/* FUN_0046b230 */
void item_page_draw(void)
{
    const int32_t alpha = 16 * I(0x9e88774u) > 255 ? 255 : 16 * I(0x9e88774u);
    const float x = slide();
    char b[256];
    texture(0x9e56718u);
    sheet(0x46b2f0, (long double)x + 27.0f, 36.0f, 288.0f, 320.0f, 640.0f, 0.0f, (uint32_t)alpha << 24 | 0xffffffu);
    gc0(0x46b2f8, 0x405e00u);
    const int32_t count = I(0x9e88dd8u);
    stage(1, 7);
    texture(0x9e56718u);
    bar(0x46b3d7, (long double)x + 40.0f, 40 * (LIST_ROW - LIST_TOP) + 60, -127.0f, I(0x9e8876cu) < 0);
    gc0(0x46b3df, 0x405e00u);
    stage(1, 4);
    for (int32_t i = 0; i != 7; i++) {
        if (i >= count) continue;
        const uint32_t colour = i == LIST_ROW - LIST_TOP ? CHOSEN_ROW : ~0u, r = 8 * (uint32_t)(LIST_TOP + i);
        const int32_t item = I(0x9e889d8u + r), n = I(0x9e889dcu + r);
        uint32_t s = P(b);
        if (item == -1) s = 0x52ca98u;               /* "Arrange Items" */
        else if (n == 1) gc3(0x46b465, 0x4c238fu, P(b), 0x4df5c8u, NAME(item));
        else gc4(0x46b48b, 0x4c238fu, P(b), 0x52ca90u, NAME(item), (uint32_t)n);
        line(0x46b4ba, (long double)x + 88.0f, (long double)(40 * i) + 60.0f, s, colour);
    }
    texture(0x9e567d8u);
    for (int32_t i = 0; i != 7; i++) {
        if (i >= count) continue;
        const int32_t item = I(0x9e889d8u + 8 * (uint32_t)(LIST_TOP + i));
        if (item != -1) icon(0x46b5ab, item, (long double)x + 48.0f, 60 + 40 * i, ~0u);
    }
    gc0(0x46b5c7, 0x405e00u);
    hand(0x46b672, 0x46b677, x);
}

/* FUN_00469da0 */
void equip_page_draw(void)
{
#define WORN(k) I(slot + 0x3634 + 4 * (uint32_t)(k))
#define WORN_ROW(k) I(slot + 0x3648 + 4 * (uint32_t)(k))
#define LISTED(r) I(0x9e7bf18u + 4 * (uint32_t)(r))
#define KIND(item) I(0x9e8bc7cu + 596u * (uint32_t)(item))
    static const uint32_t label[4] = { 0x52ca5cu, 0x52ca54u, 0x52ca4cu, 0x52ca40u };
    const uint32_t slot = SLOT;
    const uint32_t alpha = 16 * I(0x9e88774u) > 255 ? 255u : 16 * W(0x9e88774u);
    const float x = slide();
    char b[256];
    texture(0x9e56718u);
    sheet(0x469e87, (long double)x + 324.0f, 252.0f, 320.0f, 72.0f, 320.0f, 256.0f, alpha << 24 | 0xffffffu);
    gc0(0x469e8c, 0x405e00u);
    sheet(0x469f00, x, 0.0f, 320.0f, 344.0f, 0.0f, 0.0f, grey(alpha, PAGE != 1 ? 0xc0 : 0xff));   /* the side without the hand is darker */
    gc0(0x469f05, 0x405e00u);
    sheet(0x469f7c, (long double)x + 320.0f, 76.0f, 320.0f, 192.0f, 320.0f, 0.0f, grey(alpha, PAGE != 0 ? 0xc0 : 0xff));
    gc0(0x469f84, 0x405e00u);
    const int32_t count = I(0x9e88768u);
    stage(1, 7);
    texture(0x9e56718u);
    if (PAGE == 1) bar(0x46a073, (long double)x + 40.0f, 40 * (LIST_ROW - LIST_TOP) + 60, -127.0f, I(0x9e8876cu) < 0);
    bar(0x46a125, (long double)x + 364.0f, 40 * (SLOT_ROW - SLOT_TOP) + 138, 127.0f, I(0x9e8876cu) > 0);
    gc0(0x46a12d, 0x405e00u);
    stage(1, 4);
    for (int32_t i = 0; i != 7; i++) {               /* the list; red: worn already, or no more of its kind fit */
        if (i >= count) continue;
        uint32_t colour = PAGE == 1 ? ~0u : DIM;
        if (PAGE == 1 && i == LIST_ROW - LIST_TOP) {
            const int32_t item = LISTED(LIST_ROW), kind = KIND(item), most = I(0x9e8bc80u + 596u * (uint32_t)item);
            int32_t n = 0;
            colour = CHOSEN_ROW;
            for (int k = 0; k != 5; k++) if (WORN(k) != -1 && WORN_ROW(k) == LIST_ROW - 1) { colour = RED; n = 1; }
            for (int k = 0; k != 5; k++) if (k != SLOT_ROW && WORN(k) != -1 && KIND(WORN(k)) == kind) n++;
            if (n >= most)
                for (int k = 0; k != 5; k++) if (k != SLOT_ROW && WORN(k) != -1 && KIND(WORN(k)) == kind) colour = RED;
        }
        const int32_t item = LISTED(LIST_TOP + i);
        line(0x46a2d7, (long double)x + 88.0f, (long double)(40 * i) + 60.0f, item == -1 ? 0x52ca74u : NAME(item), colour);   /* "Remove Equipment" */
    }
    const int32_t places = *(const int16_t *)(uintptr_t)(slot + 0x24);
    for (int32_t i = 0; i != 3; i++) {
        const uint32_t colour = PAGE == 1 ? DIM : i == SLOT_ROW - SLOT_TOP ? CHOSEN_ROW : ~0u;
        const int32_t item = WORN(SLOT_TOP + i);
        if (i < places && item == -1) continue;
        line(0x46a38c, (long double)x + 408.0f, (long double)(40 * i) + 138.0f, i < places ? NAME(item) : 0x52ca64u, colour);   /* "------------" */
    }
    /* the values the two items touch: now, and with the chosen one */
    const int32_t pair[2] = { WORN(SLOT_ROW), LISTED(LIST_ROW) };
    int32_t of[2][4] = { { 0 } }, now[4] = { 0 }, then[4] = { 0 };
    for (int32_t j = 0; j != PAGE + 1 && j != 2; j++) gc2(0x46a415, 0x469c90u, (uint32_t)pair[j], P(of[j]));   /* retail: no bound; the page is 0 or 1 here */
    for (int32_t k = 0; k != 5; k++) {
        gc2(0x46a468, 0x469c90u, (uint32_t)WORN(k), P(now));
        gc2(0x46a49d, 0x469c90u, (uint32_t)(PAGE == 1 && k == SLOT_ROW ? LISTED(LIST_ROW) : WORN(k)), P(then));
    }
    float y = 262.0f;
    for (uint32_t m = 0; m != 4; m++) {
        const int32_t own = I(slot + 0x10 + 4 * m);
        if (of[0][m] == 0 && of[1][m] == 0) continue;
        line(0x46a51e, (long double)x + 356.0f, y, label[m], ~0u);
        gc3(0x46a53b, 0x4c238fu, P(b), 0x4df5c0u, (uint32_t)(own + now[m]));
        line(0x46a561, (long double)x + 484.0f, y, P(b), ~0u);
        line(0x46a586, (long double)x + 532.0f, y, 0x52ca3cu, ~0u);
        int change = PAGE == 1;
        for (int k = 0; k != 5; k++) if (WORN_ROW(k) == LIST_ROW - 1) change = 0;
        if (change) {
            gc3(0x46a5dd, 0x4c238fu, P(b), 0x4df5c0u, (uint32_t)(own + then[m]));
            line(0x46a61d, (long double)x + 564.0f, y, P(b), then[m] > now[m] ? 0xffff9b9bu : then[m] < now[m] ? 0xff9b9bffu : ~0u);
        }
        y = (float)((long double)y + 24.0f);
    }
    texture(0x9e567d8u);
    for (int32_t i = 0; i != 7; i++) {
        if (i >= count) continue;
        const int32_t item = LISTED(LIST_TOP + i);
        if (item != -1) icon(0x46a730, item, (long double)x + 48.0f, 60 + 40 * i, PAGE == 0 ? DIM : ~0u);
    }
    for (int32_t i = 0; i != 3; i++) {
        const int32_t item = WORN(SLOT_TOP + i);
        if (i < places && item != -1) icon(0x46a822, item, (long double)x + 368.0f, 138 + 40 * i, PAGE == 1 ? DIM : ~0u);
    }
    gc0(0x46a842, 0x405e00u);
    for (int32_t r = 0; r != 7; r++)                 /* a mark at each list row she wears */
        for (int k = 0; k != 5; k++)
            if (WORN(k) != -1 && WORN_ROW(k) == LIST_TOP + r - 1) line(0x46a8a9, (long double)x + 44.0f, (long double)(40 * r) + 64.0f, 0x4df16cu, PAGE == 0 ? DIM : ~0u);
    hand(0x46a973, 0x46a978, x);
    gc3(0x46a995, 0x4072a0u, (uint32_t)(ftol(x) + 440), 24, (uint32_t)SLOT_ROW);
}
