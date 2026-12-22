/* d3dx_texture.h — textures of the linked D3DX 8.1 (module M12 of docs/findings/d3dx-map.md): from an image file in memory to a texture with
 * its mip levels, a surface filled from memory or from another surface, the choice of a format the card has, and the lock of a surface that
 * cannot always be locked. Pointers are uint32_t where retail only hands them on. What returns an HRESULT returns retail's.
 * A picture reaches a surface through the image readers (d3dx_image), two codecs and the blitter (d3dx_blt).
 * Gates into what is not ported (the game asks for flat textures only): volumes, D3DXLoadVolumeFromMemory 0x49358d and
 * D3DXLoadVolumeFromVolume 0x493bbe. */
#pragma once
#include "d3dx.h"

/* FUN_00493302: the row of D3DX's table of formats; a row of unknowns for a format that is not there */
const dx_format *dx_format_row(uint32_t format);
/* FUN_00493326 (registers ECX, EDX): how far `row` is from `wanted`, smaller is better; all ones = it cannot stand in */
uint32_t dx_format_distance(const dx_format *wanted, const dx_format *row);
/* FUN_0049339b: the format nearest to `wanted` that the device can make (device 0: of the table alone); 0 = none */
uint32_t dx_format_nearest(uint32_t device, uint32_t usage, uint32_t type, const dx_format *wanted);
/* FUN_0049347d: the four 16-bit PNG formats of D3DX's own -> the ordinary ones */
uint32_t dx_png_format(uint32_t format);
/* FUN_004934ae: D3DXLoadSurfaceFromMemory; pops 40 */
uint32_t dx_load_surface_from_memory(uint32_t surface, uint32_t dst_palette, uint32_t dst_rect, uint32_t memory, uint32_t format, uint32_t pitch,
                                     uint32_t palette, const uint32_t *rect, uint32_t filter, uint32_t key);
/* FUN_00493660 (usage in EDX): what a texture can be on this device; each pointer may be 0 */
uint32_t dx_texture_requirements(uint32_t device, uint32_t *width, uint32_t *height, uint32_t *depth, uint32_t *mips, uint32_t *format, uint32_t pool,
                                 uint32_t type, uint32_t usage);
/* FUN_0049398a: D3DXCheckTextureRequirements; pops 28 */
uint32_t dx_check_texture_requirements(uint32_t device, uint32_t *width, uint32_t *height, uint32_t *mips, uint32_t usage, uint32_t *format, uint32_t pool);
/* FUN_004939b2: D3DXCreateTexture; pops 32 */
uint32_t dx_create_texture(uint32_t device, uint32_t width, uint32_t height, uint32_t mips, uint32_t usage, uint32_t format, uint32_t pool, uint32_t *out);
/* FUN_00493a18: D3DXLoadSurfaceFromSurface; pops 32 */
uint32_t dx_load_surface_from_surface(uint32_t dst, uint32_t dst_palette, const uint32_t *dst_rect, uint32_t src, uint32_t src_palette,
                                      const uint32_t *src_rect, uint32_t filter, uint32_t key);
/* FUN_00493c44: D3DXFilterTexture, the mip levels below `level`; pops 16 */
uint32_t dx_filter_texture(uint32_t texture, uint32_t palette, uint32_t level, uint32_t filter);
/* FUN_00493f28: a texture (type 3), volume (4) or cube (5) from a file in memory */
uint32_t dx_texture_from_memory(uint32_t device, uint32_t data, uint32_t size, uint32_t width, uint32_t height, uint32_t depth, uint32_t mips,
                                uint32_t usage, uint32_t format, uint32_t pool, uint32_t filter, uint32_t mip_filter, uint32_t key, uint32_t info,
                                uint32_t palette, uint32_t type, uint32_t *out);
/* FUN_0049459b: D3DXCreateTextureFromFileInMemoryEx; pops 60 */
uint32_t dx_texture_from_file(uint32_t device, uint32_t data, uint32_t size, uint32_t width, uint32_t height, uint32_t mips, uint32_t usage,
                              uint32_t format, uint32_t pool, uint32_t filter, uint32_t mip_filter, uint32_t key, uint32_t info, uint32_t palette,
                              uint32_t *out);
/* FUN_0049ec98 (thiscall, pops 24): memory for a surface's rectangle (0 = all of it) described in `side`. flags: 1 read only, 0x10000 through a
 * surface of its own, 0x20000 the content may go */
uint32_t dx_lock_surface(dx_lock *self, dx_side *side, uint32_t surface, uint32_t palette, const int32_t *rect, uint32_t key, uint32_t flags);
uint32_t dx_unlock_surface(dx_lock *self);                           /* FUN_0049ec0e */
uint32_t dx_lock_dtor(dx_lock *self);                                /* FUN_0049ec93 */
