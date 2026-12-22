/* d3dx_mesh.c — src/d3dx_mesh.h */
#include "d3dx_mesh.h"
#include "d3dx_core.h"
#include "gate.h"

#define P(x) ((uint32_t)(uintptr_t)(x))
#define AT(a) ((uint8_t *)(uintptr_t)(a))
#define W(a) (*(uint32_t *)(uintptr_t)(a))
#define MESH(a) ((dx_mesh *)(void *)AT(a))
#define NEW(site, n) gc1(site, 0x4c2132u, n)                 /* operator new, delete */
#define DELETE(site, p) gc1(site, 0x4c20ecu, p)
#define ARGS(...) sizeof((uint32_t[]){ __VA_ARGS__ }) / 4, (uint32_t[]){ __VA_ARGS__ }
#define COM(site, o, slot, ...) gcn(site, W(W(o) + (slot)), ARGS(o, ##__VA_ARGS__))      /* a method of a COM object */
#define THIS(site, callee, self, ...) g_gate.call(site, callee, self, ARGS(__VA_ARGS__))
#define FAILED(r) ((int32_t)(r) < 0)
#define NO_SYSLOCK 0x800u                                    /* D3DLOCK_NOSYSLOCK: in every lock of the library */
#define READ_ONLY 0x10u                                      /* D3DLOCK_READONLY */
#define ONLY_16BIT 0xffffu

/* in assembly: gcc must not conclude from a copy that its pointers are not 0, they are tested later */
static void copied(uint32_t to, uint32_t from, uint32_t n) { __asm__ volatile("rep movsb" : "+D"(to), "+S"(from), "+c"(n) : : "memory"); }
static void cleared(uint32_t to, uint32_t n) { __asm__ volatile("rep stosb" : "+D"(to), "+c"(n) : "a"(0) : "memory"); }

/* ---- the reference count ---- */
/* FUN_00483a47: a mesh inside another object counts there */
uint32_t dx_mesh_addref(dx_mesh *self)
{
    if (self->outer != 0) return COM(0x483a55, self->outer, COM_ADDREF);
    return ++self->refs;
}
/* FUN_00489e66 */
uint32_t dx_mesh16_release(dx_mesh *self)
{
    if (self->outer != 0) return COM(0x489e75, self->outer, COM_RELEASE);
    const uint32_t left = --self->refs;
    if (left == 0) {
        gct0(0x489e8b, 0x4839cdu, P(self));                  /* dx_mesh16_dtor */
        DELETE(0x489e91, P(self));
    }
    return left;
}
/* D3DUSAGE_* that the options ask for of both buffers */
static uint32_t shared_usage(uint32_t options)
{
    uint32_t usage = 0;
    if ((options & MESH_DONOTCLIP) != 0) usage |= 0x20;
    if ((options & MESH_POINTS) != 0) usage |= 0x40;
    if ((options & MESH_RTPATCHES) != 0) usage |= 0x80;
    if ((options & MESH_NPATCHES) != 0) usage |= 0x100;
    return usage;
}
/* FUN_0048a95e: no buffers yet (dx_mesh16_resize makes them). The vertex cache's two numbers stay unwritten till then */
dx_mesh *dx_mesh16_ctor(dx_mesh *self, uint32_t device, uint32_t fvf, uint32_t options)
{
    self->vtable = VT_MESH16;
    self->fvf = fvf;
    self->options = options;
    self->flags = (options & MESH_VB_SHARE) != 0 ? MESH_HAS_ATTRIBUTES | MESH_SHARES_VERTICES : MESH_HAS_ATTRIBUTES;
    self->d3d = 0;
    self->device = device;
    self->vb = self->ib = 0;
    self->stride = dx_fvf_stride(fvf);
    self->n_vertices = self->max_vertices = 0;
    self->vertex_remap = self->locked_indices = self->adjacency = self->attributes = self->face_remap = 0;
    self->table = self->n_table = 0;
    self->n_faces = self->max_faces = 0;
    self->refs = 1;
    self->outer = 0;
    /* D3DPOOL: 0 default, 1 managed, 2 system memory; system memory wins */
    self->ib_pool = (options & MESH_IB_SYSTEMMEM) != 0 ? 2 : (options & MESH_IB_MANAGED) != 0 ? 1 : 0;
    self->vb_pool = (options & MESH_VB_SYSTEMMEM) != 0 ? 2 : (options & MESH_VB_MANAGED) != 0 ? 1 : 0;
    uint32_t usage = shared_usage(options);
    if ((options & MESH_IB_WRITEONLY) != 0) usage |= 8;
    if ((options & MESH_IB_DYNAMIC) != 0) usage |= 0x200;
    if ((options & MESH_IB_SOFTWARE) != 0) usage |= 0x10;
    self->ib_usage = usage;
    usage = shared_usage(options);
    if ((options & MESH_VB_WRITEONLY) != 0) usage |= 8;
    if ((options & MESH_VB_DYNAMIC) != 0) usage |= 0x200;
    if ((options & MESH_VB_SOFTWARE) != 0) usage |= 0x10;
    self->vb_usage = usage;
    COM(0x48aaa5, device, COM_ADDREF);
    COM(0x48aab2, self->device, DEV8_DIRECT3D, P(&self->d3d));
    return self;
}
/* FUN_004839cd: the arrays' pointers stay in the dead object, the interfaces' do not */
void dx_mesh16_dtor(dx_mesh *self)
{
    self->vtable = VT_MESH16;
    if (self->d3d != 0) { COM(0x4839e0, self->d3d, COM_RELEASE); self->d3d = 0; }
    if (self->device != 0) { COM(0x4839f1, self->device, COM_RELEASE); self->device = 0; }
    if (self->vb != 0) { COM(0x483a02, self->vb, COM_RELEASE); self->vb = 0; }
    if (self->ib != 0) { COM(0x483a13, self->ib, COM_RELEASE); self->ib = 0; }
    DELETE(0x483a1d, self->adjacency);
    DELETE(0x483a25, self->attributes);
    DELETE(0x483a2d, self->face_remap);
    DELETE(0x483a35, self->table);
    DELETE(0x483a3d, self->vertex_remap);
}

/* ---- what it is ---- */
/* FUN_0048396f */
uint32_t dx_mesh_num_faces(const dx_mesh *self) { return self->n_faces; }
/* FUN_00483b53 */
uint32_t dx_mesh_num_vertices(const dx_mesh *self) { return self->n_vertices; }
/* FUN_00483979 */
uint32_t dx_mesh_fvf(const dx_mesh *self) { return self->fvf; }
/* FUN_00483983 */
uint32_t dx_mesh_options(const dx_mesh *self) { return self->options; }
/* FUN_00483a63 */
uint32_t dx_mesh_device(const dx_mesh *self, uint32_t *out)
{
    if (out == 0) return DX_E_INVALIDCALL;
    COM(0x483a7e, self->device, COM_ADDREF);
    *out = self->device;
    return 0;
}
/* FUN_00483b97 */
uint32_t dx_mesh_vertex_buffer(const dx_mesh *self, uint32_t *out)
{
    if (out == 0) return DX_E_INVALIDCALL;
    *out = self->vb;
    COM(0x483bb5, self->vb, COM_ADDREF);
    return 0;
}
/* FUN_00483bbd */
uint32_t dx_mesh_index_buffer(const dx_mesh *self, uint32_t *out)
{
    if (out == 0) return DX_E_INVALIDCALL;
    *out = self->ib;
    COM(0x483bdb, self->ib, COM_ADDREF);
    return 0;
}
/* FUN_0048398d: either pointer may be 0 */
uint32_t dx_mesh_attribute_table(const dx_mesh *self, uint32_t table, uint32_t *n)
{
    if (n != 0) *n = self->n_table;
    if (table != 0 && self->table != 0) copied(table, self->table, self->n_table * sizeof(dx_range));
    return 0;
}

/* ---- its buffers ---- */
/* FUN_00483a8d */
uint32_t dx_mesh_lock_vb(const dx_mesh *self, uint32_t flags, uint32_t out) { return COM(0x483aaa, self->vb, BUF8_LOCK, 0, 0, out, flags | NO_SYSLOCK); }
/* FUN_0048392c */
uint32_t dx_mesh_unlock_vb(const dx_mesh *self) { return COM(0x483936, self->vb, BUF8_UNLOCK); }
/* FUN_0048393c */
uint32_t dx_mesh_lock_ib(const dx_mesh *self, uint32_t flags, uint32_t out) { return COM(0x483959, self->ib, BUF8_LOCK, 0, 0, out, flags | NO_SYSLOCK); }
/* FUN_0048395f */
uint32_t dx_mesh_unlock_ib(const dx_mesh *self) { return COM(0x483969, self->ib, BUF8_UNLOCK); }
/* FUN_00483c50 */
uint32_t dx_mesh_lock_indices(const dx_mesh *self, uint32_t out, uint32_t flags) { return COM(0x483c69, self->ib, BUF8_LOCK, 0, 0, out, flags | NO_SYSLOCK); }
/* FUN_00483c6f */
uint32_t dx_mesh_lock_vertices(const dx_mesh *self, uint32_t out, uint32_t flags) { return COM(0x483c88, self->vb, BUF8_LOCK, 0, 0, out, flags | NO_SYSLOCK); }
/* FUN_00483ab0: whoever may write the attributes loses the table made from them */
uint32_t dx_mesh_lock_attributes(dx_mesh *self, uint32_t flags, uint32_t *out)
{
    if ((flags & READ_ONLY) == 0) {
        DELETE(0x483abf, self->table);
        self->table = self->n_table = 0;
        self->flags &= ~(uint32_t)MESH_HAS_TABLE;
    }
    *out = self->attributes;
    return 0;
}
/* FUN_00483ae0 */
uint32_t dx_mesh_unlock_attributes(void) { return 0; }

/* ---- drawing ---- */
/* FUN_00487547: with a table one call for the subset's range, else one for every run of faces that have the attribute. What the device answers is
 * not looked at. A subset that is not there draws nothing, but the buffers are set */
uint32_t dx_mesh_draw_subset(const dx_mesh *self, uint32_t attribute)
{
    if (self->vb == 0) return 0;
    COM(0x487568, self->device, DEV8_SET_VERTEX_SHADER, self->fvf);
    COM(0x48757b, self->device, DEV8_SET_STREAM_SOURCE, 0, self->vb, self->stride);
    COM(0x48758b, self->device, DEV8_SET_INDICES, self->ib, 0);
    uint32_t first_vertex = 0, n_vertices, first_face, n = 0;
    if ((self->flags & MESH_HAS_TABLE) != 0) {
        const dx_range *table = (const dx_range *)(const void *)AT(self->table);
        uint32_t i = attribute;                              /* its row, when all attributes are in use */
        if (attribute >= self->n_table || table[attribute].attribute != attribute)
            for (i = 0; i < self->n_table && table[i].attribute != attribute; i++) ;
        if (i >= self->n_table) return 0;
        first_vertex = table[i].first_vertex;
        n_vertices = table[i].n_vertices;
        first_face = table[i].first_face;
        n = table[i].n_faces;
    } else {
        uint32_t i = 0;
        for (; i < self->n_faces; i++) {
            if (W(self->attributes + 4 * i) == attribute) { n++; continue; }
            if (n != 0) COM(0x48762f, self->device, DEV8_DRAW_INDEXED, 4, 0, self->n_vertices, 3 * (i - n), n);
            n = 0;
        }
        n_vertices = self->n_vertices;
        first_face = i - n;
    }
    if (n != 0) COM(0x48765b, self->device, DEV8_DRAW_INDEXED, 4, first_vertex, n_vertices, 3 * first_face, n);   /* 4: a triangle list */
    return 0;
}

/* ---- growing ---- */
/* FUN_0048412b: the first time it does not tell when there was no memory. HeapValidate's answer is thrown away */
uint32_t dx_grow_dwords(uint32_t *array, uint32_t n, uint32_t used, uint32_t *room)
{
    const uint32_t old = *array;
    uint32_t p = old;
    if (old == 0) {
        const uint32_t heap = gcn(0x48413d, W(0x4d1160u), 0, 0);     /* GetProcessHeap */
        gc3(0x484144, W(0x4d115cu), heap, 0, 0);                     /* HeapValidate */
        p = NEW(0x484153, 4 * n);
        *room = n;
    } else if (n > *room) {
        p = NEW(0x484171, 4 * n);
        if (p == 0) return 0;
        for (uint32_t i = 0; i < used; i++) W(p + 4 * i) = W(old + 4 * i);
        *room = n;
        DELETE(0x4841a0, old);
    }
    *array = p;
    return 1;
}
/* FUN_00487aa7: room for so many faces and vertices (it never shrinks), the numbers set, the device's vertex cache looked up. What was there is
 * kept, the rest is 0. A failure leaves the mesh half changed, and a buffer that was made but could not be filled is never released.
 * Returns what the last call to the device said, which may be more than 0 */
uint32_t dx_mesh16_resize(dx_mesh *self, uint32_t faces, uint32_t vertices)
{
    uint32_t old_vertices = 0, new_vertices = 0, old_indices = 0, new_indices = 0;       /* locked, while not 0 */
    uint32_t vb = 0, ib = 0, d3d = 0, r;
    uint32_t adjacency_room = self->max_faces, attribute_room = self->max_faces, face_room = self->max_faces, vertex_room = self->max_vertices;
    if (faces >= ONLY_16BIT || vertices >= ONLY_16BIT) return DX_E_INVALIDCALL;
    if (self->max_faces < faces) {
        r = COM(0x487b17, self->device, DEV8_CREATE_INDEX_BUFFER, 6 * faces, self->ib_usage, 0x65, self->ib_pool, P(&ib));   /* D3DFMT_INDEX16 */
        if (FAILED(r)) goto out;
        if (self->n_faces != 0) {
            r = COM(0x487b41, self->ib, BUF8_LOCK, 0, 0, P(&old_indices), NO_SYSLOCK);
            if (FAILED(r)) goto out;
            r = COM(0x487b5d, ib, BUF8_LOCK, 0, 0, P(&new_indices), NO_SYSLOCK);
            if (FAILED(r)) goto out;
            copied(new_indices, old_indices, 6 * self->n_faces);
            cleared(new_indices + 6 * self->n_faces, 6 * (faces - self->n_faces));
            r = COM(0x487bb2, ib, BUF8_UNLOCK);
            if (FAILED(r)) goto out;
            new_indices = 0;
            r = COM(0x487bc9, self->ib, BUF8_UNLOCK);
            if (FAILED(r)) goto out;
            old_indices = 0;
        }
        if (self->ib != 0) COM(0x487be7, self->ib, COM_RELEASE);
        self->ib = ib;
        self->max_faces = faces;
        r = DX_E_OUTOFMEMORY;
        if ((self->flags & MESH_HAS_ADJACENCY) != 0 && gc4(0x487c0d, 0x484252u, P(&self->adjacency), faces, self->n_faces, P(&adjacency_room)) == 0) goto out;
        if ((self->flags & MESH_HAS_ATTRIBUTES) != 0) {
            if (gc4(0x487c35, 0x48412bu, P(&self->attributes), faces, self->n_faces, P(&attribute_room)) == 0) goto out;       /* dx_grow_dwords */
            cleared(self->attributes + 4 * self->n_faces, 4 * (faces - self->n_faces));
        }
        if ((self->flags & MESH_HAS_FACE_REMAP) != 0 && gc4(0x487c72, 0x4841b5u, P(&self->face_remap), faces, self->n_faces, P(&face_room)) == 0) goto out;
    }
    if (self->max_vertices < vertices) {
        r = DX_E_OUTOFMEMORY;
        if ((self->flags & MESH_HAS_VERTEX_REMAP) != 0 && gc4(0x487c9c, 0x4841b5u, P(&self->vertex_remap), vertices, self->n_vertices, P(&vertex_room)) == 0) goto out;
        if ((self->flags & MESH_SHARES_VERTICES) == 0) {
            r = COM(0x487cd0, self->device, DEV8_CREATE_VERTEX_BUFFER, self->stride * vertices, self->vb_usage, self->fvf, self->vb_pool, P(&vb));
            if (FAILED(r)) goto out;
            if (self->n_vertices != 0) {
                r = COM(0x487cfa, self->vb, BUF8_LOCK, 0, 0, P(&old_vertices), NO_SYSLOCK);
                if (FAILED(r)) goto out;
                r = COM(0x487d16, vb, BUF8_LOCK, 0, 0, P(&new_vertices), NO_SYSLOCK);
                if (FAILED(r)) goto out;
                copied(new_vertices, old_vertices, self->n_vertices * self->stride);
                cleared(new_vertices + self->n_vertices * self->stride, (vertices - self->n_vertices) * self->stride);
                r = COM(0x487d68, vb, BUF8_UNLOCK);
                if (FAILED(r)) goto out;
                new_vertices = 0;
                r = COM(0x487d7f, self->vb, BUF8_UNLOCK);
                if (FAILED(r)) goto out;
                old_vertices = 0;
            }
            if (self->vb != 0) COM(0x487d9f, self->vb, COM_RELEASE);
            self->vb = vb;
            self->max_vertices = vertices;
        }
    }
    self->n_vertices = vertices;
    self->n_faces = faces;

    uint32_t caps[53], card[267];                            /* D3DCAPS8: [1] the adapter; D3DADAPTER_IDENTIFIER8: [258] the maker, [259] the chip */
    r = COM(0x487dca, self->device, DEV8_CAPS, P(caps));
    if (FAILED(r)) goto out;
    r = COM(0x487de1, self->device, DEV8_DIRECT3D, P(&d3d));
    if (FAILED(r)) goto out;
    r = COM(0x487e03, d3d, D3D8_ADAPTER_IDENTIFIER, caps[1], 2, P(card));      /* 2: D3DENUM_NO_WHQL_LEVEL */
    if (FAILED(r)) goto out;
    if (card[258] == 0x1002 && card[259] >= 0x5144 && card[259] <= 0x5147) self->flags |= MESH_ON_R100;
    if ((self->flags & MESH_ON_R100) != 0) {
        self->cache_size = self->cache_restart = 0;
        goto out;
    }
    if (W(DX_VCACHE_DEVICE) != self->device) {               /* asked once a device: the last one's answer is kept */
        uint32_t cache[4] = { 0 };                           /* D3DDEVINFO_D3DVERTEXCACHE: "CACH", 0 = strips suit it better, entries, restart length */
        gc1(0x487e76, 0x494cd2u, 1);                         /* dx_debug_mute: most drivers do not know the question */
        r = COM(0x487e8a, self->device, DEV8_GET_INFO, 4, P(cache), 16);
        gc1(0x487e95, 0x494cd2u, 0);
        if (FAILED(r) || r == 1 || cache[0] != 0x48434143) { cache[1] = 1; cache[2] = 12; cache[3] = 7; }
        if (cache[1] == 0) cache[2] = cache[3] = 0;
        W(DX_VCACHE_DEVICE + 4) = cache[2];
        W(DX_VCACHE_DEVICE + 8) = cache[3];
        W(DX_VCACHE_DEVICE) = self->device;
        r = 0;
    }
    self->cache_size = W(DX_VCACHE_DEVICE + 4);
    self->cache_restart = W(DX_VCACHE_DEVICE + 8);           /* retail caps an old answer at the cache's size, then overwrites it: no effect */
out:
    if (d3d != 0) COM(0x487f0f, d3d, COM_RELEASE);
    if (new_indices != 0) COM(0x487f22, ib, BUF8_UNLOCK);
    if (old_indices != 0) COM(0x487f31, self->ib, BUF8_UNLOCK);
    if (new_vertices != 0) COM(0x487f40, vb, BUF8_UNLOCK);
    if (old_vertices != 0) COM(0x487f4f, self->vb, BUF8_UNLOCK);
    return r;
}

/* ---- copying ---- */
/* FUN_00488491: another mesh's contents into this one, which has the size already. Arrays only one of them has are left out; the attribute table
 * is made when the other one has it, but stays as it was when the other one has none. A failure empties this mesh */
uint32_t dx_mesh16_copy(dx_mesh *self, const dx_mesh *from)
{
    uint32_t to_vertices = 0, from_vertices = 0, to_indices = 0, from_indices = 0, r;    /* locked, while not 0 */
    r = THIS(0x4884ae, 0x483c50u, P(self), P(&to_indices), 0);                           /* dx_mesh_lock_indices */
    if (FAILED(r)) goto out;
    r = THIS(0x4884c7, 0x483c50u, P(from), P(&from_indices), READ_ONLY);
    if (FAILED(r)) goto out;
    copied(to_indices, from_indices, 6 * self->n_faces);
    const uint32_t both = self->flags & from->flags;
    if ((both & MESH_HAS_ADJACENCY) != 0) copied(self->adjacency, from->adjacency, 6 * self->n_faces);
    if ((both & MESH_HAS_ATTRIBUTES) != 0) copied(self->attributes, from->attributes, 4 * self->n_faces);
    if ((both & MESH_HAS_FACE_REMAP) != 0) copied(self->face_remap, from->face_remap, 2 * self->n_faces);
    if ((from->flags & MESH_HAS_TABLE) != 0) {
        if ((self->flags & MESH_HAS_TABLE) == 0 || self->n_table != from->n_table) {
            DELETE(0x488581, self->table);
            self->n_table = from->n_table;
            self->table = NEW(0x488596, self->n_table * sizeof(dx_range));
            if (self->table == 0) { r = DX_E_OUTOFMEMORY; goto out; }
            self->flags |= MESH_HAS_TABLE;
        }
        copied(self->table, from->table, self->n_table * sizeof(dx_range));
    }
    if (self->n_vertices != 0) {
        if ((both & MESH_HAS_VERTEX_REMAP) != 0) copied(self->vertex_remap, from->vertex_remap, 2 * self->n_vertices);
        if ((self->flags & MESH_SHARES_VERTICES) == 0) {
            r = THIS(0x488604, 0x483c6fu, P(from), P(&from_vertices), READ_ONLY);        /* dx_mesh_lock_vertices */
            if (FAILED(r)) goto out;
            r = THIS(0x488618, 0x483c6fu, P(self), P(&to_vertices), 0);
            if (FAILED(r)) goto out;
            copied(to_vertices, from_vertices, self->stride * self->n_vertices);
        }
    }
out:
    if (to_vertices != 0) COM(0x48864d, self->vb, BUF8_UNLOCK);
    if (from_vertices != 0) COM(0x48865e, from->vb, BUF8_UNLOCK);
    if (from_indices != 0) COM(0x48866f, from->ib, BUF8_UNLOCK);
    if (to_indices != 0) COM(0x48867d, self->ib, BUF8_UNLOCK);
    if (FAILED(r)) {
        self->flags &= ~(uint32_t)MESH_HAS_TABLE;
        self->n_vertices = self->n_faces = 0;
    }
    return r;
}
/* FUN_0048ac87: a new mesh gets this one's size and all but the vertices. It takes over the flags too, so it has a vertex remap when this one
 * does: resized, but its entries are never copied */
uint32_t dx_mesh16_clone_faces(const dx_mesh *self, dx_mesh *to)
{
    uint32_t to_indices = 0, from_indices = 0, r;            /* locked, while not 0 */
    to->flags = (to->flags & MESH_SHARES_VERTICES) | (self->flags & ~(uint32_t)MESH_SHARES_VERTICES);
    r = THIS(0x48acb4, 0x487aa7u, P(to), self->n_faces, self->n_vertices);               /* dx_mesh16_resize */
    if (FAILED(r)) goto out;
    r = THIS(0x48accb, 0x483c50u, P(to), P(&to_indices), 0);                             /* dx_mesh_lock_indices */
    if (FAILED(r)) goto out;
    r = THIS(0x48ace3, 0x483c50u, P(self), P(&from_indices), READ_ONLY);
    if (FAILED(r)) goto out;
    if ((self->flags & MESH_HAS_ATTRIBUTES) != 0) copied(to->attributes, self->attributes, 4 * self->n_faces);
    if ((self->flags & MESH_HAS_FACE_REMAP) != 0) copied(to->face_remap, self->face_remap, 2 * self->n_faces);
    if (self->table != 0) {
        to->table = NEW(0x48ad48, self->n_table * sizeof(dx_range));
        if (to->table == 0) { r = DX_E_OUTOFMEMORY; goto out; }
        copied(to->table, self->table, self->n_table * sizeof(dx_range));
        to->n_table = self->n_table;
    }
    copied(to_indices, from_indices, 6 * self->n_faces);     /* retail looks at each for 0xffff, and writes 0xffff then */
    if ((self->flags & MESH_HAS_ADJACENCY) != 0) copied(to->adjacency, self->adjacency, 6 * self->n_faces);
out:
    if (from_indices != 0) COM(0x48ae28, self->ib, BUF8_UNLOCK);
    if (to_indices != 0) COM(0x48ae37, to->ib, BUF8_UNLOCK);
    return r;
}
/* FUN_0048bb54: the vertices into another buffer, in another format when it is one */
uint32_t dx_mesh_clone_vertices(const dx_mesh *self, uint32_t fvf, uint32_t vb)
{
    uint32_t to = 0, from = 0, r;                            /* locked, while not 0 */
    r = COM(0x48bb7a, vb, BUF8_LOCK, 0, 0, P(&to), NO_SYSLOCK);
    if (FAILED(r)) goto out;
    r = THIS(0x48bb8c, 0x483c6fu, P(self), P(&from), READ_ONLY);                         /* dx_mesh_lock_vertices */
    if (FAILED(r)) goto out;
    if (fvf == self->fvf) copied(to, from, self->n_vertices * self->stride);
    else {
        dx_converter c;
        dx_converter_init(&c, self->fvf, fvf);
        for (uint32_t i = 0; i < self->n_vertices; i++) dx_convert(&c, AT(from + i * c.from.stride), AT(to + i * c.to.stride));
    }
out:
    if (to != 0) COM(0x48bc0e, vb, BUF8_UNLOCK);
    if (from != 0) COM(0x48bc1d, self->vb, BUF8_UNLOCK);
    return r;
}
static int bad_format(uint32_t fvf) { return fvf == 0 || (fvf & 1) != 0 || (fvf & FVF_POSITION) == 4; }          /* 4: transformed vertices */
/* FUN_0048aabe: buffers that may only be written cannot be cloned, and shared vertices only in the same format on the same device.
 * MESH_SHARES_VERTICES goes into this mesh's flags too: from then on it does not grow its vertices either */
uint32_t dx_mesh16_clone_fvf(dx_mesh *self, uint32_t options, uint32_t fvf, uint32_t device, uint32_t *out)
{
    const uint32_t share = options & MESH_VB_SHARE;
    uint32_t mesh = 0, r;
    if (bad_format(fvf) || (options & 0xfffe2000) != 0) return DX_E_INVALIDCALL;
    if (share != 0 && (fvf != self->fvf || device != self->device)) return DX_E_INVALIDCALL;
    if ((self->options & (MESH_IB_WRITEONLY | MESH_VB_WRITEONLY)) != 0) return DX_E_INVALIDCALL;
    if ((options & MESH_32BIT) != 0) {
        mesh = NEW(0x48ab45, sizeof(dx_mesh));
        if (mesh != 0) mesh = gct3(0x48ab5d, 0x489f26u, mesh, device, fvf, options);     /* the 32-bit constructor */
        if (mesh == 0) return DX_E_OUTOFMEMORY;
        r = gct1(0x48ab80, 0x48ae44u, P(self), mesh);        /* … and its dx_mesh16_clone_faces */
        if (FAILED(r)) { COM(0x48ac71, mesh, COM_RELEASE); return r; }
        if (share != 0) {
            self->flags |= MESH_SHARES_VERTICES;
            MESH(mesh)->vb = self->vb;
            COM(0x48aba5, self->vb, COM_ADDREF);
        }
    } else {
        if (self->n_faces > ONLY_16BIT || self->n_vertices > ONLY_16BIT) return DX_E_INVALIDCALL;
        mesh = NEW(0x48abc7, sizeof(dx_mesh));
        if (mesh != 0) mesh = gct3(0x48abe2, 0x48a95eu, mesh, device, fvf, options);     /* dx_mesh16_ctor */
        if (mesh == 0) return DX_E_OUTOFMEMORY;
        r = gct1(0x48ac02, 0x48ac87u, P(self), mesh);        /* dx_mesh16_clone_faces */
        if (FAILED(r)) { COM(0x48ac64, mesh, COM_RELEASE); return r; }
        if (share != 0) {
            self->flags |= MESH_SHARES_VERTICES;
            MESH(mesh)->vb = self->vb;
            COM(0x48ac23, self->vb, COM_ADDREF);
        }
    }
    if (share == 0) {
        r = THIS(0x48ac39, 0x48bb54u, P(self), fvf, MESH(mesh)->vb);                     /* dx_mesh_clone_vertices */
        if (FAILED(r)) { COM(0x48ac57, mesh, COM_RELEASE); return r; }
    }
    *out = mesh;
    return r;
}
/* FUN_0048c4dd: when the buffers cannot be made the mesh is lost, never freed. So is one of 65535 faces or vertices: let through here, refused there */
uint32_t dx_create_mesh_fvf(uint32_t faces, uint32_t vertices, uint32_t options, uint32_t fvf, uint32_t device, uint32_t *out)
{
    if ((options & 0xfffe3000) != 0 || device == 0 || out == 0 || bad_format(fvf) || faces == 0 || vertices == 0) return DX_E_INVALIDCALL;
    *out = 0;
    uint32_t mesh = 0, r;
    if ((options & MESH_32BIT) != 0) {
        mesh = NEW(0x48c546, sizeof(dx_mesh));
        if (mesh != 0) mesh = gct3(0x48c559, 0x489f26u, mesh, device, fvf, options);
        if (mesh == 0) return DX_E_OUTOFMEMORY;
        r = THIS(0x48c56a, 0x486e9fu, mesh, faces, vertices);
    } else {
        if (faces > ONLY_16BIT || vertices > ONLY_16BIT) return DX_E_INVALIDCALL;
        mesh = NEW(0x48c581, sizeof(dx_mesh));
        if (mesh != 0) mesh = gct3(0x48c594, 0x48a95eu, mesh, device, fvf, options);     /* dx_mesh16_ctor */
        if (mesh == 0) return DX_E_OUTOFMEMORY;
        r = THIS(0x48c5ac, 0x487aa7u, mesh, faces, vertices);                            /* dx_mesh16_resize */
    }
    if (!FAILED(r)) *out = mesh;
    return r;
}
