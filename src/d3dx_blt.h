/* d3dx_blt.h — the linked D3DX 8.1's blitter (module M16 of docs/findings/d3dx-map.md): a picture from one format and size to another. CBlt (src/d3dx.h
 * dx_blt) holds the two codecs and the filter; 0x49eaf4 tries the ways one after the other. All that do work return an HRESULT, E_FAIL = not my case.
 * blt, self = the object (thiscall in retail).
 * Gates into functions not ported (the game never gets there): the DXT copy 0x49baf4, the triangle 3D 0x49b680, the 2 x 2 box filters of the other formats
 * 0x49c03e 0x49c06f 0x49c1bf 0x49c2e3 0x49c432 0x49c585 0x49c6c4 0x49c75f 0x49c8ab 0x49c9cc 0x49cb18 */
#pragma once
#include "d3dx.h"

dx_blt *dx_blt_ctor(dx_blt *self);                                   /* FUN_0049b339 */
void dx_blt_dtor(dx_blt *self);                                      /* FUN_0049b343 */
/* the 2 x 2 box filter of four bytes a pixel: out of width x height pixels at `source` half as many each way at `target`; rows are pitch bytes apart. 0 */
uint32_t dx_box2x2_c(uint32_t target, uint32_t source, uint32_t width, uint32_t height, uint32_t pitch, uint32_t target_pitch);     /* FUN_0049bc82 */
uint32_t dx_box2x2_mmx(uint32_t target, uint32_t source, uint32_t width, uint32_t height, uint32_t pitch, uint32_t target_pitch);   /* FUN_0049bec1 */
uint32_t dx_box2x2_choose(uint32_t target, uint32_t source, uint32_t width, uint32_t height, uint32_t pitch, uint32_t target_pitch); /* FUN_0049bfd7 */
uint32_t dx_blt_box_8888(const dx_blt *blt);                         /* FUN_0049bda8 */
uint32_t dx_blt_copy(const dx_blt *blt);                             /* FUN_0049cc57 */
uint32_t dx_blt_convert(const dx_blt *blt);                          /* FUN_0049cd8f */
uint32_t dx_blt_none(const dx_blt *blt);                             /* FUN_0049ce80 */
uint32_t dx_blt_point(const dx_blt *blt);                            /* FUN_0049d082 */
uint32_t dx_blt_box(const dx_blt *blt);                              /* FUN_0049d286 */
uint32_t dx_blt_run(dx_blt *self, dx_side *target, const dx_side *source, uint32_t filter);   /* FUN_0049eaf4; pops 12 */
