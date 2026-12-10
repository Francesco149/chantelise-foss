/* ending.c — src/ending.h */
#include "ending.h"
#include "gate.h"
#include "scene.h"
#include "retail_data.h"

RETAIL_STATIC(0x57fd10, int32_t, s_staff_t, );   /* the staff roll's tick (0x41b0c0 counts it) */

/* FUN_0041b070 */
uint32_t staff_roll_start(void)
{
    gc0(0x41b070, 0x479030u);
    s_staff_t = 0;
    return gc2(0x41b089, 0x430740u, 0x42000000u, 0xc2800000u);   /* (32.0f, −64.0f) */
}

/* FUN_0041b0a0 */
int32_t staff_roll_done(void) { return s_staff_t >= 6240; }

RETAIL_STATIC(0x9e9f234, int32_t, s_seen, );      /* nonzero: straight to the title, no prompt (lead: the credits from the title menu) */
RETAIL_STATIC(0x9c5a95c, uint16_t, s_unlock_a, );   /* title.c */
RETAIL_STATIC(0x4df864, const char, s_ask, [24]) = "Save your victory data?";
#define A(p) ((uint32_t)(uintptr_t)(p))

static uint32_t to_title(uint32_t site_free, uint32_t site_load, uint32_t site_fade)
{
    g_scene = 0;
    gc0(site_free, 0x45fd50u);
    gc0(site_load, 0x458b10u);
    return gc2(site_fade, 0x458790u, 0, 60);
}

/* FUN_0041b0c0 */
uint32_t staff_roll_tick(void)
{
    int32_t t = s_staff_t;
    if (t < 6240) {
        uint16_t h = g_pad[0].held;
        for (int n = h & 0x40 ? 40 : h & 0x20 ? 10 : 1; n != 0; n--) {
            if (t == 6120) { gc2(0x41b107, 0x458680u, 0, 120); t = s_staff_t; }
            if (t < 6240) s_staff_t = ++t;
        }
        return (uint32_t)t;
    }
    if (t < 6244) {
        if (s_seen != 0) return to_title(0x41b147, 0x41b14c, 0x41b155);
        if (t == 6242) { gc3(0x41b172, 0x447400u, 6, 4, 1); t = s_staff_t; }
        if (t == 6243) { gc3(0x41b190, 0x447400u, 6, 5, 1); t = s_staff_t; }
        return (uint32_t)(s_staff_t = t + 1);
    }
    if (t == 6244) {
        char *b = g_gate.buf(0x41b0c0u);
        gc0(0x41b19c, 0x406310u);
        gc2(0x41b1ab, 0x4c238fu, A(b), A(s_ask));
        gc1(0x41b1b5, 0x4798f0u, A(b));
    } else if (t == 6246) {
        if (gc0(0x41b1c6, 0x458830u) == 0) return 0;
        return to_title(0x41b1dd, 0x41b1e2, 0x41b1eb);
    } else {
        uint32_t pick = gc1(0x41b1fd, 0x479930u, 0), r = gc0(0x41b207, 0x430770u);
        if (pick != 1 && pick != 2) return r;
        uint32_t to = 0xffffffffu;
        s_unlock_a = 1;
        if (pick == 1) {
            ((uint8_t *)&g_save_slot_dw[(uint32_t)g_slot * 4267u])[0x37e5] = 1;
            to = (uint32_t)g_slot;
        }
        gc1(0x41b250, 0x464950u, to);
        gc2(0x41b259, 0x458680u, 0, 120);
    }
    return (uint32_t)++s_staff_t;
}
