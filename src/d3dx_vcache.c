/* d3dx_vcache.c — src/d3dx_vcache.h
 *
 * How the order is made: each attribute range on its own. Every face stands in the list of its valence (how many of its neighbours are still to be
 * placed); the walk starts at the head of the lowest one and goes on around one corner of the face, edge by edge, keeping one side branch for
 * later. It goes back to the branch when the fan ahead would not fit what the cache still holds: its size less the device's restart length, less
 * the misses since the branch was left. Ties are decided by list order (last linked, first taken).
 *
 * The adjacency the order works on is WORDs, three a face, in the faces' current numbers, 0xffff = none. A neighbour that does not list the face back
 * (only adjacency that is not symmetric) makes dx_valence_lower count below 0, and the byte's 255 indexes past the four heads: kept as in retail. */
#include "d3dx_vcache.h"
#include "gate.h"

#define P(x) ((uint32_t)(uintptr_t)(x))
#define NEW(site, n) gc1(site, 0x4c2132u, n)                 /* operator new, delete */
#define DELETE(site, p) gc1(site, 0x4c20ecu, p)
#define OPT_VERTEXCACHE 0x04000000u                          /* D3DXMESHOPT_* */
#define OPT_STRIPREORDER 0x08000000u
#define NONE 0xffffu

/* the face's record; the pointer to them is read anew each time, as retail does */
#define FACE(self, local) ((dx_valence_face *)(uintptr_t)(self)->faces + (int32_t)(local))
/* the four heads, indexed by a byte that is above 3 only with adjacency that is not symmetric */
#define HEADS(self) ((uint16_t *)(void *)((uint8_t *)(self) + offsetof(dx_valence, heads)))
#define ADJACENT(self) ((const uint16_t *)(uintptr_t)(self)->adjacency)

/* FUN_0048423c */
uint32_t dx_find_dword(const uint32_t *three, uint32_t value)
{
    uint32_t i = 0;
    do {
        if (three[i] == value) break;
    } while (++i < 3);
    return i;
}

/* FUN_00484348 */
uint32_t dx_find_word(const uint16_t *three, uint32_t value)
{
    uint32_t i = 0;
    do {
        if (three[i] == (uint16_t)value) break;
    } while (++i < 3);
    return i;
}

/* FUN_00484d9b: no lists yet; the other fields are left as they are */
dx_valence *dx_valence_ctor(dx_valence *self, uint32_t mesh, uint32_t adjacency, uint32_t room)
{
    self->faces = 0;
    self->order = 0;
    self->mesh = mesh;
    self->adjacency = adjacency;
    self->room = (uint16_t)room;
    return self;
}

/* FUN_00484dbe */
void dx_valence_free(dx_valence *self)
{
    DELETE(0x484dc4, self->faces);
    DELETE(0x484dcc, self->order);
}

/* FUN_00484df4: the head of the lowest valence that has a face, as the mesh numbers it (the sum is not cut to a WORD), else 0xffff */
uint32_t dx_valence_next(const dx_valence *self)
{
    for (uint32_t i = 0; i < 4; i++)
        if (self->heads[i] != NONE) return (uint32_t)self->heads[i] + self->first;
    return NONE;
}

/* FUN_00484eaf: the entries are allocated the first time only, emptied each time */
uint32_t dx_fifo_init(dx_fifo *self)
{
    if (self->entries == 0) {
        self->entries = NEW(0x484ec0, self->size << 1);
        if (self->entries == 0) return DX_E_OUTOFMEMORY;
    }
    uint16_t *entries = (uint16_t *)(uintptr_t)self->entries;
    for (uint32_t i = 0; i < self->size; i++) entries[i] = NONE;
    self->pushed = 0;
    self->at = 0;
    self->unknown_00 = 0;
    return 0;
}

/* FUN_00484ef7: a bool in AL; the rest of EAX is what is left of the size */
uint32_t dx_fifo_has(const dx_fifo *self, uint32_t vertex)
{
    const uint32_t size = self->size;
    const uint16_t *entries = (const uint16_t *)(uintptr_t)self->entries;
    for (uint32_t i = 0; i < size; i++)
        if (entries[i] == (uint16_t)vertex) return (size & ~0xffu) | 1;
    return size & ~0xffu;
}

/* FUN_00484f1f: the next place, before it goes back to 0 */
uint32_t dx_fifo_push(dx_fifo *self, uint32_t vertex)
{
    ((uint16_t *)(uintptr_t)self->entries)[self->at] = (uint16_t)vertex;
    self->pushed++;
    const uint32_t next = ++self->at;
    if (next == self->size) self->at = 0;
    return next;
}

/* FUN_00484f45 */
dx_edge *dx_edge_before(dx_edge *out, const dx_edge *at)
{
    const uint32_t edge = (at->edge + 2) % 3, face = at->face;
    out->face = face;
    out->edge = edge;
    return out;
}

/* FUN_00484fb0: the face over the edge before `at`'s, and which of its edges leads back (3: none of them); no face: 0xffff, 0xffff */
dx_edge *dx_edge_across(dx_edge *out, const dx_edge *at, const dx_valence *lists)
{
    const uint32_t face = (uint16_t)at->face, edge = (at->edge + 2) % 3;
    const uint32_t other = ADJACENT(lists)[3 * face + edge];
    uint32_t back = NONE;
    if (other != NONE) back = dx_find_word(ADJACENT(lists) + 3 * other, face);
    out->face = other;
    out->edge = back;
    return out;
}

/* FUN_004850d3: out of the list of its valence; EAX is left at the records */
uint32_t dx_valence_unlink(dx_valence *self, uint32_t face)
{
    const uint32_t local = (uint16_t)face;
    const uint16_t previous = FACE(self, local)->previous;
    if (previous != NONE) {
        const uint16_t next = FACE(self, local)->next;
        FACE(self, previous)->next = next;
        if (next != NONE) FACE(self, next)->previous = previous;
    } else {
        const uint8_t valence = FACE(self, local)->valence;
        const uint16_t next = FACE(self, local)->next;
        HEADS(self)[valence] = next;
        if (next != NONE) FACE(self, next)->previous = NONE;
    }
    FACE(self, local)->next = NONE;
    FACE(self, local)->previous = NONE;
    return self->faces;
}

/* FUN_00485157: to the head of the list of its valence; EAX is left at the record's offset */
uint32_t dx_valence_link(dx_valence *self, uint32_t face)
{
    const uint32_t local = (uint16_t)face;
    uint16_t *head = &HEADS(self)[FACE(self, local)->valence];
    const uint16_t old = *head;
    FACE(self, local)->next = old;
    if (old != NONE) FACE(self, old)->previous = (uint16_t)local;
    *head = (uint16_t)local;
    FACE(self, local)->previous = NONE;
    return local * sizeof(dx_valence_face);
}

/* FUN_004851a3 */
uint32_t dx_valence_lower(dx_valence *self, uint32_t face)
{
    const uint32_t local = (uint16_t)(face - self->first);
    dx_valence_unlink(self, local);
    FACE(self, local)->valence--;
    return dx_valence_link(self, local);
}

/* FUN_00489939: *found = it was there; EAX is the one callee's or the other's */
uint32_t dx_fifo_touch(dx_fifo *self, uint32_t vertex, uint8_t *found)
{
    const uint32_t has = dx_fifo_has(self, vertex);
    *found = (uint8_t)has;
    if ((uint8_t)has != 0) return has;
    return dx_fifo_push(self, vertex);
}

/* FUN_00489b87: the lists of faces first .. first + count - 1; a face's valence = its adjacency entries that are not empty. The records are allocated
 * once, for `room` faces, with a DWORD a face when asked for (the strip order does). When that fails the records are deleted, their pointer left. */
uint32_t dx_valence_build(dx_valence *self, uint32_t first, uint32_t count, uint32_t want_order)
{
    if (self->faces == 0) {
        self->faces = NEW(0x489ba3, self->room * (uint32_t)sizeof(dx_valence_face));
        int failed = self->faces == 0;
        if (!failed && (uint8_t)want_order != 0) {
            self->order = NEW(0x489bbe, self->room * 4u);
            failed = self->order == 0;
        }
        if (failed) {
            DELETE(0x489bd5, self->faces);
            return DX_E_OUTOFMEMORY;
        }
    }
    for (uint32_t i = 0; i < 4; i++) self->heads[i] = NONE;
    self->count = (uint16_t)count;
    self->first = (uint16_t)first;
    const int32_t n = (uint16_t)count;
    uint32_t face = (uint16_t)first;
    if (n != 0) {
        uint32_t i = 0;
        do {
            const uint16_t *adjacent = ADJACENT(self) + 3 * face;
            uint8_t valence = 0;
            for (uint32_t k = 0; k < 3; k++)
                if (adjacent[k] != NONE) valence++;
            FACE(self, (uint16_t)i)->taken = 0;
            FACE(self, (uint16_t)i)->valence = valence;
            dx_valence_link(self, i);
            i++;
            face = (uint16_t)(first + i);
        } while ((int32_t)face < (int32_t)self->first + n);
    }
    uint32_t *order = (uint32_t *)(uintptr_t)self->order;
    if (order != 0) {
        for (int32_t k = 0; k < n; k++) order[k] = 0;
        self->unknown_1c = 0;
    }
    return 0;
}

/* FUN_00489c83: placed: out of its list, its free neighbours one lower */
void dx_valence_take(dx_valence *self, uint32_t face)
{
    const uint32_t local = (uint16_t)(face - self->first);
    FACE(self, local)->taken = 1;
    dx_valence_unlink(self, local);
    const uint16_t *adjacent = ADJACENT(self) + 3 * (uint32_t)(uint16_t)face;
    for (uint32_t k = 0; k < 3; k++) {
        const uint16_t other = adjacent[k];
        if (other != NONE && FACE(self, other - self->first)->taken == 0) dx_valence_lower(self, other);
    }
    if (self->order != 0) ((uint32_t *)(uintptr_t)self->order)[local] = 0xffffffffu;
}

/* a face that is there and not placed yet */
static int is_free(const dx_valence *lists, uint32_t face)
{
    return face != NONE && FACE(lists, (uint16_t)face - lists->first)->taken == 0;
}

/* FUN_0048c0f2: place[face] = its new number, then face_at[new number] = face. Faces in no range keep what `place` held (0xffff: none). */
uint32_t dx_vcache_order(const dx_mesh *mesh, dx_valence *lists, uint32_t *place, uint32_t *face_at, uint32_t cache_size)
{
    dx_fifo cache = { .size = cache_size };          /* no entries yet: the first range's init allocates them */
    uint32_t result = 0;
    const int32_t longest = (int32_t)(cache_size - mesh->cache_restart);
    dx_edge now, branch = { NONE, 0xffffffffu };
    uint32_t misses = 0;                             /* since the branch was left */

    for (uint32_t r = 0; r < mesh->n_table; r++) {
        const dx_range *range = (const dx_range *)(uintptr_t)mesh->table + r;
        const uint32_t count = range->n_faces, first = range->first_face;
        uint32_t placed = 0;
        result = gct0(0x48c161, 0x484eafu, P(&cache));                        /* dx_fifo_init */
        if ((int32_t)result < 0) goto done;
        result = gct3(0x48c176, 0x489b87u, P(lists), first, count, 0);        /* dx_valence_build */
        if ((int32_t)result < 0) goto done;

        while ((now.face = (uint16_t)dx_valence_next(lists)) != NONE) {
            const uint16_t *adjacent = ADJACENT(lists) + 3 * now.face;
            now.edge = is_free(lists, adjacent[0]) ? 1 : is_free(lists, adjacent[1]) ? 2 : 0;
            for (;;) {
                if (branch.face != NONE) {
                    /* how long is the fan from here? */
                    uint32_t length = 1;
                    dx_edge at = now, next;
                    for (;;) {
                        dx_edge_across(&next, &at, lists);
                        if (!is_free(lists, next.face)) break;
                        length++;
                        at = next;
                    }
                    if ((int32_t)(length + misses - 1) > longest) {
                        if (FACE(lists, (uint16_t)branch.face - lists->first)->taken == 0) now = branch;
                        branch.face = NONE;
                    }
                }
                int stuck = 0;
                for (;;) {                           /* straight on while the face over the edge before is free */
                    dx_valence_take(lists, now.face);
                    place[now.face] = (uint16_t)placed + first;
                    placed++;
                    const uint16_t *corners = (const uint16_t *)(uintptr_t)mesh->locked_indices + 3 * now.face;
                    for (uint32_t k = 0; k < 3; k++) {
                        uint8_t found;
                        dx_fifo_touch(&cache, corners[k], &found);
                        misses += 1u - found;
                    }
                    dx_edge ahead, before, side;
                    dx_edge_across(&ahead, &now, lists);
                    dx_edge_across(&side, dx_edge_before(&before, &now), lists);
                    const int on = is_free(lists, ahead.face), turn = is_free(lists, side.face);
                    if (on) {
                        if (turn && branch.face == NONE) {
                            misses = 0;
                            branch = side;
                        }
                        now = ahead;
                        continue;
                    }
                    if (turn) {
                        now = side;
                        break;
                    }
                    now = branch;
                    branch.face = NONE;
                    if (now.face != NONE && FACE(lists, (uint16_t)now.face - lists->first)->taken == 0) continue;
                    stuck = 1;
                    break;
                }
                if (stuck) break;
            }
        }
    }
    for (uint16_t i = 0; i < mesh->n_faces; i++) face_at[i] = NONE;           /* WORD counters */
    for (uint16_t i = 0; i < mesh->n_faces; i++) {
        const uint16_t to = (uint16_t)place[i];
        if (to != NONE) face_at[to] = i;
    }
done:
    DELETE(0x48c1ea, cache.entries);
    return result;
}

/* FUN_0048ca91: reorder the faces of every attribute range. In: face_at[face] = the face's number in `adjacency` (DWORDs, three a face, -1 = none),
 * place = the reverse. Out: place and face_at of the new order. A mesh whose device has no vertex cache (size 0: an R100) gets strips instead. */
uint32_t dx_reorder(dx_mesh *mesh, uint32_t flags, uint32_t *place, uint32_t *face_at, const uint32_t *adjacency)
{
    const uint32_t cache_size = mesh->cache_size != 0 ? mesh->cache_size : 12;
    if ((flags & OPT_VERTEXCACHE) != 0 && mesh->cache_size == 0) flags = (flags & ~OPT_VERTEXCACHE) | OPT_STRIPREORDER;
    dx_valence lists = { .faces = 0, .order = 0 };  /* freed at the end even when nothing was made */
    uint32_t result;
    if (adjacency == 0 || ((flags & OPT_STRIPREORDER) != 0 && (flags & OPT_VERTEXCACHE) != 0)) {
        result = DX_E_INVALIDCALL;
    } else {
        uint32_t room = 0;                           /* the longest range */
        const dx_range *range = (const dx_range *)(uintptr_t)mesh->table;
        for (uint32_t n = mesh->n_table; n != 0; n--, range++)
            if (room < range->n_faces) room = range->n_faces;
        const uint32_t n_faces = mesh->n_faces;
        const uint32_t block = NEW(0x48cb28, n_faces * 6);   /* retail runs an empty constructor over it (FUN_00483be3, 0x483c8e) */
        if (block == 0) {
            result = DX_E_OUTOFMEMORY;
        } else {
            /* the adjacency in WORDs and current numbers; a neighbour stays only if it is in the same range, listed once, and shares the edge's
             * two vertices the other way round */
            for (uint32_t r = 0; r < mesh->n_table; r++) {
                range = (const dx_range *)(uintptr_t)mesh->table + r;
                const uint32_t first = range->first_face, end = range->n_faces + first;
                if (first >= end) continue;
                uint16_t *out = (uint16_t *)(uintptr_t)block + 3 * first;
                for (uint32_t i = first; i != end; i++) {
                    const uint32_t *mine = adjacency + 3 * face_at[i];
                    for (uint32_t k = 0; k < 3; k++, out++) {
                        const uint32_t entry = mine[k];
                        if (entry == 0xffffffffu) {
                            *out = NONE;
                            continue;
                        }
                        const uint32_t at = (uint16_t)place[(uint16_t)entry];
                        uint16_t value = NONE;
                        if (at >= first && at < end && entry != mine[(k + 1) % 3] && entry != mine[(k + 2) % 3]) {
                            const uint32_t back = dx_find_dword(adjacency + 3 * face_at[at], face_at[i]);
                            const uint16_t *indices = (const uint16_t *)(uintptr_t)mesh->locked_indices;
                            if (indices[3 * i + k] == indices[3 * at + (back + 1) % 3] && indices[3 * i + (k + 1) % 3] == indices[3 * at + back])
                                value = (uint16_t)at;
                        }
                        *out = value;
                    }
                }
            }
            for (uint32_t i = 0; i < mesh->n_faces; i++) {
                place[i] = i;
                face_at[i] = i;
            }
            dx_valence made;
            lists = *dx_valence_ctor(&made, P(mesh), block, room);
            gct0(0x48cd38, 0x484dbeu, P(&made));                             /* dx_valence_free: nothing of its own yet */
            if ((flags & OPT_STRIPREORDER) != 0) {
                result = gct3(0x48cd4f, 0x48bffcu, P(mesh), P(&lists), P(place), P(face_at));    /* the strip order: not ported */
            } else {
                const uint32_t a[4] = { P(&lists), P(place), P(face_at), cache_size };
                result = g_gate.call(0x48cd60, 0x48c0f2u, P(mesh), 4, a);    /* dx_vcache_order */
            }
        }
        DELETE(0x48cd6a, block);
    }
    gct0(0x48cd77, 0x484dbeu, P(&lists));                                    /* dx_valence_free */
    return result;
}
