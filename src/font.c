/* font.c — src/font.h */
#include "font.h"
#include "pacer.h"
#include "gate.h"
#include "scene.h"
#include "com.h"
#include "sysapi.h"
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

RETAIL_STATIC(0x57c994, uint32_t, s_hdc, );
RETAIL_STATIC(0x57c998, uint32_t, s_hfont, );
RETAIL_STATIC(0x57c99c, uint32_t, s_hfont_old, );
RETAIL_STATIC(0x4df2a4, int32_t, s_face, );
RETAIL_STATIC(0x4df288, const char *const, s_faces, [6]);   /* [4] in .data; only the debug font menu 0x4064a0 changes the index */

/* FUN_00405ef0: the DC is never deleted; a D3DXCreateFont failure leaks the font too (selected) */
uint32_t font_create(uint32_t obj, uint32_t device, uint32_t unused, int32_t height)
{
    s_hdc = g_sys.CreateCompatibleDC(0);
    uint32_t f = g_sys.CreateFontA(height, s_font_weight, 0x80, 2, 0x41, s_faces[s_face]);
    s_hfont = f;
    if (f == 0) return 0;
    s_hfont_old = g_sys.SelectObject(s_hdc, f);
    uint32_t *o = (uint32_t *)(uintptr_t)(obj + 4);
    if (*o != 0) {
        gc1(0x405f63, COM_FN(uint32_t, (void *)(uintptr_t)*o, 8), *o);   /* ID3DXFont::Release: retail's own D3DX code */
        *o = 0;
    }
    uint32_t hr = gc3(0x405f78, 0x4932cfu, device, s_hfont, obj + 4);   /* stdcall */
    if ((int32_t)hr < 0) { s_font_bad = 1; return hr; }
    g_sys.SelectObject(s_hdc, s_hfont_old);
    return g_sys.DeleteObject(s_hfont);
}

RETAIL_STATIC(0x9dc0fc8, int32_t, s_dbg_font, );     /* retail never writes it: the body below is unreachable (code-read port, unverified) */
RETAIL_STATIC(0x57c988, int32_t, s_dbg_row, );       /* 0 face, 1 size, 2 weight, 3..8 colours */
RETAIL_STATIC(0x4df2b0, int32_t, s_font_rgb, [6]);   /* R G B, shadow R G B */
RETAIL_STATIC(0x4df334, const char, s_fmt_cur, [2]) = ">";
RETAIL_STATIC(0x4df338, const char, s_fmt_sb, [8]) = "SB %3d ";
RETAIL_STATIC(0x4df340, const char, s_fmt_sg, [8]) = "SG %3d ";
RETAIL_STATIC(0x4df348, const char, s_fmt_sr, [8]) = "SR %3d ";
RETAIL_STATIC(0x4df350, const char, s_fmt_b, [8]) = "B  %3d ";
RETAIL_STATIC(0x4df358, const char, s_fmt_g, [8]) = "G  %3d ";
RETAIL_STATIC(0x4df360, const char, s_fmt_r, [8]) = "R  %3d ";
RETAIL_STATIC(0x4df368, const char, s_fmt_bold, [11]) = "BOLD %3d  ";
RETAIL_STATIC(0x4df374, const char, s_fmt_size, [9]) = "SIZE %3d";
RETAIL_STATIC(0x4df380, const char, s_fmt_font, [9]) = "FONT %3d";
RETAIL_STATIC(0x4df38c, const char, s_fmt_sp, [2]) = " ";

static void dbg_font_step(int d)
{
    int32_t row = s_dbg_row;
    if (row == 0) s_face = (s_face + 6 + d) % 6;
    else if (row == 1) s_font_h += d;
    else if (row == 2) { if (d < 0 ? s_font_weight > 200 : s_font_weight < 2000) s_font_weight += 100 * d; }
    else {
        int32_t *c = &s_font_rgb[row >= 3 && row <= 7 ? row - 3 : 5];
        if (d < 0 ? *c > 0 : *c < 255) *c += d;
    }
}

/* FUN_004064a0 */
uint32_t font_debug_menu(void)
{
    static const uint32_t site[9] = { 0x40670a, 0x40672e, 0x406752, 0x406779, 0x40679d, 0x4067c1, 0x4067e8, 0x40680c, 0x406830 };
    if (s_dbg_font == 0) return 0;
    uint16_t e = g_pad[0].edge, rep = g_pad[0].rpt;
    char *b = g_gate.buf(0x4064a0u);
    if (rep & 2) { dbg_font_step(-1); gc0(0x406595, 0x405e60u); }
    if (rep & 1) { dbg_font_step(1); gc0(0x40668c, 0x405e60u); }
    gc3(0x40669d, SPRINTF, A(b), A(s_fmt_sp), 0);
    dbg_text_put(0, s_dbg_row + 30, b);
    if (e & 4) s_dbg_row = (s_dbg_row + 8) % 9;
    if (e & 8) s_dbg_row = (s_dbg_row + 10) % 9;
    const char *const fmt[9] = { s_fmt_font, s_fmt_size, s_fmt_bold, s_fmt_r, s_fmt_g, s_fmt_b, s_fmt_sr, s_fmt_sg, s_fmt_sb };
    for (int i = 0; i < 9; i++) {
        int32_t v = i == 0 ? s_face : i == 1 ? s_font_h : i == 2 ? s_font_weight : s_font_rgb[i - 3];
        gc3(site[i], SPRINTF, A(b), A(fmt[i]), (uint32_t)v);
        dbg_text_put(1, 30 + i, b);
    }
    gc3(0x406852, SPRINTF, A(b), A(s_fmt_cur), 0);
    return (uint32_t)dbg_text_put(0, s_dbg_row + 30, b);
}
