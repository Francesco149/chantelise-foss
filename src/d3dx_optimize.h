/* d3dx_optimize.h — ID3DXMesh::Optimize and OptimizeInplace of the linked D3DX 8.1, 16-bit indices. The object: dx_mesh in src/d3dx.h; self =
 * the object (thiscall in retail, stdcall for the two methods). Adjacency and remaps handed in or out are DWORDs, those the mesh keeps WORDs.
 * Not ported, behind gates that name them (the game does not reach them): the vertex buffer reordered in place 0x4896db (OptimizeInplace only),
 * adjacency rewritten in place 0x4833df, the two arrays that grow while vertices are split 0x484844 (DWORDs) and 0x4848e2 (WORDs), and in
 * src/d3dx_vcache.c the strip order 0x48bffc. */
#pragma once
#include "d3dx.h"

#define DX_E_CANNOT_ATTRIBUTE_SORT 0x88760b56u               /* D3DXERR_CANNOTATTRSORT */
enum {                                                       /* D3DXMESHOPT_* */
    OPT_SHARE_VERTICES = 0x1000, OPT_COMPACT = 0x01000000, OPT_ATTRIBUTE_SORT = 0x02000000, OPT_VERTEX_CACHE = 0x04000000,
    OPT_STRIP_REORDER = 0x08000000, OPT_IGNORE_VERTICES = 0x10000000,
    OPT_DO_NOT_SPLIT = 0x20000000,                           /* lets nothing happen that the other bits do not */
    OPT_UNKNOWN_40000000 = 0x40000000,                       /* keeps faces and vertices where they are; asks for a table */
    OPT_FACE_REMAP_IS_PLACE = 0x80000000u                    /* the face remap says where each face went, not which face is there */
};

/* the steps. Those that move indices work in the locked index buffer, which is the device's memory: rhost's shadow puts no device memory back, so
 * a second run would move them again (no shadow: probes and replaced runs) */
int32_t dx_compare_attributes(const uint32_t *a, const uint32_t *b);                             /* FUN_00483740: qsort's */
uint32_t dx_compact_faces(const dx_mesh *self, uint32_t *place, uint32_t *face_at, uint32_t *vertex_map);   /* FUN_004845ac; pops 12 */
uint32_t dx_vertex_order(const dx_mesh *self, const uint32_t *face_at, uint32_t *order);         /* FUN_00484692; pops 8 */
uint32_t dx_attribute_ids(const dx_mesh *self, uint32_t *ids, uint32_t *n);                      /* FUN_00484714; pops 8 */
void dx_remap_face(const dx_mesh *self, uint32_t face, const uint32_t *vertex_map, const uint32_t *place);   /* FUN_00484bbe; pops 12 */
void dx_swap_faces(const dx_mesh *self, uint32_t a, uint32_t b);                                 /* FUN_00484cbf; pops 8 */
uint32_t dx_sort_attributes(dx_mesh *self, uint32_t *place, uint32_t *face_at, uint32_t *vertex_map, uint32_t keep_vertices);   /* FUN_00489072; pops 16 */
uint32_t dx_split_shared_vertices(dx_mesh *self, uint32_t *split_from, uint32_t *n_split);      /* FUN_0048946b; pops 8 */
uint32_t dx_permute_faces(dx_mesh *self, uint32_t *place, const uint32_t *vertex_map);           /* FUN_00489820; pops 8 */

/* the whole */
uint32_t dx_mesh16_optimize_core(dx_mesh *self, uint32_t flags, const uint32_t *adjacency, uint32_t *adjacency_out, uint32_t *face_remap,
                                 uint32_t *vertex_remap, uint32_t source_vb, uint32_t source_fvf);   /* FUN_0048d405; pops 28 */
uint32_t dx_mesh16_optimize_clone(dx_mesh *self, uint32_t flags, const uint32_t *adjacency, uint32_t *adjacency_out, uint32_t *face_remap,
                                  uint32_t *vertex_remap, uint32_t fvf, uint32_t *out);          /* FUN_0048fc31; pops 28 */
uint32_t dx_mesh16_optimize(dx_mesh *self, uint32_t flags, const uint32_t *adjacency, uint32_t *adjacency_out, uint32_t *face_remap,
                            uint32_t *vertex_remap, uint32_t *out);                              /* FUN_0048dca8: ID3DXMesh::Optimize */
uint32_t dx_mesh16_optimize_inplace(dx_mesh *self, uint32_t flags, const uint32_t *adjacency, uint32_t *adjacency_out, uint32_t *face_remap,
                                    uint32_t *vertex_remap);                                     /* FUN_0048de4a: … OptimizeInplace */
