/* d3dx_xread.h — what the linked D3DX 8.1 reads one Mesh object of an X file with (module M7 of docs/findings/d3dx-map.md): the reader, the
 * arrays it fills for dx_xmesh_build (src/d3dx_xbuild.h), the table of bone names and the buffer of bone matrices, both ID3DXBuffers
 * (src/d3dx.h: dx_buffer, dx_name_buffer). Those that take `self` are thiscall in retail, the others cdecl; the reader is stdcall. */
#pragma once
#include "d3dx.h"

/* a D3DXMATERIAL: the materials of the list, before they are packed into one buffer (0x494e91) */
typedef struct dx_xmaterial {
    uint32_t diffuse[4], ambient[4], specular[4], emissive[4];   /* floats' bits */
    uint32_t power;
    uint32_t texture;                                /* a text of its own, or 0 */
} dx_xmaterial;
DX_SIZE(dx_xmaterial, 0x48); DX_AT(dx_xmaterial, ambient, 0x10); DX_AT(dx_xmaterial, specular, 0x20); DX_AT(dx_xmaterial, emissive, 0x30);
DX_AT(dx_xmaterial, power, 0x40); DX_AT(dx_xmaterial, texture, 0x44);

/* arrays of n with their constructors' work done; 0 = none (*out = 0, E_OUTOFMEMORY) */
uint32_t dx_xvertices_new(uint32_t *out, uint32_t n);                   /* FUN_00495090 */
uint32_t dx_xfaces_new(uint32_t *out, uint32_t n);                      /* FUN_004951a6 */
uint32_t dx_xcorners_new(uint32_t *out, uint32_t n);                    /* FUN_004957c8 */
dx_xface *dx_xface_ctor(dx_xface *self);                                /* FUN_0049507e: thiscall */

/* a buffer whose data begins at a multiple of 16 */
uint32_t dx_aligned_create(uint32_t size, uint32_t *out);               /* FUN_00494c7b */
uint32_t dx_aligned_init(dx_buffer *self, uint32_t size);               /* FUN_00494a16: pops 4 */
void dx_aligned_dtor(dx_buffer *self);                                  /* FUN_004949df */
dx_buffer *dx_aligned_delete(dx_buffer *self, uint32_t flags);          /* FUN_004949fa: pops 4 */

/* the bone names */
uint32_t dx_names_create(uint32_t size, uint32_t *out);                 /* FUN_00494c2a */
dx_name_buffer *dx_names_ctor(dx_name_buffer *self);                    /* FUN_00494bf3 */
void dx_names_dtor(dx_name_buffer *self);                               /* FUN_00494c25 */
dx_name_buffer *dx_names_delete(dx_name_buffer *self, uint32_t flags);  /* FUN_00494c09: pops 4 */
uint32_t dx_names_init(dx_name_buffer *self, uint32_t size);            /* FUN_00494a47: pops 4 */
uint32_t dx_names_add(dx_name_buffer *self, uint32_t text);             /* FUN_00494a6b: pops 4 */

/* one Mesh object (an IDirectXFileData) -> an ID3DXMesh and what comes with it. Pointers may be 0 but for mesh_out; names, matrices and bones
 * are read only when bones_out asks for them, the progressive mesh's info only when pminfo_out does */
uint32_t dx_xread_mesh(uint32_t data, uint32_t options, uint32_t device, uint32_t adjacency_out, uint32_t materials_out,
                       uint32_t n_materials_out, uint32_t mesh_out, uint32_t pminfo_out, uint32_t pminfo_size_out, uint32_t names_out,
                       uint32_t matrices_out, uint32_t bones_out, uint32_t n_bones_out);       /* FUN_0049179c: pops 52 */
