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

RETAIL_STATIC(0x9e8bc78, int32_t, s_item, [149 * 512]);   /* item table, 596 bytes each: +0 the amount, +4 the kind (size: not RE'd) */

/* FUN_00469c90: an equipped item's amount onto the bonus row; EAX as retail leaves it */
uint32_t item_bonus_469c90(int32_t id, int32_t *b)
{
    if (id == -1) return 0xffffffffu;
    const int32_t *it = &s_item[149 * id];
    uint32_t off = (uint32_t)id * 596u;
    switch (it[1]) {
    case 2: b[0] += it[0]; return (uint32_t)(uintptr_t)b;
    case 3: b[1] += it[0]; return off;
    case 4: b[2] += it[0]; return (uint32_t)it[0];
    case 5: b[3] += it[0]; return off;
    case 100: b[1] += it[0]; b[3] += it[0]; return (uint32_t)it[0];
    default: return off;
    }
}

RETAIL_STATIC(0x9c48efc, uint32_t, s_eq, [18]);     /* 0x9c48efc..0x9c48f40: [0] 0.1f, [1..6] flags, [7..12] 24 byte flags, [13] 5 / 15 / 30,
                                                     * [14..17] the slot's 4 stats (+0x10..) + the bonus row */
RETAIL_STATIC(0x9e88798, int32_t, s_9e88798, );
#define EQ_B(va) (((uint8_t *)s_eq)[(va) - 0x9c48efcu])

/* FUN_0046e070: the 5 equipped items' (slot +0x3634) effects; EAX 16 */
uint32_t equip_update_46e070(void)
{
    const uint32_t *s = &g_save_slot_dw[(uint32_t)g_slot * 4267u];
    int32_t *b = (int32_t *)(void *)g_gate.buf(0x46e070u);
    memset(b, 0, 16);
    memset(s_eq, 0, 13 * 4);
    s_9e88798 = 0;
    s_eq[13] = 5;
    for (int i = 0; i < 5; i++) {
        const uint32_t *e = &s[0x3634 / 4 + i];
        gc2(0x46e191, 0x469c90u, *e, (uint32_t)(uintptr_t)b);
        int32_t id = (int32_t)*e;
        switch (id) {
        case 32: s_eq[0] = 0x3dcccccdu; break;
        case 33: s_eq[1] = 1; break;
        case 34: s_eq[2] = 1; break;
        case 35: s_eq[3] = 1; break;
        case 40: if ((int32_t)s_eq[13] < 15) s_eq[13] = 15; break;
        case 41: if ((int32_t)s_eq[13] < 30) s_eq[13] = 30; break;
        case 44: s_eq[6] = 1; break;
        case 48: s_eq[4] = 1; break;
        case 49: EQ_B(0x9c48f18) = 1; break;
        case 51: s_eq[5] = 1; break;
        case 56: EQ_B(0x9c48f24) = 1; break;
        case 57: EQ_B(0x9c48f22) = 1; break;
        case 58: EQ_B(0x9c48f23) = 1; break;
        case 59: EQ_B(0x9c48f25) = 1; break;
        case 60: EQ_B(0x9c48f26) = 1; break;
        case 61: EQ_B(0x9c48f27) = 1; break;
        case 64: EQ_B(0x9c48f19) = 1; break;
        case 65: EQ_B(0x9c48f1a) = 1; break;
        case 66: EQ_B(0x9c48f1b) = 1; break;
        case 67: EQ_B(0x9c48f1c) = 1; break;
        case 68: EQ_B(0x9c48f1e) = 1; break;
        case 69: EQ_B(0x9c48f1d) = 1; break;
        case 70: EQ_B(0x9c48f1f) = 1; break;
        case 71: EQ_B(0x9c48f20) = 1; break;
        case 72: case 73: case 74: case 75: case 76: case 77: case 78: case 79:
            EQ_B(0x9c48f21) = (uint8_t)(id - 71); break;
        case 120: EQ_B(0x9c48f2a) = 1; break;
        case 121: EQ_B(0x9c48f28) = 1; break;
        case 122: EQ_B(0x9c48f29) = 1; break;
        case 123: EQ_B(0x9c48f2b) = 1; break;
        case 124: EQ_B(0x9c48f2e) = 1; break;
        case 125: EQ_B(0x9c48f2c) = 1; break;
        case 126: EQ_B(0x9c48f2d) = 1; break;
        case 127: EQ_B(0x9c48f2f) = 1; break;
        default: break;
        }
    }
    for (int i = 0; i < 4; i++) s_eq[14 + i] = s[4 + i] + (uint32_t)b[i];
    return 16;
}

RETAIL_STATIC(0x9dc0fdc, int32_t, s_hold, );         /* scene.c: the loader busy flag */
RETAIL_STATIC(0x9dc0fec, int32_t, s_warp, [4]);      /* scene.c: request, map, fade, nofade */

/* FUN_00458c70: a map change request (map-exits.md), ignored while loading */
uint32_t map_warp_458c70(int32_t to, int32_t fade, int32_t nofade)
{
    int32_t h = s_hold;
    if (h != 0) return (uint32_t)h;
    s_warp[2] = fade;
    gc2(0x458c85, 0x458680u, (uint32_t)fade, 17);
    s_warp[1] = to; s_warp[0] = 1; s_warp[3] = nofade;
    return (uint32_t)to;
}

/* FUN_00407140 (recet lead speech_bubble_close): loud = with SE 372 */
uint32_t bubble_close(uint32_t loud)
{
    s_bubble_end = 1;
    return loud == 0 ? 0 : gc1(0x407157, 0x47b710u, 372);
}

RETAIL_STATIC(0x9c48dc4, int32_t, s_stones, [17]);   /* [0..5] lead: the stone queue (−1 empty), [16] 0x9c48e04 how many were just spent */

/* FUN_0046ea50: the spent stones (0x9c48dd8[..]) back in at the front while the six aren't full; EAX dead */
void stones_back_46ea50(void)
{
    int32_t n = s_stones[16];
    if (n <= 0) return;
    for (int32_t i = 0; i != n; i++) {
        int c = 0;
        for (int k = 0; k < 6; k++) c += s_stones[k] >= 0;
        if (c >= 6) continue;
        for (int k = 5; k > 0; k--) s_stones[k] = s_stones[k - 1];
        n = s_stones[16];
        s_stones[0] = s_stones[5 + (n - i)];
    }
}

RETAIL_STATIC(0x57cde0, int32_t, s_57cde0, [3]);
RETAIL_STATIC(0x57c9a4, uint8_t, s_bub, [0x430]);   /* 4 rows of 256 chars, then 0x57cda4 x, a8 y, c4 the row count, d0 = 1 (one object: a 5th row runs into them) */
#define BUB_I(va) (*(int32_t *)(void *)&s_bub[(va) - 0x57c9a4])

/* FUN_00407070 */
uint32_t bubble_open(uint32_t x, uint32_t y, uint32_t unused, const char *text)
{
    int32_t up = s_bubble_t2;
    s_57cde0[0] = 0; s_57cde0[1] = 0; s_57cde0[2] = 0;
    s_bubble_auto = 0;
    s_bubble_t = 1;
    if (up == 0) s_bubble_t2 = 1;
    gc1(0x4070b4, 0x47b710u, up == 0 ? 372 : 370);
    BUB_I(0x57cda8) = (int32_t)y; BUB_I(0x57cda4) = (int32_t)x;
    BUB_I(0x57cdd0) = 1;
    s_bubble_end = 0;
    BUB_I(0x57cdc4) = 0;
    uint32_t row = 0, col = 0;
    for (int32_t i = 0; i < 256; i++) {
        uint8_t c = (uint8_t)text[i];
        if (c == 0) break;
        if (c == '<') {
            i += 3;
            s_bub[256 * row++ + col] = 0;
            BUB_I(0x57cdc4) = (int32_t)row;
            col = 0;
        } else s_bub[256 * row + col++] = c;
    }
    s_bub[256 * row + col] = 0;
    BUB_I(0x57cdc4) = (int32_t)row + 1;
    return col;
}
