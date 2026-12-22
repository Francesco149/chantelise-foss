/* d3dx_vcache.h — the linked D3DX 8.1's face order for the device's vertex cache (D3DXMESHOPT_VERTEXCACHE): the valence lists and the simulated cache
 * it uses, the walk, and the function that prepares its adjacency. Objects: src/d3dx.h. self = the object (thiscall in retail).
 * The strip order (FUN_0048bffc) uses the same lists; the game does not reach it and it is not ported. */
#pragma once
#include "d3dx.h"

typedef struct dx_edge {                             /* a face and which of its three edges */
    uint32_t face, edge;
} dx_edge;

uint32_t dx_find_dword(const uint32_t *three, uint32_t value);                /* FUN_0048423c: where among three, 3 = nowhere */
uint32_t dx_find_word(const uint16_t *three, uint32_t value);                 /* FUN_00484348: the same of WORDs */

/* the faces of a range, listed by how many neighbours each still has */
dx_valence *dx_valence_ctor(dx_valence *self, uint32_t mesh, uint32_t adjacency, uint32_t room);   /* FUN_00484d9b; pops 12 */
void dx_valence_free(dx_valence *self);                                      /* FUN_00484dbe */
uint32_t dx_valence_next(const dx_valence *self);                            /* FUN_00484df4: the face to start with next */
uint32_t dx_valence_unlink(dx_valence *self, uint32_t face);                 /* FUN_004850d3: `face` counted from the range's first; pops 4 */
uint32_t dx_valence_link(dx_valence *self, uint32_t face);                   /* FUN_00485157: the same; pops 4 */
uint32_t dx_valence_lower(dx_valence *self, uint32_t face);                  /* FUN_004851a3: a neighbour less; `face` as in the mesh; pops 4 */
uint32_t dx_valence_build(dx_valence *self, uint32_t first, uint32_t count, uint32_t want_order);   /* FUN_00489b87; pops 12 */
void dx_valence_take(dx_valence *self, uint32_t face);                       /* FUN_00489c83; pops 4 */

/* the simulated cache */
uint32_t dx_fifo_init(dx_fifo *self);                                        /* FUN_00484eaf */
uint32_t dx_fifo_has(const dx_fifo *self, uint32_t vertex);                  /* FUN_00484ef7; pops 4 */
uint32_t dx_fifo_push(dx_fifo *self, uint32_t vertex);                       /* FUN_00484f1f; pops 4 */
uint32_t dx_fifo_touch(dx_fifo *self, uint32_t vertex, uint8_t *found);      /* FUN_00489939: in it, else put in; pops 8 */

/* the walk */
dx_edge *dx_edge_before(dx_edge *out, const dx_edge *at);                    /* FUN_00484f45: the edge before, same face; pops 8 */
dx_edge *dx_edge_across(dx_edge *out, const dx_edge *at, const dx_valence *lists);    /* FUN_00484fb0: the face over the edge before; pops 12 */
uint32_t dx_vcache_order(const dx_mesh *mesh, dx_valence *lists, uint32_t *place, uint32_t *face_at, uint32_t cache_size);   /* FUN_0048c0f2; pops 16 */
uint32_t dx_reorder(dx_mesh *mesh, uint32_t flags, uint32_t *place, uint32_t *face_at, const uint32_t *adjacency);           /* FUN_0048ca91; pops 16 */
