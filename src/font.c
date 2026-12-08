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
