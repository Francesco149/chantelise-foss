/* d3dx_filter.h — the linked D3DX 8.1 changes the size of an image: BOX (halves), LINEAR and TRIANGLE, between two codecs that hand over rows of float[4].
 * Objects: src/d3dx.h. blt = this (thiscall in retail). All return an HRESULT; E_FAIL also means: not this filter's case, try another. */
#pragma once
#include "d3dx.h"

uint32_t dx_triangle_weights(uint32_t sources, uint32_t targets, uint32_t wrap);   /* FUN_0049b377: a list to be freed, 0: no memory or a size of 0 */
dx_target_row *dx_target_row_ctor(dx_target_row *self);              /* FUN_0049b361 */
void dx_target_row_dtor(dx_target_row *self);                        /* FUN_0049b36e */
uint32_t dx_target_rows_delete(dx_target_row *self, uint32_t flags); /* FUN_0049b634: 1 free the memory, 2 an array; pops 4 */
uint32_t dx_box_3d(const dx_blt *blt);                               /* FUN_0049d6a9 */
uint32_t dx_linear_2d(const dx_blt *blt);                            /* FUN_0049dc3b */
uint32_t dx_linear_3d(const dx_blt *blt);                            /* FUN_0049e021 */
uint32_t dx_triangle_2d(const dx_blt *blt);                          /* FUN_0049e752 */
