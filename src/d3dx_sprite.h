/* d3dx_sprite.h — ID3DXSprite of the linked D3DX 8.1: D3DXCreateSprite, the object's life and its ten methods.
 * The object: dx_sprite in src/d3dx.h, methods by slot (VT_SPRITE). Those that take `self` first are stdcall in retail unless "thiscall" is said.
 * The game's text goes through it: ID3DXFont draws its glyph textures with one. */
#pragma once
#include "d3dx.h"

/* its life */
uint32_t dx_sprite_create(uint32_t device, uint32_t *out);           /* FUN_00493263: D3DXCreateSprite */
dx_sprite *dx_sprite_ctor(dx_sprite *self);                          /* FUN_00496d3b: thiscall */
uint32_t dx_sprite_init(dx_sprite *self, uint32_t device);           /* FUN_004962ef: thiscall, pops 4 */
void dx_sprite_dtor(dx_sprite *self);                                /* FUN_004962af: thiscall */
dx_sprite *dx_sprite_delete(dx_sprite *self, uint32_t flags);        /* FUN_00493174: 1 = the object's memory too; thiscall, pops 4 */

/* the methods of the interface */
uint32_t dx_sprite_query(dx_sprite *self, const uint32_t *iid, uint32_t *out);       /* FUN_004963f9: QueryInterface */
uint32_t dx_addref(dx_sprite *self);                                 /* FUN_0049499e: AddRef; also ID3DXBuffer's and ID3DXFont's, whose count is at the same place */
uint32_t dx_sprite_release(dx_sprite *self);                         /* FUN_0049643d */
uint32_t dx_sprite_device(dx_sprite *self, uint32_t *out);           /* FUN_00496364: GetDevice */
uint32_t dx_sprite_begin(dx_sprite *self);                           /* FUN_00496455 */
uint32_t dx_sprite_draw(dx_sprite *self, uint32_t texture, uint32_t rect, const uint32_t *scaling, const uint32_t *centre, float rotation,
                        const uint32_t *translation, uint32_t colour);               /* FUN_00496891 */
uint32_t dx_sprite_draw_transform(dx_sprite *self, uint32_t texture, const uint32_t *rect, uint32_t transform, uint32_t colour);   /* FUN_00496968 */
uint32_t dx_sprite_end(dx_sprite *self);                             /* FUN_0049638a */
uint32_t dx_sprite_lost(dx_sprite *self);                            /* FUN_004963b5: OnLostDevice */
uint32_t dx_sprite_reset(void);                                      /* FUN_004963f4: OnResetDevice; pops 4 */
