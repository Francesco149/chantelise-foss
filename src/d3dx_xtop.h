/* d3dx_xtop.h — what loads a model, of the linked D3DX 8.1: D3DXLoadMeshFromX (a whole .x file into one mesh) and D3DXLoadSkinMeshFromXof (one
 * mesh object into a skinned mesh), the walk over the file's frames, the join of two meshes and of two material buffers. One mesh object is read by
 * 0x49179c (not ported). Objects: src/d3dx.h. */
#pragma once
#include "d3dx.h"

/* D3DXMATERIAL; an array of them in one buffer is followed by the texture names they point at */
typedef struct dx_material {
    float diffuse[4], ambient[4], specular[4], emissive[4], power;
    uint32_t texture;                                /* char *, or 0 */
} dx_material;
DX_SIZE(dx_material, 0x48); DX_AT(dx_material, specular, 0x20); DX_AT(dx_material, texture, 0x44);

/* FUN_00492e98: D3DXLoadMeshFromX; pops 28. adjacency, materials and n may be 0 */
uint32_t dx_mesh_from_x(uint32_t filename, uint32_t options, uint32_t device, uint32_t adjacency, uint32_t materials, uint32_t n, uint32_t mesh);
/* FUN_00492ace: one data object of the file under `matrix` (float[16], which a transform matrix object changes) into the mesh so far */
uint32_t dx_x_walk(uint32_t data, uint32_t matrix, uint32_t options, uint32_t device, uint32_t mesh, uint32_t adjacency, uint32_t materials, uint32_t n);
/* FUN_0049125c: a new mesh of the first's faces and vertices and then the second's. adjacency1 / 2: DWORD [faces][3] or 0; materials: ID3DXBuffer
 * or 0; the last four: where the mesh, the adjacency buffer, the material buffer and the count go */
uint32_t dx_meshes_join(uint32_t mesh1, uint32_t adjacency1, uint32_t materials1, uint32_t n1, uint32_t mesh2, uint32_t adjacency2,
                        uint32_t materials2, uint32_t n2, uint32_t device, uint32_t mesh_out, uint32_t adjacency_out, uint32_t materials_out,
                        uint32_t n_out);
/* FUN_004929b6: D3DXLoadSkinMeshFromXof; pops 36. options is not looked at */
uint32_t dx_skin_mesh_from_xof(uint32_t object, uint32_t options, uint32_t device, uint32_t adjacency, uint32_t materials, uint32_t n,
                               uint32_t bone_names, uint32_t bone_offsets, uint32_t skin);
/* FUN_00494e91: n materials and their names into one new buffer */
uint32_t dx_materials_pack(uint32_t materials, uint32_t n, uint32_t out);
/* FUN_00494f8a: two material buffers into one (either may be 0) */
uint32_t dx_materials_join(uint32_t buffer1, uint32_t n1, uint32_t buffer2, uint32_t n2, uint32_t out);
