/* d3dx_xread.c — src/d3dx_xread.h
 *
 * A Mesh object of an X file is a list of positions and a list of faces (polygons), followed by children in any order: texture coordinates and
 * colours by vertex, normals by face corner, materials, skin weights and so on. The reader makes one vertex a position and one face a triangle
 * of each polygon's fan, lets every child fill its part, then hands the lists to dx_xmesh_build, which splits the vertices whose corners differ.
 *
 * What is odd about it:
 * - only a child that answers for IDirectXFileData is read: a reference to an object ({name}) directly under the mesh is passed over. Within a
 *   material list references are followed, and so are those to a material's texture name;
 * - hardly a count is checked against the size of the object's data, only the two of the mesh itself, and it must be exact;
 * - a second list of the same kind reads over the first; what the first had allocated for corners, adjacency apart, is not given back;
 * - when the caller asks for a progressive mesh's info, normals are by vertex (their faces are only counted), so no vertex is split for them;
 * - running out of memory for the bones or a bone's weights ends the read with the code of the last GetData, which is success, and no mesh;
 * - the bones are handed out as soon as they are made: should the read fail later, the caller holds a pointer to memory given back. */
#include "d3dx_xread.h"
#include "d3dx_core.h"
#include "gate.h"
#include "x87.h"

#define P(x) ((uint32_t)(uintptr_t)(x))
#define AT(a) ((uint8_t *)(uintptr_t)(a))
#define B(a) (*(uint8_t *)(uintptr_t)(a))
#define H(a) (*(uint16_t *)(uintptr_t)(a))
#define W(a) (*(uint32_t *)(uintptr_t)(a))
#define FLOAT(a) (*(const float *)(uintptr_t)(a))
#define NEW(site, n) gc1(site, 0x4c2132u, n)                 /* operator new, delete */
#define DELETE(site, p) gc1(site, 0x4c20ecu, p)
#define ARGS(...) sizeof((uint32_t[]){ __VA_ARGS__ }) / 4, (uint32_t[]){ __VA_ARGS__ }
#define CALL(site, callee, ...) gcn(site, callee, ARGS(__VA_ARGS__))
#define COM(site, o, slot, ...) gcn(site, W(W(o) + (slot)), ARGS(o, ##__VA_ARGS__))      /* a method of a COM object */
#define RELEASE(site, cell) do { if ((cell) != 0) { COM(site, cell, COM_RELEASE); (cell) = 0; } } while (0)
#define SLOT(self, off) W(W(self) + (off))
#define FAILED(r) ((int32_t)(r) < 0)
#define NONE 0xffffffffu
#define NO_DATA 0x88760b5au                                  /* D3DXERR_LOADEDMESHASNODATA */
#define VERTEX(array, i) ((array) + (i) * (uint32_t)sizeof(dx_xvertex))
#define FACE(array, i) ((array) + (i) * (uint32_t)sizeof(dx_xface))
#define CORNER(array, i) ((array) + (i) * (uint32_t)sizeof(dx_xcorner))
#define ONE 0x3f800000u                                      /* 1.0f */

/* the ids of the templates, in .rdata */
#define IID_FILE_DATA 0x4d5cd4u
#define IID_FILE_REFERENCE 0x4d5cc4u
#define TID_MATERIAL_LIST 0x4d6558u
#define TID_TEXTURE_COORDS 0x4d6568u
#define TID_NORMALS 0x4d6578u
#define TID_TEXTURE_FILENAME 0x4d6588u
#define TID_VERTEX_COLOURS 0x4d6598u
#define TID_SKIN_HEADER 0x4d65a8u
#define TID_DUPLICATION_INDICES 0x4d65b8u
#define TID_FACE_ADJACENCY 0x4d65c8u
#define TID_SKIN_WEIGHTS 0x4d65d8u
#define TID_PM_INFO 0x4d65e8u
#define TID_FVF_DATA 0x4d6618u
#define REFERENCE_RESOLVE 0x14u                              /* IDirectXFileDataReference */
#define TEXT_C 0x4d663cu                                     /* "C" */
#define LC_NUMERIC_ 4u

/* `rep movsd` of n / 4 dwords, `rep movsb` of the rest */
static void copied(uint32_t to, uint32_t from, uint32_t n)
{
    uint32_t dwords = n >> 2, rest = n & 3;
    __asm__ volatile("rep movsl" : "+D"(to), "+S"(from), "+c"(dwords) : : "memory");
    __asm__ volatile("rep movsb" : "+D"(to), "+S"(from), "+c"(rest) : : "memory");
}
/* … and `rep stos` likewise */
static void cleared(uint32_t to, uint32_t n)
{
    uint32_t dwords = n >> 2, rest = n & 3;
    __asm__ volatile("rep stosl" : "+D"(to), "+c"(dwords) : "a"(0) : "memory");
    __asm__ volatile("rep stosb" : "+D"(to), "+c"(rest) : "a"(0) : "memory");
}
static void words(uint32_t to, uint32_t from, uint32_t n) { for (uint32_t k = 0; k < n; k++) W(to + 4 * k) = W(from + 4 * k); }
static uint32_t length_of(uint32_t text)
{
    uint32_t n = 0;
    while (B(text + n) != 0) n++;
    return n;
}
static int same_id(uint32_t a, uint32_t b) { return W(a) == W(b) && W(a + 4) == W(b + 4) && W(a + 8) == W(b + 8) && W(a + 12) == W(b + 12); }

/* ---- the arrays ---- */
/* FUN_00495090: position, normal and texture coordinates 0, colour (1, 1, 1, 0), every vertex its own ring. The bytes at 0x39 and 0x3e stay */
uint32_t dx_xvertices_new(uint32_t *out, uint32_t n)
{
    const uint32_t made = NEW(0x4950ab, n * (uint32_t)sizeof(dx_xvertex));
    if (made != 0) gc4(0x4950c8, 0x483be3u, made, sizeof(dx_xvertex), n, 0x483c8eu);        /* dx_construct */
    *out = made;
    if (made == 0) return DX_E_OUTOFMEMORY;
    for (uint32_t i = 0; i < n; i++) {
        const uint32_t at = VERTEX(*out, i);
        for (uint32_t k = 0; k < 3; k++) W(at + 4 * k) = 0;                 /* position */
        for (uint32_t k = 0; k < 3; k++) W(at + 0x24 + 4 * k) = 0;          /* normal */
        for (uint32_t k = 0; k < 3; k++) W(at + 0xc + 4 * k) = ONE;
        W(at + 0x18) = 0;
        W(at + 0x1c) = 0;
        W(at + 0x20) = 0;
        W(at + 0x30) = i;                                    /* first, next */
        W(at + 0x34) = i;
        B(at + 0x38) = 0;                                    /* set */
        W(at + 0x40) = i;                                    /* row */
        H(at + 0x3a) = 0;
        H(at + 0x3c) = 0;
    }
    return 0;
}
/* FUN_0049507e: no points, no flags; the flags' upper half stays */
dx_xface *dx_xface_ctor(dx_xface *self)
{
    self->flags &= 0xf0;
    self->points[0] = self->points[1] = self->points[2] = NONE;
    return self;
}
/* FUN_004951a6: and the constructor's work once more */
uint32_t dx_xfaces_new(uint32_t *out, uint32_t n)
{
    const uint32_t made = NEW(0x4951be, n * (uint32_t)sizeof(dx_xface));
    if (made != 0) gc4(0x4951d9, 0x483be3u, made, sizeof(dx_xface), n, 0x49507eu);
    *out = made;
    if (made == 0) return DX_E_OUTOFMEMORY;
    for (uint32_t i = 0; i < n; i++) {
        const uint32_t at = FACE(*out, i);
        B(at + 0xc) &= 0xf0;
        W(at) = NONE;
        W(at + 4) = NONE;
        W(at + 8) = NONE;
    }
    return 0;
}
/* FUN_004957c8 */
uint32_t dx_xcorners_new(uint32_t *out, uint32_t n)
{
    const uint32_t made = NEW(0x4957e4, n * (uint32_t)sizeof(dx_xcorner));
    if (made != 0) gc4(0x495800, 0x483be3u, made, sizeof(dx_xcorner), n, 0x483c8eu);
    *out = made;
    if (made == 0) return DX_E_OUTOFMEMORY;
    for (uint32_t i = 0; i < n; i++) {
        const uint32_t at = CORNER(*out, i);
        W(at) = NONE;                                        /* point, face */
        W(at + 4) = NONE;
        for (uint32_t k = 0; k < 3; k++) W(at + 0x14 + 4 * k) = 0;
        W(at + 0xc) = 0;
        W(at + 0x10) = 0;
        B(at + 8) &= 0xfe;
        B(at + 8) &= 0xfd;
    }
    return 0;
}

/* ---- the buffer aligned to 16 ---- */
/* FUN_00494c7b */
uint32_t dx_aligned_create(uint32_t size, uint32_t *out)
{
    const uint32_t made = NEW(0x494c7f, sizeof(dx_buffer));
    if (made == 0) return DX_E_OUTOFMEMORY;
    dx_buffer_ctor((dx_buffer *)(void *)AT(made));
    W(made) = VT_BUFFER_ALIGNED;
    const uint32_t r = gct1(0x494caf, SLOT(made, XBUFFER_INIT), made, size);
    if (!FAILED(r)) *out = made;
    else gct1(0x494cca, SLOT(made, XBUFFER_DTOR), made, 1);
    return r;
}
/* FUN_00494a16: 16 more than asked, the data moved up by 1 .. 16 and the byte before it told how far. The size says what was allocated */
uint32_t dx_aligned_init(dx_buffer *self, uint32_t size)
{
    self->size = size;
    const uint32_t r = gct1(0x494a24, 0x494978u, P(self), size + 16);                       /* dx_buffer_init */
    if (FAILED(r)) return r;
    const uint8_t by = (uint8_t)(16 - (self->data & 15));
    self->data += by;
    B(self->data - 1) = by;
    return r;
}
/* FUN_004949df: the data moved back, then as a plain buffer (which gets its vtable back) */
void dx_aligned_dtor(dx_buffer *self)
{
    const uint32_t data = self->data;
    self->vtable = VT_BUFFER_ALIGNED;
    if (data != 0) self->data = data - B(data - 1);
    gct0(0x4949f5, 0x494963u, P(self));                      /* dx_buffer_dtor */
}
/* FUN_004949fa */
dx_buffer *dx_aligned_delete(dx_buffer *self, uint32_t flags)
{
    gct0(0x4949fd, 0x4949dfu, P(self));
    if ((flags & 1) != 0) DELETE(0x494a0a, P(self));
    return self;
}

/* ---- the bone names: pointers from the start of the block, texts from its end ---- */
/* FUN_00494bf3 */
dx_name_buffer *dx_names_ctor(dx_name_buffer *self)
{
    dx_buffer_ctor(&self->b);
    self->next_pointer = 0;
    self->lowest_text = 0;
    self->b.vtable = VT_BUFFER_NAMES;
    return self;
}
/* FUN_00494c25 */
void dx_names_dtor(dx_name_buffer *self) { gct0(0x494c25, 0x494963u, P(self)); }
/* FUN_00494c09 */
dx_name_buffer *dx_names_delete(dx_name_buffer *self, uint32_t flags)
{
    gct0(0x494c0c, 0x494c25u, P(self));
    if ((flags & 1) != 0) DELETE(0x494c19, P(self));
    return self;
}
/* FUN_00494a47 */
uint32_t dx_names_init(dx_name_buffer *self, uint32_t size)
{
    const uint32_t r = gct1(0x494a4e, 0x494978u, P(self), size);
    if (FAILED(r)) return r;
    self->next_pointer = self->b.data;
    self->lowest_text = self->b.size + self->b.data;
    return 0;
}
/* FUN_00494c2a */
uint32_t dx_names_create(uint32_t size, uint32_t *out)
{
    const uint32_t made = NEW(0x494c2e, sizeof(dx_name_buffer));
    if (made == 0) return DX_E_OUTOFMEMORY;
    dx_names_ctor((dx_name_buffer *)(void *)AT(made));
    const uint32_t r = gct1(0x494c58, SLOT(made, XBUFFER_INIT), made, size);
    if (!FAILED(r)) *out = made;
    else gct1(0x494c73, SLOT(made, XBUFFER_DTOR), made, 1);
    return r;
}
/* FUN_00494a6b: one more text and the pointer to it. A full block is exchanged for one 1.2 times as long (the product rounded down), or as long
 * as size + length if that is more. Neither need be enough: a block of a few bytes is then written in front of and behind */
uint32_t dx_names_add(dx_name_buffer *self, uint32_t text)
{
    const uint32_t length = length_of(text);
    if (self->next_pointer + 4 > self->lowest_text - length - 1) {
        const uint32_t size = self->b.size;
        uint32_t wanted = (uint32_t)(int64_t)((long double)size * 1.2f);
        if (size + length > wanted) wanted = size + length;
        const uint32_t larger = NEW(0x494ad3, ((wanted + 3) >> 2) << 2);
        if (larger == 0) return DX_E_OUTOFMEMORY;
        const uint32_t used = self->b.data - self->lowest_text + self->b.size;
        const uint32_t texts = larger - used + wanted;
        copied(texts, self->lowest_text, used);
        const uint32_t moved = texts - self->lowest_text;
        uint32_t to = larger;
        for (uint32_t from = self->b.data; from < self->next_pointer; from += 4, to += 4) W(to) = W(from) + moved;
        DELETE(0x494b2d, self->b.data);
        self->b.data = larger;
        self->b.size = wanted;
        self->next_pointer = to;
        self->lowest_text = texts;
    }
    self->lowest_text += ~length;                            /* - (length + 1) */
    for (uint32_t to = self->lowest_text, from = text;; to++, from++) {
        const uint8_t c = B(from);
        B(to) = c;
        if (c == 0) break;
    }
    W(self->next_pointer) = self->lowest_text;
    self->next_pointer += 4;
    return 0;
}

/* ---- the reader ---- */
/* retail's locals that live from one child to the next; those whose address a callee gets are cells here too */
typedef struct xread {
    uint32_t pminfo_out, pminfo_size_out, bones_out, n_bones_out;
    uint32_t result;
    uint32_t size, mesh_data;                                /* GetData of the mesh, then of each child (size) */
    uint32_t n_vertices, n_faces, n_triangles, face_list;    /* face_list: the mesh's faces in mesh_data */
    uint32_t faces, vertices, corners, n_corners;
    uint32_t object, child, data, type;                      /* the mesh's child, its IDirectXFileData, what GetData and GetType say */
    uint32_t reference, material_object, material, material_data, texture_object, texture, file_name;
    uint32_t materials, n_materials;
    uint32_t has_normals, has_colours, has_uv, has_duplicates;
    uint32_t adjacency, fvfdata;
    uint32_t names, matrices, matrix_data, bones, bone;      /* bone: how many SkinWeights so far */
    uint32_t mesh;
} xread;

/* the templates: each answers 1 to go on with the next child, 0 to end the read with x->result */
static int fail(xread *x, uint32_t result)
{
    x->result = result;
    return 0;
}
static int texture_coords(xread *x)
{
    x->has_uv = 1;
    if (W(x->data) != x->n_vertices) return fail(x, DX_E_FAIL);
    x->data += 4;
    for (uint32_t i = 0; i < x->n_vertices; i++, x->data += 8) {
        W(VERTEX(x->vertices, i) + 0x1c) = W(x->data);
        W(VERTEX(x->vertices, i) + 0x20) = W(x->data + 4);
    }
    return 1;
}
/* a channel of a vertex colour: 1 and above is 255, 0 and below 0, else rounded to the nearest. A NaN is neither and comes out 0 */
static uint32_t byte_of(float c)
{
    if (c >= 1.0f) return 255;
    if (c <= 0.0f) return 0;
    return (uint32_t)(int64_t)((long double)c * 255.0f + 0.5f);
}
static float share_of(uint32_t byte) { return (float)((long double)(int32_t)byte * 0.0039215688593685626983642578125f); }
/* by vertex index, in any order. The colour goes through eight bits a channel */
static int vertex_colours(xread *x)
{
    const uint32_t n = W(x->data);
    x->data += 4;
    x->has_colours = 1;
    for (uint32_t done = 0; done < n;) {
        const uint32_t vertex = W(x->data);
        const float red = x87_moved(FLOAT(x->data + 4));
        const uint32_t green = W(x->data + 8), blue = W(x->data + 12), alpha = W(x->data + 16);
        x->data += 20;
        if (vertex >= x->n_vertices) return fail(x, DX_E_FAIL);
        const uint32_t r = byte_of(red);
        const uint32_t g = byte_of(FLOAT(P(&green)));
        const uint32_t b = byte_of(FLOAT(P(&blue)));
        const uint32_t a = byte_of(FLOAT(P(&alpha)));
        const uint32_t colour = ((a << 8 | r) << 8 | g) << 8 | b;
        float channels[4];
        channels[0] = share_of(colour >> 16 & 0xff);
        channels[1] = share_of(colour >> 8 & 0xff);
        channels[2] = share_of(colour & 0xff);
        channels[3] = share_of(colour >> 24);
        done++;
        words(VERTEX(x->vertices, vertex) + 0xc, P(channels), 4);
    }
    return 1;
}
/* normals by vertex, for a progressive mesh: as many as there are vertices, and as many faces of them as the mesh has */
static int normals_by_vertex(xread *x)
{
    const uint32_t n = W(x->data);
    x->has_normals = 1;
    if (W(x->data + 4 + 12 * n) != x->n_faces || n != x->n_vertices) return fail(x, DX_E_FAIL);
    for (uint32_t i = 0, from = x->data + 4; i < x->n_vertices; i++, from += 12) words(VERTEX(x->vertices, i) + 0x24, from, 3);
    return 1;
}
/* normals, then faces that name them corner by corner: a corner record each, for dx_xmesh_build to give them to the vertices */
static int normals_by_corner(xread *x)
{
    x->n_corners = 3 * x->n_triangles;
    x->result = CALL(0x491deb, 0x4957c8u, P(&x->corners), x->n_corners);
    if (FAILED(x->result)) return 0;
    const uint32_t n = W(x->data);
    uint32_t list = x->data + 12 * n;                        /* their faces: a count, then polygons */
    x->has_normals = 1;
    if (W(list + 4) != x->n_faces) return fail(x, DX_E_FAIL);
    const uint32_t normals = x->data + 4;
    uint32_t mesh_face = x->face_list, triangle = 0, corner = 0;
    list += 8;
    for (uint32_t f = 0; f < x->n_faces; f++) {
        const uint32_t count = W(list);
        if (count < 3 || count != W(mesh_face)) return fail(x, DX_E_FAIL);
        uint32_t of[3];
        of[0] = W(list + 4);
        for (uint32_t j = 0; j < count - 2; j++, triangle++) {
            of[1] = W(list + 8 + 4 * j);
            of[2] = W(list + 12 + 4 * j);
            for (uint32_t k = 0; k < 3; k++) {
                if (of[k] >= n) return fail(x, DX_E_FAIL);
                const uint32_t at = CORNER(x->corners, corner);
                W(at + 4) = triangle;
                W(at) = W(FACE(x->faces, triangle) + 4 * k);
                B(at + 8) |= XCORNER_HAS_NORMAL;
                corner++;
                words(at + 0x14, normals + 12 * of[k], 3);
            }
        }
        mesh_face += 4 * count + 4;
        list += 4 * count + 4;
    }
    return 1;
}
/* which vertex of the file each vertex is a copy of: the copies go into its ring. A vertex copied from a copy is refused */
static int duplication_indices(xread *x)
{
    const uint32_t n = W(x->data);
    x->data += 4;
    x->has_duplicates = 1;
    if (n != x->n_vertices || W(x->data) > n) return fail(x, DX_E_INVALIDCALL);
    x->data += 4;
    for (uint32_t i = 0; i < x->n_vertices; i++) {
        const uint32_t at = VERTEX(x->vertices, i);
        W(at + 0x30) = W(x->data);
        x->data += 4;
        const uint32_t first = W(at + 0x30);
        if (first >= x->n_vertices) return fail(x, DX_E_FAIL);
        if (first != i) {
            W(at + 0x34) = W(VERTEX(x->vertices, first) + 0x34);
            W(VERTEX(x->vertices, W(at + 0x30)) + 0x34) = i;
        }
    }
    for (uint32_t i = 0; i < x->n_vertices; i++) {
        const uint32_t first = W(VERTEX(x->vertices, i) + 0x30);
        if (W(VERTEX(x->vertices, first) + 0x30) != first) return fail(x, DX_E_INVALIDCALL);
    }
    return 1;
}
static int face_adjacency(xread *x)
{
    const uint32_t n = W(x->data);
    x->data += 4;
    if (n != 3 * x->n_triangles) return fail(x, DX_E_INVALIDCALL);
    DELETE(0x492045, x->adjacency);
    x->adjacency = NEW(0x49204e, 4 * n);
    if (x->adjacency == 0) return fail(x, DX_E_OUTOFMEMORY);
    copied(x->adjacency, x->data, 4 * n);
    return 1;
}
/* IDirectXFileData of an enumerated object, which is one or a reference to one */
typedef struct data_sites { uint32_t query, query_reference, resolve, release; } data_sites;
static int data_of(xread *x, uint32_t object, uint32_t *data, data_sites at)
{
    if (!FAILED(COM(at.query, object, COM_QUERY, IID_FILE_DATA, P(data)))) return 1;
    x->result = COM(at.query_reference, object, COM_QUERY, IID_FILE_REFERENCE, P(&x->reference));
    if (FAILED(x->result)) return 0;
    x->result = COM(at.resolve, x->reference, REFERENCE_RESOLVE, P(data));
    if (FAILED(x->result)) return 0;
    RELEASE(at.release, x->reference);
    return 1;
}
/* a material's children: the name of its texture (the last one stands) */
static int material_texture(xread *x, uint32_t material)
{
    while (!FAILED(COM(0x4923ab, x->material, XDATA_NEXT_OBJECT, P(&x->texture_object)))) {
        if (!data_of(x, x->texture_object, &x->texture, (data_sites){ 0x4922a7, 0x4922bc, 0x4922d3, 0x4922eb })) return 0;
        x->result = COM(0x4922fc, x->texture, XDATA_TYPE, P(&x->type));
        if (FAILED(x->result)) return 0;
        if (same_id(x->type, TID_TEXTURE_FILENAME)) {
            x->result = COM(0x49232e, x->texture, XDATA_DATA, 0, P(&x->size), P(&x->file_name));
            if (FAILED(x->result)) return 0;
            const uint32_t n = length_of(W(x->file_name)) + 1;
            const uint32_t text = NEW(0x492354, n);
            W(material + 0x44) = text;
            if (text == 0) return fail(x, DX_E_OUTOFMEMORY);
            copied(text, W(x->file_name), n);
        }
        RELEASE(0x492389, x->texture_object);
        RELEASE(0x49239a, x->texture);
    }
    return 1;
}
/* colour and power, specular and emissive colour; ambient is black, the three other alphas are 1 */
static void material_values(uint32_t material, uint32_t from)
{
    W(material) = W(from);
    W(material + 4) = W(from + 4);
    W(material + 8) = W(from + 8);
    W(material + 12) = W(from + 12);
    W(material + 0x40) = W(from + 16);
    W(material + 0x20) = W(from + 20);
    W(material + 0x24) = W(from + 24);
    W(material + 0x28) = W(from + 28);
    W(material + 0x2c) = ONE;
    W(material + 0x30) = W(from + 32);
    W(material + 0x34) = W(from + 36);
    W(material + 0x38) = W(from + 40);
    W(material + 0x3c) = ONE;
    W(material + 0x44) = 0;
    W(material + 0x10) = 0;
    W(material + 0x14) = 0;
    W(material + 0x18) = 0;
    W(material + 0x1c) = ONE;
}
/* the faces' materials by polygon (those the list does not reach have the first), then as many Material objects as the list says */
static int material_list(xread *x)
{
    const uint32_t n = W(x->data);
    x->n_materials = n;
    if (n == 0) return 1;
    const uint32_t listed = W(x->data + 4);
    const uint32_t bytes = n * (uint32_t)sizeof(dx_xmaterial);
    x->materials = NEW(0x49209e, bytes);
    if (x->materials == 0) return fail(x, DX_E_OUTOFMEMORY);
    cleared(x->materials, bytes);
    uint32_t mesh_face = x->face_list, at = x->data + 8, triangle = 0;
    for (uint32_t f = 0; f < listed; f++, at += 4) {
        const uint32_t count = W(mesh_face);
        if (count - 2 != 0) {
            uint32_t j = 0;
            do {
                W(FACE(x->faces, triangle) + 0x20) = W(at);
                if (W(at) >= x->n_materials) return fail(x, DX_E_FAIL);
                triangle++;
            } while (++j < count - 2);
        }
        mesh_face += 4 * count + 4;
    }
    for (; triangle < x->n_triangles; triangle++) W(FACE(x->faces, triangle) + 0x20) = 0;

    uint32_t got = 0;
    if (!FAILED(COM(0x49216a, x->child, XDATA_NEXT_OBJECT, P(&x->material_object)))) {
        uint32_t material = x->materials;                    /* no look at how many there were to be */
        do {
            if (!data_of(x, x->material_object, &x->material, (data_sites){ 0x49218d, 0x4921a2, 0x4921b9, 0x4921d1 })) return 0;
            x->result = COM(0x4921e8, x->material, XDATA_DATA, 0, P(&x->size), P(&x->material_data));
            if (FAILED(x->result)) return 0;
            material_values(material, x->material_data);
            if (!material_texture(x, material)) return 0;
            RELEASE(0x4923c0, x->material_object);
            RELEASE(0x4923d1, x->material);
            got++;
            material += (uint32_t)sizeof(dx_xmaterial);
        } while (!FAILED(COM(0x4923e8, x->child, XDATA_NEXT_OBJECT, P(&x->material_object))));
    }
    if (got != x->n_materials) return fail(x, DX_E_FAIL);
    for (uint32_t i = 0; i < x->n_triangles; i++) {
        const uint32_t face = FACE(x->faces, i);
        W(face + 0x24) = W(face + 0x20);
        B(face + 0xc) |= XFACE_HAS_MATERIAL;
    }
    return 1;
}
/* the progressive mesh's info: kept as it is */
static int pm_info(xread *x)
{
    W(x->pminfo_size_out) = x->size;
    const uint32_t kept = NEW(0x492449, x->size);
    W(x->pminfo_out) = kept;
    if (kept == 0) return fail(x, DX_E_OUTOFMEMORY);
    copied(kept, x->data, x->size);
    return 1;
}
/* XSkinMeshHeader, three words, of which the third counts the bones: the bones, the table of their names and their matrices */
static int skin_header(xread *x)
{
    const uint32_t counts = x->data + 4;
    W(x->n_bones_out) = H(counts);
    const uint32_t n = H(counts);
    const uint32_t made = NEW(0x49249c, n * (uint32_t)sizeof(dx_bone) + 4);
    uint32_t bones = 0;
    if (made != 0) {                                         /* new dx_bone[n] */
        bones = made + 4;
        W(made) = n;
        gc5(0x4924c3, 0x4c25efu, bones, sizeof(dx_bone), n, 0x4834b7u, 0x4834c4u);
    }
    x->bones = bones;
    if (bones == 0) return 0;                                /* and the result stays what GetData said */
    W(x->bones_out) = bones;
    x->result = CALL(0x4924ed, 0x494c2au, (uint32_t)H(counts) << 5, P(&x->names));
    if (FAILED(x->result)) return 0;
    x->result = CALL(0x49250a, 0x494c7bu, (uint32_t)H(counts) << 6, P(&x->matrices));
    if (FAILED(x->result)) return 0;
    x->matrix_data = COM(0x492522, x->matrices, XBUFFER_POINTER);
    return 1;
}
/* SkinWeights: the bone's name, its vertices, their weights and its offset matrix. Nothing says there is room for one more */
static int skin_weights(xread *x)
{
    gct1(0x492557, 0x494a6bu, x->names, W(x->data));         /* a name that does not fit is left out, no more */
    x->data += 4;
    const uint32_t bone = x->bones + x->bone * (uint32_t)sizeof(dx_bone);
    W(bone) = W(x->data);
    const uint32_t vertices = NEW(0x49257a, W(bone) << 2);
    W(bone + 4) = vertices;
    if (vertices == 0) return 0;                             /* success again, as above */
    copied(vertices, x->data + 4, W(bone) << 2);
    const uint32_t weights = NEW(0x4925ac, W(bone) << 2);
    W(bone + 8) = weights;
    if (weights == 0) return 0;
    copied(weights, x->data + 4 + (W(bone) << 2), W(bone) << 2);
    words(x->matrix_data + (x->bone << 6), x->data + 4 + 8 * W(bone), 16);
    x->data -= 4;
    x->bone++;
    return 1;
}
/* FVFData: a row of extra elements for every vertex */
static int fvf_data(xread *x)
{
    const uint32_t made = NEW(0x492613, sizeof(dx_xfvfdata));
    x->fvfdata = made;
    if (made == 0) return fail(x, DX_E_OUTOFMEMORY);
    W(made) = W(x->data);
    x->data += 4;
    const uint32_t bytes = W(x->data) << 2;
    x->data += 4;
    W(made + 4) = bytes / x->n_vertices;
    const uint32_t rows = NEW(0x49264b, bytes);
    W(made + 8) = rows;
    if (rows == 0) return fail(x, DX_E_OUTOFMEMORY);
    copied(rows, x->data, bytes);
    return 1;
}
/* one child that is an IDirectXFileData */
static int mesh_child(xread *x)
{
    x->result = COM(0x491ad2, x->child, XDATA_TYPE, P(&x->type));
    if (FAILED(x->result)) return 0;
    x->result = COM(0x491af0, x->child, XDATA_DATA, 0, P(&x->size), P(&x->data));
    if (FAILED(x->result)) return 0;
    const uint32_t type = x->type;
    if (same_id(type, TID_TEXTURE_COORDS)) return texture_coords(x);
    if (same_id(type, TID_VERTEX_COLOURS)) return vertex_colours(x);
    if (same_id(type, TID_NORMALS) && x->pminfo_out != 0) return normals_by_vertex(x);
    if (same_id(type, TID_NORMALS)) return normals_by_corner(x);
    if (same_id(type, TID_DUPLICATION_INDICES)) return duplication_indices(x);
    if (same_id(type, TID_FACE_ADJACENCY)) return face_adjacency(x);
    if (same_id(type, TID_MATERIAL_LIST)) return material_list(x);
    if (same_id(type, TID_PM_INFO) && x->pminfo_out != 0) return pm_info(x);
    if (same_id(type, TID_SKIN_HEADER) && x->bones_out != 0) return skin_header(x);
    if (same_id(type, TID_SKIN_WEIGHTS) && x->matrix_data != 0) return skin_weights(x);
    if (same_id(type, TID_FVF_DATA)) return fvf_data(x);
    return 1;
}

/* the positions and the faces of the Mesh itself: the vertex and triangle arrays. 0 = end the read with x->result */
static int positions_and_faces(xread *x)
{
    x->n_vertices = W(x->mesh_data);
    const uint32_t positions_end = 12 * x->n_vertices;
    x->n_faces = W(x->mesh_data + positions_end + 4);        /* read before the size is looked at */
    x->n_corners = 0;
    if (x->n_vertices == 0 || x->n_faces == 0) return fail(x, NO_DATA);
    if (x->size < 4 * (x->n_faces + 3 * x->n_vertices) + 8) return fail(x, DX_E_FAIL);
    const uint32_t end = x->mesh_data + x->size;
    uint32_t face = x->mesh_data + positions_end + 8, f = 0;
    x->n_triangles = 0;
    while (f < x->n_faces && face < end) {
        const uint32_t count = W(face);
        if (count < 3) return fail(x, DX_E_FAIL);
        f++;
        x->n_triangles += count - 2;
        face += 4 * count + 4;
    }
    if (f != x->n_faces || face != end) return fail(x, DX_E_FAIL);

    x->result = CALL(0x491965, 0x495090u, P(&x->vertices), x->n_vertices);
    if (FAILED(x->result)) return 0;
    for (uint32_t i = 0, from = x->mesh_data + 4; i < x->n_vertices; i++, from += 12) {
        const uint32_t vertex = VERTEX(x->vertices, i);
        words(vertex, from, 3);
        W(vertex + 0xc) = ONE;                               /* the colour, as the array's constructor had it */
        W(vertex + 0x10) = ONE;
        W(vertex + 0x14) = ONE;
        W(vertex + 0x18) = 0;
    }
    x->result = CALL(0x4919dc, 0x4951a6u, P(&x->faces), x->n_triangles);
    if (FAILED(x->result)) return 0;
    x->face_list = x->mesh_data + positions_end + 8;
    uint32_t list = x->face_list, triangle = 0;
    for (f = 0; f < x->n_faces; f++) {
        const uint32_t count = W(list);
        uint32_t of[3];
        of[0] = W(list + 4);
        for (uint32_t j = 0; j < count - 2; j++, triangle++) {
            of[1] = W(list + 8 + 4 * j);
            of[2] = W(list + 12 + 4 * j);
            for (uint32_t k = 0; k < 3; k++) {
                W(FACE(x->faces, triangle) + 4 * k) = of[k];             /* in before it is looked at */
                if (of[k] >= x->n_vertices) return fail(x, DX_E_FAIL);
            }
        }
        list += 4 * count + 4;
    }
    return 1;
}

/* all of it between the locale's changes. 0 = x->result says why not */
static int read_mesh(xread *x, uint32_t object, uint32_t options, uint32_t device, uint32_t adjacency_out, uint32_t materials_out,
                     uint32_t n_materials_out, uint32_t mesh_out, uint32_t names_out, uint32_t matrices_out)
{
    x->result = COM(0x4918b5, object, XDATA_DATA, 0, P(&x->size), P(&x->mesh_data));
    if (FAILED(x->result)) return 0;
    if (!positions_and_faces(x)) return 0;

    for (uint32_t r = COM(0x491aa4, object, XDATA_NEXT_OBJECT, P(&x->object)); !FAILED(r);
         r = COM(0x49269e, object, XDATA_NEXT_OBJECT, P(&x->object))) {
        if (!FAILED(COM(0x491abe, x->object, COM_QUERY, IID_FILE_DATA, P(&x->child)))) {
            if (!mesh_child(x)) return 0;
            RELEASE(0x49267b, x->child);
        }
        RELEASE(0x49268e, x->object);
    }

    /* no normals came: every face that is one gets them made up, all in smoothing group 1 */
    if (!x->has_normals)
        for (uint32_t i = 0; i < x->n_triangles; i++) {
            const uint32_t face = FACE(x->faces, i);
            if (W(face) == NONE) continue;
            B(face + 0xc) |= XFACE_NEEDS_NORMAL;
            H(face + 0x28) = 1;
        }
    uint32_t fvf = 2;                                        /* D3DFVF_XYZ */
    if (x->fvfdata != 0) {
        fvf = W(x->fvfdata);
        W(x->fvfdata + 0xc) = 0;                             /* sets before the row's */
    }
    if (x->has_normals) fvf |= FVF_NORMAL;
    if (x->has_colours) fvf |= FVF_DIFFUSE;
    if (x->has_uv) {                                         /* the file's coordinates are set 0, the row's sets move up */
        if (x->fvfdata != 0) W(x->fvfdata + 0xc) = 1;
        if ((fvf & 0xf00) == 0x800) return fail(x, DX_E_INVALIDCALL);
        fvf = (fvf & 0xffff0000u) << 2 | ((fvf & 0xffff) + 0x100);
    }
    x->result = CALL(0x4927a2, 0x495890u, P(&x->faces), x->n_triangles, P(&x->vertices), x->n_vertices, x->corners, x->n_corners, x->fvfdata,
                     x->has_duplicates, x->adjacency, options, fvf, device, P(&x->mesh), adjacency_out);
    if (FAILED(x->result)) return 0;

    if (materials_out != 0) {
        if (x->n_materials == 0) W(materials_out) = 0;
        else {
            x->result = CALL(0x4927d1, 0x494e91u, x->materials, x->n_materials, materials_out);
            if (FAILED(x->result)) return 0;
        }
    }
    if (n_materials_out != 0) W(n_materials_out) = x->n_materials;
    if (x->bones_out != 0) {
        W(x->bones_out) = x->bones;
        x->bones = 0;
    }
    if (names_out != 0) {
        W(names_out) = x->names;
        x->names = 0;
    }
    if (matrices_out != 0) {
        W(matrices_out) = x->matrices;
        x->matrices = 0;
    }
    W(mesh_out) = x->mesh;
    x->mesh = 0;
    return 1;
}

/* what is still held goes back */
static void cleanup(xread *x)
{
    if (x->bones != 0) gct1(0x492849, 0x483c05u, x->bones, 3);                  /* delete [] */
    RELEASE(0x49285a, x->names);
    RELEASE(0x49286a, x->matrices);
    DELETE(0x492876, x->adjacency);
    DELETE(0x49287e, x->faces);
    DELETE(0x492886, x->vertices);
    DELETE(0x49288e, x->corners);
    if (x->fvfdata != 0) DELETE(0x4928a3, W(x->fvfdata + 8));
    DELETE(0x4928aa, x->fvfdata);
    if (x->materials != 0)
        for (uint32_t i = 0; i < x->n_materials; i++) DELETE(0x4928c9, W(x->materials + i * (uint32_t)sizeof(dx_xmaterial) + 0x44));
    DELETE(0x4928d8, x->materials);
    RELEASE(0x4928e8, x->object);
    RELEASE(0x4928f8, x->child);
    RELEASE(0x492908, x->material_object);
    RELEASE(0x492918, x->material);
    RELEASE(0x492928, x->reference);
    RELEASE(0x492938, x->texture);
    RELEASE(0x492948, x->texture_object);
    RELEASE(0x49295b, x->mesh);
}

/* FUN_0049179c. The numbers of a file are read with the locale's numeric part set to "C" */
uint32_t dx_xread_mesh(uint32_t data, uint32_t options, uint32_t device, uint32_t adjacency_out, uint32_t materials_out,
                       uint32_t n_materials_out, uint32_t mesh_out, uint32_t pminfo_out, uint32_t pminfo_size_out, uint32_t names_out,
                       uint32_t matrices_out, uint32_t bones_out, uint32_t n_bones_out)
{
    xread x = { .pminfo_out = pminfo_out, .pminfo_size_out = pminfo_size_out, .bones_out = bones_out, .n_bones_out = n_bones_out };
    if (adjacency_out != 0) W(adjacency_out) = 0;
    if (materials_out != 0) W(materials_out) = 0;
    if (mesh_out == 0) return DX_E_INVALIDCALL;
    W(mesh_out) = 0;
    if (pminfo_out != 0) W(pminfo_out) = 0;
    if (pminfo_size_out != 0) W(pminfo_size_out) = 0;
    if (names_out != 0) W(names_out) = 0;
    if (matrices_out != 0) W(matrices_out) = 0;
    if (bones_out != 0) W(bones_out) = 0;
    if (n_bones_out != 0) W(n_bones_out) = 0;

    const uint32_t was = gc1(0x491875, 0x4c397au, gc2(0x49186f, 0x4c39a5u, LC_NUMERIC_, 0));     /* _strdup(setlocale(..)) */
    if (was == 0 || !(B(was) == 'C' && B(was + 1) == 0)) gc2(0x49189c, 0x4c39a5u, LC_NUMERIC_, TEXT_C);
    read_mesh(&x, data, options, device, adjacency_out, materials_out, n_materials_out, mesh_out, names_out, matrices_out);
    cleanup(&x);
    if (was != 0) {
        if (!(B(was) == 'C' && B(was + 1) == 0)) gc2(0x492988, 0x4c39a5u, LC_NUMERIC_, was);
        gc1(0x492995, 0x4c2140u, was);                       /* free */
    }
    return x.result;
}
