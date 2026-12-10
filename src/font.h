/* font.h — the glyph cache's per-tick ageing + its debug rows (FUN_004664c0; the scene update's first call) */
#pragma once
#include <stdint.h>

/* 200 entries, 28 bytes from 0x9e6e04c (the fields before +0 unknown here) */
typedef struct glyph_slot { int32_t used, age, w2, w3, w4, w5, w6; } glyph_slot;

int32_t font_stats(void);   /* FUN_004664c0: used slots age += 1; debug rows 0 / 1 at col 30: a free (or age ≥ 2) slot, the used count; → row 1's dbg_text_put */
uint32_t font_make(void);      /* FUN_00405e60: the D3DX font at the current height / weight, ≤ 11 tries; 0 = made */
uint32_t font_menu(void);      /* FUN_00406310: mode 1: 22 px · w/640, weight 100; mode 2: 40, 200 */
void font_message(void);       /* FUN_00406150: mode 2: 22 px · w/640, weight 100; mode 1: 60, 200 */
uint32_t font_create(uint32_t obj, uint32_t device, uint32_t unused, int32_t height);   /* FUN_00405ef0 (thiscall, ret 0xc): CreateFontA, then D3DXCreateFont 0x4932cf into obj +4 */
uint32_t font_debug_menu(void);   /* FUN_004064a0: an on-screen font editor, only if 0x9dc0fc8 (no code in the exe writes it) */
