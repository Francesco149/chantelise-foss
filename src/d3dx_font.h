/* d3dx_font.h — ID3DXFont of the linked D3DX 8.1: D3DXCreateFont, the object's life, its eleven methods, and the glyph cache behind them.
 * Not a cache of glyphs at all: a text is drawn by GDI into a DIB, copied tile by tile into small textures and each tile shown with a sprite.
 * The objects: dx_font, dx_glyph_cache in src/d3dx.h, methods by slot (VT_FONT). One cache a device, in a list, shared and counted by its fonts.
 * Those that take `self` first are stdcall in retail unless "thiscall" is said; the cache's are all thiscall. AddRef is dx_addref
 * (src/d3dx_sprite.h). The game's second text mode (chante.ini fontmode1 / fontmode2) draws through DrawTextA. */
#pragma once
#include "d3dx.h"

/* the font */
uint32_t dx_font_create(uint32_t device, uint32_t hfont, uint32_t *out);            /* FUN_004932cf: D3DXCreateFont */
uint32_t dx_font_create_indirect(uint32_t device, uint32_t logfont, uint32_t *out); /* FUN_004931f4: D3DXCreateFontIndirect */
dx_font *dx_font_ctor(dx_font *self);                                /* FUN_00496294: thiscall */
uint32_t dx_font_init(dx_font *self, uint32_t device, uint32_t logfont);            /* FUN_00496108: thiscall, pops 8 */
void dx_font_dtor(dx_font *self);                                    /* FUN_004960ce: thiscall */
dx_font *dx_font_delete(dx_font *self, uint32_t flags);              /* FUN_00493158: 1 = the object's memory too; thiscall, pops 4 */

/* the methods of the interface */
uint32_t dx_font_query(dx_font *self, const uint32_t *iid, uint32_t *out);          /* FUN_00496238: QueryInterface */
uint32_t dx_font_release(dx_font *self);                             /* FUN_0049627c */
uint32_t dx_font_device(dx_font *self, uint32_t *out);               /* FUN_00496166: GetDevice */
uint32_t dx_font_logfont(dx_font *self, uint32_t *out);              /* FUN_0049618c: GetLogFont */
uint32_t dx_font_begin(dx_font *self);                               /* FUN_004961b0 */
uint32_t dx_font_draw_text_a(dx_font *self, uint32_t text, uint32_t count, uint32_t rect, uint32_t format, uint32_t colour);   /* FUN_004961ce */
uint32_t dx_font_draw_text_w(dx_font *self, uint32_t text, uint32_t count, uint32_t rect, uint32_t format, uint32_t colour);   /* FUN_004961f4 */
uint32_t dx_font_end(dx_font *self);                                 /* FUN_004961bf */
uint32_t dx_font_lost(dx_font *self);                                /* FUN_0049621a: OnLostDevice */
uint32_t dx_font_reset(dx_font *self);                               /* FUN_00496229: OnResetDevice */

/* the glyph cache */
uint32_t dx_glyph_cache_get(uint32_t device, uint32_t *out);         /* FUN_004a5dbf: the device's, counted up, or a new one */
dx_glyph_cache *dx_glyph_cache_ctor(dx_glyph_cache *self);           /* FUN_004a53ea */
uint32_t dx_glyph_cache_init(dx_glyph_cache *self, uint32_t device); /* FUN_004a576b: pops 4 */
uint32_t dx_glyph_cache_textures(dx_glyph_cache *self);              /* FUN_004a5682 */
void dx_glyph_cache_dtor(dx_glyph_cache *self);                      /* FUN_004a5435 */
dx_glyph_cache *dx_glyph_cache_delete(dx_glyph_cache *self, uint32_t flags);        /* FUN_004a552e: pops 4 */
void dx_glyph_cache_release(dx_glyph_cache *self);                   /* FUN_004a575f */
uint32_t dx_glyph_cache_put_back(dx_glyph_cache *self);              /* FUN_004a573c: the DC's own font */
uint32_t dx_glyph_cache_begin(dx_glyph_cache *self);                 /* FUN_004a554a */
uint32_t dx_glyph_cache_end(dx_glyph_cache *self);                   /* FUN_004a55d7 */
uint32_t dx_glyph_cache_lost(dx_glyph_cache *self);                  /* FUN_004a5607 */
uint32_t dx_glyph_cache_draw_text(dx_glyph_cache *self, uint32_t font, uint32_t text, uint32_t count, uint32_t *rect, uint32_t format,
                                  uint32_t colour, uint32_t wide);   /* FUN_004a58ac: pops 28 */
