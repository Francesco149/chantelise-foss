/* d3dx_skin.c — src/d3dx_skin.h
 *
 * A skin mesh is a mesh and, per bone, the vertices it moves with their weights. From those the class makes a table per vertex (every influence,
 * the four largest weights first) and from the table the indexed blended mesh the game draws: faces are dealt to groups whose bones fit the
 * matrix palette, the mesh is optimised with a group as each face's attribute, and each vertex gets its weights and the places of its bones in
 * its group's palette. Counts are unsigned throughout. */
#include "d3dx_skin.h"
#include "d3dx_core.h"
#include "gate.h"
#include "x87.h"

#define P(x) ((uint32_t)(uintptr_t)(x))
#define AT(a) ((uint8_t *)(uintptr_t)(a))
#define W(a) (*(uint32_t *)(uintptr_t)(a))
#define H16(a) (*(uint16_t *)(uintptr_t)(a))
#define F(a) ((float *)(uintptr_t)(a))
#define MESH(a) ((dx_mesh *)(void *)AT(a))
#define BONE(a) ((dx_bone *)(void *)AT(a))
#define SET(a) ((dx_bone_set *)(void *)AT(a))
#define NEW(site, n) gc1(site, 0x4c2132u, n)                 /* operator new, delete */
#define DELETE(site, p) gc1(site, 0x4c20ecu, p)
#define ARGS(...) sizeof((uint32_t[]){ __VA_ARGS__ }) / 4, (uint32_t[]){ __VA_ARGS__ }
#define COM(site, o, slot, ...) gcn(site, W(W(o) + (slot)), ARGS(o, ##__VA_ARGS__))      /* a method of a COM object */
#define THIS(site, callee, self, ...) g_gate.call(site, callee, self, ARGS(__VA_ARGS__))
#define FAILED(r) ((int32_t)(r) < 0)
#define VT_METHOD_MAX_VERTEX 0x58u
#define NONE 0xffffffffu

/* D3DCAPS8, in dwords */
enum { CAPS_DWORDS = 53, CAPS_BLEND_MATRICES = 0xa8 / 4, CAPS_BLEND_INDEX = 0xac / 4, CAPS_VERTEX_SHADERS = 0xc4 / 4 };
enum { RS_SOFTWARE_PROCESSING = 153, CREATE_PURE_OR_HARDWARE = 0x50, CREATE_MIXED = 0x80 };

static void cleared(uint32_t to, uint32_t n) { __asm__ volatile("rep stosb" : "+D"(to), "+c"(n) : "a"(0) : "memory"); }
static void filled(uint32_t to, uint32_t n) { __asm__ volatile("rep stosb" : "+D"(to), "+c"(n) : "a"(0xff) : "memory"); }
static void copied(uint32_t to, uint32_t from, uint32_t n) { __asm__ volatile("rep movsb" : "+D"(to), "+S"(from), "+c"(n) : : "memory"); }
/* fld dword: a signalling NaN is quiet from here on, and no later operation can prefer the other one for it */
static long double loaded(const float *p)
{
    long double r;
    __asm__("flds %1" : "=t"(r) : "m"(*p));
    return r;
}
static void set_bit(uint32_t sets, uint32_t bone) { W(sets + 4 * (bone >> 5)) |= 1u << (bone & 31); }

/* ---- bone sets and bones ---- */
/* FUN_00483483 */
dx_bone_set *dx_bone_set_ctor(dx_bone_set *self)
{
    for (uint32_t i = 0; i < 8; i++) self->bits[i] = 0;
    return self;
}
/* FUN_00483493 */
uint32_t dx_bone_set_count(const dx_bone_set *self)
{
    uint32_t n = 0;
    for (uint32_t i = 0; i < 8; i++)
        for (uint32_t left = self->bits[i]; left != 0; left &= left - 1) n++;
    return n;
}
/* FUN_0048f7a1: a dword at a time, so either source may be the target; what is left in EAX is the last one */
uint32_t dx_bone_set_union(dx_bone_set *out, const dx_bone_set *a, const dx_bone_set *b)
{
    uint32_t last = 0;
    for (uint32_t i = 0; i < 8; i++) out->bits[i] = last = a->bits[i] | b->bits[i];
    return last;
}
/* FUN_004834b7 */
dx_bone *dx_bone_ctor(dx_bone *self)
{
    self->n = 0;
    self->vertices = 0;
    self->weights = 0;
    return self;
}
/* FUN_004834c4: n stays */
void dx_bone_dtor(dx_bone *self)
{
    DELETE(0x4834ca, self->vertices);
    const uint32_t weights = self->weights;
    self->vertices = 0;
    DELETE(0x4834d6, weights);
    self->weights = 0;
}
/* FUN_00483c05: the compiler's helper for delete and delete[] */
uint32_t dx_bones_delete(dx_bone *self, uint32_t flags)
{
    if ((flags & 2) != 0) {
        const uint32_t block = P(self) - 4;
        gc4(0x483c20, 0x4c271fu, P(self), sizeof *self, W(block), 0x4834c4u);   /* the array's destructors, last first */
        if ((flags & 1) != 0) DELETE(0x483c2b, block);
        return block;
    }
    gct0(0x483c38, 0x4834c4u, P(self));
    if ((flags & 1) != 0) DELETE(0x483c43, P(self));
    return P(self);
}

/* ---- the object ---- */
/* FUN_00489efa: what the object knows about its mesh stays unwritten until something asks */
dx_skin_mesh *dx_skin16_ctor(dx_skin_mesh *self)
{
    self->vtable = VT_SKIN16;
    self->bones = 0;
    self->mesh = 0;
    self->matrices = 0;
    self->influences = 0;
    self->bone_table = 0;
    self->weight_table = 0;
    self->valid = 0;
    self->vertices = 0;
    self->vertices_room = 0;
    self->matrices_room = 0;
    self->vertex_rest = 0;
    return self;
}
/* FUN_0048616d: each pointer is zeroed around its delete, the matrices' is not */
void dx_skin16_dtor(dx_skin_mesh *self)
{
    uint32_t p;
    self->vtable = VT_SKIN16;
    if (self->bones != 0) gct1(0x486182, 0x483c05u, self->bones, 3);
    p = self->influences;
    self->bones = 0;
    DELETE(0x48618d, p);
    p = self->bone_table;
    self->influences = 0;
    DELETE(0x486198, p);
    p = self->weight_table;
    self->bone_table = 0;
    DELETE(0x4861a3, p);
    self->weight_table = 0;
    if (self->mesh != 0) {
        COM(0x4861b8, self->mesh, COM_RELEASE);
        self->mesh = 0;
    }
    if (self->vertices != 0) {
        DELETE(0x4861c6, self->vertices);
        self->vertices = 0;
    }
    if (self->matrices != 0) DELETE(0x4861d7, self->matrices);
}
/* FUN_00489e12 */
dx_skin_mesh *dx_skin16_delete(dx_skin_mesh *self, uint32_t flags)
{
    gct0(0x489e15, 0x48616du, P(self));
    if ((flags & 1) != 0) DELETE(0x489e22, P(self));
    return self;
}
/* FUN_00485829 */
uint32_t dx_skin_query_interface(dx_skin_mesh *self, const uint32_t *iid, uint32_t *out)
{
    *out = 0;
    const uint32_t *unknown = (const uint32_t *)AT(DX_IID_UNKNOWN), *skin = (const uint32_t *)AT(DX_IID_SKIN_MESH);
    if ((iid[0] == unknown[0] && iid[1] == unknown[1] && iid[2] == unknown[2] && iid[3] == unknown[3])
        || (iid[0] == skin[0] && iid[1] == skin[1] && iid[2] == skin[2] && iid[3] == skin[3])) {
        *out = P(self);
        COM(0x48585e, P(self), COM_ADDREF);
        return 0;
    }
    return DX_E_NOINTERFACE;
}
/* FUN_004861e0 */
uint32_t dx_skin_addref(dx_skin_mesh *self) { return ++self->refs; }
/* FUN_00489ee2 */
uint32_t dx_skin16_release(dx_skin_mesh *self)
{
    if (--self->refs != 0) return self->refs;
    gct1(0x489ef0, 0x489e12u, P(self), 1);
    return 0;
}
/* FUN_00483e6f: the references (1), the bones (made only when there are none and some are asked for), the counts per vertex, and what the card can
 * blend. A card with software processing off (a mixed device) is asked with it off; that state is put back from the variable that held the
 * argument and then the bones' block, which it keeps if the card does not answer GetRenderState. A failure on the way leaves it off */
uint32_t dx_skin_init(dx_skin_mesh *self, uint32_t n_bones)
{
    uint32_t slot = n_bones, hr, caps[CAPS_DWORDS], created[4];
    self->refs = 1;
    if (n_bones != 0 && self->bones == 0) {
        uint32_t bones = 0;
        const uint32_t block = NEW(0x483ea4, n_bones * sizeof(dx_bone) + 4);
        slot = block;
        if (block != 0) {                                    /* the count before the array */
            W(block) = n_bones;
            gc5(0x483ec7, 0x4c25efu, block + 4, sizeof(dx_bone), n_bones, 0x4834b7u, 0x4834c4u);
            bones = block + 4;
        }
        self->bones = bones;
        if (bones == 0) return DX_E_OUTOFMEMORY;
    }
    self->n_bones = n_bones;
    const uint32_t influences = NEW(0x483eec, MESH(self->mesh)->n_vertices << 2);
    self->influences = influences;
    if (influences == 0) return DX_E_OUTOFMEMORY;
    cleared(influences, MESH(self->mesh)->n_vertices << 2);
    self->mixed_processing = 0;
    self->indexed_blending = 0;
    hr = COM(0x483f34, MESH(self->mesh)->device, 0x1c, P(caps));           /* GetDeviceCaps */
    if (hr != 0) return hr;
    self->blend_matrices = caps[CAPS_BLEND_MATRICES];
    hr = COM(0x483f52, MESH(self->mesh)->device, 0x24, P(created));        /* GetCreationParameters */
    if (hr != 0) return hr;
    if ((created[3] & CREATE_PURE_OR_HARDWARE) != 0) {
        if (self->blend_matrices < 2) return DX_E_NOT_AVAILABLE_SKIN;
    } else if ((created[3] & CREATE_MIXED) != 0) {
        COM(0x483f89, MESH(self->mesh)->device, 0xcc, RS_SOFTWARE_PROCESSING, P(&slot));      /* GetRenderState */
        COM(0x483f9a, MESH(self->mesh)->device, 0xc8, RS_SOFTWARE_PROCESSING, 0);             /* SetRenderState */
        hr = COM(0x483fb0, MESH(self->mesh)->device, 0x1c, P(caps));
        if (hr != 0) return hr;
        const uint32_t before = slot;
        self->blend_matrices = caps[CAPS_BLEND_MATRICES];
        COM(0x483fca, MESH(self->mesh)->device, 0xc8, RS_SOFTWARE_PROCESSING, before);
        self->mixed_processing = 1;
    }
    if (caps[CAPS_BLEND_INDEX] != 0 || caps[CAPS_VERTEX_SHADERS] >= 0xfffe0101u) self->indexed_blending = 1;
    return 0;
}
/* FUN_004864d6: not a mesh whose buffers cannot be read */
uint32_t dx_skin_attach(dx_skin_mesh *self, uint32_t mesh, uint32_t n_bones)
{
    if ((COM(0x4864e1, mesh, 0x20) & (MESH_VB_WRITEONLY | MESH_IB_WRITEONLY)) != 0) return DX_E_INVALIDCALL;
    self->mesh = mesh;
    COM(0x4864f7, mesh, COM_ADDREF);
    return THIS(0x486500, 0x483e6fu, P(self), n_bones);
}
/* FUN_0048650a: the bones' array (with its count) becomes the object's, also when the rest fails */
uint32_t dx_skin_attach_bones(dx_skin_mesh *self, uint32_t mesh, uint32_t bones, uint32_t n_bones)
{
    self->bones = bones;
    return THIS(0x486519, 0x4864d6u, P(self), mesh, n_bones);
}
/* FUN_0048c43f: the class after the mesh's index size; an object that fails to take the mesh is deleted, `bones` with it */
uint32_t dx_create_skin_mesh(uint32_t mesh, uint32_t n_bones, uint32_t bones, uint32_t *out)
{
    uint32_t skin, result;
    if ((COM(0x48c44a, mesh, 0x20) & MESH_32BIT) != 0) {
        skin = NEW(0x48c453, sizeof(dx_skin_mesh));
        if (skin != 0) skin = gct0(0x48c45f, 0x489eb6u, skin);
        if (skin == 0) return DX_E_OUTOFMEMORY;
        result = THIS(0x48c477, 0x486156u, skin, mesh, bones, n_bones);
        if (FAILED(result)) {
            gct1(0x48c486, 0x489df6u, skin, 1);
            return result;
        }
    } else {
        skin = NEW(0x48c48d, sizeof(dx_skin_mesh));
        if (skin != 0) skin = P(dx_skin16_ctor((dx_skin_mesh *)AT(skin)));
        if (skin == 0) return DX_E_OUTOFMEMORY;
        result = THIS(0x48c4b8, 0x48650au, skin, mesh, bones, n_bones);
        if (FAILED(result)) {
            gct1(0x48c4c7, 0x489e12u, skin, 1);
            return result;
        }
    }
    *out = skin;
    return 0;
}

/* ---- what the mesh it wraps answers ---- */
/* FUN_0048627c */
uint32_t dx_skin_num_faces(const dx_skin_mesh *self) { return COM(0x486286, self->mesh, 0x10); }
/* FUN_0048628c */
uint32_t dx_skin_num_vertices(const dx_skin_mesh *self) { return COM(0x486296, self->mesh, 0x14); }
/* FUN_0048629c */
uint32_t dx_skin_fvf(const dx_skin_mesh *self) { return COM(0x4862a6, self->mesh, 0x18); }
/* FUN_004862ac */
uint32_t dx_skin_declaration(const dx_skin_mesh *self, uint32_t to) { return COM(0x4862ba, self->mesh, 0x1c, to); }
/* FUN_004858bd */
uint32_t dx_skin_options(const dx_skin_mesh *self) { return COM(0x4858c7, self->mesh, 0x20); }
/* FUN_004861ed */
uint32_t dx_skin_device(const dx_skin_mesh *self, uint32_t out) { return COM(0x4861fb, self->mesh, 0x24, out); }
/* FUN_00486201 */
uint32_t dx_skin_vertex_buffer(const dx_skin_mesh *self, uint32_t out) { return COM(0x48620f, self->mesh, 0x30, out); }
/* FUN_00486215 */
uint32_t dx_skin_index_buffer(const dx_skin_mesh *self, uint32_t out) { return COM(0x486223, self->mesh, 0x34, out); }
/* FUN_00485870 */
uint32_t dx_skin_lock_vb(const dx_skin_mesh *self, uint32_t flags, uint32_t out) { return COM(0x485882, self->mesh, 0x38, flags, out); }
/* FUN_00486229 */
uint32_t dx_skin_unlock_vb(const dx_skin_mesh *self) { return COM(0x486233, self->mesh, 0x3c); }
/* FUN_00486239: indices that may be written make the faces' count of bones stale */
uint32_t dx_skin_lock_ib(dx_skin_mesh *self, uint32_t flags, uint32_t out)
{
    if ((flags & 0x10) == 0) self->valid &= ~(uint32_t)SKIN_KNOWS_FACE_MOST;             /* D3DLOCK_READONLY */
    return COM(0x486256, self->mesh, 0x40, flags, out);
}
/* FUN_0048625c */
uint32_t dx_skin_unlock_ib(const dx_skin_mesh *self) { return COM(0x486266, self->mesh, 0x44); }
/* FUN_00485888 */
uint32_t dx_skin_lock_attributes(const dx_skin_mesh *self, uint32_t flags, uint32_t out) { return COM(0x48589a, self->mesh, 0x58, flags, out); }
/* FUN_0048626c */
uint32_t dx_skin_unlock_attributes(const dx_skin_mesh *self) { return COM(0x486276, self->mesh, 0x5c); }
/* FUN_004858a0 */
uint32_t dx_skin_original_mesh(const dx_skin_mesh *self, uint32_t *out)
{
    COM(0x4858ab, self->mesh, COM_ADDREF);
    *out = self->mesh;
    return 0;
}

/* ---- the influences ---- */
/* FUN_004858cd */
uint32_t dx_skin_bone_influences(const dx_skin_mesh *self, uint32_t bone)
{
    return bone < self->n_bones ? BONE(self->bones)[bone].n : 0;
}
/* FUN_004858ea */
uint32_t dx_skin_get_bone(const dx_skin_mesh *self, uint32_t bone, uint32_t *vertices, uint32_t *weights)
{
    if (bone >= self->n_bones) return DX_E_INVALIDCALL;
    const dx_bone *b = &BONE(self->bones)[bone];
    copied(P(vertices), b->vertices, b->n << 2);
    b = &BONE(self->bones)[bone];
    copied(P(weights), b->weights, b->n << 2);
    return 0;
}
/* FUN_004862c0: SetBoneInfluence. The bone is not checked. A bone that had none keeps what it was given before (a leak), and one that finds no
 * memory for its weights holds its freed vertices with a count of 0 */
uint32_t dx_skin_set_bone(dx_skin_mesh *self, uint32_t bone, uint32_t n, const uint32_t *vertices, const uint32_t *weights)
{
    dx_bone *b = &BONE(self->bones)[bone];
    const uint32_t bytes = n << 2;
    uint32_t p;
    if (b->n != 0) {
        DELETE(0x4862dd, b->vertices);
        DELETE(0x4862e5, b->weights);
        b->n = 0;
    }
    p = NEW(0x4862fb, bytes);
    b->vertices = p;
    if (p == 0) return DX_E_OUTOFMEMORY;
    p = NEW(0x486310, bytes);
    b->weights = p;
    if (p == 0) {
        DELETE(0x486320, b->vertices);
        return DX_E_OUTOFMEMORY;
    }
    b->n = n;
    copied(b->vertices, P(vertices), bytes);
    copied(b->weights, P(weights), bytes);
    p = self->bone_table;
    self->valid &= ~7u;
    DELETE(0x486365, p);
    p = self->weight_table;
    self->bone_table = 0;
    DELETE(0x486371, p);
    self->weight_table = 0;
    return 0;
}
/* FUN_0048594e: GetMaxVertexInfluences: counts every vertex's influences (a bone listed twice for a vertex counts twice) */
uint32_t dx_skin_max_vertex_influences(dx_skin_mesh *self, uint32_t *out)
{
    if ((self->valid & SKIN_KNOWS_VERTEX_MOST) == 0) {
        self->vertex_most = 0;
        cleared(self->influences, MESH(self->mesh)->n_vertices << 2);
        for (uint32_t bone = 0; bone < self->n_bones; bone++) {
            const dx_bone *b = &BONE(self->bones)[bone];
            for (uint32_t k = 0; k < b->n; k++) {
                W(self->influences + 4 * W(b->vertices + 4 * k)) += 1;
                const uint32_t has = W(self->influences + 4 * W(b->vertices + 4 * k));
                if (has > self->vertex_most) self->vertex_most = has;
            }
        }
        self->valid |= SKIN_KNOWS_VERTEX_MOST;
    }
    if (out != 0) *out = self->vertex_most;
    return 0;
}
/* FUN_00485edb: the two tables, a row of vertex_most per vertex, in the bones' order; then the four largest weights of a row are sorted to its front.
 * The sort looks for a weight above 0, and above the best one so far: where none is left (zeros, negatives, NaNs), the entry at the row's start is
 * the "largest" and changes places with the one at hand */
uint32_t dx_skin_tables(dx_skin_mesh *self)
{
    uint32_t hr, p;
    if ((self->valid & SKIN_HAS_TABLES) != 0) return 0;
    hr = COM(0x485efa, P(self), VT_METHOD_MAX_VERTEX, P(&self->vertex_most));
    if (FAILED(hr)) return hr;
    if (self->bone_table != 0) {
        DELETE(0x485f0f, self->bone_table);
        self->bone_table = 0;
    }
    if (self->weight_table != 0) {
        DELETE(0x485f20, self->weight_table);
        self->weight_table = 0;
    }
    p = NEW(0x485f36, (MESH(self->mesh)->n_vertices * self->vertex_most) << 2);
    self->bone_table = p;
    p = NEW(0x485f4b, (MESH(self->mesh)->n_vertices * self->vertex_most) << 2);
    const uint32_t bone_table = self->bone_table;
    self->weight_table = p;
    if (bone_table == 0 || p == 0) {
        DELETE(0x486103, bone_table);
        p = self->weight_table;
        self->bone_table = 0;
        DELETE(0x48610e, p);
        self->weight_table = 0;
        return DX_E_OUTOFMEMORY;
    }
    cleared(self->influences, MESH(self->mesh)->n_vertices << 2);
    for (uint32_t bone = 0; bone < self->n_bones; bone++) {
        const dx_bone *b = &BONE(self->bones)[bone];
        for (uint32_t k = 0; k < b->n; k++) {
            const uint32_t v = W(b->vertices + 4 * k);
            W(self->bone_table + 4 * (self->vertex_most * v + W(self->influences + 4 * v))) = bone;
            const uint32_t at = self->vertex_most * v + W(self->influences + 4 * v);
            F(self->weight_table)[at] = x87_moved(F(b->weights)[k]);
            W(self->influences + 4 * v) += 1;
        }
    }
    for (uint32_t v = 0; v < MESH(self->mesh)->n_vertices; v++) {
        const uint32_t row = self->vertex_most * v;
        uint32_t *bones = (uint32_t *)AT(self->bone_table) + row, *weights = (uint32_t *)AT(self->weight_table) + row;
        for (uint32_t i = 0;; i++) {
            uint32_t has = W(self->influences + 4 * v);
            const uint32_t sorted = has > 4 ? 4 : has;
            if (i >= sorted) break;
            uint32_t largest = 0;
            long double value = 0;
            if (i < has) {
                has = W(self->influences + 4 * v);
                for (uint32_t k = i; k < has; k++) {
                    const long double w = loaded((const float *)&weights[k]);
                    if (value < w) {
                        value = w;
                        largest = k;
                    }
                }
            }
            const uint32_t bone = bones[i];
            bones[i] = bones[largest];
            bones[largest] = bone;
            const float weight = x87_moved(*(const float *)&weights[i]);
            weights[i] = weights[largest];
            *(float *)&weights[largest] = weight;
        }
        for (uint32_t j = W(self->influences + 4 * v); j < self->vertex_most; j++) {
            W(self->bone_table + 4 * (self->vertex_most * v + j)) = 0;
            F(self->weight_table)[self->vertex_most * v + j] = 0;
        }
    }
    self->valid |= SKIN_HAS_TABLES;
    return 0;
}
/* FUN_00486385: GetMaxFaceInfluences: the different bones of a face's corners, all of them; the object's `valid` bit is dropped by a writing
 * LockIndexBuffer */
uint32_t dx_skin_max_face_influences(dx_skin_mesh *self, uint32_t *out)
{
    if ((self->valid & SKIN_KNOWS_FACE_MOST) == 0) {
        uint32_t indices = 0;
        const uint32_t hr = gct0(0x4863a2, 0x485edbu, P(self));
        if (hr != 0) return hr;
        const uint32_t list = NEW(0x4863b9, self->vertex_most * 12);
        if (list == 0) return DX_E_OUTOFMEMORY;
        self->face_most = 0;
        THIS(0x4863de, 0x483c50u, self->mesh, P(&indices), 0x10);
        uint32_t corner = 0;
        for (uint32_t face = 0; face < MESH(self->mesh)->n_faces; face++) {
            uint32_t n = 0;
            filled(list, self->vertex_most * 12);
            for (uint32_t k = 0; k < 3; k++, corner += 2) {
                const uint32_t v = H16(indices + corner);
                for (uint32_t i = 0; i < W(self->influences + 4 * v); i++) {
                    uint32_t at = 0;
                    while (at < n && W(list + 4 * at) != W(self->bone_table + 4 * (self->vertex_most * v + i))) at++;
                    if (at == n) {
                        W(list + 4 * at) = W(self->bone_table + 4 * (self->vertex_most * v + i));
                        n++;
                    }
                }
            }
            if (n > self->face_most) self->face_most = n;
        }
        COM(0x4864af, MESH(self->mesh)->ib, 0x30);
        indices = 0;
        DELETE(0x4864b7, list);
        self->valid |= SKIN_KNOWS_FACE_MOST;
    }
    if (out != 0) *out = self->face_most;
    return 0;
}

/* ---- the conversion ---- */
/* FUN_0048f7f3: each vertex with more than `limit` influences gets the first `limit` scaled to a sum of 1 and the others zeroed. With adjacency,
 * the vertex's point representative is scaled instead, and at the end every vertex takes its representative's row (as many entries as the vertex
 * itself has). The representatives are asked for at the first vertex over the limit; without one nothing happens beyond the scaling */
uint32_t dx_skin_limit_weights(dx_skin_mesh *self, uint32_t limit, uint32_t adjacency)
{
    uint32_t hr, have = 0, reps = 0, v;
    if ((self->valid & SKIN_HAS_TABLES) == 0) {
        hr = gct0(0x48f802, 0x485edbu, P(self));
        if (hr != 0) return hr;
    }
    for (v = 0; v < MESH(self->mesh)->n_vertices; v++) {
        if (W(self->influences + 4 * v) <= limit) continue;
        uint32_t of = v;
        if (have == 0 && adjacency != 0) {
            reps = NEW(0x48f849, MESH(self->mesh)->n_vertices << 2);
            if (reps == 0) return DX_E_OUTOFMEMORY;
            hr = COM(0x48f866, self->mesh, 0x50, adjacency, reps);      /* ConvertAdjacencyToPointReps */
            if (hr != 0) {
                DELETE(0x48f91e, reps);
                return hr;
            }
            have = 1;
        }
        if (have != 0) of = W(reps + 4 * v);
        float *weights = F(self->weight_table) + self->vertex_most * of;
        uint32_t k;
        long double sum = 0;
        for (k = 0; k < limit; k++) sum = x87_adds(sum, &weights[k]);
        const long double scale = (long double)1.0 / sum;
        for (k = 0; k < limit; k++) weights[k] = (float)(loaded(&weights[k]) * scale);
        for (; k < W(self->influences + 4 * of); k++) weights[k] = 0;
    }
    if (have == 0) return 0;
    for (v = 0; v < MESH(self->mesh)->n_vertices; v++) {
        if (W(reps + 4 * v) == v) continue;
        for (uint32_t k = 0; k < W(self->influences + 4 * v); k++) {
            const uint32_t of = W(reps + 4 * v);
            W(self->bone_table + 4 * (self->vertex_most * v + k)) = W(self->bone_table + 4 * (self->vertex_most * of + k));
            F(self->weight_table)[self->vertex_most * v + k] = x87_moved(F(self->weight_table)[self->vertex_most * of + k]);
        }
    }
    DELETE(0x48f973, reps);
    return 0;
}
/* FUN_004909d3: the number of attributes (the table's rows, else the different ids of the faces) into the object, and the bits that hold it; the
 * conversion looks at neither. The local for the list of ids starts as `self` (retail makes room by pushing ECX): if the list finds no memory,
 * what gets deleted is the skin mesh */
uint32_t *dx_skin_attribute_count(dx_skin_mesh *self, uint32_t *mask, uint32_t *bits)
{
    uint32_t n_bits = 0, all = 0, ids = P(self);
    THIS(0x4909eb, 0x483c50u, self->mesh, self->mesh + 0x40, 0x10);
    COM(0x4909fb, self->mesh, 0x48, 0, P(&self->n_attributes));         /* GetAttributeTable: how many */
    if (self->n_attributes == 0) {
        THIS(0x490a0a, 0x484714u, self->mesh, P(&ids), P(&self->n_attributes));
        DELETE(0x490a12, ids);
    }
    COM(0x490a21, MESH(self->mesh)->ib, 0x30);
    MESH(self->mesh)->locked_indices = 0;
    const uint32_t n = self->n_attributes;
    if (n != 0)
        do {
            n_bits++;
            all = all * 2 | 1;
        } while ((n & all) != n);
    *mask = all;
    *bits = n_bits;
    return bits;
}

/* FUN_00490a55: ConvertToIndexedBlendedMesh(options, palette size, adjacency, adjacency out, combination count and table, face and vertex remaps,
 * the new mesh). Faces go to groups first fit: a group is begun, then every face not yet placed, in order, joins it if the group's bones and its own
 * still fit the palette and it has the attribute of the group's first face. A face of more bones than the palette is never placed, and the groups
 * grow until there is no memory. The clone is optimised with the group as each face's attribute, so each row of its table is one group.
 * Retail's slips, kept: a face remap the caller passes in is deleted at the end; if the optimised clone fails, the mesh is left with the group
 * numbers (freed) as its attributes; success drops all that the object knew about its tables, as failure does */
uint32_t dx_skin16_to_indexed_blended(dx_skin_mesh *self, uint32_t options, uint32_t adjacency, uint32_t palette, uint32_t adjacency_out,
                                      uint32_t *n_combos, uint32_t *combos, uint32_t face_remap, uint32_t *vertex_remap, uint32_t *out)
{
    uint32_t result, f;
    const uint32_t n_faces = MESH(self->mesh)->n_faces;
    if ((options & 1) != 0 || (options & 0xe0fe2000u) != 0) return DX_E_INVALIDCALL;
    if (self->n_bones == 0) {                                /* nothing to blend: a clone */
        const uint32_t mesh = self->mesh, device = MESH(mesh)->device;
        const uint32_t fvf = COM(0x490ab4, mesh, 0x18);
        const uint32_t made = (COM(0x490abb, mesh, 0x20) & MESH_32BIT) | options;
        return COM(0x490ac6, mesh, 0x28, made, fvf, device, P(out));
    }
    *combos = 0;
    *out = 0;
    *n_combos = 0;
    {
        uint32_t mask, bits;
        THIS(0x490ae7, 0x4909d3u, P(self), P(&mask), P(&bits));
    }
    result = THIS(0x490af4, 0x48f7f3u, P(self), self->blend_matrices, adjacency);
    if (result != 0) goto unknown;
    uint32_t most = 4;
    if (self->indexed_blending != 0) most = self->blend_matrices;
    else if (self->mixed_processing == 0) return DX_E_NOT_AVAILABLE_SKIN;
    const uint32_t per_vertex = self->vertex_most < most ? self->vertex_most : most;
    uint32_t remap = face_remap;
    if (remap == 0) remap = NEW(0x490b35, n_faces << 2);
    if (remap == 0) {
        result = DX_E_OUTOFMEMORY;
        goto unknown;
    }

    uint32_t n_groups = 0, left = n_faces, indices = 0, vbuf = 0, mesh = 0;
    uint32_t room = (uint32_t)(long long)(((long double)self->n_bones * 1.2 + (long double)palette) - 1.0) / palette;
    uint32_t groups, face_sets, group_of, map;
    {
        uint32_t p = NEW(0x490b99, room << 5);
        if (p != 0) gc4(0x490bb7, 0x483be3u, p, sizeof(dx_bone_set), room, 0x483483u);
        groups = p;
        p = NEW(0x490bd5, n_faces << 5);
        if (p != 0) gc4(0x490bf4, 0x483be3u, p, sizeof(dx_bone_set), n_faces, 0x483483u);
        face_sets = p;
    }
    group_of = NEW(0x490c0c, n_faces << 2);
    if (groups == 0 || face_sets == 0 || group_of == 0) goto no_memory;
    filled(group_of, n_faces << 2);

    /* each face's bones: of each corner the first `per_vertex` of its row, weights of 0 and all */
    THIS(0x490c50, 0x483c50u, self->mesh, P(&indices), 0x10);
    {
        uint32_t corner = 0;
        for (f = 0; f < n_faces; f++)
            for (uint32_t k = 0; k < 3; k++, corner += 2) {
                const uint32_t v = H16(indices + corner);
                uint32_t n = W(self->influences + 4 * v);
                if (n >= per_vertex) n = per_vertex;
                for (uint32_t i = 0; i < n; i++) set_bit(face_sets + 32 * f, W(self->bone_table + 4 * (self->vertex_most * v + i)));
            }
    }
    COM(0x490cdc, MESH(self->mesh)->ib, 0x30);

    if (n_faces != 0) {
        uint32_t attribute = 0;
        do {
            uint32_t begun = 0;
            if (n_groups >= room) {                          /* more groups than the guess: 1.2 times as much room */
                const double larger = (double)((long double)room * 1.2);
                uint32_t w[2];
                __builtin_memcpy(w, &larger, 8);
                room = (uint32_t)(long long)g_gate.callf(0x490d1a, 0x4c38abu, 2, w);            /* ceil */
                uint32_t p = NEW(0x490d2b, room << 5);
                if (p != 0) gc4(0x490d4e, 0x483be3u, p, sizeof(dx_bone_set), room, 0x483483u);
                if (p == 0) goto no_memory;
                if ((n_groups << 5) != 0) {
                    uint32_t n = n_groups, to = p;
                    do {
                        copied(to, groups + (to - p), 32);
                        to += 32;
                    } while (--n != 0);
                }
                DELETE(0x490d8d, groups);
                groups = p;
            }
            for (f = 0; f < n_faces; f++) {
                dx_bone_set joined;
                if (W(group_of + 4 * f) != NONE) continue;
                for (uint32_t i = 0; i < 8; i++) joined.bits[i] = 0;
                dx_bone_set_union(&joined, SET(groups + 32 * n_groups), SET(face_sets + 32 * f));
                if (dx_bone_set_count(&joined) > palette) continue;
                if (begun == 0) {
                    attribute = W(MESH(self->mesh)->attributes + 4 * f);
                    begun = 1;
                }
                if (W(MESH(self->mesh)->attributes + 4 * f) != attribute) continue;
                left--;
                W(group_of + 4 * f) = n_groups;
                copied(groups + 32 * n_groups, P(&joined), 32);
            }
            n_groups++;
        } while (left != 0);
    }

    /* the clone, with the groups as attributes */
    const uint32_t attributes = MESH(self->mesh)->attributes;
    MESH(self->mesh)->attributes = group_of;
    uint32_t fvf = per_vertex != 0 ? (2 * per_vertex + 4) | FVF_LAST_WEIGHT_IS_INDEX : 2;
    fvf |= COM(0x490e71, self->mesh, 0x18) & 0xffffeff1u;
    {
        const uint32_t a[7] = { options | 0x3000000u, adjacency, adjacency_out, remap, P(&vbuf), fvf, P(&mesh) };   /* compact, attribute sort */
        result = g_gate.call(0x490e9c, 0x48fc31u, self->mesh, 7, a);
    }
    if (result != 0) goto fail;
    MESH(self->mesh)->attributes = attributes;
    const uint32_t table = MESH(mesh)->table;
    *n_combos = MESH(mesh)->n_table;
    result = gc2(0x490ecf, 0x4834e3u, ((palette + 6) * MESH(mesh)->n_table) << 2, P(combos));
    if (result != 0) goto fail;
    const uint32_t list = COM(0x490ee6, *combos, XBUFFER_POINTER);
    uint32_t ids = list + 24 * *n_combos;
    map = NEW(0x490f07, (self->n_bones * n_groups) << 2);
    if (map == 0) goto no_memory;

    /* the combinations (D3DXBONECOMBINATION, their bone ids behind them) and where each bone sits in its group's palette */
    for (uint32_t g = 0; g < *n_combos; g++, ids += palette << 2) {
        const dx_range *row = (const dx_range *)AT(table) + g;
        const uint32_t combo = list + 24 * g;
        const uint32_t first = row->first_face;
        const uint32_t old = W(remap + 4 * first);
        W(combo) = W(MESH(self->mesh)->attributes + 4 * old);
        W(combo + 8) = row->n_faces;
        W(combo + 4) = row->first_face;
        W(combo + 16) = row->n_vertices;
        W(combo + 12) = row->first_vertex;
        W(combo + 20) = ids;
        uint32_t slot = 0;
        for (uint32_t bone = 0; bone < self->n_bones; bone++)
            if ((W(groups + 4 * (8 * g + (bone >> 5))) & (1u << (bone & 31))) != 0) {
                W(W(combo + 20) + 4 * slot) = bone;
                W(map + 4 * (self->n_bones * g + bone)) = slot;
                slot++;
            }
        for (; slot < palette; slot++) W(W(combo + 20) + 4 * slot) = NONE;
    }

    /* the vertices: the first per_vertex - 1 weights and four bytes of places in the palette */
    const uint32_t old_vertex = COM(0x490ff4, vbuf, XBUFFER_POINTER);
    if (per_vertex != 0) {
        uint32_t data = 0;
        COM(0x491017, mesh, 0x38, 0, P(&data));
        dx_fvf layout;
        dx_fvf_init(&layout, fvf);
        uint32_t g = 0, done = 0, at = 0, combo = list;
        const uint32_t n_weights = per_vertex - 1;
        for (uint32_t i = 0; i < MESH(mesh)->n_vertices; i++, at += layout.stride) {
            const uint32_t vertex = data + at + 12;
            const uint32_t index = vertex + 4 * n_weights;
            const uint32_t old = W(old_vertex + 4 * i);
            for (uint32_t k = 0; k < n_weights; k++) F(vertex)[k] = x87_moved(F(self->weight_table)[self->vertex_most * old + k]);
            uint32_t n = W(self->influences + 4 * old);
            if (n >= per_vertex) n = per_vertex;
            uint32_t k;
            for (k = 0; k < n; k++)
                *AT(index + k) = (uint8_t)W(map + 4 * (self->n_bones * g + W(self->bone_table + 4 * (self->vertex_most * old + k))));
            if (k < 4) cleared(index + k, 4 - k);
            done++;
            if (W(combo + 16) <= done) {                     /* the combination's vertices are through */
                g++;
                combo += 24;
                done = 0;
            }
        }
        COM(0x49112e, mesh, 0x3c);
    }
    DELETE(0x491137, face_sets);
    DELETE(0x49113f, groups);
    DELETE(0x491147, group_of);
    DELETE(0x49114f, remap);                                 /* the caller's too */
    DELETE(0x491157, map);
    if (vertex_remap != 0) *vertex_remap = vbuf;
    else COM(0x49116d, vbuf, COM_RELEASE);
    *out = mesh;
    result = 0;
    goto unknown;

no_memory:
    result = DX_E_OUTOFMEMORY;
fail:
    DELETE(0x491184, groups);
    DELETE(0x49118c, group_of);
    DELETE(0x491194, face_sets);
    if (remap != face_remap) DELETE(0x4911a5, remap);
    DELETE(0x4911ad, 0);
    if (vbuf != 0) COM(0x4911bd, vbuf, COM_RELEASE);
    if (mesh != 0) COM(0x4911ca, mesh, COM_RELEASE);
unknown:
    self->valid = 0;
    return result;
}
