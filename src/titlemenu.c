/* titlemenu.c — src/titlemenu.h */
#include "titlemenu.h"
#include "gate.h"
#include "sysapi.h"
#include "retail_data.h"
#include <stdint.h>

#define I(a) (*(int32_t *)(uintptr_t)(a))
#define W(a) (*(uint32_t *)(uintptr_t)(a))
#define F(a) (*(float *)(uintptr_t)(a))
#define B(a) (*(uint8_t *)(uintptr_t)(a))
#define LEAVES I(0x9e9f200u)                         /* > 0: the ticks since the last choice */
#define OPEN I(0x9e9f204u)                           /* the sub-page's 0..10 */
#define PAGE I(0x9e9f208u)                           /* 0 the items, 1 the slots, 2 back to the items, 3 options, 4 the scenes, 5 another list */
#define ROW I(0x9e9f210u)
#define TOP I(0x9e9f214u)
#define ITEM I(0x9e9f218u)
#define CHOSEN I(0x9e9f21cu)                         /* ticks since an item was chosen */
#define ASKS I(0x9e9f220u)                           /* the yes / no box's 0..8 */
#define ASKED I(0x9e9f224u)                          /* ... closing */
#define NO I(0x9e9f228u)
#define IDLE I(0x9e9f1fcu)
#define ITEMS I(0x9e9f1f4u)
#define KIND I(0x9e9f1d8u + 4u * (uint32_t)ITEM)     /* 1 erases a slot, 2 options, 3 4 6 its own page, 5 quits */
#define SCENE W(0x9b27284u)
#define MAP W(0x9b272dcu)
#define STARTS W(0x9b2741cu)
#define PAD B(0x9e6d7fcu)                            /* 0x10 yes, 0x20 no */
#define STICK B(0x9e6d7feu)                          /* 1 right, 2 left, 4 up, 8 down */
static uint32_t bits(long double v) { float f = (float)v; uint32_t u; __builtin_memcpy(&u, &f, 4); return u; }
static void sound(uint32_t site, uint32_t id) { gc1(site, 0x47b710u, id); }
static void cursor(uint32_t site, float x, long double y) { gc2(site, 0x4307b0u, bits(x), bits(y)); }
static uint32_t slot(void) { return 17068u * (uint32_t)ROW; }
static void to_row(uint32_t site, float x, int32_t high) { cursor(site, x, (long double)(int32_t)((uint32_t)ROW * (uint32_t)high) + 292.0f); }
static void to_item(uint32_t site, int32_t x)
{
    cursor(site, F(0x5319b8u + 4u * (uint32_t)x), (long double)(int32_t)(W(0x5319b4u) * (uint32_t)ITEM) + F(0x9e9f1d4u) + 270.0f);
}
static void refused(void) { sound(0x47cc22, 362); }

static void leave(void)
{
    if (++LEAVES == 30) {
        gc2(0x47c674, 0x458680u, 0, 17);
        W(0x9b272acu) = (uint32_t)ROW;
        gc0(0x47c686, 0x437690u); gc0(0x47c68b, 0x437710u);
    }
    if (LEAVES <= 30 || gc0(0x47c69f, 0x458830u) == 0) return;
    if (KIND == 3) { SCENE = 3; W(0x9e9f234u) = 1; }
    else if (STARTS == 1) { SCENE = 1; W(0x9e9f22cu) = 1; MAP = 1; W(0x9b272b0u) = 0; W(0x9b272b8u) = 0; }
    else if (STARTS == 2) {
        SCENE = 1;
        MAP = gc1(0x47c712, 0x468770u, 42);
        W(0x9b272b0u) = 0; W(0x9b272b8u) = 0; W(0x9e9f22cu) = 1;
    } else {                                         /* the slot's own place: the world map, the hidden maps, a map */
        W(0x9b272b0u) = 0; W(0x9b272b8u) = 0;
        const uint8_t at = B(0x9c4e140u + slot() + 0x3630);
        if (at == 1) { SCENE = 1; MAP = 0; }
        else if (at == 2) { SCENE = 1; MAP = gc1(0x47c781, 0x468770u, 42); }
        else { MAP = 0; SCENE = 8; }
    }
    gc0(0x47c7a0, 0x476d50u); gc0(0x47c7a5, 0x45f9c0u); gc2(0x47c7ad, 0x458790u, 0, 17); gc0(0x47c7b5, 0x458b10u);
}

static void ask(int32_t high)
{
    if (ASKED != 0) { if (--ASKS == 0) ASKED = 0; return; }
    if (++ASKS <= 8) return;
    const uint8_t pad = PAD;
    ASKS = 8;
    if (pad & 0x20) { ASKED = 1; sound(0x47c896, 317); to_row(0x47c8ba, 148.0f, high); return; }
    if (pad & 0x10) {
        if (KIND != 1) { sound(0x47c97c, 323); LEAVES++; STARTS = (uint32_t)NO + 1; return; }
        if (NO == 0) {                               /* erased, both copies; saved */
            const uint32_t s = slot();
            gc1(0x47c916, 0x4647b0u, 0x9c4e140u + s); gc1(0x47c91c, 0x4647b0u, 0x9c3c368u + s);
            gc1(0x47c923, 0x464950u, ~0u);
            sound(0x47c92d, 323);
        } else sound(0x47c93c, 317);
        ASKED = 1;
        to_row(0x47c96a, 148.0f, high);
        return;
    }
    if (KIND == 1) {
        if ((STICK & 3) == 0) return;
        sound(0x47c9c2, 326);
        NO ^= 1;
        cursor(0x47c9f7, (float)((long double)(NO * 124) + 180.0f), 248.0f);
    } else {
        if ((STICK & 12) == 0) return;
        sound(0x47ca11, 326);
        NO ^= 1;
        cursor(0x47ca3e, 188.0f, (long double)(NO * 40) + 208.0f);
    }
}

static void choose(void)                             /* a row of the open page */
{
    if (PAGE == 5) {
        const uint32_t i = 0x531ab8u + 8u * (uint32_t)(TOP + ROW);
        gc3(0x47cb0c, 0x447400u, W(i), W(i + 4), 1);
        return;
    }
    if (PAGE == 4) {                                 /* three of them only once their flag is kept */
        const uint32_t i = (uint32_t)(TOP + ROW), k = W(0x5319d8u + 8 * i), kept = B(0x9c5a95eu);
        if (k == 1 && (kept & 1)) gc1(0x47cb48, 0x47c640u, i);
        else if (k == 2 && (kept & 2)) gc1(0x47cb68, 0x47c640u, i);
        else if (k == 3 && (kept & 4)) gc1(0x47cb8c, 0x47c640u, i);
        else refused();
        return;
    }
    if (PAGE == 3) {
        sound(0x47cba3, 323);
        gc1(0x47cbaa, 0x464950u, ~0u);
        PAGE = 2; CHOSEN = 0;
        to_item(0x47cacf, ITEM);
        return;
    }
    if (KIND == 1) {
        if (W(0x9c4e148u + slot()) == 0) { refused(); return; }
        ASKS = 1; ASKED = 0; NO = 1;
        cursor(0x47cc4b, 304.0f, 248.0f);
        sound(0x47cc55, 323);
        return;
    }
    sound(0x47cc67, 323);
    STARTS = W(0x9c4e148u + slot()) == 0;
    LEAVES++;
}
static void option(int32_t by)                       /* the options' rows */
{
    static const struct { uint32_t at, down, up, id; int32_t top; } O[5] = {
        { 0x9c5a94cu, 0x47cda5, 0x47ce75, 0, 9 }, { 0x9c5a948u, 0x47cdcf, 0x47ce9f, 326, 9 }, { 0x9c5a950u, 0x47cdfc, 0x47cecd, 456, 9 },
        { 0x9c5a958u, 0x47ce29, 0x47cefb, 326, 2 }, { 0x9c5a954u, 0x47cf23, 0x47cf23, 326, 1 } };
    const int32_t r = ROW >= 0 && ROW <= 3 ? ROW : 4, v = I(O[r].at);
    if (by < 0 ? v <= 0 : v >= O[r].top) return;
    I(O[r].at) = v + by;
    if (r == 0) gc0(by < 0 ? O[r].down : O[r].up, 0x47b720u);   /* sets the volume */
    else sound(by < 0 ? O[r].down : O[r].up, O[r].id);
}
static void rows(int32_t n, int32_t high)            /* the open page without a button */
{
    if (PAGE != 4 && PAGE != 5) {
        if (STICK & 4) { ROW = (ROW + n - 1) % n; sound(0x47cced, 326); to_row(0x47cd11, 148.0f, high); }
        if (STICK & 8) { ROW = (ROW + n + 1) % n; sound(0x47cd40, 326); to_row(0x47cd64, 148.0f, high); }
        if (PAGE != 3) return;
        if (STICK & 2) option(-1);
        else if (STICK & 1) option(1);
        return;
    }
    const int32_t all = PAGE == 4 ? 27 : 65;
    if (STICK & 4) {
        if (ROW > 0) { ROW--; sound(0x47cf63, 326); if (PAGE == 4) to_row(0x47cf95, 148.0f, high); else to_row(0x47cfbe, 90.0f, high); }
        else if (TOP > 0) { TOP--; sound(0x47cfdf, 326); }
    }
    if (STICK & 8) {
        if (ROW < n - 1) { ROW++; sound(0x47d00e, 326); if (PAGE == 4) to_row(0x47d040, 148.0f, high); else to_row(0x47d06c, 90.0f, high); }
        else if (TOP < all - n) { TOP++; sound(0x47d096, 326); }
    }
}
static void page(int32_t n, int32_t high)
{
    const uint8_t pad = PAD;
    if (pad & 0x20) {                                /* back */
        if (PAGE == 3) { sound(0x47ca69, 323); gc1(0x47ca70, 0x464950u, ~0u); } else sound(0x47ca7f, 317);
        CHOSEN = 0;
        PAGE = PAGE == 1 ? 0 : 2;
        to_item(0x47cacf, ITEM);
    } else if (pad & 0x10) choose();
    else rows(n, high);
}

static void items(void)
{
    if (CHOSEN > 0) {                                /* the chosen one opens at tick 10 */
        if (++CHOSEN != 10) return;
        const int32_t k = KIND;
        switch (k) {
        case 5: W(0x9e9f230u) = 1; g_sys.PostMessageA(W(0x9e6f65cu), 16, 0, 0); return;   /* WM_CLOSE */
        case 3: LEAVES++; return;
        case 4: PAGE = 4; gc1(0x47d131, 0x47c640u, ~0u); ROW = 0; TOP = 0; cursor(0x47d14c, 148.0f, 292.0f); return;
        case 6: PAGE = 5; ROW = 0; TOP = 0; cursor(0x47d17e, 90.0f, 292.0f); return;
        default: PAGE = k == 2 ? 3 : 1; ROW = 0; cursor(0x47d118, 148.0f, 292.0f); return;
        }
    }
    if (++IDLE < 3930) {
        const int32_t n = ITEMS;
        if (PAD & 0x10) { IDLE = 0; CHOSEN++; sound(0x47d1de, 323); }
        else if (STICK & 4) { IDLE = 0; ITEM = (n + ITEM - 1) % n; sound(0x47d217, 326); to_item(0x47d295, KIND); }
        else if (STICK & 8) { IDLE = 0; ITEM = (n + ITEM + 1) % n; sound(0x47d25c, 326); to_item(0x47d295, KIND); }
    }
    if (IDLE == 3960 && gc1(0x47d2ae, 0x40b3b0u, 0x5325ccu) == 0) { IDLE = 0; I(0x531734u) = -1; }   /* "chan_op.wmv": not there */
}

/* FUN_0047c650 */
void title_menu_tick(void)
{
    if (LEAVES > 0) leave();
    else {
        const int list = PAGE == 3 || PAGE == 4 || PAGE == 5;
        const int32_t n = list ? 5 : 3, high = list ? 32 : 58;
        if (PAGE != 0 && PAGE != 2) { if (++OPEN > 10) OPEN = 10; }
        else if (--OPEN < 0) OPEN = 0;
        if (ASKS > 0) ask(high);
        else if (OPEN == 10) page(n, high);
        else if (OPEN == 0) items();
    }
    W(0x9e9f20cu)++;
    gc0(0x47d2d0, 0x430770u);
}
