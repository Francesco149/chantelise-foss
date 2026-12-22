/* d3dx_skin.h — ID3DXSkinMesh of the linked D3DX 8.1 with 16-bit indices: the bones' influences, the per-vertex tables, the conversion to an
 * indexed blended mesh. The object: dx_skin_mesh in src/d3dx.h, methods by slot (VT_SKIN16; most are the 32-bit class's too). Those that take
 * `self` first are stdcall in retail unless "thiscall" is said. Vertex numbers, tables and counts are DWORDs whatever the mesh's indices are.
 * Behind gates still: the 32-bit class (0x486156, 0x489eb6, 0x489df6) and the other three forms of skinning (ConvertToBlendedMesh 0x48fd7a,
 * GenerateSkinnedMesh 0x48f982, UpdateSkinnedMesh 0x4859e7), which the game never reaches. */
#pragma once
#include "d3dx.h"

#define DX_E_NOT_AVAILABLE_SKIN 0x88760b57u          /* the card cannot blend enough matrices */

/* bone sets and bones */
dx_bone_set *dx_bone_set_ctor(dx_bone_set *self);                       /* FUN_00483483: thiscall */
uint32_t dx_bone_set_count(const dx_bone_set *self);                    /* FUN_00483493: thiscall */
uint32_t dx_bone_set_union(dx_bone_set *out, const dx_bone_set *a, const dx_bone_set *b);   /* FUN_0048f7a1: thiscall, pops 8 */
dx_bone *dx_bone_ctor(dx_bone *self);                                   /* FUN_004834b7: thiscall */
void dx_bone_dtor(dx_bone *self);                                       /* FUN_004834c4: thiscall */
uint32_t dx_bones_delete(dx_bone *self, uint32_t flags);                /* FUN_00483c05: thiscall, pops 4 */

/* the object */
dx_skin_mesh *dx_skin16_ctor(dx_skin_mesh *self);                       /* FUN_00489efa: thiscall */
void dx_skin16_dtor(dx_skin_mesh *self);                                /* FUN_0048616d: thiscall */
dx_skin_mesh *dx_skin16_delete(dx_skin_mesh *self, uint32_t flags);     /* FUN_00489e12: thiscall, pops 4 */
uint32_t dx_skin_query_interface(dx_skin_mesh *self, const uint32_t *iid, uint32_t *out);   /* FUN_00485829 */
uint32_t dx_skin_addref(dx_skin_mesh *self);                            /* FUN_004861e0 */
uint32_t dx_skin16_release(dx_skin_mesh *self);                         /* FUN_00489ee2 */
uint32_t dx_skin_init(dx_skin_mesh *self, uint32_t n_bones);            /* FUN_00483e6f: thiscall, pops 4 */
uint32_t dx_skin_attach(dx_skin_mesh *self, uint32_t mesh, uint32_t n_bones);              /* FUN_004864d6: thiscall, pops 8 */
uint32_t dx_skin_attach_bones(dx_skin_mesh *self, uint32_t mesh, uint32_t bones, uint32_t n_bones);   /* FUN_0048650a: thiscall, pops 12 */
uint32_t dx_create_skin_mesh(uint32_t mesh, uint32_t n_bones, uint32_t bones, uint32_t *out);   /* FUN_0048c43f */

/* what the mesh it wraps answers */
uint32_t dx_skin_num_faces(const dx_skin_mesh *self);                   /* FUN_0048627c */
uint32_t dx_skin_num_vertices(const dx_skin_mesh *self);                /* FUN_0048628c */
uint32_t dx_skin_fvf(const dx_skin_mesh *self);                         /* FUN_0048629c */
uint32_t dx_skin_declaration(const dx_skin_mesh *self, uint32_t to);    /* FUN_004862ac */
uint32_t dx_skin_options(const dx_skin_mesh *self);                     /* FUN_004858bd */
uint32_t dx_skin_device(const dx_skin_mesh *self, uint32_t out);        /* FUN_004861ed */
uint32_t dx_skin_vertex_buffer(const dx_skin_mesh *self, uint32_t out); /* FUN_00486201 */
uint32_t dx_skin_index_buffer(const dx_skin_mesh *self, uint32_t out);  /* FUN_00486215 */
uint32_t dx_skin_lock_vb(const dx_skin_mesh *self, uint32_t flags, uint32_t out);          /* FUN_00485870 */
uint32_t dx_skin_unlock_vb(const dx_skin_mesh *self);                   /* FUN_00486229 */
uint32_t dx_skin_lock_ib(dx_skin_mesh *self, uint32_t flags, uint32_t out);                /* FUN_00486239 */
uint32_t dx_skin_unlock_ib(const dx_skin_mesh *self);                   /* FUN_0048625c */
uint32_t dx_skin_lock_attributes(const dx_skin_mesh *self, uint32_t flags, uint32_t out);  /* FUN_00485888 */
uint32_t dx_skin_unlock_attributes(const dx_skin_mesh *self);           /* FUN_0048626c */
uint32_t dx_skin_original_mesh(const dx_skin_mesh *self, uint32_t *out);                   /* FUN_004858a0 */

/* the influences */
uint32_t dx_skin_bone_influences(const dx_skin_mesh *self, uint32_t bone);                 /* FUN_004858cd: GetNumBoneInfluences */
uint32_t dx_skin_get_bone(const dx_skin_mesh *self, uint32_t bone, uint32_t *vertices, uint32_t *weights);   /* FUN_004858ea */
uint32_t dx_skin_set_bone(dx_skin_mesh *self, uint32_t bone, uint32_t n, const uint32_t *vertices, const uint32_t *weights);   /* FUN_004862c0 */
uint32_t dx_skin_max_vertex_influences(dx_skin_mesh *self, uint32_t *out);                 /* FUN_0048594e */
uint32_t dx_skin_tables(dx_skin_mesh *self);                            /* FUN_00485edb: thiscall */
uint32_t dx_skin_max_face_influences(dx_skin_mesh *self, uint32_t *out);                   /* FUN_00486385 */

/* the conversion */
uint32_t dx_skin_limit_weights(dx_skin_mesh *self, uint32_t limit, uint32_t adjacency);    /* FUN_0048f7f3: thiscall, pops 8 */
uint32_t *dx_skin_attribute_count(dx_skin_mesh *self, uint32_t *mask, uint32_t *bits);     /* FUN_004909d3: thiscall, pops 8 */
uint32_t dx_skin16_to_indexed_blended(dx_skin_mesh *self, uint32_t options, uint32_t adjacency, uint32_t palette, uint32_t adjacency_out,
                                      uint32_t *n_combos, uint32_t *combos, uint32_t face_remap, uint32_t *vertex_remap,
                                      uint32_t *out);                   /* FUN_00490a55: ConvertToIndexedBlendedMesh */
