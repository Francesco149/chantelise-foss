/* field.c — src/field.h */
#include "field.h"
#include "gate.h"
#include "retail_data.h"

RETAIL_STATIC(0x57cdd8, int32_t, s_bubble_t, );    /* nonzero: a bubble is up; counts ticks */
RETAIL_STATIC(0x57cddc, int32_t, s_bubble_t2, );
RETAIL_STATIC(0x57cdd4, int32_t, s_bubble_auto, ); /* 1: bubble 1 closes itself at 180 */
RETAIL_STATIC(0x57c9a0, int32_t, s_bubble_end, );  /* > 0: counts to 10, then both timers clear */
RETAIL_STATIC(0x57cdf0, int32_t, s_57cdf0, );      /* > 0: counts past s_57cdf4, then 0 */
RETAIL_STATIC(0x57cdf4, int32_t, s_57cdf4, );
RETAIL_STATIC(0x9dbe61c, int32_t, s_evt_on, );
RETAIL_STATIC(0x9dbe5ec, uint32_t, s_evt_5ec, );
RETAIL_STATIC(0x9dbe600, uint32_t, s_evt_600, [3]);
RETAIL_STATIC(0x9dbe620, uint32_t, s_evt_620, [3]);

/* FUN_00440690 */
uint32_t field_tick(void)
{
    gc0(0x440690, 0x46dee0u);
    gc0(0x440695, 0x42d050u);
    gc0(0x44069a, 0x43a990u);
    gc0(0x44069f, 0x40d2e0u);
    return gc0(0x4406a4, 0x4405d0u);   /* tail jmp */
}

/* FUN_004076a0 */
uint32_t bubble_tick(void)
{
    if (s_bubble_t != 0) {
        int32_t t = ++s_bubble_t;
        s_bubble_t2++;
        if (s_bubble_auto == 1 && t == 180) gc1(0x4076d3, 0x407140u, 1);   /* recet lead: speech_bubble_close */
        if (s_bubble_end > 0 && ++s_bubble_end == 10) { s_bubble_end = 0; s_bubble_t = 0; s_bubble_t2 = 0; }
    }
    if (s_57cdf0 > 0 && ++s_57cdf0 > s_57cdf4) s_57cdf0 = 0;
    return gc0(0x407720, 0x40b0b0u);
}

/* FUN_00447490 */
uint32_t evt_447490(void)
{
    if (s_evt_on == 0) return 0;
    gc3(0x4474ad, 0x447400u, s_evt_620[0], s_evt_620[1], s_evt_620[2]);
    return gc3(0x4474c6, 0x46e4a0u, s_evt_600[0], s_evt_600[1], s_evt_5ec);
}

/* FUN_0045fff0 */
uint32_t tex_free8(void)
{
    return gc1(0x45fff2, 0x45e2a0u, 8);
}
