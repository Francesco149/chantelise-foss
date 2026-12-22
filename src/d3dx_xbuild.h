/* d3dx_xbuild.h — what the linked D3DX 8.1 makes of the vertices, faces and corners read from an X file: an ID3DXMesh (module M8 of
 * docs/findings/d3dx-map.md). The structs: dx_xvertex, dx_xface, dx_xcorner, dx_xfvfdata (src/d3dx.h). Faces and vertices come as the address
 * of the variable that holds the array's address: the vertex array moves when it grows. All cdecl in retail. */
#pragma once
#include "d3dx.h"

/* which of the face's corners is at the point, or at a copy of it: 3 = none */
uint32_t dx_face_corner(const dx_xface *face, uint32_t point, const dx_xvertex *vertices);      /* FUN_00494d62 */
/* red, green, blue, alpha as floats → a D3DCOLOR */
uint32_t dx_floats_to_colour(const float *colour);                                              /* FUN_00494d8c */
/* 1 = two vertices have the same colour, texture coordinates and normal */
uint32_t dx_same_attributes(const dx_xvertex *a, const dx_xvertex *b);                          /* FUN_00495224 */
/* one more vertex at the end of *array; 0 = no memory to make it longer */
uint32_t dx_xvertices_push(uint32_t *array, const dx_xvertex *vertex, uint32_t *n, uint32_t *room);      /* FUN_004952a8 */
/* a corner brings its normal and / or texture coordinates (0 = none) to its vertex, which is copied when another corner brought others */
uint32_t dx_xvertex_attributes(dx_xface *face, uint32_t corner, const uint32_t *normal, const uint32_t *uv, uint32_t *array, uint32_t *n,
                               uint32_t *room);                                                 /* FUN_004954f8 */
/* faces, vertices and corners → a mesh of the FVF, and its adjacency when asked for */
uint32_t dx_xmesh_build(uint32_t faces, uint32_t n_faces, uint32_t vertices, uint32_t n_vertices, uint32_t corners, uint32_t n_corners,
                        uint32_t fvfdata, uint32_t by_point_reps, uint32_t adjacency_in, uint32_t options, uint32_t fvf, uint32_t device,
                        uint32_t mesh_out, uint32_t adjacency_out);                             /* FUN_00495890 */
