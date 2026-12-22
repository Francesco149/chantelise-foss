/* d3dx_codec.h — D3DX's pixel codecs (module M15 of docs/findings/d3dx-map.md): a CCodec turns one row of a surface into float RGBA and back.
 * The game makes two formats only, R8G8B8 and A8R8G8B8; the other 35 constructors stay retail, behind gates. */
#pragma once
#include "d3dx.h"

enum { DX_FMT_R8G8B8 = 20, DX_FMT_A8R8G8B8 = 21, DX_FMT_A8P8 = 40, DX_FMT_P8 = 41 };   /* the D3DFORMAT numbers the code here compares */

void dx_codec_dtor(dx_codec *self);
void dx_codec_dtor_thunk(dx_codec *self);
dx_codec *dx_codec_delete(dx_codec *self, uint32_t flag);
void dx_x87_truncate(uint32_t ecx);
dx_codec *dx_codec_ctor(dx_codec *self, const dx_side *side, uint32_t bits, uint32_t kind);
dx_codec *dx_r8g8b8_ctor(dx_codec *self, const dx_side *side);
dx_codec *dx_a8r8g8b8_ctor(dx_codec *self, const dx_side *side);
uint32_t dx_codec_conversion(dx_codec *self, const dx_codec *other);
void dx_codec_quantise_key(dx_codec *self);
void dx_codec_apply_key(const dx_codec *self, float *row);
void dx_encode_r8g8b8(const dx_codec *self, uint32_t y, uint32_t z, const float *row);
void dx_encode_a8r8g8b8(const dx_codec *self, uint32_t y, uint32_t z, const float *row);
void dx_decode_r8g8b8(const dx_codec *self, uint32_t y, uint32_t z, float *row);
void dx_decode_a8r8g8b8(const dx_codec *self, uint32_t y, uint32_t z, float *row);
dx_codec *dx_codec_create(const dx_side *side);
