/* worldmap.c — src/worldmap.h */
#include "worldmap.h"
#include "gate.h"
#include "scene.h"
#include "retail_data.h"
#include <string.h>

RETAIL_STATIC(0x52d3d0, int32_t, s_open_n, );          /* rows in s_open */
RETAIL_STATIC(0x52d3d4, const float, s_place_xy, [12][2]);
RETAIL_STATIC(0x52d4a4, const int32_t, s_place, [12 * 34 + 24]);   /* 34 dwords a place: [4 · door] the door's map kind (door 1..), [4] the place's own, [5] −2: no doors */
RETAIL_STATIC(0x9e887ac, int32_t, s_open, [12]);       /* the places shown */
RETAIL_STATIC(0x9e8891c, float, s_wm_t, );
RETAIL_STATIC(0x9e88920, int32_t, s_wm_go, );          /* 1: chosen, fading out */
RETAIL_STATIC(0x9e88924, int32_t, s_9e88924, );
RETAIL_STATIC(0x9e88928, int32_t, s_wm_place, );
RETAIL_STATIC(0x9e8892c, int32_t, s_wm_door, );        /* 0 = from the start */
RETAIL_STATIC(0x9e88930, int32_t, s_wm_win, );         /* the door window: 1 opening / open, 2 closing */
RETAIL_STATIC(0x9e88934, int32_t, s_wm_win_t, );       /* 0..8 */
RETAIL_STATIC(0x9c5b01c, int32_t, s_map_kind, [1742 * 64]);
RETAIL_STATIC(0x9b2741c, int32_t, s_op_kind, );
RETAIL_STATIC(0x9b272b0, int32_t, s_practice, [4]);    /* b0, b4, b8 (Survival Dungeon? lead), bc */
RETAIL_STATIC(0x9b272c4, int32_t, s_9b272c4, );
RETAIL_STATIC(0x9b27608, int32_t, s_force_map, );      /* −1: none (lead: debug) */

#define HAND_SET 0x430740u
#define HAND_MOVE 0x4307b0u
#define SE 0x47b710u

static uint32_t fbits(float f) { uint32_t u; memcpy(&u, &f, 4); return u; }
/* the hand beside a place; s: scaled */
static void hand(uint32_t site, uint32_t callee, int32_t p, float k)
{
    float y = (float)(((long double)s_place_xy[p][1] + 28.0f) * k), x = (float)(((long double)s_place_xy[p][0] - 16.0f) * k);
    gc2(site, callee, fbits(x), fbits(y));
}

/* FUN_00476da0 */
uint32_t worldmap_init(int32_t how)
{
    uint32_t *sd = &g_save_slot_dw[(uint32_t)g_slot * 4267u];
    const uint8_t *s = (const uint8_t *)sd;
    int32_t k = s_map_kind[(uint32_t)g_map * 1742u];
    if (k >= 0) s_wm_place = 0;
    if (k >= 1) s_wm_place = 1;
    if (k >= 2 && k <= 49) s_wm_place = 2 + (k - 2) / 8;
    if (s_practice[2] != 0) s_wm_place = 8;
    for (int i = 0; i < 5; i++)
        if (sd[0x3634 / 4 + i] == 50) sd[0x4298 / 4 + i] = 0;
    s_wm_go = 0; s_9e88924 = 0; s_wm_win_t = 0; s_wm_win = 0;
    gc0(0x476ebb, 0x479030u);
    s_wm_t = 0.0f;
    hand(0x476ef1, HAND_SET, s_wm_place, 1.0f);
    int32_t n;
    if (how == 1) {
        hand(0x476f31, HAND_SET, 1, 0.7f);
        n = 1;
        s_open[0] = 11;
        s_wm_place = 11;
    } else {
        hand(0x476fd5, HAND_SET, s_wm_place, 1.0f);
        n = 2;
        s_open[0] = 0; s_open[1] = 1;
    }
    if (how == 0) {
        for (int i = 0; i < 7; i++) if (s[0x37b4 + i] == 1) s_open[n++] = i + 2;
    } else {
        for (int i = 0; i < 5; i++) if (s[0x37b4 + i] == 1) s_open[n++] = i + 2;
        for (int i = 0; i < n; i++) if (s_open[i] == 7) s_open[i] = 10;
    }
    s_open_n = n;
    if (s[0x379f] != 0) s_open_n = 9;
    return gc0(0x476fa9, 0x437690u);   /* tail jmp */
}

static void chosen(void)
{
    g_scene = 1;
    gc0(0x47757d, 0x45fbc0u);
    int32_t d = s_wm_door, p = s_wm_place;
    s_practice[2] = 0;
    if (d != 0) {
        s_9b272c4 = d - 1;
        s_practice[0] = 1;
        if (p == 1) {
            g_map = 1;
            if (d - 1 < 2) s_practice[0] = 2;
        } else g_map = (int32_t)gc1(0x477626, 0x468770u, (uint32_t)s_place[34 * p + 4 * d]);
    } else if (p == 8) {
        s_practice[0] = 1; s_practice[1] = 0; s_practice[2] = 1; s_practice[3] = 0;
        gc0(0x4775b3, 0x477430u);
        g_map = (int32_t)gc0(0x4775b8, 0x477510u);
        gc0(0x4775c2, 0x479060u);
    } else {
        g_map = p;
        s_practice[0] = 0;
        g_map = (int32_t)gc1(0x477626, 0x468770u, (uint32_t)s_place[34 * p + 4]);
    }
    if (s_force_map != -1) g_map = s_force_map;
    gc0(0x477642, 0x447d90u);
    gc0(0x477647, 0x437710u);
    gc2(0x47764f, 0x458790u, 0, 17);
    gc0(0x477657, 0x458b10u);
}

static void door_window(const uint8_t *s)
{
    if (s_wm_win == 1) {
        if (s_wm_win_t < 8) s_wm_win_t++;
    } else if (--s_wm_win_t == 0) {
        s_wm_win = 0;
        return;
    }
    if (s_wm_win_t != 8) return;
    uint16_t e = g_pad[0].edge;
    if (e & 0x10) {
        if (s[0x37af] != 0 && s_wm_place == 1 && s_wm_door != 3) { gc1(0x4776be, SE, 362); return; }
        gc1(0x4776e0, SE, 323);
        s_wm_go = 1;
        gc2(0x4776ee, 0x458680u, 0, 17);
    } else if (e & 0x20) {
        gc1(0x477704, SE, 317);
        s_wm_win = 2;
        hand(0x477739, HAND_MOVE, s_wm_place, 1.0f);
    } else gc0(0x477746, 0x477030u);
}

/* FUN_00477530 */
uint32_t worldmap_tick(void)
{
    const uint8_t *s = (const uint8_t *)&g_save_slot_dw[(uint32_t)g_slot * 4267u];
    s_op_kind = 0;
    if (s_wm_go != 0) {
        if (gc0(0x477565, 0x458830u) != 0) chosen();
    } else if (s_wm_win > 0) {
        door_window(s);
    } else if (s_wm_t > 10.0f) {
        if (g_pad[0].edge & 0x10) {
            s_wm_door = 0;
            if (s_place[34 * s_wm_place + 5] == -2) {
                s_wm_go = 1;
                gc2(0x477797, 0x458680u, 0, 17);
                gc1(0x4777a4, SE, 323);
            } else {
                s_wm_win = 1;
                gc2(0x4777bf, HAND_MOVE, 0x43600000u, 0x43080000u);   /* (224, 136) */
                gc1(0x4777cc, SE, 323);
            }
        } else gc1(0x4777d4, 0x477260u, 0);
    }
    uint32_t r = gc0(0x4777dc, 0x430770u);
    s_wm_t = (float)((long double)s_wm_t + 1.0f);
    return r;
}

RETAIL_STATIC(0x9b27298, int32_t, s_9b27298, );
RETAIL_STATIC(0x52d434, const int32_t, s_grid, [2 * 15]);   /* two 3 x 5 grids of places, -1: none (the second one's last two overlap s_place's unused head) */

/* FUN_00477030 */
void worldmap_door_input(void)
{
    const uint8_t *s = (const uint8_t *)&g_save_slot_dw[(uint32_t)g_slot * 4267u];
    int32_t p = s_wm_place, n = 2, all = s_place[34 * p + 35];
    for (int32_t i = 0; i != all - 1; i++)
        if (s[0x379f] != 0 || s[0x3a70 + s_place[34 * p + 4 + 4 * i]] != 0) n++;
    if (n > all) n = all;
    float x = 224.0f, dy = 0.0f;
    if (g_scene == 11 || s_9b27298 != 0) { x = 112.0f; dy = -32.0f; n--; }
    if (p == 8 || n <= 1) return;
    if (g_pad[0].rpt & 4) s_wm_door = (s_wm_door + n - 1) % n;
    else if (g_pad[0].rpt & 8) s_wm_door = (s_wm_door + n + 1) % n;
    else return;
    gc2(0x477160, HAND_MOVE, fbits(x), fbits((float)((long double)(32 * s_wm_door) + dy + 136.0f)));
    gc1(0x47716a, SE, 326);
}

/* FUN_00477230 */
int32_t worldmap_is_open(int32_t place)
{
    for (int32_t i = 0; i != s_open_n; i++) if (s_open[i] == place) return 1;
    return 0;
}

/* FUN_00477260: from the current place in the pad's direction; left / right that finds nothing tries the next row down */
void worldmap_place_input(int32_t alt)
{
    uint16_t r = g_pad[0].rpt;
    int32_t dx = 0, dy = 0;
    if (r & 2) dx = -1;
    else if (r & 1) dx = 1;
    else if (r & 4) dy = -1;
    else if (r & 8) dy = 1;
    else return;
    const int32_t *g = &s_grid[15 * alt];
    int32_t at = 0;
    while (g[at] != s_wm_place) if (++at == 15) return;
    int32_t c0 = at % 3, r0 = at / 3, c = c0, w = r0;
    for (int pass = 0; ; pass++) {
        for (int k = 0; k != 5; k++) {
            c = (dx + c + 3) % 3;
            w = (dy + w + 5) % 5;
            int32_t id = g[3 * w + c];
            if (id == -1 || gc1(0x47733b, 0x477230u, (uint32_t)id) == 0) continue;
            if ((c0 == c && r0 == w) || id == g[at]) continue;
            s_wm_place = id;
            hand(0x4773b9, HAND_MOVE, id, alt != 0 ? 0.7f : 1.0f);
            gc1(0x4773c3, SE, 326);
            return;
        }
        if (pass != 0 || dx == 0) return;
        c = c0; w = (r0 + 6) % 5;
    }
}
