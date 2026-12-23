/* menu.c — src/menu.h */
#include "menu.h"
#include "gate.h"
#include "scene.h"
#include "retail_data.h"

#define MENU_RESET 0x479030u
#define ITEM_LIST 0x478ee0u   /* (all): the slot's items → 0x9e889d8 (id, count) pairs */

RETAIL_STATIC(0x9e88718, int32_t, s_pm, [32]);           /* the pause menu's state, 0x9e88718..0x9e88794 */
#define PM(va) s_pm[((va) - 0x9e88718) / 4]
RETAIL_STATIC(0x9e6f6ec, uint32_t, s_hand_anim, [7]);    /* [1] x [2] y (raw floats), [3] rows, [4] dx [6] dy, [5] the chosen row's timer */
RETAIL_STATIC(0x9e7bf08, uint32_t, s_9e7bf08, [4]);      /* [0] the hand's slide ticks (float) */
RETAIL_STATIC(0x9e6f708, int32_t, s_list_at, [12800]);   /* list row → item index */
RETAIL_STATIC(0x9e7bf18, int32_t, s_list_id, [12800]);   /* list row → item id; row 0 = −1 */
RETAIL_STATIC(0x9e8bc78, int32_t, s_item, [149 * 512]);  /* field.c: 596 bytes an item, +4 the kind */
RETAIL_STATIC(0x9dc1024, int32_t, s_9dc1024, );
RETAIL_STATIC(0x9b272b0, int32_t, s_practice, );
RETAIL_STATIC(0x9b272b8, int32_t, s_9b272b8, );

/* FUN_00468540 */
int32_t pause_menu_init(void)
{
    static const int32_t rows8[8] = { 0, 1, 8, 6, 7, 3, 4, 5 }, rows7[7] = { 0, 1, 6, 7, 3, 4, 5 };
    const uint8_t *s = (const uint8_t *)&g_save_slot_dw[(uint32_t)g_slot * 4267u];
    const uint32_t *cnt = &g_save_slot_dw[(uint32_t)g_slot * 4267u + 0x362c / 4];
    gc0(0x468561, MENU_RESET);
    int32_t n = 1;
    for (int32_t va = 0x9e88770; va <= 0x9e88780; va += 4) PM(va) = 0;
    for (int32_t va = 0x9e88730; va <= 0x9e8873c; va += 4) PM(va) = 0;
    for (int32_t va = 0x9e8871c; va <= 0x9e88728; va += 4) PM(va) = 0;
    PM(0x9e88768) = 1;
    s_list_id[0] = -1;
    if (*cnt != 0) {
        uint32_t j = 0;
        do {
            int32_t id = (int8_t)s[0x2c + j];
            int32_t kind = s_item[149 * id + 1];
            if (kind != 0 && kind != 1 && kind != 20 && kind != 30) {
                s_list_id[n] = id;
                s_list_at[n] = (int32_t)j;
                PM(0x9e88768) = ++n;
            }
        } while (++j != *cnt);
    }
    gc1(0x46862f, ITEM_LIST, 1);
    for (int32_t i = 0; i < 8; i++) PM(0x9e88740 + 4 * i) = i;
    int32_t rows;
    if (s_9dc1024 == 1 && s_practice != 0) {
        rows = 8;
        for (int i = 0; i < 8; i++) PM(0x9e88740 + 4 * i) = rows8[i];
        if (s_9b272b8 == 0) PM(0x9e88744) = 2;
    } else {
        rows = 7;
        for (int i = 0; i < 7; i++) PM(0x9e88740 + 4 * i) = rows7[i];
    }
    PM(0x9e8876c) = 0; s_9e7bf08[1] = 0; PM(0x9e8872c) = 0; PM(0x9e88718) = 0;
    s_hand_anim[5] = 0; s_hand_anim[0] = 0; s_9e7bf08[3] = 0;
    s_hand_anim[4] = 0; s_hand_anim[6] = 0;
    s_hand_anim[1] = 0x43b80000u; s_hand_anim[2] = 0x431e0000u;   /* 368.0f, 158.0f */
    s_hand_anim[3] = (uint32_t)rows;
    s_9e7bf08[0] = 0;
    return rows;
}

RETAIL_STATIC(0x9e8bb0c, int32_t, s_shop_top, );     /* first row shown */
RETAIL_STATIC(0x9e8bb14, int32_t, s_shop_row, );
RETAIL_STATIC(0x9e88dd8, int32_t, s_item_n, );       /* 0x478ee0's row count */
RETAIL_STATIC(0x9e9e67c, int32_t, s_9e9e67c, );
RETAIL_STATIC(0x9e8bb1c, int32_t, s_9e8bb1c, [20]);  /* 10 pairs, the first = −1: empty */

/* FUN_00479480 */
uint32_t shop_list_refresh(void)
{
    gc1(0x479482, ITEM_LIST, 0);
    if (s_shop_row >= s_item_n) {
        int32_t r = s_shop_row - 1;
        if (r < 0) r = 0;
        s_shop_row = r;
        if (s_shop_top > 0 && r - s_shop_top > 0) s_shop_top--;
    }
    gc0(0x4794bf, 0x479100u);
    s_9e9e67c = 0;
    for (int i = 0; i < 20; i += 2) s_9e8bb1c[i] = -1;
    gc0(0x4794e3, 0x4798d0u);
    return gc2(0x4794ef, 0x430740u, 0, 0xc2800000u);   /* (0, −64.0f) */
}

RETAIL_STATIC(0x9e6f6f0, float, s_hx, );             /* s_hand_anim[1] [2] [4] [6] and s_9e7bf08[0] as the tick uses them */
RETAIL_STATIC(0x9e6f6f4, float, s_hy, );
RETAIL_STATIC(0x9e6f6fc, float, s_hdx, );
RETAIL_STATIC(0x9e6f704, float, s_hdy, );
RETAIL_STATIC(0x9e7bf08, float, s_slide, );
RETAIL_STATIC(0x9e6f6ec, int32_t, s_prompt_close, );
RETAIL_STATIC(0x9e6f700, int32_t, s_yes_t, );        /* > 0: "yes", counts; 15: act, then wait for the fade */
RETAIL_STATIC(0x9dc102c, int32_t, s_restart, );      /* scene.c */
RETAIL_STATIC(0x9c5b01c, int32_t, s_map_kind, [1742 * 64]);
#define SE 0x47b710u
#define PM_ROW PM(0x9e88740 + 4 * PM(0x9e88778))     /* the chosen row's action */

static void prompt_input(void)
{
    uint16_t e = g_pad[0].edge;
    if (e & 0x20) { gc1(0x468920, SE, 317); s_prompt_close = 1; return; }
    if (e & 0x10) {
        gc1(0x468949, SE, 323);
        if (PM(0x9e88718) == 0) s_yes_t = 1;
        else s_prompt_close = 1;
        return;
    }
    if (g_pad[0].rpt & 3) {
        gc1(0x468980, SE, 326);
        PM(0x9e88718) ^= 1;
        float x = (float)((long double)(PM(0x9e88718) * 124) + 180.0f);
        uint32_t xb; __builtin_memcpy(&xb, &x, 4);
        gc2(0x4689b6, 0x468af0u, xb, 0x43640000u);   /* (x, 228.0f) */
    }
    if (s_slide > 0.0f) {
        s_slide = (float)((long double)s_slide - 1.0f);
        s_hx = (float)((long double)s_hdx + s_hx);
        s_hy = (float)((long double)s_hdy + s_hy);
    }
}

static void prompt_yes(void)
{
    if (++s_yes_t == 15) {
        if (PM_ROW == 2) { gc0(0x468807, 0x458f20u); s_restart = 1; }
        else gc2(0x46881b, 0x458680u, 0, 17);
    }
    if (s_yes_t < 15 || gc0(0x468830, 0x458830u) == 0) return;
    if (PM_ROW == 8) {
        gc0(0x46884d, 0x458f10u);
        int32_t k = s_map_kind[(uint32_t)g_map * 1742u];
        if (k >= 42 && k <= 48) {
            gc0(0x468877, 0x461640u);
            gc0(0x46887c, 0x45ffe0u);
            g_map = (int32_t)gc1(0x468883, 0x468770u, 42);
            gc0(0x468890, 0x437690u);
            g_scene = 1;
            s_practice = 0;
        } else {
            g_scene = 8;
            gc0(0x4688b1, 0x45ffe0u);
            gc0(0x4688b6, 0x461640u);
        }
        gc0(0x4688bb, 0x458b10u);
        gc2(0x4688c3, 0x458790u, 0, 17);
    }
    if (PM_ROW == 5) {
        gc0(0x4688df, 0x458f10u);
        g_scene = 0;
        gc0(0x4688ea, 0x45ffe0u);
        gc0(0x4688ef, 0x461640u);
        gc0(0x4688f4, 0x458b10u);
        gc2(0x4688fc, 0x458790u, 0, 17);
    }
}

/* FUN_004687a0 */
uint32_t pause_menu_tick(void)
{
    if (PM(0x9e8872c) > 0) {
        if (s_prompt_close != 0) { PM(0x9e8872c)--; PM(0x9e88770) = 0; }
        else PM(0x9e8872c)++;
        if (PM(0x9e8872c) > 8) {
            PM(0x9e8872c) = 8;
            if (s_yes_t <= 0) prompt_input();
            else prompt_yes();
        }
    } else if (PM(0x9e8877c) <= 0) {
        gc0(0x468acf, 0x469990u);
    } else {
        int page;
        if (PM(0x9e88780) == 0) {
            int32_t v = --PM(0x9e8877c);
            if (v <= 0) PM(0x9e8877c) = 0;
            page = v == 10;
        } else {
            int32_t v = ++PM(0x9e8877c);
            if (v > 10) PM(0x9e8877c) = 10;
            page = v >= 10;
        }
        if (page) {
            int32_t row = PM_ROW;
            if (row == 6) gc0(0x468a79, 0x468fd0u);
            else if (row == 7) gc0(0x468a91, 0x468e10u);
            else if (row == 3) gc0(0x468aa9, 0x468b30u);
            else gc0(0x468abc, 0x469510u);
        }
    }
    return (uint32_t)++PM(0x9e88774);
}

/* FUN_00468af0: the pause menu's hand, 8 ticks */
void pause_hand_move(float x, float y)
{
    s_slide = 8.0f;
    s_hdx = (float)(((long double)x - s_hx) * 0.125f);
    s_hdy = (float)(((long double)y - s_hy) * 0.125f);
}

RETAIL_STATIC(0x9e889d8, int32_t, s_stack, [128][2]);   /* the items as stacks: id (-2: free), count */

/* FUN_00478ee0 */
uint32_t item_stacks(int32_t all)
{
    const uint32_t *d = &g_save_slot_dw[(uint32_t)g_slot * 4267u];
    const int8_t *s = (const int8_t *)d;
    for (int i = 0; i < 128; i++) { s_stack[i][0] = -2; s_stack[i][1] = 0; }
    s_item_n = all == 1;
    if (all == 1) s_stack[0][0] = -1;   /* the "nothing" row */
    for (uint32_t i = 0; i != d[0x362c / 4]; i++) {
        int worn = 0;
        if (all == 0)
            for (int k = 0; k < 5; k++) if (d[0x3634 / 4 + k] != 0xffffffffu && d[0x365c / 4 + k] == i) worn = 1;
        if (worn) continue;
        int32_t id = s[0x2c + i];
        for (int k = 0; k < 128; k++) {
            if (s_stack[k][0] == -2) {
                s_stack[k][0] = id; s_stack[k][1]++;
                s_item_n++;
                break;
            }
            if (s_stack[k][0] == id) { s_stack[k][1]++; break; }
        }
    }
    return d[0x362c / 4];
}

RETAIL_STATIC(0x9e9e674, int32_t, s_shop_kind, );       /* 1: the travelling merchant (no room, no voices) */
RETAIL_STATIC(0x9e88de0, int32_t, s_stock_n, );
RETAIL_STATIC(0x9e88de8, int32_t, s_stock, [100]);      /* (size: not RE'd) */
RETAIL_STATIC(0x52df70, const int32_t, s_goods, [100][7]);   /* [0] the kind, [2] its chapter; -1 ends (size: at most the caller's 100) */
RETAIL_STATIC(0x9b275c0, int32_t, s_rich, );

/* FUN_004790c0 */
void shuffle(int32_t *a, uint32_t n)
{
    for (uint32_t i = 0; i != n; i++) {
        uint32_t j = gc0(0x4790d4, 0x45d540u) % n;
        int32_t t = a[i];
        a[i] = a[j];
        a[j] = t;
    }
}

/* `take` random goods of one kind (fewer on sale: retail's stale stack, kept by using its buffer) */
static void stock_add(uint32_t site, int32_t kind, int32_t chapter, int take)
{
    int32_t *b = (int32_t *)(void *)g_gate.buf(0x479100u), n = 0;
    for (int32_t i = 0; s_goods[i][0] != -1; i++)
        if (s_goods[i][0] == kind && (chapter < 0 || s_goods[i][2] == chapter)) b[n++] = i;
    if (n <= 0) return;
    gc2(site, 0x4790c0u, (uint32_t)(uintptr_t)b, (uint32_t)n);
    for (int k = 0; k < take; k++) s_stock[s_stock_n + k] = b[k];
    s_stock_n += take;
}

/* FUN_00479100 */
void shop_stock(void)
{
    static const uint16_t k_flag[5] = { 0x37bf, 0x37c4, 0x37cf, 0x37d5, 0x37e5 };
    uint32_t *d = &g_save_slot_dw[(uint32_t)g_slot * 4267u];
    const uint8_t *s = (const uint8_t *)d;
    s_stock_n = 0;
    if ((s_rich != 0 || s[0x379e] != 0) && (int32_t)d[8] < 1000000) d[8] = 1000000;
    int32_t ch = 0;
    for (int i = 0; i < 5; i++) if (s[k_flag[i]] != 0) ch = i + 1;
    if (s_shop_kind != 0) {
        stock_add(0x479396, 5, -1, 1);
        stock_add(0x4793ed, 9, -1, 1);
        stock_add(0x479446, 6, -1, 2);
    } else {
        stock_add(0x4791f8, 0, -1, 1);
        stock_add(0x479250, 4, -1, 1);
        stock_add(0x4792a9, 1, -1, 2);
        stock_add(0x479323, 2, ch, 4);
    }
}

RETAIL_STATIC(0x9b2741c, int32_t, s_op_kind, );
#define PM_PAGE PM(0x9e88784)                            /* the equipment page: 0 the equip slots, 1 the list of what can be worn */
#define PM_SEL(p) PM(0x9e88730 + 4 * (p))
#define PM_TOP(p) PM(0x9e8871c + 4 * (p))

static void pause_row_chosen(int32_t row)
{
    if (row == 1 || row == 3 || row == 6 || row == 7) {
        s_9e7bf08[0] = 0;
        PM_PAGE = 0;
        for (int i = 0; i < 4; i++) { PM_SEL(i) = 0; PM_TOP(i) = 0; }
        uint32_t x = 0x43b80000u, y = 0x430a0000u;       /* (368, 138) */
        if (row == 6) {
            PM_PAGE = 1;
            x = 0x42400000u; y = 0x42700000u;            /* (48, 60) */
            for (int32_t va = 0x9e88788; va <= 0x9e88794; va += 4) PM(va) = 0;
        }
        if (row == 7) { x = 0x42800000u; y = 0x42880000u; }   /* (64, 68) */
        if (row == 3) { x = 0x42400000u; y = 0x42c00000u; }   /* (48, 96) */
        s_hand_anim[1] = x; s_hand_anim[2] = y;
        PM(0x9e88780) = 1;
        PM(0x9e8877c)++;
    } else if (row == 4) {                               /* save: +0x3630 = where (1 the town, map 0; 2 the kinds 42..48; 0 all else: gone on with at the world map) */
        uint8_t *s = (uint8_t *)&g_save_slot_dw[(uint32_t)g_slot * 4267u];
        uint8_t w = 0;
        if (s_9dc1024 == 1) {
            if (g_map == 0) w = 1;
            else {
                int32_t k = s_map_kind[(uint32_t)g_map * 1742u];
                if (k >= 42 && k <= 48) w = 2;
            }
        }
        s[0x3630] = w;
        gc1(0x469b18, 0x464950u, (uint32_t)g_slot);
        PM(0x9e88770) = 0;
    } else if (row == 2 || row == 5 || row == 8) {
        s_9e7bf08[1] = row == 5 ? 0 : row == 8 ? 2 : 1;
        PM(0x9e8872c) = 1; PM(0x9e88718) = 0;
        s_hand_anim[0] = 0; s_9e7bf08[0] = 0;
        s_hand_anim[1] = 0x43340000u; s_hand_anim[2] = 0x43640000u;   /* (180, 228) */
    }
}

/* FUN_00469990 */
uint32_t pause_rows_tick(void)
{
    int32_t rows = (int32_t)s_hand_anim[3];
    if (PM(0x9e88770) > 0) {
        int32_t t = ++PM(0x9e88770);
        if (t == 15) pause_row_chosen(PM_ROW);
        else if (t > 15 && PM_ROW != 5) gc0(0x469b9a, 0x458f20u);
    } else if (g_pad[0].edge & 0x10) {
        uint32_t se = 323;
        if (PM_ROW != 4) PM(0x9e88770)++;
        else if (s_op_kind == 1) se = 362;
        else { s_9e7bf08[3] = 60; PM(0x9e88770)++; }
        gc1(0x469c57, SE, se);
    } else if (g_pad[0].edge & 0x20) {
        gc0(0x469bfb, 0x458f20u);
    } else {
        if (g_pad[0].rpt & 4) {
            PM(0x9e88778) = (rows + PM(0x9e88778) - 1) % rows;
            gc1(0x469c29, SE, 326);
        }
        if (g_pad[0].rpt & 8) {
            PM(0x9e88778) = (rows + PM(0x9e88778) + 1) % rows;
            gc1(0x469c57, SE, 326);
        }
    }
    int32_t v = (int32_t)s_9e7bf08[3];
    if (v > 0) s_9e7bf08[3] = (uint32_t)--v;
    return (uint32_t)v;
}

/* the hand beside the page's chosen row */
static void equip_hand(uint32_t site, int32_t page)
{
    float y = (float)((long double)(40 * (PM_SEL(page) - PM_TOP(page))) + (page != 0 ? 60.0f : 138.0f));
    uint32_t yb; __builtin_memcpy(&yb, &y, 4);
    gc2(site, 0x468af0u, page != 0 ? 0x42400000u : 0x43b80000u, yb);   /* x 48 / 368 */
}

/* the item of list row `row` fits: not worn yet, and fewer of its kind worn (the slot itself aside) than it allows */
static int equip_fits(const uint32_t *d, int32_t row)
{
    const int32_t *eq = (const int32_t *)&d[0x3634 / 4], *at = (const int32_t *)&d[0x3648 / 4];
    const int32_t *it = &s_item[149 * s_list_id[row]];
    int worn = 0, n = 0;
    for (int i = 0; i < 5; i++) {
        if (eq[i] == -1) continue;
        if (at[i] == row - 1) worn = 1;
        if (i != PM_SEL(0) && s_item[149 * eq[i] + 1] == it[1]) n++;
    }
    return !worn && n < it[2];
}

/* FUN_00469510 */
void equip_page_tick(void)
{
    uint32_t *d = &g_save_slot_dw[(uint32_t)g_slot * 4267u];
    if (PM(0x9e8876c) > 0) {
        if (++PM(0x9e8876c) == 8) { PM(0x9e8876c) = 0; PM_PAGE = 1; equip_hand(0x46958f, 1); }
    } else if (PM(0x9e8876c) < 0) {
        if (--PM(0x9e8876c) == -8) { PM(0x9e8876c) = 0; PM_PAGE = 0; equip_hand(0x4695e1, 0); }
    } else if (g_pad[0].edge & 0x20) {
        gc1(0x4695fc, SE, 317);
        if (PM_PAGE == 1) { PM_PAGE = 0; equip_hand(0x46963e, 0); }
        else { PM(0x9e88780) = 0; PM(0x9e88770) = 0; }
    } else if (g_pad[0].edge & 0x10) {
        if (PM_PAGE == 1) {
            int32_t row = PM_SEL(1);
            if (row == 0 || equip_fits(d, row)) {
                d[0x3634 / 4 + PM_SEL(0)] = (uint32_t)s_list_id[row];
                d[0x365c / 4 + PM_SEL(0)] = (uint32_t)s_list_at[row];
                d[0x3648 / 4 + PM_SEL(0)] = (uint32_t)(row - 1);
                gc1(0x46975b, SE, 323);
                PM(0x9e8876c) = -1;
                return;
            }
            gc1(0x46977a, SE, 362);
        } else if (d[0x4298 / 4 + PM_SEL(0)] != 0) {     /* a cursed slot (lead) */
            gc1(0x46979a, SE, 362);
        } else {
            gc1(0x4697ac, SE, 323);
            PM(0x9e8876c) = 1;
            return;
        }
    } else {
        int32_t n = PM(0x9e88768), shown = 7;
        if (PM_PAGE == 0) { n = *(const int16_t *)((const uint8_t *)d + 0x24); shown = 3; }
        if ((g_pad[0].rpt & 4) && PM_SEL(PM_PAGE) > 0) {
            gc1(0x469800, SE, 326);
            int32_t p = PM_PAGE;
            if (--PM_SEL(p) - PM_TOP(p) < 0) PM_TOP(p)--;
            equip_hand(0x46987e, p);
        }
        if ((g_pad[0].rpt & 8) && PM_SEL(PM_PAGE) < n - 1) {
            gc1(0x4698ab, SE, 326);
            int32_t p = PM_PAGE;
            if (++PM_SEL(p) - PM_TOP(p) >= shown) PM_TOP(p)++;
            equip_hand(0x46992b, p);
        }
    }
    if (PM(0x9e8876c) == 0 && s_slide > 0.0f) {
        s_slide = (float)((long double)s_slide - 1.0f);
        s_hx = (float)((long double)s_hdx + s_hx);
        s_hy = (float)((long double)s_hdy + s_hy);
    }
}
