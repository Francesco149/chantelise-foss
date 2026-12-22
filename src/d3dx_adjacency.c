/* d3dx_adjacency.c — src/d3dx_adjacency.h
 *
 * ConvertPointRepsToAdjacency puts the three edges of every face of the attribute table's ranges into a hash, then goes over the faces again and
 * gives each edge that has no neighbour yet one of the edges that run the other way: the one whose face's normal is closest to its own, the last
 * face put in if none is strictly closer. Both edges then leave the hash. A face with two equal representatives has no edges. GenerateAdjacency
 * makes the representatives itself (epsilon 0: a hash of the positions; else a sweep over the vertices sorted by x) and calls the slot of the
 * former.
 *
 * Stays retail's, behind a gate that names it, because the game never asks for an epsilon but 0: 0x48a770, which sorts the vertices for the
 * sweep.
 *
 * Retail divides by vertices / 3 to find a chain: a mesh of 1 or 2 vertices whose faces reach a hash divides by 0, here as there. */
#include "d3dx_adjacency.h"
#include "d3dx_core.h"
#include "gate.h"
#include "x87.h"

#define P(x) ((uint32_t)(uintptr_t)(x))
#define AT(a) ((uint8_t *)(uintptr_t)(a))
#define W(a) (*(uint32_t *)(uintptr_t)(a))
#define H(a) (*(uint16_t *)(uintptr_t)(a))
#define F(a) ((const float *)(uintptr_t)(a))
#define EDGE(a) ((dx_hash_edge *)(void *)AT(a))
#define POINT(a) ((dx_hash_point *)(void *)AT(a))
#define NEW(site, n) gc1(site, 0x4c2132u, n)                 /* operator new, delete */
#define DELETE(site, p) gc1(site, 0x4c20ecu, p)
#define ARGS(...) sizeof((uint32_t[]){ __VA_ARGS__ }) / 4, (uint32_t[]){ __VA_ARGS__ }
#define COM(site, o, slot, ...) gcn(site, W(W(o) + (slot)), ARGS(o, ##__VA_ARGS__))      /* a method of a COM object */
#define THIS(site, callee, self, ...) g_gate.call(site, callee, self, ARGS(__VA_ARGS__))
#define FAILED(r) ((int32_t)(r) < 0)
#define NONE 0xffffu                                         /* a face whose first index is this is unused */
#define GONE 0xffffffffu                                     /* no neighbour, no representative, the end of a list of corners */
#define READ_ONLY 0x10u                                      /* D3DLOCK_READONLY */

static void filled(uint32_t to, uint32_t n) { __asm__ volatile("rep stosb" : "+D"(to), "+c"(n) : "a"(0xff) : "memory"); }
static void cleared(uint32_t to, uint32_t n) { __asm__ volatile("rep stosb" : "+D"(to), "+c"(n) : "a"(0) : "memory"); }

/* ---- the edges' hash ---- */
/* FUN_00486c2d: the first edge of that face from v1 to v2 leaves its chain */
void dx_edge_remove(uint32_t v1, uint32_t v2, uint32_t face, uint32_t table, uint32_t size)
{
    uint32_t *head = (uint32_t *)AT(table) + v1 % size, previous = 0;
    for (uint32_t at = *head; at != 0; previous = at, at = EDGE(at)->next) {
        if (EDGE(at)->face != face || EDGE(at)->v2 != v2 || EDGE(at)->v1 != v1) continue;
        if (previous != 0) EDGE(previous)->next = EDGE(at)->next;
        else *head = EDGE(at)->next;
        return;
    }
}

/* the normal of the triangle (a, b, c), (a - b) x (a - c), not yet of unit length. Which of the differences go through memory as floats and
 * which stay in the FPU's registers is retail's */
static void face_cross(float normal[3], const float *a, const float *b, const float *c)
{
    const long double ux = x87_subs(a[0], &b[0]), uy = x87_subs(a[1], &b[1]), uz = x87_subs(a[2], &b[2]);
    const float vx = (float)x87_subs(a[0], &c[0]), vy = (float)x87_subs(a[1], &c[1]);
    const long double vz = x87_subs(a[2], &c[2]);
    normal[0] = (float)(vz * uy - (long double)vy * uz);
    normal[1] = (float)((long double)vx * uz - vz * ux);
    normal[2] = (float)((long double)vy * ux - (long double)vx * uy);
}
/* FUN_00486d59: the cosine between the normals of the faces (a, b, c) and (d, e, f), vertex numbers. A face without area has a normal of 0 */
long double dx_normals_dot(uint32_t a, uint32_t b, uint32_t c, uint32_t d, uint32_t e, uint32_t f, uint32_t positions, uint32_t stride)
{
    float first[3], second[3];
    face_cross(first, F(positions + a * stride), F(positions + b * stride), F(positions + c * stride));
    gc2(0x486e0a, 0x47fdd7u, P(first), P(first));            /* D3DXVec3Normalize, src/d3dxmath.c vec_normalize */
    face_cross(second, F(positions + d * stride), F(positions + e * stride), F(positions + f * stride));
    gc2(0x486e7f, 0x47fdd7u, P(second), P(second));
    return ((long double)second[2] * first[2] + (long double)second[1] * first[1]) + (long double)second[0] * first[0];
}

/* FUN_00486c7b: the face of an edge from v1 to v2 (`none` if there is none), which leaves the hash. Of several, the one whose normal is closest
 * to the asking face's, which is (v2, v1, v3). The first of the chain stays unless another is strictly closer (a NaN never is), and its cosine,
 * rounded to a float, is computed anew for every other */
uint32_t dx_edge_best(uint32_t v1, uint32_t v2, uint32_t v3, uint32_t table, uint32_t size, uint32_t none, uint32_t positions, uint32_t stride)
{
    uint32_t *head = (uint32_t *)AT(table) + v1 % size;
    uint32_t at = *head, previous = 0, face = none;
    for (; at != 0; previous = at, at = EDGE(at)->next)
        if (EDGE(at)->v2 == v2 && EDGE(at)->v1 == v1) {
            face = EDGE(at)->face;
            break;
        }
    if (at == 0) return face;
    uint32_t best = at, before_best = previous;
    for (uint32_t trail = at, walk = EDGE(at)->next; walk != 0; trail = walk, walk = EDGE(walk)->next) {
        if (EDGE(walk)->v2 != v2 || EDGE(walk)->v1 != v1) continue;
        const float so_far = (float)g_gate.callf(0x486cef, 0x486d59u, ARGS(EDGE(best)->v1, EDGE(best)->v2, EDGE(best)->v3, v2, v1, v3, positions, stride));
        const long double other = g_gate.callf(0x486d0e, 0x486d59u, ARGS(EDGE(walk)->v1, EDGE(walk)->v2, EDGE(walk)->v3, v2, v1, v3, positions, stride));
        if (other > so_far) {
            before_best = trail;
            best = walk;
            face = EDGE(walk)->face;
        }
    }
    if (face != none) {
        if (before_best != 0) EDGE(before_best)->next = EDGE(best)->next;
        else *head = EDGE(best)->next;
    }
    return face;
}

/* ---- the positions' hash ---- */
/* FUN_0048b705: the vertex that stands for this one: a point at the same position (-0 equals +0, but their bits put them into different chains
 * unless the table makes them one; a NaN equals nothing) none of whose own faces has this point's representative as a corner (such a face would
 * lose an edge). 1: *found = it. 0: this vertex becomes a point, *found = all ones */
uint32_t dx_point_insert(uint32_t position, uint32_t vertex, uint32_t table, uint32_t entries, uint32_t size, uint32_t vertex_corner,
                         uint32_t next_corner, uint32_t indices, uint32_t *n_points, uint32_t *found)
{
    const uint32_t hash = (W(position + 4) + W(position) + W(position + 8)) % size;
    *found = GONE;
    uint32_t *head = (uint32_t *)AT(table) + hash;
    for (uint32_t at = *head; at != 0; at = POINT(at)->next) {
        if (F(at)[0] != F(position)[0] || F(at)[1] != F(position)[1] || F(at)[2] != F(position)[2]) continue;
        uint32_t corner = W(vertex_corner + 4 * vertex);
        for (; corner != GONE; corner = W(next_corner + 4 * corner)) {
            const uint32_t face = indices + 6 * (corner / 3), point = POINT(at)->vertex;
            if (H(face) == point || H(face + 2) == point || H(face + 4) == point) break;
        }
        if (corner == GONE) {
            *found = POINT(at)->vertex;
            return 1;
        }
    }
    dx_hash_point *point = POINT(entries + 20 * *n_points);
    *n_points += 1;
    point->position[0] = W(position);                        /* as they are: a signalling NaN stays one */
    point->position[1] = W(position + 4);
    point->position[2] = W(position + 8);
    point->vertex = vertex;
    point->next = *head;
    *head = P(point);
    return 0;
}

/* ---- the mesh's methods ---- */
/* the three corners of a face as representatives. 0: two of them are one, the face has no edges */
static int corners(uint32_t at[3], const uint16_t *face, const uint32_t *point_reps)
{
    for (uint32_t k = 0; k < 3; k++) at[k] = point_reps != 0 ? point_reps[face[k]] : face[k];
    return at[0] != at[1] && at[0] != at[2] && at[1] != at[2];
}
/* FUN_0048766d: point_reps may be 0 (every vertex stands for itself). Only the faces of the attribute table's ranges are looked at (without a
 * table: all); the others get no neighbours. Success is what the vertex buffer's lock answered. E_FAIL: the table's ranges held more faces than
 * the mesh has, noticed after the fact (the edges then ran past their array) */
uint32_t dx_mesh16_points_to_adjacency(dx_mesh *self, const uint32_t *point_reps, uint32_t *adjacency)
{
    const uint32_t all = 3 * self->n_faces, size = self->n_vertices / 3;
    uint32_t indices = 0, vertices = 0, table = 0, entries = 0, n_edges = 0, result, r, f, k;
    dx_range whole;                                          /* only its faces are read */
    const dx_range *ranges;
    uint32_t n_ranges;
    if (adjacency == 0 || (self->options & MESH_IB_WRITEONLY) != 0) {
        result = DX_E_INVALIDCALL;
        goto out;
    }
    table = NEW(0x4876bd, 4 * size);
    entries = NEW(0x4876cc, 20 * all);
    if (table == 0 || entries == 0) {
        result = DX_E_OUTOFMEMORY;
        goto out;
    }
    result = THIS(0x4876f0, 0x483c50u, P(self), P(&indices), READ_ONLY);      /* dx_mesh_lock_indices */
    if (FAILED(result)) goto out;
    result = THIS(0x487708, 0x483c6fu, P(self), P(&vertices), READ_ONLY);     /* dx_mesh_lock_vertices */
    if (FAILED(result)) goto out;
    cleared(table, 4 * size);
    if (self->n_table == 0) {
        whole.first_face = 0;
        whole.n_faces = self->n_faces;
        ranges = &whole;
        n_ranges = 1;
    } else {
        n_ranges = self->n_table;
        ranges = (const dx_range *)(const void *)AT(self->table);
    }
    for (r = 0; r < n_ranges; r++) {
        const uint32_t first = ranges[r].first_face, end = first + ranges[r].n_faces;
        for (f = first; f < end; f++) {
            const uint16_t *face = (const uint16_t *)AT(indices) + 3 * f;
            uint32_t at[3];
            if (face[0] == NONE || !corners(at, face, point_reps)) continue;
            for (k = 0; k < 3; k++) {
                dx_hash_edge *edge = EDGE(entries + 20 * n_edges);
                uint32_t *head = (uint32_t *)AT(table) + at[k] % size;
                edge->face = f;
                edge->v1 = at[k];
                edge->v2 = at[(k + 1) % 3];
                edge->v3 = at[(k + 2) % 3];
                edge->next = *head;
                *head = P(edge);
                n_edges++;
            }
        }
    }
    filled(P(adjacency), 12 * self->n_faces);
    for (r = 0; r < n_ranges; r++) {
        const uint32_t first = ranges[r].first_face, end = first + ranges[r].n_faces;
        for (f = first; f < end; f++) {
            const uint16_t *face = (const uint16_t *)AT(indices) + 3 * f;
            uint32_t *beside = adjacency + 3 * f, at[3];
            if (face[0] == NONE) continue;
            if (!corners(at, face, point_reps)) {
                beside[0] = beside[1] = beside[2] = GONE;
                continue;
            }
            for (k = 0; k < 3; k++) {
                if (beside[k] != GONE) continue;             /* the neighbour came first and named both */
                const uint32_t from = at[k], to = at[(k + 1) % 3];
                const uint32_t other = gcn(0x4879a5, 0x486c7bu, ARGS(to, from, at[(k + 2) % 3], table, size, GONE, vertices, self->stride));
                beside[k] = other;
                if (other == GONE) continue;
                dx_edge_remove(from, to, f, table, size);
                /* which edge of the neighbour it is: the one that begins where this one ends */
                const uint16_t *theirs = (const uint16_t *)AT(indices) + 3 * other;
                uint32_t j = 0;
                for (; j < 3; j++)
                    if ((point_reps != 0 ? point_reps[theirs[j]] : theirs[j]) == to) break;
                adjacency[3 * other + j] = f;
            }
        }
    }
    if ((int32_t)n_edges > (int32_t)all) result = DX_E_FAIL;
out:
    if (indices != 0) COM(0x487a79, self->ib, BUF8_UNLOCK);
    if (vertices != 0) COM(0x487a88, self->vb, BUF8_UNLOCK);
    DELETE(0x487a8e, table);
    DELETE(0x487a96, entries);
    return result;
}

/* FUN_0048b287: representatives from the positions, then adjacency from them through the mesh's own slot. With epsilon 0 a vertex is stood for
 * by an earlier one at exactly its position. Else (a NaN too) the vertices are swept in the order 0x48a770 gives them: a vertex not yet stood
 * for takes every one behind it within the distance, as far as the sweep's window reaches, which grows while the x of the window's end is at
 * most epsilon below the vertex's own. Both ways leave alone a vertex one of whose faces has the other as a corner */
uint32_t dx_mesh16_generate_adjacency(dx_mesh *self, float epsilon, uint32_t *adjacency)
{
    dx_fvf layout;
    uint32_t block = 0, entries = 0, vertex_corner = 0, next_corner = 0, xs = 0, order = 0, point_reps = 0;
    uint32_t indices = 0, vertices = 0, n_points = 0, result, v, f, k, m;
    dx_fvf_init(&layout, self->fvf);                         /* only the stride is read */
    const uint32_t size = self->n_vertices / 3;
    if (adjacency == 0 || (self->options & MESH_IB_WRITEONLY) != 0) {
        result = DX_E_INVALIDCALL;
        goto out;
    }
    block = NEW(0x48b2f4, 4 * size);
    const uint32_t n = self->n_vertices;
    entries = NEW(0x48b306, 20 * n);
    if (entries != 0) gc4(0x48b323, 0x483be3u, entries, 20, n, 0x483c8eu);   /* dx_construct: a constructor that sets nothing */
    vertex_corner = NEW(0x48b342, 4 * self->n_vertices);
    next_corner = NEW(0x48b354, 12 * self->n_faces);
    point_reps = NEW(0x48b363, 4 * self->n_vertices);
    if (block == 0 || entries == 0 || vertex_corner == 0 || next_corner == 0 || point_reps == 0) goto no_memory;
    cleared(block, 4 * size);
    filled(vertex_corner, 4 * self->n_vertices);
    result = THIS(0x48b3d2, 0x483c50u, P(self), P(&indices), READ_ONLY);      /* dx_mesh_lock_indices */
    if (FAILED(result)) goto out;
    /* the corners of each vertex, the last face first: vertex_corner begins a list that next_corner links */
    for (f = 0; f < self->n_faces; f++)
        for (k = 0; k < 3; k++) {
            const uint32_t corner = 3 * f + k, at = H(indices + 2 * corner);
            W(next_corner + 4 * corner) = W(vertex_corner + 4 * at);
            W(vertex_corner + 4 * at) = corner;
        }
    result = THIS(0x48b441, 0x483c6fu, P(self), P(&vertices), READ_ONLY);     /* dx_mesh_lock_vertices */
    if (FAILED(result)) goto out;
    if (epsilon == 0.0f) {
        uint32_t position = vertices;
        for (v = 0; v < self->n_vertices; v++, position += layout.stride) {
            uint32_t found;
            if (dx_point_insert(position, v, block, entries, size, vertex_corner, next_corner, indices, &n_points, &found))
                W(point_reps + 4 * v) = found;
            else
                W(point_reps + 4 * v) = v;
        }
    } else {
        xs = NEW(0x48b4bf, 4 * self->n_vertices);
        order = NEW(0x48b4d0, 4 * self->n_vertices);
        if (xs == 0 || order == 0) goto no_memory;
        for (v = 0; v < self->n_vertices; v++) *(float *)AT(xs + 4 * v) = x87_moved(*F(vertices + v * layout.stride));
        gc3(0x48b50c, 0x48a770u, order, xs, self->n_vertices);               /* stays retail's: the game does not reach it */
        const long double close = (long double)epsilon * epsilon;
        filled(point_reps, 4 * self->n_vertices);
        uint32_t end = 0;                                    /* of the window, a place in `order`; it never goes back */
        for (k = 0; k < self->n_vertices; k++) {
            if (end < self->n_vertices) {
                const uint32_t x = xs + 4 * W(order + 4 * k);
                while (end < self->n_vertices && (long double)*F(x) - *F(xs + 4 * W(order + 4 * end)) <= epsilon) end++;
            }
            const uint32_t i = W(order + 4 * k);
            if (W(point_reps + 4 * i) != GONE) continue;
            W(point_reps + 4 * i) = i;
            const float *here = F(vertices + i * layout.stride);
            for (m = k + 1; m < end; m++) {
                const uint32_t j = W(order + 4 * m);
                if (W(point_reps + 4 * j) != GONE) continue;
                const float *there = F(vertices + j * layout.stride);
                const long double dx = (long double)there[0] - here[0], dy = (long double)there[1] - here[1], dz = (long double)there[2] - here[2];
                if (!((dz * dz + dy * dy) + dx * dx < close)) continue;
                uint32_t corner = W(vertex_corner + 4 * i);
                for (; corner != GONE; corner = W(next_corner + 4 * corner)) {
                    const uint32_t face = indices + 6 * (corner / 3);
                    if (H(face) == j || H(face + 2) == j || H(face + 4) == j) break;
                }
                if (corner == GONE) W(point_reps + 4 * j) = i;
            }
        }
    }
    result = COM(0x48b68d, P(self), XMESH_POINTS_TO_ADJACENCY, point_reps, P(adjacency));
    goto out;
no_memory:
    result = DX_E_OUTOFMEMORY;
out:
    DELETE(0x48b69e, block);
    DELETE(0x48b6a6, entries);
    DELETE(0x48b6ae, vertex_corner);
    DELETE(0x48b6b6, next_corner);
    DELETE(0x48b6be, xs);
    DELETE(0x48b6c6, order);
    DELETE(0x48b6ce, point_reps);
    if (vertices != 0) COM(0x48b6e1, self->vb, BUF8_UNLOCK);
    if (indices != 0) COM(0x48b6ef, self->ib, BUF8_UNLOCK);
    return result;
}
