/* menu.c — src/menu.h */
#include "menu.h"
#include "gate.h"
#include "scene.h"
#include "retail_data.h"

#define MENU_RESET 0x479030u
#define ITEM_LIST 0x478ee0u   /* (all): the slot's items → 0x9e889d8 (id, count) pairs */

RETAIL_STATIC(0x9e88718, int32_t, s_pm, [27]);           /* the pause menu's state, 0x9e88718..0x9e88780 */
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
