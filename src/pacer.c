/* pacer.c — the frame pacer and its helpers (WinMain's loop: one pacer_tick per message-loop turn) */
#include "pacer.h"
#include "app.h"
#include "retail_data.h"

RETAIL_GLOBAL(0x9b27620, uint32_t, g_pace_mode, );
RETAIL_GLOBAL(0x9b27624, uint32_t, g_pace_mode_next, );
RETAIL_GLOBAL(0x52bdf0, const uint32_t, g_pace_period, [3]) = { 50, 100, 150 };
RETAIL_GLOBAL(0x9e6dff8, uint32_t, g_pace_now, );
RETAIL_GLOBAL(0x9e6dffc, uint32_t, g_pace_prev, );
RETAIL_GLOBAL(0x9e6e000, uint32_t, g_pace_acc, );
RETAIL_GLOBAL(0x9e6e004, uint32_t, g_pace_rem, );
RETAIL_GLOBAL(0x9e6f684, int32_t, g_app_active, );
RETAIL_GLOBAL(0x9e6f690, int32_t, g_app_flag_next, );
RETAIL_GLOBAL(0x9e6f688, int32_t, g_app_flag, );
RETAIL_GLOBAL(0x9dc0fd0, int32_t, g_load_meter, );
RETAIL_GLOBAL(0x9dbf1b0, char, g_dbg_text, [80 * 0x40]);
RETAIL_STATIC(0x52c0b0, const char, s_fmt_3d, [5]) = "%3d ";
/* the values the debug rows print (names: leads) */
RETAIL_STATIC(0x9e6f660, int32_t, s_dbg_a0, );
RETAIL_STATIC(0x9e6e024, int32_t, s_dbg_a1, );
RETAIL_STATIC(0x9e6f668, int32_t, s_dbg_a2, );
RETAIL_STATIC(0x9e6d808, int32_t, s_dbg_b0, );
RETAIL_STATIC(0x9e6f664, int32_t, s_dbg_b1, );
RETAIL_STATIC(0x9e6f698, void *, s_d3d, );          /* IDirect3D8* (DAT_D3D) */
RETAIL_STATIC(0x9e6f69c, void *, s_d3d_device, );   /* IDirect3DDevice8* */

static uint32_t unbound_u(void) { return 0; }
static void unbound_v(void) {}
static int unbound_sprintf(int site, char *buf, const char *fmt, int32_t v) { (void)site; (void)buf; (void)fmt; (void)v; return 0; }
static void unbound_sleep(int site, uint32_t ms) { (void)site; (void)ms; }
static char s_host_buf[256];
static char *host_buf(int fn) { (void)fn; return s_host_buf; }
/* host builds: no retail behind these (tools/rhost binds the gates) */
pacer_calls g_pacer_calls = { unbound_u, unbound_u, unbound_u, unbound_v, unbound_sprintf, unbound_sleep, host_buf };

/* FUN_00465fb0 */
uint32_t pace_clock_read(void)
{
    return g_pace_now = g_pacer_calls.clock_read();
}

/* FUN_00465fc0: acc = 3·now − 3·prev + rem (mod 2^32) */
void pace_accumulate(void)
{
    g_pace_acc = g_pace_now * 3u - g_pace_prev * 3u + g_pace_rem;
}

/* FUN_00465ff0: rem = acc mod period (unsigned div); prev = now */
void pace_mark(void)
{
    g_pace_rem = g_pace_acc % g_pace_period[g_pace_mode];
    g_pace_prev = g_pace_now;
}

/* FUN_00466020 */
void app_flag_latch(void)
{
    g_app_flag = g_app_flag_next;
}

/* FUN_00466040 */
int app_render(void)
{
    if (!s_d3d) return 0;
    if (!s_d3d_device) return 0;
    g_pacer_calls.scene_draw();   /* 0x45a180 */
    return 1;
}

/* FUN_00466070 */
void load_meter_set(uint32_t after, uint32_t before)
{
    int32_t v = (int32_t)((after - before) * 3u);
    g_load_meter = v > 400 ? 400 : v;
}

/* FUN_00457d20: copies up to 80 bytes of s (to its NUL) into row `row` at column `col` (the NUL is not copied) */
int dbg_text_put(int col, int row, const char *s)
{
    int i;
    for (i = 0; i != 80; i++) {
        char c = s[i];
        if (!c) break;
        g_dbg_text[i + 80 * row + col] = c;
    }
    return i;
}

/* FUN_004660a0 / FUN_00466120: three values formatted "%3d " into one 256-byte stack buffer, each put as a debug row
 * (the buffer: dbg_buf — retail's own frame under rhost; site = which of the six sprintf calls) */
void dbg_counters_a(void)
{
    char *b = g_pacer_calls.dbg_buf(0);
    g_pacer_calls.sprintf3(0, b, s_fmt_3d, s_dbg_a0); dbg_text_put(0, 0x34, b);
    g_pacer_calls.sprintf3(1, b, s_fmt_3d, s_dbg_a1); dbg_text_put(0, 0x35, b);
    g_pacer_calls.sprintf3(2, b, s_fmt_3d, s_dbg_a2); dbg_text_put(0, 0x36, b);
}
void dbg_counters_b(void)
{
    char *b = g_pacer_calls.dbg_buf(1);
    g_pacer_calls.sprintf3(3, b, s_fmt_3d, s_dbg_b0); dbg_text_put(0, 0x37, b);
    g_pacer_calls.sprintf3(4, b, s_fmt_3d, s_dbg_b1); dbg_text_put(0, 0x38, b);
    g_pacer_calls.sprintf3(5, b, s_fmt_3d, g_load_meter); dbg_text_put(0, 0x3a, b);
}

/* FUN_004661a0: latch the mode, read the clock, accumulate; not due (acc < period, unsigned) → maybe Sleep, return 1.
 * Due: mark; clock; active (0 or 2) → latch, mode+1 logic steps, render (0 = no device: return 0), 2 → 1; then
 * clock again → load meter, the debug rows; return 1. */
int pacer_tick(void)
{
    g_pace_mode = g_pace_mode_next;
    pace_clock_read();
    pace_accumulate();
    uint32_t period = g_pace_period[g_pace_mode];
    if (g_pace_acc < period) {
        if (g_pace_acc >= period - 10u) return 1;
        int32_t w = (int32_t)(period - g_pace_acc - 10u);
        if (w > 10) { g_pacer_calls.sleep(0, 5); return 1; }
        if (w > 30) w = 30;
        g_pacer_calls.sleep(1, (uint32_t)(w / 3 + 1));
        return 1;
    }
    pace_mark();
    uint32_t before = g_pacer_calls.clock_before();
    if (g_app_active == 0 || g_app_active == 2) {
        app_flag_latch();
        if (g_pace_mode + 1u != 0)
            for (uint32_t i = 0; i != g_pace_mode + 1u; i++) app_step();
        if (!app_render()) return 0;
        if (g_app_active == 2) g_app_active = 1;
    }
    load_meter_set(g_pacer_calls.clock_after(), before);
    dbg_counters_a();
    dbg_counters_b();
    return 1;
}
