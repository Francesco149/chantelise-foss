/* d3dx_mesh.h — ID3DXMesh with 16-bit indices, of the linked D3DX 8.1: its methods, how it grows, is copied and cloned, D3DXCreateMeshFVF.
 * The object: dx_mesh in src/d3dx.h, methods by slot (VT_MESH16; many are the 32-bit mesh's too). Those that take `self` first are stdcall in
 * retail unless "thiscall" is said. */
#pragma once
#include "d3dx.h"

/* the reference count */
uint32_t dx_mesh_addref(dx_mesh *self);                              /* FUN_00483a47 */
uint32_t dx_mesh16_release(dx_mesh *self);                           /* FUN_00489e66 */
dx_mesh *dx_mesh16_ctor(dx_mesh *self, uint32_t device, uint32_t fvf, uint32_t options);   /* FUN_0048a95e: thiscall, pops 12 */
void dx_mesh16_dtor(dx_mesh *self);                                  /* FUN_004839cd: thiscall */

/* what it is */
uint32_t dx_mesh_num_faces(const dx_mesh *self);                     /* FUN_0048396f */
uint32_t dx_mesh_num_vertices(const dx_mesh *self);                  /* FUN_00483b53 */
uint32_t dx_mesh_fvf(const dx_mesh *self);                           /* FUN_00483979 */
uint32_t dx_mesh_options(const dx_mesh *self);                       /* FUN_00483983: also CSkinMesh's GetNumBones, whose count is at the same place */
uint32_t dx_mesh_device(const dx_mesh *self, uint32_t *out);         /* FUN_00483a63 */
uint32_t dx_mesh_vertex_buffer(const dx_mesh *self, uint32_t *out);  /* FUN_00483b97 */
uint32_t dx_mesh_index_buffer(const dx_mesh *self, uint32_t *out);   /* FUN_00483bbd */
uint32_t dx_mesh_attribute_table(const dx_mesh *self, uint32_t table, uint32_t *n);   /* FUN_0048398d */

/* its buffers */
uint32_t dx_mesh_lock_vb(const dx_mesh *self, uint32_t flags, uint32_t out);          /* FUN_00483a8d */
uint32_t dx_mesh_unlock_vb(const dx_mesh *self);                     /* FUN_0048392c */
uint32_t dx_mesh_lock_ib(const dx_mesh *self, uint32_t flags, uint32_t out);          /* FUN_0048393c */
uint32_t dx_mesh_unlock_ib(const dx_mesh *self);                     /* FUN_0048395f */
uint32_t dx_mesh_lock_attributes(dx_mesh *self, uint32_t flags, uint32_t *out);       /* FUN_00483ab0 */
uint32_t dx_mesh_unlock_attributes(void);                            /* FUN_00483ae0; pops 4 */
uint32_t dx_mesh_lock_indices(const dx_mesh *self, uint32_t out, uint32_t flags);     /* FUN_00483c50: the library's own way in; thiscall, pops 8 */
uint32_t dx_mesh_lock_vertices(const dx_mesh *self, uint32_t out, uint32_t flags);    /* FUN_00483c6f: the same */

/* drawing, growing, copying */
uint32_t dx_mesh_draw_subset(const dx_mesh *self, uint32_t attribute);                /* FUN_00487547 */
uint32_t dx_grow_dwords(uint32_t *array, uint32_t n, uint32_t used, uint32_t *room);  /* FUN_0048412b: cdecl; 0 = no memory */
uint32_t dx_mesh16_resize(dx_mesh *self, uint32_t faces, uint32_t vertices);          /* FUN_00487aa7: thiscall, pops 8 */
uint32_t dx_mesh16_copy(dx_mesh *self, const dx_mesh *from);         /* FUN_00488491: thiscall, pops 4 */
uint32_t dx_mesh16_clone_faces(const dx_mesh *self, dx_mesh *to);    /* FUN_0048ac87: thiscall, pops 4 */
uint32_t dx_mesh_clone_vertices(const dx_mesh *self, uint32_t fvf, uint32_t vb);      /* FUN_0048bb54: thiscall, pops 8 */
uint32_t dx_mesh16_clone_fvf(dx_mesh *self, uint32_t options, uint32_t fvf, uint32_t device, uint32_t *out);   /* FUN_0048aabe */
uint32_t dx_create_mesh_fvf(uint32_t faces, uint32_t vertices, uint32_t options, uint32_t fvf, uint32_t device, uint32_t *out);   /* FUN_0048c4dd: D3DXCreateMeshFVF */
