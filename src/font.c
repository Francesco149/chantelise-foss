/* font.c — src/font.h */
#include "font.h"
#include "pacer.h"
#include "gate.h"
#include "retail_data.h"

RETAIL_STATIC(0x9e6e04c, glyph_slot, s_glyph, [200]);
RETAIL_STATIC(0x52c140, const char, s_fmt_total, [10]) = "TOTAL %3d";
RETAIL_STATIC(0x52c14c, const char, s_fmt_blank, [10]) = "         ";
RETAIL_STATIC(0x52c158, const char, s_fmt_over, [10]) = "OVER FONT";

#define SPRINTF 0x4c238fu
#define A(p) ((uint32_t)(uintptr_t)(p))

/* FUN_004664c0 */
int32_t font_stats(void)
{
    int32_t used = 0, pick = -1, i;
    for (i = 0; i < 200; i++)
        if (s_glyph[i].used != 0) { used++; s_glyph[i].age++; }
    for (i = 0; i < 200 && s_glyph[i].used != 0; i++) {}
    if (i < 200) pick = i;
    else
        for (i = 0; i < 200; i++)
            if (s_glyph[i].age >= 2) { pick = i; break; }
    char *b = g_gate.buf(0x4664c0u);
    if (pick == -1) gc3(0x466536, SPRINTF, A(b), A(s_fmt_over), (uint32_t)pick);
    else gc3(0x46654d, SPRINTF, A(b), A(s_fmt_blank), (uint32_t)pick);
    dbg_text_put(30, 0, b);
    gc3(0x46656e, SPRINTF, A(b), A(s_fmt_total), (uint32_t)used);
    return dbg_text_put(30, 1, b);
}

RETAIL_STATIC(0x9b277b0, uint8_t, s_font_mode, );    /* 0x4643f0: chante.ini fontmode1 << 1 | fontmode2 */
RETAIL_STATIC(0x52bda0, int32_t, s_screen_w, );      /* 640 */
RETAIL_STATIC(0x4df2a8, int32_t, s_font_h, );        /* CreateFont's cHeight */
RETAIL_STATIC(0x4df2ac, int32_t, s_font_weight, );   /* … cWeight */
RETAIL_STATIC(0x57c990, int32_t, s_font_bad, );      /* 1: D3DXCreateFont failed */
RETAIL_STATIC(0x9e6f69c, uint32_t, s_device, );
RETAIL_STATIC(0x57cdd0, int32_t, s_57cdd0, );
RETAIL_STATIC(0x9e0c30c, int32_t, s_9e0c30c, );
#define FONT_OBJ 0x539d68u
#define FONT_MAKE 0x405ef0u   /* thiscall (device, 0, height): CreateFontA + D3DXCreateFont */

static int32_t ftol(long double x) { return (int32_t)(int64_t)x; }   /* __ftol: chop, low dword */
static long double font_h(void) { return (long double)(int32_t)((uint32_t)s_screen_w * 22u) * 0.0015625f; }   /* 22 px at 640 */

/* FUN_00405e60 */
uint32_t font_make(void)
{
    s_font_bad = 0;
    gct3(0x405e7f, FONT_MAKE, FONT_OBJ, s_device, 0, (uint32_t)s_font_h);
    for (int i = 10; i != 0; i--)
        if (s_font_bad != 0) {
            s_font_bad = 0;
            gct3(0x405eb0, FONT_MAKE, FONT_OBJ, s_device, 0, (uint32_t)s_font_h);
        }
    if (s_font_bad != 0) return 1;
    s_57cdd0 = 1;
    s_9e0c30c = 1;
    return 0;
}

/* FUN_00406310: the menu font; remade even when nothing changed. EAX dead (mode 0 leaves the caller's) */
uint32_t font_menu(void)
{
    uint8_t m = s_font_mode;
    if (m & 1) {
        long double h = font_h();
        if ((long double)s_font_h == h && s_font_weight == 100) return gc0(0x4063a2, 0x405e60u);
        s_font_h = ftol(h);
        s_font_weight = 100;
        if (gc0(0x406365, 0x405e60u) != 0) {
            s_font_h = ftol(font_h() - 1.0f);
            return gc0(0x406399, 0x405e60u);
        }
    } else {
        if (!(m & 2)) return 0;
        s_font_h = 40;
        s_font_weight = 200;
    }
    return gc0(0x4063c1, 0x405e60u);
}

/* FUN_00406150: the message font. Mode 2 compares the int height with 22 · 640 · 0.0015625f = 22.0000003…: never equal, so it is remade
 * every call (engine-quirks.md 7). A failed make leaves the height one less, not retried here */
void font_message(void)
{
    uint8_t m = s_font_mode;
    if (m & 2) {
        long double h = font_h();
        if ((long double)s_font_h == h && s_font_weight == 100) return;
        s_font_h = ftol(h);
        s_font_weight = 100;
        if (gc0(0x4061a9, 0x405e60u) != 0) s_font_h = ftol(font_h() - 1.0f);
    } else if ((m & 1) && (s_font_h != 60 || s_font_weight != 200)) {
        s_font_h = 60;
        s_font_weight = 200;
        if (gc0(0x40620a, 0x405e60u) != 0) s_font_h = 59;
    }
}
