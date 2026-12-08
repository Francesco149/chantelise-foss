/* fade.c — the screen fade's state (src/fade.h) */
#include "fade.h"
#include "retail_data.h"

RETAIL_GLOBAL(0x9b27430, int32_t, g_fade_count, );
RETAIL_GLOBAL(0x9b27434, int32_t, g_fade_phase, );
RETAIL_GLOBAL(0x9b27438, int32_t, g_fade_kind, );
RETAIL_GLOBAL(0x52a148, int32_t, g_fade_len, ) = 170;
RETAIL_STATIC(0x9dc0470, fade_cell, s_a, [100]);       /* cleared by both starts */
RETAIL_STATIC(0x9dc0920, fade_cell, s_b, [100]);       /* x = col·64 − 288, y = 216 − row·48, z = 0 */
RETAIL_STATIC(0x9dbe840, const fade_cell, s_va, [100]);   /* fade_close: 30 steps back along these (set elsewhere) */
RETAIL_STATIC(0x9dbed00, const fade_cell, s_vb, [100]);

/* FUN_00458630 */
int32_t fade_tick(void)
{
    int32_t ph = g_fade_phase;
    if (ph == 0) return 0;
    if (ph == 1) {
        int32_t end = g_fade_len + 1;
        if (++g_fade_count > end) g_fade_count = end;
        return end;
    }
    int32_t c = ++g_fade_count;
    if (c > g_fade_len) { g_fade_count = 0; g_fade_phase = 0; }
    return c;
}

/* FUN_00458830 */
int32_t fade_done(void)
{
    if (g_fade_phase != 1) return 0;
    if (g_fade_kind == 2) return g_fade_count == 31;
    return g_fade_count == g_fade_len;
}

/* retail rounds each step through memory (fld / fsub dword / fstp dword): a volatile float store keeps gcc from carrying
 * the 30-step chain in st(i) at the CW's precision */
static inline float sub_f32(float a, float b) { volatile float r = a - b; return r; }

/* the grid both starts lay out: row r (y 216 − 48r: fild, fsubr 216.0f, kept in st0), col c (fild, fsub 288.0f) */
static void grid_reset(int i, int c, int r)
{
    s_a[i].x = 0; s_a[i].y = 0; s_a[i].z = 0;
    s_b[i].x = (float)((double)(c * 64) - 288.0);
    s_b[i].y = (float)(216.0 - (double)(r * 48));
    s_b[i].z = 0;
}

/* FUN_00458680: phase 1 from count 1; each cell starts 30 steps back along its velocity (one float sub + store each) */
int32_t fade_close(int32_t kind, int32_t len)
{
    g_fade_count = 1;
    g_fade_phase = 1;
    g_fade_kind = kind;
    g_fade_len = len;
    for (int r = 0, i = 0; r < 10; r++)
        for (int c = 0; c < 10; c++, i++) {
            grid_reset(i, c, r);
            for (int k = 0; k < 30; k++) {
                s_a[i].x = sub_f32(s_a[i].x, s_va[i].x);
                s_a[i].y = sub_f32(s_a[i].y, s_va[i].y);
                s_a[i].z = sub_f32(s_a[i].z, s_va[i].z);
                s_b[i].x = sub_f32(s_b[i].x, s_vb[i].x);
                s_b[i].y = sub_f32(s_b[i].y, s_vb[i].y);
                s_b[i].z = sub_f32(s_b[i].z, s_vb[i].z);
            }
        }
    return 1200;
}

/* FUN_00458790: phase −1 from count 0 */
int32_t fade_open(int32_t kind, int32_t len)
{
    g_fade_kind = kind;
    g_fade_count = 0;
    g_fade_phase = -1;
    g_fade_len = len;
    for (int r = 0, i = 0; r < 10; r++)
        for (int c = 0; c < 10; c++, i++) grid_reset(i, c, r);
    return 1200;
}
