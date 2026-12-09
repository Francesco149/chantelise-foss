/* title.c — src/title.h */
#include "title.h"
#include "gate.h"
#include "retail_data.h"

RETAIL_STATIC(0x9e9f204, int32_t, s_9e9f204, );
RETAIL_STATIC(0x9e9f208, int32_t, s_9e9f208, );
RETAIL_STATIC(0x5319d4, int32_t, s_bgm_pick, );                /* retail .data: −1 */
RETAIL_STATIC(0x5319dc, const int32_t, s_bgm_tab, [16]);        /* 8-byte records, the id first (size: not RE'd) */

/* FUN_0047c610 */
int32_t title_bgm_select(void)
{
    if (s_9e9f204 == 10 && s_9e9f208 == 4) return s_bgm_tab[2 * s_bgm_pick];
    return -1;
}

RETAIL_STATIC(0x9e9f1fc, int32_t, s_title_idle, );     /* scene.c / audio.c: title idle counter */
RETAIL_STATIC(0x9e9f22c, int32_t, s_9e9f22c, );
RETAIL_STATIC(0x9e9f200, int32_t, s_9e9f200, [11]);    /* 0x9e9f200..0x9e9f228 (holds s_9e9f204 / s_9e9f208) */
RETAIL_STATIC(0x9e9f1d8, int32_t, s_menu_item, [7]);   /* the title menu's rows (item ids) */
RETAIL_STATIC(0x9e9f1f4, int32_t, s_menu_n, );
RETAIL_STATIC(0x9e9f1d4, float, s_menu_dy, );
RETAIL_STATIC(0x9c5a95c, uint16_t, s_unlock_a, );      /* lead: cleared-game unlocks (leg 19: Event Player / Jukebox) */
RETAIL_STATIC(0x9c5a95e, uint8_t, s_unlock_b, );
RETAIL_STATIC(0x5319b8, const uint32_t, s_menu_x, ) = 0x435c0000u;   /* 220.0f, passed raw */
#define K_270 270.0f   /* 0x4d5b6c */

/* FUN_0047c4f0 */
uint32_t title_menu_init(void)
{
    s_title_idle = 0; s_9e9f22c = 0;
    for (int i = 0; i < 11; i++) s_9e9f200[i] = 0;
    gc0(0x47c541, 0x479030u);
    gc0(0x47c546, 0x4648b0u);
    s_menu_item[0] = 0; s_menu_item[1] = 1; s_menu_item[2] = 2;
    int32_t n = 3;
    if (s_unlock_a != 0) { s_menu_item[3] = 3; s_menu_item[4] = 6; n = 5; }
    if (s_unlock_b != 0) s_menu_item[n++] = 4;
    s_menu_item[n++] = 5;
    s_menu_n = n;
    s_menu_dy = n == 4 ? 22.0f : n == 5 ? 11.0f : n == 7 ? -30.0f : 0.0f;
    float y = (float)((long double)s_menu_dy + K_270);
    uint32_t yb; __builtin_memcpy(&yb, &y, 4);
    return gc2(0x47c600, 0x430740u, s_menu_x, yb);
}
