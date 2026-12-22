/* d3dx_adjacency.h — which faces of a 16-bit mesh are neighbours: GenerateAdjacency and ConvertPointRepsToAdjacency of the linked D3DX 8.1,
 * and what they are made of. Neighbours are face numbers in DWORDs, three a face, all ones for none. A point representative is the vertex that
 * stands for every vertex at its position. */
#pragma once
#include "d3dx.h"

/* the edges' hash (dx_hash_edge) */
void dx_edge_remove(uint32_t v1, uint32_t v2, uint32_t face, uint32_t table, uint32_t size);      /* FUN_00486c2d */
uint32_t dx_edge_best(uint32_t v1, uint32_t v2, uint32_t v3, uint32_t table, uint32_t size, uint32_t none, uint32_t positions,
                      uint32_t stride);                                                           /* FUN_00486c7b */
long double dx_normals_dot(uint32_t a, uint32_t b, uint32_t c, uint32_t d, uint32_t e, uint32_t f, uint32_t positions,
                           uint32_t stride);                                                      /* FUN_00486d59: in st0 */

/* the positions' hash (dx_hash_point) */
uint32_t dx_point_insert(uint32_t position, uint32_t vertex, uint32_t table, uint32_t entries, uint32_t size, uint32_t vertex_corner,
                         uint32_t next_corner, uint32_t indices, uint32_t *n_points, uint32_t *found);   /* FUN_0048b705: 1 = found */

/* the mesh's slots 19 and 21 (stdcall) */
uint32_t dx_mesh16_points_to_adjacency(dx_mesh *self, const uint32_t *point_reps, uint32_t *adjacency);  /* FUN_0048766d */
uint32_t dx_mesh16_generate_adjacency(dx_mesh *self, float epsilon, uint32_t *adjacency);                /* FUN_0048b287 */
