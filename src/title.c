/* title.c — src/title.h */
#include "title.h"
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
