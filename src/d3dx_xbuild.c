/* d3dx_xbuild.c — src/d3dx_xbuild.h
 *
 * The X reader keeps one vertex a position of the file. A face's corner may bring a normal (or texture coordinates) of its own; the first corner
 * to reach a vertex gives it its own, a later one with others gets a copy. The copies of one vertex form a ring through `next`, all with the
 * same `first`, which is also how a face's corner is found again after its index has moved to a copy.
 *
 * What the game never reaches stays behind gates: normals to make up (0x495667), face colours (0x4953cc), the places of the texture coordinate
 * sets an FVFData row's sets follow (0x48384d). A mesh with 32-bit indices is D3DXCreateMeshFVF's business (its gates, src/d3dx_mesh.c). */
#include "d3dx_xbuild.h"
#include "d3dx_core.h"
#include "gate.h"
#include "x87.h"

#define P(x) ((uint32_t)(uintptr_t)(x))
#define AT(a) ((uint8_t *)(uintptr_t)(a))
#define W(a) (*(uint32_t *)(uintptr_t)(a))
#define H(a) (*(uint16_t *)(uintptr_t)(a))
#define NEW(site, n) gc1(site, 0x4c2132u, n)                 /* operator new, delete */
#define DELETE(site, p) gc1(site, 0x4c20ecu, p)
#define ARGS(...) sizeof((uint32_t[]){ __VA_ARGS__ }) / 4, (uint32_t[]){ __VA_ARGS__ }
#define CALL(site, callee, ...) gcn(site, callee, ARGS(__VA_ARGS__))
#define COM(site, o, slot, ...) gcn(site, W(W(o) + (slot)), ARGS(o, ##__VA_ARGS__))      /* a method of a COM object */
#define FAILED(r) ((int32_t)(r) < 0)
#define GONE 0xffffffffu                                     /* a face whose first point is this is none */
#define NO_DATA 0x88760b5au                                  /* D3DXERR_LOADEDMESHASNODATA */
#define VERTEX(array, i) ((array) + (i) * (uint32_t)sizeof(dx_xvertex))
#define FACE(array, i) ((array) + (i) * (uint32_t)sizeof(dx_xface))

static void copied(uint32_t to, uint32_t from, uint32_t n) { __asm__ volatile("rep movsb" : "+D"(to), "+S"(from), "+c"(n) : : "memory"); }
static void words(uint32_t to, uint32_t from, uint32_t n) { for (uint32_t k = 0; k < n; k++) W(to + 4 * k) = W(from + 4 * k); }

/* FUN_00494d62 */
uint32_t dx_face_corner(const dx_xface *face, uint32_t point, const dx_xvertex *vertices)
{
    const uint32_t first = W(VERTEX(P(vertices), point) + 0x30);
    uint32_t k = 0;
    while (k < 3 && W(VERTEX(P(vertices), face->points[k]) + 0x30) != first) k++;
    return k;
}

/* one channel: below 0 is 0, above 1 is 255, else rounded to the nearest. A NaN is neither, and the integer it becomes has 0 in its low half */
static uint32_t channel(float c)
{
    if (c < 0.0f) return 0;
    if (c > 1.0f) return 255;
    return (uint32_t)(int64_t)((long double)c * 255.0f + 0.5f);
}
/* FUN_00494d8c */
uint32_t dx_floats_to_colour(const float *colour)
{
    const uint32_t red = channel(colour[0]);
    const uint32_t green = channel(colour[1]);
    const uint32_t blue = channel(colour[2]);
    const uint32_t alpha = channel(colour[3]);
    return ((alpha << 8 | red) << 8 | green) << 8 | blue;
}

/* FUN_00495224: as floats, so -0 is 0 and a NaN is like nothing */
uint32_t dx_same_attributes(const dx_xvertex *a, const dx_xvertex *b)
{
    for (uint32_t k = 0; k < 4; k++)
        if (a->colour[k] != b->colour[k]) return 0;
    for (uint32_t k = 0; k < 2; k++)
        if (a->uv[k] != b->uv[k]) return 0;
    for (uint32_t k = 0; k < 3; k++)
        if (a->normal[k] != b->normal[k]) return 0;
    return 1;
}

/* FUN_004952a8: the array doubles when full. An array that is not there yet starts with room for two; should that memory be missing, retail goes
 * on and writes through null */
uint32_t dx_xvertices_push(uint32_t *array, const dx_xvertex *vertex, uint32_t *n, uint32_t *room)
{
    uint32_t block = *array;
    if (block == 0) {
        const uint32_t heap = gcn(0x4952cb, W(0x4d1160u), 0, 0);             /* GetProcessHeap */
        gc3(0x4952d2, W(0x4d115cu), heap, 0, 0);                             /* HeapValidate */
        block = NEW(0x4952dd, 2 * sizeof(dx_xvertex));
        if (block != 0) gc4(0x4952fb, 0x483be3u, block, sizeof(dx_xvertex), 2, 0x483c8eu);   /* dx_construct */
        *n = 0;
        *room = 2;
    }
    if (*n == *room) {
        const uint32_t doubled = 2 * *room;
        const uint32_t larger = NEW(0x49532c, doubled * (uint32_t)sizeof(dx_xvertex));
        if (larger == 0) return 0;
        gc4(0x49534b, 0x483be3u, larger, sizeof(dx_xvertex), doubled, 0x483c8eu);
        for (uint32_t i = 0; i < *n; i++) copied(VERTEX(larger, i), VERTEX(block, i), sizeof(dx_xvertex));
        *room = doubled;
        DELETE(0x495394, block);
        block = larger;
    }
    copied(VERTEX(block, *n), P(vertex), sizeof(dx_xvertex));
    (*n)++;
    *array = block;
    return 1;
}

/* FUN_004954f8. corner 3 (none had the point) takes the face's flags for an index, and moves them like one.
 * Retail's slip: when the vertex is copied for new texture coordinates, they are written into the vertex that was there, and the copy (which the
 * corner gets) has the old ones; only the normal goes to the copy. The reader never gives a corner texture coordinates */
uint32_t dx_xvertex_attributes(dx_xface *face, uint32_t corner, const uint32_t *normal, const uint32_t *uv, uint32_t *array, uint32_t *n,
                               uint32_t *room)
{
    const uint32_t slot = P(face) + 4 * corner;              /* &face->points[corner] */
    const uint32_t at = W(slot);
    dx_xvertex *vertex = (dx_xvertex *)AT(VERTEX(*array, at));
    if (vertex->set == 0) {
        vertex->set = 1;
        if (normal != 0) words(P(vertex->normal), P(normal), 3);
        if (uv != 0) words(P(vertex->uv), P(uv), 2);
        return 0;
    }
    int differs = 0;
    if (normal != 0) {
        const float *f = (const float *)(const void *)normal;
        differs = vertex->normal[0] != f[0] || vertex->normal[1] != f[1] || vertex->normal[2] != f[2];
    }
    if (!differs) {
        if (uv == 0) return 0;
        const float *f = (const float *)(const void *)uv;
        if (!(vertex->uv[0] != f[0] || vertex->uv[1] != f[1])) return 0;
    }
    dx_xvertex wanted;
    copied(P(&wanted), P(vertex), sizeof wanted);
    if (normal != 0) words(P(wanted.normal), P(normal), 3);
    if (uv != 0) words(P(vertex->uv), P(uv), 2);
    /* a copy that has all of it already? Once round the ring, from this vertex */
    uint32_t base = *array, i = at;
    do {
        const dx_xvertex *other = (const dx_xvertex *)AT(VERTEX(base, i));
        if (other->set != 0 && dx_same_attributes(other, &wanted)) {
            W(slot) = i;
            return 0;
        }
        i = other->next;
    } while (i != at);
    const uint32_t first = W(VERTEX(base, at) + 0x30);
    const uint32_t made = *n;
    if (CALL(0x495621, 0x4952a8u, P(array), P(&wanted), P(n), P(room)) == 0) return DX_E_OUTOFMEMORY;
    W(VERTEX(*array, made) + 0x34) = W(VERTEX(*array, first) + 0x34);        /* into the ring, behind the first */
    W(VERTEX(*array, first) + 0x34) = made;
    W(slot) = made;
    return 0;
}

/* the normal of a face, of length 1 (a face without area gets NaNs). What retail keeps in the FPU is long double here, what it stores is float */
static void face_normal(const float *a, const float *b, const float *c, float *out)
{
    const long double abx = x87_subs(a[0], &b[0]), aby = x87_subs(a[1], &b[1]), abz = x87_subs(a[2], &b[2]);
    const float acx = (float)x87_subs(a[0], &c[0]), acy = (float)x87_subs(a[1], &c[1]);
    const long double acz = x87_subs(a[2], &c[2]);
    const float x = (float)(acz * aby - acy * abz);
    const float y = (float)(abz * acx - acz * abx);
    const long double z_wide = acy * abx - aby * acx;
    const float z = (float)z_wide;
    const long double scale = 1.0f / x87_fsqrt(z_wide * z_wide + (long double)y * y + (long double)x * x);
    out[0] = (float)(x * scale);
    out[1] = (float)(y * scale);
    out[2] = (float)(z * scale);
}
/* the sum of the normals made up at a vertex, brought to length 1 */
static void unit_length(float *v)
{
    const long double z = v[2], y = v[1], x = v[0];
    const long double scale = 1.0f / x87_fsqrt(x * x + y * y + z * z);
    v[0] = (float)x87_muls(scale, &v[0]);
    v[1] = (float)x87_muls(scale, &v[1]);
    v[2] = (float)x87_muls(scale, &v[2]);
}

/* a vertex's FVFData row behind what the vertex has given: weights, normal, diffuse, specular, texture coordinates, each where the mesh has room
 * for it. A point size in the row is not stepped over */
static void put_row(const dx_xfvfdata *data, const dx_fvf *row, const uint32_t *sizes, const dx_fvf *mesh, uint32_t number, uint32_t at)
{
    uint32_t from = data->data + 4 * ((data->row_bytes >> 2) * number);
    for (uint32_t k = 0; k < row->weights; k++, from += 4)
        if (k < mesh->weights) W(at + 12 + 4 * k) = W(from);
    if (row->normal != 0) {
        dx_put_normal(mesh, at, (const uint32_t *)AT(from));
        from += 12;
    }
    if (row->diffuse != 0) {
        if (mesh->diffuse != 0) W(at + mesh->diffuse) = W(from);
        from += 4;
    }
    if (row->specular != 0) {
        if (mesh->specular != 0) W(at + mesh->specular) = W(from);
        from += 4;
    }
    if (row->n_texcoords != 0) {
        uint32_t to = at + mesh->texcoords[0];
        for (uint32_t k = 0, n = data->sets_before; k < n; k++) to += gct1(0x495dae, 0x48384du, P(mesh), k);
        for (uint32_t k = 0; k < row->n_texcoords; k++) {
            copied(to, from, sizes[k]);
            to += sizes[k];
            from += sizes[k];
        }
    }
}

/* FUN_00495890: normals made up where faces ask for them, face colours, then each corner's attributes into the vertices; faces with a point twice
 * are dropped; the mesh; its vertices, attributes and indices; its adjacency, given or generated. The faces that have no corner are dropped only
 * after the copies are made, so a copy can save a face that had a point twice */
uint32_t dx_xmesh_build(uint32_t faces, uint32_t n_faces, uint32_t vertices, uint32_t n_vertices, uint32_t corners, uint32_t n_corners,
                        uint32_t fvfdata, uint32_t by_point_reps, uint32_t adjacency_in, uint32_t options, uint32_t fvf, uint32_t device,
                        uint32_t mesh_out, uint32_t adjacency_out)
{
    uint32_t mesh = 0, vb = 0, ib = 0, attributes = 0, buffer = 0, reps = 0, new_index = 0;
    uint32_t count = n_vertices, room = n_vertices;          /* of the vertex array */
    uint32_t valid = 0, result;
    dx_fvf to, row;                                          /* the mesh's vertices, the FVFData's rows */
    uint32_t sizes[8];                                       /* of the rows' texture coordinates */

    dx_fvf_init(&to, fvf);
    dx_fvf_init(&row, fvfdata != 0 ? W(fvfdata) : 2);
    dx_fvf_texcoord_sizes(&row, sizes);

    int made_up = 0;
    if (n_faces != 0)
        for (uint32_t i = 0, list = W(faces); i < n_faces; i++)
            if ((AT(FACE(list, i))[0xc] & XFACE_NEEDS_NORMAL) != 0) made_up = 1;
    if (made_up && to.normal != 0) {
        for (uint32_t i = 0; i < n_faces; i++) {
            const uint32_t face = FACE(W(faces), i);
            if ((AT(face)[0xc] & XFACE_NEEDS_NORMAL) == 0) continue;
            const uint32_t list = W(vertices);
            float normal[3];
            face_normal((const float *)AT(VERTEX(list, W(face))), (const float *)AT(VERTEX(list, W(face + 4))),
                        (const float *)AT(VERTEX(list, W(face + 8))), normal);
            for (uint32_t k = 0; k < 3; k++) {
                const uint32_t f = FACE(W(faces), i);
                result = CALL(0x495a15, 0x495667u, f, k, H(f + 0x28), P(normal), vertices, P(&count), P(&room));
                if (FAILED(result)) goto out;
            }
        }
        for (uint32_t i = 0; i < count; i++) {
            dx_xvertex *v = (dx_xvertex *)AT(VERTEX(W(vertices), i));
            if (v->n_normals > 1) unit_length(v->normal);
        }
    }
    if (to.diffuse != 0)
        for (uint32_t i = 0; i < n_faces; i++) {
            if ((AT(FACE(W(faces), i))[0xc] & XFACE_HAS_COLOUR) == 0) continue;
            for (uint32_t k = 0; k < 3; k++) {
                const uint32_t f = FACE(W(faces), i);
                result = CALL(0x495ace, 0x4953ccu, f, k, f + 0x10, vertices, P(&count), P(&room));
                if (FAILED(result)) goto out;
            }
        }
    for (uint32_t i = 0; i < count; i++) AT(VERTEX(W(vertices), i))[0x38] = 0;       /* set */

    for (uint32_t i = 0; i < n_corners; i++) {
        const dx_xcorner *c = (const dx_xcorner *)AT(corners) + i;
        const int has_normal = c->flags & XCORNER_HAS_NORMAL;
        if (!has_normal && (c->flags & XCORNER_HAS_UV) == 0) continue;
        if (c->face >= n_faces) continue;
        const uint32_t face = FACE(W(faces), c->face);
        if (W(face) == GONE) continue;
        const uint32_t k = dx_face_corner((const dx_xface *)AT(face), c->point, (const dx_xvertex *)AT(W(vertices)));
        const uint32_t normal = has_normal && to.normal != 0 ? P(c->normal) : 0;
        const uint32_t uv = (c->flags & XCORNER_HAS_UV) != 0 && to.texcoords[0] != 0 ? P(c->uv) : 0;
        result = CALL(0x495b90, 0x4954f8u, face, k, normal, uv, vertices, P(&count), P(&room));
        if (FAILED(result)) goto out;
    }

    if (n_faces >= 0xffff || count >= 0xffff) options |= MESH_32BIT;
    if (n_faces == 0) goto none;
    for (uint32_t i = 0; i < n_faces; i++) {
        const uint32_t face = FACE(W(faces), i);
        const uint32_t a = W(face), b = W(face + 4);
        if (a == b || a == W(face + 8) || b == W(face + 8)) {
            W(face) = GONE;
            W(FACE(W(faces), i) + 4) = GONE;
            W(FACE(W(faces), i) + 8) = GONE;
        } else
            valid++;
    }
    if (valid == 0 || count == 0) goto none;

    result = CALL(0x495c3a, 0x48c4ddu, valid, count, options, fvf, device, P(&mesh));
    if (FAILED(result)) goto out;
    result = COM(0x495c56, mesh, XMESH_LOCK_VB, 0, P(&vb));
    if (FAILED(result)) goto out;
    for (uint32_t i = 0, at = vb, n = count; n != 0; i++, n--, at += to.stride) {
        words(at, VERTEX(W(vertices), i), 3);                /* the position */
        dx_put_normal(&to, at, (const uint32_t *)AT(VERTEX(W(vertices), i) + 0x24));
        if (to.diffuse != 0) W(at + to.diffuse) = dx_floats_to_colour((const float *)AT(VERTEX(W(vertices), i) + 0xc));
        dx_put_uv(&to, at, (const uint32_t *)AT(VERTEX(W(vertices), i) + 0x1c));
        if (fvfdata != 0) put_row((const dx_xfvfdata *)AT(fvfdata), &row, sizes, &to, W(VERTEX(W(vertices), i) + 0x40), at);
    }
    result = COM(0x495e16, mesh, XMESH_LOCK_IB, 0, P(&ib));
    if (FAILED(result)) goto out;
    result = COM(0x495e30, mesh, XMESH_LOCK_ATTRIBUTES, 0, P(&attributes));
    if (FAILED(result)) goto out;
    {
        uint32_t i = 0, to_at = 0, n = n_faces;
        do {
            const uint32_t face = FACE(W(faces), i);
            if (W(face) != GONE) {
                if ((AT(face)[0xc] & XFACE_HAS_MATERIAL) != 0) {
                    const uint32_t value = W(face + 0x24);
                    W(attributes + to_at) = value;
                } else
                    W(attributes + to_at) = 0;
                to_at += 4;
            }
            i++;
        } while (--n != 0);
    }
    if ((options & MESH_32BIT) != 0) {
        uint32_t at = ib;
        for (uint32_t i = 0; i < n_faces; i++) {
            if (W(FACE(W(faces), i)) == GONE) continue;
            for (uint32_t k = 0; k < 3; k++) W(at + 4 * k) = W(FACE(W(faces), i) + 4 * k);
            at += 12;
        }
    } else {
        uint32_t at = ib;
        for (uint32_t i = 0; i < n_faces; i++) {
            if (W(FACE(W(faces), i)) == GONE) continue;
            for (uint32_t k = 0; k < 3; k++) H(at + 2 * k) = H(FACE(W(faces), i) + 4 * k);
            at += 6;
        }
    }
    COM(0x495eea, mesh, XMESH_UNLOCK_ATTRIBUTES);
    attributes = 0;
    COM(0x495ef6, mesh, XMESH_UNLOCK_IB);
    ib = 0;
    COM(0x495f02, mesh, XMESH_UNLOCK_VB);
    vb = 0;

    if (adjacency_out != 0) {
        const uint32_t bytes = 12 * valid;
        result = CALL(0x495f1f, 0x4834e3u, bytes, P(&buffer));                       /* D3DXCreateBuffer */
        if (FAILED(result)) goto out;
        const uint32_t data = COM(0x495f35, buffer, XBUFFER_POINTER);
        reps = NEW(0x495f44, 4 * count);
        if (reps == 0) goto no_memory;
        for (uint32_t i = 0; i < count; i++) W(reps + 4 * i) = W(VERTEX(W(vertices), i) + 0x30);
        if (adjacency_in != 0) {
            if (valid == n_faces)
                copied(data, adjacency_in, bytes);
            else {                                           /* the rows of dropped faces go, and faces are numbered anew */
                new_index = NEW(0x495fb1, 4 * n_faces);
                if (new_index == 0) goto no_memory;
                uint32_t i = 0, number = 0;
                do {
                    if (W(FACE(W(faces), i)) == GONE) W(new_index + 4 * i) = GONE;
                    else W(new_index + 4 * i) = number++;
                    i++;
                } while (i < n_faces);
                uint32_t from = adjacency_in, at = data;
                for (i = 0; i < n_faces; i++, from += 12) {
                    if (W(new_index + 4 * i) == GONE) continue;
                    for (uint32_t k = 0; k < 3; k++, at += 4) {
                        const uint32_t next = W(from + 4 * k);
                        if (next == GONE) W(at) = GONE;
                        else W(at) = W(new_index + 4 * next);
                    }
                }
            }
        } else {
            if (by_point_reps != 0) result = COM(0x496030, mesh, XMESH_POINTS_TO_ADJACENCY, reps, data);
            else result = COM(0x49603c, mesh, XMESH_GENERATE_ADJACENCY, 0 /* 0.0f */, data);
            if (FAILED(result)) goto out;
        }
        W(adjacency_out) = buffer;
        buffer = 0;
    }
    W(mesh_out) = mesh;
    goto out;
no_memory:
    result = DX_E_OUTOFMEMORY;
    goto out;
none:
    result = NO_DATA;
out:
    if (attributes != 0) COM(0x496072, mesh, XMESH_UNLOCK_ATTRIBUTES);
    if (ib != 0) COM(0x496080, mesh, XMESH_UNLOCK_IB);
    DELETE(0x496086, reps);
    DELETE(0x49608e, new_index);
    if (buffer != 0) {
        COM(0x49609f, buffer, COM_RELEASE);
        buffer = 0;
    }
    if (vb != 0) COM(0x4960b0, mesh, XMESH_UNLOCK_VB);
    if (FAILED(result) && mesh != 0) COM(0x4960c2, mesh, COM_RELEASE);
    return result;
}
