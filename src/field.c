/* field.c — src/field.h */
#include "field.h"
#include "gate.h"
#include "scene.h"
#include "retail_data.h"
#include <string.h>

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

RETAIL_STATIC(0x57ce0c, int32_t, s_57ce0c, );      /* nonzero: counts ticks; at 120 → 0 */

/* FUN_0040b0b0: EAX = the timer after its +1 (120 even when it wraps), 0 when off */
uint32_t timer_57ce0c(void)
{
    int32_t t = s_57ce0c;
    if (t == 0) return 0;
    s_57ce0c = ++t;
    if (t == 120) s_57ce0c = 0;
    return (uint32_t)t;
}

RETAIL_STATIC(0x9c5b01c, int32_t, s_map_kind, [1742 * 64]);   /* audio.c: per map (stride 6968 bytes), its kind */
RETAIL_STATIC(0x9dbe5b0, int32_t, s_9dbe5b0, );
RETAIL_STATIC(0x9b273a8, int32_t, s_9b273a8, );

/* FUN_004405d0: the map kind's own tick (boss / stage kinds 8 15 23 31 38 47), then 0x9b273a8 = 1 if 0x9dbe5b0 > 0 */
uint32_t field_kind_tick(void)
{
    switch (s_map_kind[(uint32_t)g_map * 1742u]) {
    case 8: gc0(0x440625, 0x43f270u); break;
    case 15: gc0(0x440602, 0x43f8d0u); break;
    case 23: gc0(0x440610, 0x43fe70u); break;
    case 31: gc0(0x440617, 0x4401f0u); break;
    case 38: gc0(0x440609, 0x43fc60u); break;
    case 47: gc0(0x44061e, 0x43f620u); break;
    default: break;
    }
    int32_t r = s_9dbe5b0;
    if (r > 0) s_9b273a8 = 1;
    return (uint32_t)r;
}

RETAIL_STATIC(0x9c48dbc, int32_t, s_9c48dbc, );
RETAIL_STATIC(0x9c48f44, float, s_9c48f44, );
RETAIL_STATIC(0x9c48f48, float, s_9c48f48, );
RETAIL_STATIC(0x9c48dc4, uint32_t, s_9c48dc4, [6]);
RETAIL_STATIC(0x9b272e8, uint8_t, s_9b272e8, [0x64]);

/* FUN_00437690: the slot's dwords +0x10..+0x1c = 24, 13, 5, 10; 0x46e070; two floats = (float) slot +0xc; clears; EAX 0 */
uint32_t slot_reset_437690(void)
{
    uint32_t *s = &g_save_slot_dw[(uint32_t)g_slot * 4267u];
    s[4] = 24; s[5] = 13; s[6] = 5; s[7] = 10;
    gc0(0x4376cc, 0x46e070u);
    s_9c48dbc = 0;
    float f = (float)(int32_t)s[3];   /* fild; fst / fstp the same st0 */
    s_9c48f44 = f; s_9c48f48 = f;
    memset(s_9c48dc4, 0xff, sizeof s_9c48dc4);
    memset(s_9b272e8, 0, sizeof s_9b272e8);
    return 0;
}

/* FUN_0046e4a0(a, b, c): the three float args are copied as raw dwords (mov) */
RETAIL_STATIC(0x9c48d90, uint32_t, s_9c48d90, );
RETAIL_STATIC(0x9c48d98, uint32_t, s_9c48d98, );
RETAIL_STATIC(0x9c48d9c, uint32_t, s_9c48d9c, [3]);   /* 0.0f ×3 */
RETAIL_STATIC(0x9c48ee4, uint32_t, s_9c48ee4, );
RETAIL_STATIC(0x9b275b0, int32_t, s_9b275b0, );
RETAIL_STATIC(0x9c48c04, int32_t, s_9c48c04, );
RETAIL_STATIC(0x9c48ed4, int32_t, s_9c48ed4, );
RETAIL_STATIC(0x9c48ed0, int32_t, s_9c48ed0, );   /* audio.c: the player state */
RETAIL_STATIC(0x9c48c18, int32_t, s_9c48c18, );
#define PLAYER_OBJ 0x9c48b88u

uint32_t player_set_46e4a0(uint32_t a, uint32_t b, uint32_t c)
{
    s_9c48d90 = a; s_9c48ee4 = c; s_9b275b0 = 1; s_9c48d98 = b;
    s_9c48d9c[0] = 0; s_9c48d9c[1] = 0; s_9c48d9c[2] = 0;
    s_9c48c04 = 0; s_9c48ed4 = 0; s_9c48ed0 = 0; s_9c48c18 = 1;
    return gc2(0x46e502, 0x46c7d0u, PLAYER_OBJ, 0);
}
