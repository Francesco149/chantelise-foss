/* d3dx_optimize.c — src/d3dx_optimize.h
 *
 * The core works on two maps of the faces, `place` (where each old face goes) and `face_at` (which old face is at each place), and one of the
 * vertices, `vertex_map` (the new number of each old vertex, 0xffff = dropped). Each step fills or composes them, then the faces are moved along
 * their cycles with everything they carry. In order: split the vertices that two attributes share, drop faces marked unused, sort by attribute and
 * make the table, order each range for the vertex cache, number the vertices by first use, and at last move the vertices (a new buffer, or in
 * place) and hand out the remaps.
 *
 * Retail counts faces and vertices in WORDs; a 16-bit mesh has fewer than 0xffff of each, so the counts here do not wrap either. */
#include "d3dx_optimize.h"
#include "d3dx_core.h"
#include "gate.h"

#define P(x) ((uint32_t)(uintptr_t)(x))
#define AT(a) ((uint8_t *)(uintptr_t)(a))
#define W(a) (*(uint32_t *)(uintptr_t)(a))
#define H(a) (*(uint16_t *)(uintptr_t)(a))
#define MESH(a) ((dx_mesh *)(void *)AT(a))
#define NEW(site, n) gc1(site, 0x4c2132u, n)                 /* operator new, delete */
#define DELETE(site, p) gc1(site, 0x4c20ecu, p)
#define ARGS(...) sizeof((uint32_t[]){ __VA_ARGS__ }) / 4, (uint32_t[]){ __VA_ARGS__ }
#define COM(site, o, slot, ...) gcn(site, W(W(o) + (slot)), ARGS(o, ##__VA_ARGS__))      /* a method of a COM object */
#define THIS(site, callee, self, ...) g_gate.call(site, callee, self, ARGS(__VA_ARGS__))
#define FAILED(r) ((int32_t)(r) < 0)
#define NONE 0xffffu                                         /* a WORD index that is none; a face whose first is this is unused */
#define GONE 0xffffffffu
#define LOCK_SOURCE 0x810u                                   /* D3DLOCK_NOSYSLOCK | D3DLOCK_READONLY */

static void copied(uint32_t to, uint32_t from, uint32_t n) { __asm__ volatile("rep movsb" : "+D"(to), "+S"(from), "+c"(n) : : "memory"); }
static void filled(uint32_t to, uint32_t n) { __asm__ volatile("rep stosb" : "+D"(to), "+c"(n) : "a"(0xff) : "memory"); }
static void cleared(uint32_t to, uint32_t n) { __asm__ volatile("rep stosb" : "+D"(to), "+c"(n) : "a"(0) : "memory"); }

/* ---- the steps ---- */
/* FUN_00483740: the difference, which wraps: ids further than 2^31 apart come out the wrong way round */
int32_t dx_compare_attributes(const uint32_t *a, const uint32_t *b) { return (int32_t)(*a - *b); }

/* FUN_004845ac: the faces that are used move up to the front in the maps (the mesh is not touched), the vertices they use are numbered in their
 * old order */
uint32_t dx_compact_faces(const dx_mesh *self, uint32_t *place, uint32_t *face_at, uint32_t *vertex_map)
{
    uint32_t i, kept = 0;
    for (i = 0; i < self->n_vertices; i++) vertex_map[i] = NONE;
    for (i = 0; i < self->n_faces; i++) face_at[i] = i;
    for (i = 0; i < self->n_faces; i++) {
        const uint16_t *face = (const uint16_t *)AT(self->locked_indices) + 3 * i;
        if (face[0] == NONE) {
            place[i] = NONE;
            continue;
        }
        place[i] = kept;
        face_at[kept] = i;
        kept++;
        vertex_map[face[0]] = 1;
        vertex_map[face[1]] = 1;
        vertex_map[face[2]] = 1;
    }
    for (i = kept; i < self->n_faces; i++) face_at[i] = NONE;
    uint32_t number = 0;
    for (i = 0; i < self->n_vertices; i++)
        if (vertex_map[i] != NONE) vertex_map[i] = number++;
    return 0;
}
/* FUN_00484692: the vertices numbered as the faces, in their new order, use them first. face_at is read as WORDs */
uint32_t dx_vertex_order(const dx_mesh *self, const uint32_t *face_at, uint32_t *order)
{
    uint32_t i, number = 0;
    for (i = 0; i < self->n_vertices; i++) order[i] = NONE;
    for (i = 0; i < self->n_faces; i++) {
        const uint32_t face = (uint16_t)face_at[i];
        if (face == NONE) continue;
        const uint16_t *corner = (const uint16_t *)AT(self->locked_indices) + 3 * face;
        for (uint32_t k = 0; k < 3; k++)
            if (order[corner[k]] == NONE) order[corner[k]] = number++;
    }
    return 0;
}
/* FUN_00484714: the attributes of the used faces, each once, in the order they appear: *ids = their array (the caller's to delete), *n = how many.
 * The array starts at 10 and doubles. Without faces both are 0; without memory neither is written */
uint32_t dx_attribute_ids(const dx_mesh *self, uint32_t *ids, uint32_t *n)
{
    uint32_t list = 0, count = 0, room = 10, last = 0, result = 0;
    if (self->n_faces == 0) {
        *n = 0;
        *ids = 0;
        goto out;
    }
    list = NEW(0x48474a, 40);
    if (list == 0) {
        result = DX_E_OUTOFMEMORY;
        goto out;
    }
    for (uint32_t i = 0; i < self->n_faces; i++) {
        if (H(self->locked_indices + 6 * i) == NONE) continue;
        const uint32_t attribute = W(self->attributes + 4 * i);
        if (attribute == last && count != 0) continue;       /* a run */
        last = attribute;
        uint32_t k = 0;
        while (k < count && W(list + 4 * k) != attribute) k++;
        if (k != count) continue;
        if (count == room) {
            room *= 2;
            const uint32_t larger = NEW(0x4847cb, 4 * room);
            if (larger == 0) {
                result = DX_E_OUTOFMEMORY;
                goto out;
            }
            copied(larger, list, 4 * count);
            DELETE(0x4847ee, list);
            list = larger;
        }
        W(list + 4 * count) = attribute;
        count++;
    }
    *ids = list;
    *n = count;
    list = 0;                                                /* the caller's now */
out:
    DELETE(0x484835, list);
    return result;
}
/* FUN_00484bbe: a face's three indices through the vertex map, and its neighbours' numbers through the faces' map when the mesh keeps adjacency */
void dx_remap_face(const dx_mesh *self, uint32_t face, const uint32_t *vertex_map, const uint32_t *place)
{
    uint16_t *corner = (uint16_t *)AT(self->locked_indices) + 3 * face;
    uint16_t *beside = (uint16_t *)AT(self->adjacency) + 3 * face;
    if (corner[0] == NONE) return;
    for (uint32_t k = 0; k < 3; k++) {
        corner[k] = (uint16_t)vertex_map[corner[k]];
        if ((self->flags & MESH_HAS_ADJACENCY) != 0) {
            const uint32_t next = beside[k];
            beside[k] = next != NONE ? (uint16_t)place[next] : (uint16_t)NONE;
        }
    }
}
/* FUN_00484cbf: two faces change places with their adjacency, attribute and face remap. A WORD at a time: a face with itself stays */
void dx_swap_faces(const dx_mesh *self, uint32_t a, uint32_t b)
{
    uint16_t *ia = (uint16_t *)AT(self->locked_indices) + 3 * a, *ib = (uint16_t *)AT(self->locked_indices) + 3 * b;
    uint16_t *na = (uint16_t *)AT(self->adjacency) + 3 * a, *nb = (uint16_t *)AT(self->adjacency) + 3 * b;
    for (uint32_t k = 0; k < 3; k++) {
        uint16_t keep = ib[k];
        ib[k] = ia[k];
        ia[k] = keep;
        if ((self->flags & MESH_HAS_ADJACENCY) != 0) {
            keep = nb[k];
            nb[k] = na[k];
            na[k] = keep;
        }
    }
    if ((self->flags & MESH_HAS_ATTRIBUTES) != 0) {
        const uint32_t first = W(self->attributes + 4 * a), second = W(self->attributes + 4 * b);
        W(self->attributes + 4 * b) = first;
        W(self->attributes + 4 * a) = second;
    }
    if ((self->flags & MESH_HAS_FACE_REMAP) != 0) {
        const uint16_t first = H(self->face_remap + 2 * a), second = H(self->face_remap + 2 * b);
        H(self->face_remap + 2 * b) = first;
        H(self->face_remap + 2 * a) = second;
    }
}
/* FUN_00489072: the faces grouped by attribute (the ids in qsort's order, the faces of one in the order they had) and the attribute table that
 * says so; the vertices grouped the same way. With keep_vertices and a table the ids are the table's and each row keeps its vertex range: then a
 * vertex outside the range of the attribute that uses it first is an error (the vertices stay where they are). An attribute the old table does
 * not name counts past the end of the arrays, as in retail. place gets the new face of each old one, face_at the reverse */
uint32_t dx_sort_attributes(dx_mesh *self, uint32_t *place, uint32_t *face_at, uint32_t *vertex_map, uint32_t keep_vertices)
{
    uint32_t result = 0, counts = 0, ids = 0, old_table = 0, n_ids, i, k, last, last_at;   /* counts: faces, first face, vertices, first vertex */
    if (keep_vertices != 0 && self->table != 0) {
        n_ids = self->n_table;
        ids = NEW(0x4890a1, 4 * n_ids);
        if (ids == 0) goto no_memory;
        for (i = 0; i < n_ids; i++) W(ids + 4 * i) = W(self->table + 20 * i);
    } else {
        result = THIS(0x4890e4, 0x484714u, P(self), P(&ids), P(&n_ids));     /* dx_attribute_ids */
        if (FAILED(result)) goto out;
        gc4(0x489102, 0x4c3577u, ids, n_ids, 4, 0x483740u);  /* the CRT's qsort, dx_compare_attributes */
    }
    counts = NEW(0x489110, 16 * n_ids);
    if (counts == 0) goto no_memory;
    for (i = 0; i < n_ids; i++) W(counts + 16 * i) = W(counts + 16 * i + 8) = 0;
    for (i = 0; i < self->n_vertices; i++) vertex_map[i] = NONE;

    /* how many faces and vertices each attribute has: vertex_map holds the attribute's number meanwhile */
    for (last = 0, last_at = 0; last_at < n_ids && W(ids + 4 * last_at) != 0; last_at++) ;
    for (i = 0; i < self->n_faces; i++) {
        const uint32_t face = (uint16_t)face_at[i];
        if (face == NONE) continue;
        const uint32_t attribute = W(self->attributes + 4 * face);
        if (attribute != last) {
            for (k = 0; k < n_ids && W(ids + 4 * k) != attribute; k++) ;
            last = attribute;
            last_at = k;
        }
        for (k = 0; k < 3; k++) {
            const uint32_t vertex = H(self->locked_indices + 6 * face + 2 * k);
            if (vertex_map[vertex] != NONE) continue;
            vertex_map[vertex] = last_at;
            W(counts + 16 * last_at + 8) += 1;
        }
        W(counts + 16 * last_at) += 1;
    }
    old_table = self->table;
    self->n_table = n_ids;
    self->table = NEW(0x48920c, 20 * n_ids);
    if (self->table == 0) goto no_memory;
    uint32_t first_face = 0, first_vertex = 0;
    for (k = 0; k < n_ids; k++) {
        W(counts + 16 * k + 4) = first_face;
        W(self->table + 20 * k) = W(ids + 4 * k);
        W(self->table + 20 * k + 4) = first_face;
        W(self->table + 20 * k + 8) = W(counts + 16 * k);
        first_face += W(counts + 16 * k);
        W(counts + 16 * k + 12) = first_vertex;
        W(self->table + 20 * k + 12) = first_vertex;
        W(self->table + 20 * k + 16) = W(counts + 16 * k + 8);
        first_vertex += W(counts + 16 * k + 8);
    }
    if (keep_vertices != 0 && old_table != 0)
        for (k = 0; k < n_ids; k++) {
            W(self->table + 20 * k + 12) = W(old_table + 20 * k + 12);
            W(self->table + 20 * k + 16) = W(old_table + 20 * k + 16);
        }

    /* each face's new place */
    for (last = 0, last_at = 0; last_at < n_ids && W(ids + 4 * last_at) != 0; last_at++) ;
    for (i = 0; i < self->n_faces; i++) {
        const uint32_t face = (uint16_t)face_at[i];
        if (face == NONE) continue;
        const uint32_t attribute = W(self->attributes + 4 * face);
        if (attribute != last) {
            for (k = 0; k < n_ids && W(ids + 4 * k) != attribute; k++) ;
            last = attribute;
            last_at = k;
        }
        place[face] = W(counts + 16 * last_at + 4);
        W(counts + 16 * last_at + 4) += 1;
    }
    if (keep_vertices == 0) {
        for (i = 0; i < self->n_vertices; i++) {
            k = vertex_map[i];
            if (k == NONE) continue;
            vertex_map[i] = W(counts + 16 * k + 12);
            W(counts + 16 * k + 12) += 1;
        }
    } else {
        for (i = 0; i < self->n_vertices; i++) {
            k = vertex_map[i];
            if (k == NONE) continue;
            const uint32_t start = W(self->table + 20 * k + 12);
            if (start > i || W(self->table + 20 * k + 16) + start <= i) {
                char text[0x100];                            /* made and never shown */
                gc3(0x489457, 0x4c238fu, P(text), 0x4d6478u, i);             /* sprintf */
                result = DX_E_CANNOT_ATTRIBUTE_SORT;
                goto out;
            }
            vertex_map[i] = i;
        }
    }
    for (i = 0; i < self->n_faces; i++) face_at[i] = NONE;
    for (i = 0; i < self->n_faces; i++) {
        const uint32_t at = (uint16_t)place[i];
        if (at != NONE) face_at[at] = i;
    }
    self->flags |= MESH_HAS_TABLE;
    goto out;
no_memory:
    result = DX_E_OUTOFMEMORY;
out:
    DELETE(0x4893ca, counts);
    DELETE(0x4893d2, ids);
    DELETE(0x4893da, old_table);
    if (FAILED(result)) {                                    /* the table goes; its count stays */
        const uint32_t table = self->table;
        self->flags &= ~(uint32_t)MESH_HAS_TABLE;
        DELETE(0x4893ee, table);
        self->table = 0;
    }
    return result;
}
/* FUN_0048946b: a vertex that faces of more than one attribute use gets a copy for each further one. The mesh's indices are changed and its
 * n_vertices counts the copies; the buffer is not touched: *split_from says which vertex each copy is of (the caller's to delete, also after a
 * failure), *n_split how many there are. The copies of one vertex form a list: head[vertex], then next[copy] */
uint32_t dx_split_shared_vertices(dx_mesh *self, uint32_t *split_from, uint32_t *n_split)
{
    const uint32_t n_vertices = self->n_vertices;            /* the copies are numbered from here on */
    uint32_t next = 0, copy_attribute = 0, n_attributes = 0, room_attributes = 0, n_next = 0, room_next = 0, room_from = 0, result = 0;
    uint32_t attribute, added, copy, i;
    uint16_t added_word;
    *split_from = 0;
    *n_split = 0;
    const uint32_t head = NEW(0x4894a6, 2 * self->n_vertices);               /* uint16_t [vertices] */
    const uint32_t first_attribute = NEW(0x4894b5, 4 * self->n_vertices);    /* uint32_t [vertices]: the attribute that keeps the vertex */
    if (head == 0 || first_attribute == 0) goto no_memory;
    filled(first_attribute, 4 * self->n_vertices);
    filled(head, 2 * self->n_vertices);
    for (i = 0; i < self->n_faces; i++) {
        const uint32_t face = self->locked_indices + 6 * i;
        if (H(face) == NONE) continue;
        attribute = W(self->attributes + 4 * i);
        for (uint32_t k = 0; k < 3; k++) {
            const uint32_t corner = face + 2 * k;
            const uint32_t vertex = H(corner);
            if (W(first_attribute + 4 * vertex) == attribute) continue;
            if (W(first_attribute + 4 * vertex) == GONE) {
                W(first_attribute + 4 * vertex) = attribute;
                continue;
            }
            copy = H(head + 2 * vertex);
            while (copy != NONE && W(copy_attribute + 4 * copy) != attribute) copy = H(next + 2 * copy);
            if (copy != NONE) {
                H(corner) = (uint16_t)(n_vertices + copy);
                continue;
            }
            if (room_attributes == 0) {                      /* the first copy */
                room_next = room_attributes = room_from = 0x100;
                next = NEW(0x48959e, 0x200);
                copy_attribute = NEW(0x4895ac, 0x400);
                *split_from = NEW(0x4895b5, 0x400);
                if (next == 0 || copy_attribute == 0 || *split_from == 0) goto no_memory;
            }
            added_word = (uint16_t)self->n_vertices;
            self->n_vertices++;
            const uint16_t index = (uint16_t)*n_split;
            if (gc4(0x489606, 0x484844u, P(&copy_attribute), P(&attribute), P(&n_attributes), P(&room_attributes)) == 0) goto no_memory;
            if (gc4(0x489626, 0x4848e2u, P(&next), P(&added_word), P(&n_next), P(&room_next)) == 0) goto no_memory;
            added = H(corner);
            if (gc4(0x489646, 0x484844u, P(split_from), P(&added), P(n_split), P(&room_from)) == 0) goto no_memory;
            H(next + 2 * index) = H(head + 2 * H(corner));
            H(head + 2 * H(corner)) = index;
            H(corner) = added_word;
        }
    }
    goto out;
no_memory:
    result = DX_E_OUTOFMEMORY;
out:
    DELETE(0x4896b1, head);
    DELETE(0x4896b9, next);
    DELETE(0x4896c1, first_attribute);
    DELETE(0x4896c9, copy_attribute);
    return result;
}
/* FUN_00489820: every face to its place (place[face], 0xffff: it is dropped), cycle by cycle from the lowest face of each, the vertex map applied
 * once to each; then n_faces counts the faces that have a place. A chain that ends without coming back to its start leaves that face's indices
 * as they were */
uint32_t dx_permute_faces(dx_mesh *self, uint32_t *place, const uint32_t *vertex_map)
{
    uint32_t result = 0;
    const uint32_t done = NEW(0x48983a, self->n_vertices > self->n_faces ? self->n_vertices : self->n_faces);   /* a byte a face */
    if (done == 0) {
        result = DX_E_OUTOFMEMORY;
        goto out;
    }
    cleared(done, self->n_faces);
    for (uint32_t i = 0; i < self->n_faces; i++) {
        if (AT(done)[i] != 0) continue;
        uint32_t to = place[i];
        if (to == NONE) continue;
        while (to != i) {
            dx_swap_faces(self, i, to);
            dx_remap_face(self, to, vertex_map, place);
            AT(done)[to] = 1;
            to = place[to];
            if (to == NONE || AT(done)[to] != 0) break;
        }
        if (to == i) dx_remap_face(self, i, vertex_map, place);
    }
    uint32_t kept = 0;
    for (uint32_t i = 0; i < self->n_faces; i++) {
        if (place[i] != NONE) kept++;
        else place[i] = GONE;
    }
    self->n_faces = kept;
out:
    DELETE(0x4898fb, done);
    return result;
}

/* ---- the whole ---- */
/* FUN_0048d405: what both methods and the clone end in. COMPACT is always on, the two orders bring ATTRIBUTE_SORT with them. source_vb (of
 * source_fvf) fills a mesh that has no vertex buffer yet; the mesh's indices are locked already. The caller's face_remap gets as many faces as
 * are left, adjacency_out too. The vertex cache order writes its own numbering of the vertices to a temporary of 4 n_vertices bytes */
uint32_t dx_mesh16_optimize_core(dx_mesh *self, uint32_t flags, const uint32_t *adjacency, uint32_t *adjacency_out, uint32_t *face_remap,
                                 uint32_t *vertex_remap, uint32_t source_vb, uint32_t source_fvf)
{
    uint32_t result, place = 0, face_at = 0, sorted = 0, vertex_map = 0, order = 0, split_from = 0, n_split = 0, n_before = 0;
    uint32_t buffer = 0, old_of = 0, locked = 0, source_locked = 0, source = 0, old_remap = 0;    /* old_of: the buffer's data */
    const uint32_t faces_given = self->n_faces;
    uint32_t i, k;
    if (flags == 0 || (flags & 0x00ffefffu) != 0 || (adjacency == 0 && adjacency_out != 0) || ((flags & OPT_UNKNOWN_40000000) != 0 && self->n_table == 0)) {
        result = DX_E_INVALIDCALL;
        goto out;
    }
    flags |= OPT_COMPACT;
    if ((flags & (OPT_VERTEX_CACHE | OPT_STRIP_REORDER)) != 0) flags |= OPT_ATTRIBUTE_SORT;
    const int sorting = (flags & OPT_ATTRIBUTE_SORT) != 0 && (flags & OPT_UNKNOWN_40000000) == 0;
    if (sorting) {
        n_before = self->n_vertices;
        result = THIS(0x48d4ad, 0x48946bu, P(self), P(&split_from), P(&n_split));       /* dx_split_shared_vertices */
        if (FAILED(result)) goto out;
        if (n_split != 0 && (flags & OPT_IGNORE_VERTICES) != 0) {
            result = DX_E_CANNOT_ATTRIBUTE_SORT;
            goto out;
        }
    }
    place = NEW(0x48d4db, 4 * self->n_faces);
    face_at = NEW(0x48d4ea, 4 * self->n_faces);
    vertex_map = NEW(0x48d4f9, 4 * self->n_vertices);
    if (place == 0 || face_at == 0 || vertex_map == 0) goto no_memory;
    const uint32_t n_all = self->n_vertices;
    const uint32_t ordering = flags & (OPT_VERTEX_CACHE | OPT_STRIP_REORDER);
    if (ordering != 0) {
        sorted = NEW(0x48d535, 4 * self->n_faces);
        if (sorted == 0) goto no_memory;
    }
    if ((flags & OPT_UNKNOWN_40000000) == 0) {
        result = dx_compact_faces(self, (uint32_t *)AT(place), (uint32_t *)AT(face_at), (uint32_t *)AT(vertex_map));   /* always 0 */
    } else {
        for (i = 0; i < self->n_faces; i++) {
            W(face_at + 4 * i) = i;
            W(place + 4 * i) = i;
        }
        for (i = 0; i < self->n_vertices; i++) W(vertex_map + 4 * i) = i;
    }
    if (sorting) {
        result = THIS(0x48d5c0, 0x489072u, P(self), place, face_at, vertex_map, flags & OPT_IGNORE_VERTICES);   /* dx_sort_attributes */
        if (FAILED(result)) goto out;
    }
    if ((flags & OPT_IGNORE_VERTICES) != 0)
        for (i = 0; i < self->n_vertices; i++) W(vertex_map + 4 * i) = i;
    result = THIS(0x48d5fa, 0x489820u, P(self), place, vertex_map);                      /* dx_permute_faces */
    if (FAILED(result)) goto out;
    if (ordering != 0) {
        copied(sorted, face_at, 4 * self->n_faces);
        result = THIS(0x48d63c, 0x48ca91u, P(self), flags, place, face_at, P(adjacency));   /* dx_reorder, src/d3dx_vcache.c */
        if (FAILED(result)) goto out;
        order = NEW(0x48d653, 4 * self->n_vertices);
        if (order == 0) goto no_memory;
        if ((flags & OPT_IGNORE_VERTICES) == 0) {
            result = dx_vertex_order(self, (const uint32_t *)AT(face_at), (uint32_t *)AT(order));     /* always 0 */
            for (i = 0; i < self->n_vertices; i++)
                if (W(vertex_map + 4 * i) != NONE) W(vertex_map + 4 * i) = W(order + 4 * W(vertex_map + 4 * i));
        } else {
            for (i = 0; i < self->n_vertices; i++) W(order + 4 * i) = i;
        }
        result = THIS(0x48d6be, 0x489820u, P(self), place, order);
        if (FAILED(result)) goto out;
        for (i = 0; i < self->n_faces; i++) {
            const uint32_t at = W(face_at + 4 * i);
            W(face_at + 4 * i) = at != GONE ? W(sorted + 4 * at) : GONE;
        }
        for (i = 0; i < self->n_faces; i++) W(place + 4 * i) = NONE;
        for (i = 0; i < self->n_faces; i++) {
            const uint32_t at = W(face_at + 4 * i);
            if (at != NONE) W(place + 4 * at) = i;
        }
    }
    /* the new vertices' old numbers: wanted by the caller, or to move them */
    if (vertex_remap != 0 || n_split != 0 || self->max_vertices == 0) {
        result = gc2(0x48d749, 0x4834e3u, 4 * self->n_vertices, P(&buffer));             /* D3DXCreateBuffer */
        if (FAILED(result)) goto out;
        old_of = COM(0x48d75f, buffer, XBUFFER_POINTER);
        for (i = 0; i < self->n_vertices; i++) W(old_of + 4 * i) = GONE;
        for (i = 0; i < n_all; i++) {
            const uint32_t to = W(vertex_map + 4 * i);
            if (to != NONE) W(old_of + 4 * to) = i;
        }
        if (n_split != 0)                                    /* a copy goes back to the vertex it is of */
            for (i = 0; i < self->n_vertices; i++) {
                const uint32_t old = W(old_of + 4 * i);
                if (old != GONE && old >= n_before) W(old_of + 4 * i) = W(split_from + 4 * (old - n_before));
            }
    }
    if (n_split == 0 && self->max_vertices != 0) {           /* the same number of vertices: moved within the buffer */
        result = THIS(0x48d7d2, 0x483c6fu, P(self), P(&locked), 0);                      /* dx_mesh_lock_vertices */
        if (FAILED(result)) goto out;
        result = THIS(0x48d7ea, 0x4896dbu, P(self), vertex_map, locked);                 /* not ported */
        if (FAILED(result)) goto out;
    } else if ((self->flags & MESH_SHARES_VERTICES) == 0) {  /* a new buffer, filled from the old one or the source */
        old_remap = self->vertex_remap;
        source = self->vb;
        const uint32_t n = self->n_vertices;
        if (self->max_vertices == 0) {
            source = source_vb;
            COM(0x48d828, source, COM_ADDREF);
        }
        self->vb = 0;
        self->n_vertices = 0;
        self->max_vertices = 0;
        self->vertex_remap = 0;
        result = THIS(0x48d83f, 0x487aa7u, P(self), self->n_faces, n);                   /* dx_mesh16_resize */
        if (FAILED(result)) goto out;
        result = THIS(0x48d858, 0x483c6fu, P(self), P(&locked), 0);
        if (FAILED(result)) goto out;
        result = COM(0x48d876, source, BUF8_LOCK, 0, 0, P(&source_locked), LOCK_SOURCE);
        if (FAILED(result)) goto out;
        uint32_t to = locked;
        if (self->fvf == source_fvf) {
            for (i = 0; i < self->n_vertices; i++, to += self->stride) copied(to, source_locked + W(old_of + 4 * i) * self->stride, self->stride);
        } else {
            dx_converter c;
            dx_converter_init(&c, source_fvf, self->fvf);
            for (i = 0; i < self->n_vertices; i++, to += self->stride) dx_convert(&c, AT(source_locked + W(old_of + 4 * i) * c.from.stride), AT(to));
        }
        /* a vertex past the last used one has no old number (all ones): what lies before the source is copied, and before the old remap */
        if (old_remap != 0)
            for (i = 0; i < self->n_vertices; i++) H(self->vertex_remap + 2 * i) = (uint16_t)W(vertex_map + 4 * H(old_remap + 2 * W(old_of + 4 * i)));
        k = 0;
        for (i = 0; i < self->n_vertices; i++) {
            if (W(vertex_map + 4 * i) != NONE) k++;
            else W(vertex_map + 4 * i) = GONE;
        }
        self->n_vertices = k;
    }
    if (face_remap != 0) copied(P(face_remap), (flags & OPT_FACE_REMAP_IS_PLACE) != 0 ? place : face_at, 4 * self->n_faces);
    if (adjacency_out != 0) {
        if (adjacency_out == adjacency) {
            result = gc3(0x48d996, 0x4833dfu, place, P(adjacency_out), faces_given);     /* not ported */
            if (FAILED(result)) goto out;
        } else {
            for (i = 0; i < self->n_faces; i++) {
                const uint32_t *was = adjacency + 3 * W(face_at + 4 * i);
                for (k = 0; k < 3; k++) adjacency_out[3 * i + k] = was[k] != GONE ? W(place + 4 * was[k]) : GONE;
            }
        }
    }
    if (vertex_remap != 0) {
        *vertex_remap = buffer;
        buffer = 0;
    }
    goto out;
no_memory:
    result = DX_E_OUTOFMEMORY;
out:
    DELETE(0x48da10, vertex_map);
    DELETE(0x48da18, place);
    DELETE(0x48da20, face_at);
    DELETE(0x48da28, sorted);
    DELETE(0x48da30, split_from);
    DELETE(0x48da38, order);
    if (self->vertex_remap != old_remap) DELETE(0x48da49, old_remap);
    if (locked != 0) COM(0x48da5b, self->vb, BUF8_UNLOCK);
    if (source_locked != 0) COM(0x48da6a, source, BUF8_UNLOCK);
    if (buffer != 0) COM(0x48da77, buffer, COM_RELEASE);
    if (source != 0) COM(0x48da81, source, COM_RELEASE);
    return result;
}

/* D3DXMESH_* bits of the flags of Optimize: they are the new mesh's options, else it takes this one's (and SHARE_VERTICES as asked) */
static uint32_t options_of(const dx_mesh *self, uint32_t *flags)
{
    uint32_t options = *flags & 0x1cfffu;
    if (options != 0) {
        if ((*flags & OPT_SHARE_VERTICES) != 0) options |= MESH_VB_SHARE;
        if ((self->options & MESH_32BIT) != 0) options |= MESH_32BIT;
        *flags &= 0xfffe3000u;
    } else {
        options = self->options;
        if ((*flags & OPT_SHARE_VERTICES) != 0) options |= MESH_VB_SHARE;
        else options &= ~(uint32_t)MESH_VB_SHARE;
    }
    return options;
}

/* FUN_0048fc31: a clone of the faces (in `fvf`), optimized; its vertex buffer is made by the core from this mesh's */
uint32_t dx_mesh16_optimize_clone(dx_mesh *self, uint32_t flags, const uint32_t *adjacency, uint32_t *adjacency_out, uint32_t *face_remap,
                                  uint32_t *vertex_remap, uint32_t fvf, uint32_t *out)
{
    uint32_t mesh, result;
    const uint32_t options = options_of(self, &flags);
    if ((flags & 0xe0ffefffu) != 0) return DX_E_INVALIDCALL;
    mesh = NEW(0x48fc95, sizeof(dx_mesh));
    if (mesh != 0) mesh = gct3(0x48fcaf, 0x48a95eu, mesh, self->device, fvf, options);  /* dx_mesh16_ctor */
    if (mesh == 0) return DX_E_OUTOFMEMORY;
    result = THIS(0x48fcd8, 0x487aa7u, mesh, self->n_faces, 0);                          /* dx_mesh16_resize */
    if (FAILED(result)) goto fail;
    result = THIS(0x48fce7, 0x488491u, mesh, P(self));                                   /* dx_mesh16_copy */
    if (FAILED(result)) goto fail;
    MESH(mesh)->n_vertices = self->n_vertices;
    result = THIS(0x48fd01, 0x483c50u, mesh, P(&MESH(mesh)->locked_indices), 0);         /* dx_mesh_lock_indices */
    if (FAILED(result)) goto fail;
    result = THIS(0x48fd24, 0x48d405u, mesh, flags, P(adjacency), P(adjacency_out), P(face_remap), P(vertex_remap), self->vb, self->fvf);
    if (FAILED(result)) goto fail;
    if (MESH(mesh)->locked_indices != 0) {
        COM(0x48fd3b, MESH(mesh)->ib, BUF8_UNLOCK);
        MESH(mesh)->locked_indices = 0;
    }
    *out = mesh;
    return result;
fail:
    if (MESH(mesh)->locked_indices != 0) COM(0x48fd5d, MESH(mesh)->ib, BUF8_UNLOCK);
    COM(0x48fd63, mesh, COM_RELEASE);
    return result;
}
/* FUN_0048dca8: ID3DXMesh::Optimize, a new mesh. One that shares vertex buffers takes this one's and leaves the vertices alone */
uint32_t dx_mesh16_optimize(dx_mesh *self, uint32_t flags, const uint32_t *adjacency, uint32_t *adjacency_out, uint32_t *face_remap,
                            uint32_t *vertex_remap, uint32_t *out)
{
    uint32_t mesh, result;
    if ((flags & 0xe0fe2000u) != 0 || (flags & MESH_32BIT) != 0 || (flags & MESH_IB_WRITEONLY) != 0) return DX_E_INVALIDCALL;
    if ((self->options & (MESH_IB_WRITEONLY | MESH_VB_WRITEONLY)) != 0) return DX_E_INVALIDCALL;
    const uint32_t options = options_of(self, &flags);
    mesh = NEW(0x48dd30, sizeof(dx_mesh));
    if (mesh != 0) mesh = gct3(0x48dd4a, 0x48a95eu, mesh, self->device, self->fvf, options);
    if (mesh == 0) return DX_E_OUTOFMEMORY;
    result = THIS(0x48dd81, 0x487aa7u, mesh, self->n_faces, (MESH(mesh)->flags & MESH_SHARES_VERTICES) != 0 ? self->n_vertices : 0);
    if (FAILED(result)) goto fail;
    if ((MESH(mesh)->flags & MESH_SHARES_VERTICES) != 0) {
        const uint32_t vb = self->vb;
        self->flags |= MESH_SHARES_VERTICES;
        MESH(mesh)->vb = vb;
        COM(0x48dda7, self->vb, COM_ADDREF);
        flags |= OPT_IGNORE_VERTICES;
    }
    result = THIS(0x48ddb1, 0x488491u, mesh, P(self));
    if (FAILED(result)) goto fail;
    if ((MESH(mesh)->flags & MESH_SHARES_VERTICES) == 0) MESH(mesh)->n_vertices = self->n_vertices;
    result = THIS(0x48ddd1, 0x483c50u, mesh, P(&MESH(mesh)->locked_indices), 0);
    if (FAILED(result)) goto fail;
    result = THIS(0x48ddf4, 0x48d405u, mesh, flags, P(adjacency), P(adjacency_out), P(face_remap), P(vertex_remap), self->vb, self->fvf);
    if (FAILED(result)) goto fail;
    if (MESH(mesh)->locked_indices != 0) {
        COM(0x48de0b, MESH(mesh)->ib, BUF8_UNLOCK);
        MESH(mesh)->locked_indices = 0;
    }
    *out = mesh;
    return result;
fail:
    if (MESH(mesh)->locked_indices != 0) COM(0x48de2d, MESH(mesh)->ib, BUF8_UNLOCK);
    COM(0x48de33, mesh, COM_RELEASE);
    return result;
}
/* FUN_0048de4a: ID3DXMesh::OptimizeInplace. A mesh that shares its vertex buffer leaves the vertices alone */
uint32_t dx_mesh16_optimize_inplace(dx_mesh *self, uint32_t flags, const uint32_t *adjacency, uint32_t *adjacency_out, uint32_t *face_remap,
                                    uint32_t *vertex_remap)
{
    uint32_t result;
    if ((flags & 0xe0ffefffu) != 0 || (self->options & (MESH_IB_WRITEONLY | MESH_VB_WRITEONLY)) != 0) {
        result = DX_E_INVALIDCALL;
    } else {
        result = THIS(0x48de76, 0x483c50u, P(self), P(&self->locked_indices), 0);
        if (!FAILED(result)) {
            if ((self->flags & MESH_SHARES_VERTICES) != 0) flags |= OPT_IGNORE_VERTICES;
            result = THIS(0x48dea1, 0x48d405u, P(self), flags, P(adjacency), P(adjacency_out), P(face_remap), P(vertex_remap), 0, self->fvf);
        }
    }
    if (self->locked_indices != 0) {
        COM(0x48deb4, self->ib, BUF8_UNLOCK);
        self->locked_indices = 0;
    }
    return result;
}
