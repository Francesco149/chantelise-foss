/* shoptick.c — src/shoptick.h. Names: leads. */
#include "shoptick.h"
#include "crt.h"
#include "gate.h"
#include "pacer.h"

#define I(a) (*(int32_t *)(uintptr_t)(a))
#define W(a) (*(uint32_t *)(uintptr_t)(a))
#define F(a) (*(float *)(uintptr_t)(a))
#define B(a) (*(uint8_t *)(uintptr_t)(a))
#define P(x) ((uint32_t)(uintptr_t)(x))
#define SLOT (0x9c3c368u + 17068u * W(0x9b272acu))
#define TAB I(0x9e9e680u)                            /* 0 buy, 1 sell, 2 talk, 3 exit */
#define ROW(tab) I(0x9e8bb10u + 4 * (uint32_t)(tab))
#define TOP(tab) I(0x9e8bb08u + 4 * (uint32_t)(tab))
#define TICKS I(0x9e9e688u)
#define LEAVING I(0x9e9e684u)
#define KIND I(0x9e9e678u)
#define GOODS_N I(0x9e9e670u)
#define BAG_N I(0x9e88dd8u)
#define GOODS(i) I(0x9e89108u + 4 * (uint32_t)(i))
#define BAG(i) I(0x9e889d8u + 8 * (uint32_t)(i))
#define ITEM(i) (596u * (uint32_t)(i))
#define PRICE(i) I(0x9e8bc74u + ITEM(i))
#define GROUP(i) I(0x9e8bc7cu + ITEM(i))             /* 0 none, 1 20 30: not shown on the equipment page */
#define BOUGHT(s, i) I((s) + 0x322c + 4 * (uint32_t)(i))
#define SOLD(s, i) I((s) + 0x342c + 4 * (uint32_t)(i))
#define HELD(s, i) I((s) + 0x3fe8 + 4 * (uint32_t)(i))   /* her stock of things sold to her */
#define COUNT(s) I((s) + 0x362c)
#define WORN(s, k) I((s) + 0x3634 + 4 * (uint32_t)(k))
#define WORN_LIST(s, k) I((s) + 0x3648 + 4 * (uint32_t)(k))
#define WORN_AT(s, k) I((s) + 0x365c + 4 * (uint32_t)(k))
#define SAYS I(0x52e868u)
#define SHOWN F(0x9e9e68cu)                          /* letters of her line shown */
#define STAYS F(0x9e9e690u)                          /* ticks the line stays; -1: until something else */
#define VOICE(line) I(0x52df74u + 28 * (uint32_t)(line))
#define se(site, id) gc1(site, 0x47b710u, id)
#define KEYS B(0x9e6d7fcu)
#define PAD B(0x9e6d7feu)                            /* 1 right, 2 left, 4 up, 8 down */

static int32_t ftol(long double v) { return (int32_t)(int64_t)v; }

/* FUN_0046e6a0 */
int32_t item_room(int32_t item)
{
    const uint32_t s = SLOT;
    int32_t n = 0;
    for (int32_t i = 0; i != COUNT(s); i++) n += (int8_t)B(s + 0x2c + (uint32_t)i) == item;
    return n < 99;
}

/* FUN_004798a0 */
void shop_say(int32_t line, int32_t delay)
{
    if (I(0x9e9e674u) != 0) return;
    for (uint32_t p = 0x9e8bb1cu; p != 0x9e8bb6cu; p += 8)
        if (I(p) == -1) { I(p - 4) = line; I(p) = delay; }
}

static void on_sale(int32_t item) { GOODS(GOODS_N) = item; GOODS_N++; }

/* FUN_00479570 */
void shop_restock(int32_t kind)
{
    const uint32_t s = SLOT;
    const int32_t all = I(0x9b275c0u);               /* /shopall */
    int32_t page[10], n = 1;
    GOODS_N = 0;
    page[0] = 0;
    if (kind == 0) {
        if (B(s + 0x37bf) != 0) { page[0] = 0; page[1] = 1; n = 2; }
        if (B(s + 0x37c4) != 0) { page[0] = 0; page[1] = 1; page[2] = 2; n = 3; }
        if (B(s + 0x37cf) != 0) { page[0] = 1; page[1] = 2; page[2] = 3; n = 3; }
        if (B(s + 0x37d5) != 0) { page[0] = 2; page[1] = 3; page[2] = 4; n = 3; }
        if (B(s + 0x37e5) != 0) { page[0] = 4; page[1] = 5; page[2] = 6; n = 3; }
    } else page[0] = kind == 3 ? 7 : kind == 4 ? 8 : 6;
    page[n] = -1;
    for (int32_t k = 0; k != 10 && page[k] != -1; k++) {
        for (int32_t i = 0; i != 128; i++) {
            int32_t item = i;
            if (all == 0 && B(s + 0x379e) == 0) {
                item = I(0x52e86cu + 4 * (uint32_t)(128 * page[k] + i)) - 7;
                if (item == -1) break;
            }
            if (I(0x9e8bc70u + ITEM(item)) != 0) on_sale(item);
        }
        if (all != 0 || B(s + 0x379e) != 0) break;
    }
    if (kind == 1 || kind == 2) {
        for (uint32_t r = 0x52fa6cu; r != 0x52fb34u && I(r) != -1; r += 20) {   /* what she makes out of up to four things she holds */
            int32_t have = 1;
            for (uint32_t k = 1; k != 5 && I(r + 4 * k) != -1; k++)
                if (I(s + 0x3fcc + 4 * W(r + 4 * k)) == 0) have = 0;
            if (have) on_sale(I(r) - 7);
        }
        for (int32_t i = 0; i != 128; i++) {
            char b[256];
            int32_t listed = 0;
            if (GROUP(i) == 20 || GROUP(i) == 0) continue;
            gc3(0x4797c2, 0x4c238fu, P(b), 0x530d28u, W(s + 0x3fe8 + 4 * (uint32_t)i));
            dbg_text_put(30 + 4 * (i % 10), i / 10 + 12, b);
            if (HELD(s, i) <= 0) continue;
            for (int32_t k = 0; k != GOODS_N; k++) if (GOODS(k) == i) listed = 1;
            if (!listed) on_sale(i);
        }
    }
    /* sorted by item; retail runs off the list when it is empty */
    for (int32_t i = 0; i < GOODS_N - 1; i++)
        for (int32_t k = i + 1; k != GOODS_N; k++) {
            const int32_t a = GOODS(i), b = GOODS(k);
            if (b < a) { GOODS(k) = a; GOODS(i) = b; }
        }
}

/* the cursor back inside a list that got shorter */
static void cursor_inside(int32_t n)
{
    const int32_t t = TAB;
    if (ROW(t) < n) return;
    if (--ROW(t) < 0) ROW(t) = 0;
    if (TOP(t) > 0 && ROW(t) - TOP(t) > 0) TOP(t)--;
}

static void buy(uint32_t s)
{
    int32_t item = GOODS(ROW(0)), cost = PRICE(item);
    for (int32_t n = BOUGHT(s, item); n > 0; n--) cost = (int32_t)(2u * (uint32_t)cost);
    if (I(s + 0x20) < cost) {
        se(0x479e13, 0x13d);
        shop_say((crt_rand() & 1) == 0 ? 0x191 : 0x192, 20);
        return;
    }
    I(s + 0x20) -= cost;
    I(s + 0x28) += cost;
    se(0x479bec, 0x14d);
    shop_say(0x18d + (crt_rand() & 3), 20);
    item = GOODS(ROW(TAB));
    if (item >= 88 && item <= 95) gc1(0x479c51, 0x46e5b0u, (uint32_t)item);
    else if (item >= 80 && item <= 87) gc2(0x479c7b, 0x46e510u, W(0x9e8bc78u + ITEM(item)), 0);
    else {
        static const uint32_t k_site[3] = { 0x479c9b, 0x479ccb, 0x479cfb };
        for (int32_t k = 0; k < 3; k++)              /* the three things kept for every save */
            if (GOODS(ROW(TAB)) == 0x35 + k) { B(0x9c5a95eu) |= (uint8_t)(1 << k); gc1(k_site[k], 0x464950u, ~0u); }
        gc1(0x479d17, 0x46e700u, (uint32_t)GOODS(ROW(TAB)));
        gc1(0x479d1e, 0x478ee0u, 0);
    }
    BOUGHT(s, GOODS(ROW(TAB)))++;
    if (KIND < 2) return;
    HELD(s, GOODS(ROW(TAB)))--;
    if (HELD(s, GOODS(ROW(TAB))) < 0) HELD(s, GOODS(ROW(TAB))) = 0;
    gc1(0x479dad, 0x479570u, W(0x9e9e678u));
    cursor_inside(GOODS_N);
}

/* the last one of `item` that is not worn out of the bag, the worn places moved along */
static void bag_remove(uint32_t s, int32_t item)
{
    const int32_t last = COUNT(s) - 1;
    int32_t i = last;
    for (; i != -1; i--) {
        int32_t worn = 0;
        for (int32_t k = 0; k != 5; k++) if (WORN(s, k) != -1 && WORN_AT(s, k) == i) worn = 1;
        if (!worn && (int8_t)B(s + 0x2c + (uint32_t)i) == item) break;
    }
    if (i == -1) return;
    if (i != last) do {
        B(s + 0x2c + (uint32_t)i) = B(s + 0x2d + (uint32_t)i);
        for (int32_t k = 0; k != 5; k++) {
            if (WORN_LIST(s, k) == i + 1) WORN_LIST(s, k) = i;
            if (WORN_AT(s, k) == i + 1) WORN_AT(s, k) = i;
        }
    } while (++i != COUNT(s) - 1);
    COUNT(s)--;
}

static void sell(uint32_t s)
{
    char b[256];
    if (BAG_N <= 0) { se(0x47a123, 0x13d); return; }
    const int32_t item = BAG(ROW(TAB)), full = PRICE(item);
    if (full == -1) { se(0x479e8c, 0x16a); return; }
    int32_t p = full / 2, n = SOLD(s, item);
    if (n > 0) {
        long double v = p;
        for (; n != 0; n--) v *= 0.97f;
        p = ftol(v);
        if (p < full / 20) p = full / 20;
    }
    I(s + 0x20) += p;
    if (I(s + 0x20) > 9999999) I(s + 0x20) = 9999999;
    SOLD(s, item)++;
    if (HELD(s, item) < 0) HELD(s, item) = 0;
    HELD(s, item)++;
    gc1(0x479f31, 0x479570u, W(0x9e9e678u));
    gc3(0x479f41, 0x4c238fu, P(b), 0x530d80u, (uint32_t)item);
    dbg_text_put(30, 12, b);
    bag_remove(s, item);
    gc1(0x479ff2, 0x478ee0u, 0);
    for (int32_t k = 0; k != 5; k++) WORN_LIST(s, k) = -1;
    for (int32_t i = 0, row = 0; i != COUNT(s); i++) {
        const int32_t it = (int8_t)B(s + 0x2c + (uint32_t)i);
        for (int32_t k = 0; k != 5; k++)
            if (WORN_LIST(s, k) == -1 && WORN(s, k) == it) { WORN_LIST(s, k) = row; WORN_AT(s, k) = i; break; }
        if (GROUP(it) != 0 && GROUP(it) != 1 && GROUP(it) != 20 && GROUP(it) != 30) row++;
    }
    cursor_inside(BAG_N);
    if (TOP(TAB) >= BAG_N - 5 && TOP(TAB) > 0) TOP(TAB)--;
    se(0x47a10c, 0x14d);
}

static int32_t leave(void)
{
    if (++LEAVING == 2) {
        const int32_t v = VOICE(I(0x9e88decu));
        SAYS = 1; SHOWN = 0.0f; STAYS = -1.0f;
        if (v >= 0) shop_say(v, 0);
    }
    if (I(0x9e9e674u) == 1) return LEAVING == 60;
    if (LEAVING == 120) gc2(0x47a1b8, 0x458680u, 0, 17);
    if (LEAVING > 30 && gc0(0x47a1cf, 0x458830u) != 0) {
        I(0x9b27284u) = 1;
        gc0(0x47a1e2, 0x45fef0u);
        gc2(0x47a1eb, 0x458790u, 0, 17);
    }
    return 0;
}

static void ask(uint32_t site, uint32_t site2, uint32_t format, int32_t item)
{
    char b[256];
    gc3(site, 0x4c238fu, P(b), format, 0x9e8bc84u + ITEM(item));
    gc1(site2, 0x4798f0u, P(b));
    shop_say((crt_rand() & 1) == 0 ? 0x230 : 0x231, 0);
}

static void chosen(void)
{
    if (TAB == 0) {
        if (item_room(GOODS(ROW(0))) == 0) { se(0x47a2c7, 0x16a); return; }
        se(0x47a230, 0x143);
        ask(0x47a264, 0x47a26e, 0x530d64u, GOODS(ROW(TAB)));
    } else if (TAB == 1) {
        if (BAG_N <= 0) return;
        const int32_t item = BAG(ROW(1));
        if (PRICE(item) == -1) { se(0x47a2c7, 0x16a); return; }
        se(0x47a2d9, 0x143);
        ask(0x47a2ef, 0x47a2f9, 0x530d48u, item);
    } else if (TAB == 2) {
        SAYS = (SAYS + 1) % I(0x9e88de0u);
        if (SAYS < 2) SAYS = 2;
        const int32_t v = VOICE(I(0x9e88de8u + 4 * (uint32_t)SAYS));
        if (v >= 0) shop_say(v, 0);
        SHOWN = 0.0f;
        se(0x47a39c, 0x143);
        STAYS = -1.0f;
    } else if (TAB == 3) {
        se(0x47a3c1, 0x143);
        LEAVING++;
    }
}

static void to_tab(uint32_t site, int32_t d)
{
    TAB = (TAB + d) % 4;
    if ((TAB == 0 || TAB == 1) && STAYS == -1.0f) STAYS = 0.0f;
    se(site, 0x146);
}

static void moves(void)
{
    char b[256];
    if (PAD & 2) to_tab(0x47a424, 3);
    if (PAD & 1) to_tab(0x47a476, 5);
    if (TAB >= 2) return;
    const int32_t n = TAB != 0 ? BAG_N : GOODS_N;
    gc3(0x47a4ae, 0x4c238fu, P(b), 0x530d40u, (uint32_t)ROW(TAB)); dbg_text_put(30, 15, b);
    gc3(0x47a4d9, 0x4c238fu, P(b), 0x530d38u, (uint32_t)TOP(TAB)); dbg_text_put(30, 16, b);
    gc3(0x47a4fd, 0x4c238fu, P(b), 0x530d30u, (uint32_t)BAG_N); dbg_text_put(30, 17, b);
    if ((PAD & 4) && ROW(TAB) > 0) {
        se(0x47a532, 0x146);
        ROW(TAB)--;
        if (ROW(TAB) - TOP(TAB) < 0) TOP(TAB)--;
    }
    if ((PAD & 8) && ROW(TAB) < n - 1) {
        se(0x47a57e, 0x146);
        ROW(TAB)++;
        if (ROW(TAB) - TOP(TAB) > 5) TOP(TAB)++;
    }
}

/* FUN_00479b50 */
int32_t shop_tick(void)
{
    const uint32_t s = SLOT;
    const int32_t said = (int32_t)gc1(0x479b7e, 0x479930u, 1);
    gc0(0x479b88, 0x430770u);
    if (said == 1) { if (TAB == 0) buy(s); else sell(s); }
    else if (said == 0) {
        if (LEAVING > 0) { if (leave()) return 1; }
        else if (KEYS & 0x10) chosen();
        else moves();
    }
    if (++TICKS == 1) {
        const int32_t line = I(0x9e88de8u), v = VOICE(line);
        SAYS = 0; SHOWN = 0.0f; STAYS = 60.0f;
        if (line == 3) { I(0x9e9e67cu) = 1; STAYS = 160.0f; }   /* she walks in first */
        if (v >= 0) shop_say(v, 0);
    }
    if (STAYS > 0.0f) STAYS = (float)((long double)STAYS - 1.0f);
    if (I(0x9c5a958u) < 0) I(0x9c5a958u) = 0;        /* the text speed */
    else if (I(0x9c5a958u) > 2) I(0x9c5a958u) = 2;
    const long double shown = (long double)SHOWN + F(0x52faf8u + 4 * W(0x9c5a958u));
    SHOWN = (float)shown;
    if (shown > 500.0f) SHOWN = 500.0f;
    for (uint32_t p = 0x9e8bb1cu; p != 0x9e8bb6cu; p += 8)
        if (I(p) >= 0 && --I(p) == -1) se(0x47a69d, W(p - 4));
    return 0;
}
