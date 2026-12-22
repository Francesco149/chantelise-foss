/* d3dx_xtop.c — src/d3dx_xtop.h
 *
 * The parser of .x files is the system's d3dxof.dll: a file object gets the templates D3DX knows, then enumerates the file's top data objects. Of
 * those only meshes, frames and frame transform matrices mean anything here. Every mesh found is read by 0x49179c, put through the matrix of the
 * frames above it and joined to the meshes found before. The template texts and the ids stay in the exe's data: only their addresses are passed. */
#include "d3dx_xtop.h"
#include "d3dx_core.h"
#include "gate.h"

#define P(x) ((uint32_t)(uintptr_t)(x))
#define AT(a) ((uint8_t *)(uintptr_t)(a))
#define W(a) (*(uint32_t *)(uintptr_t)(a))
#define H(a) (*(uint16_t *)(uintptr_t)(a))
#define ARGS(...) sizeof((uint32_t[]){ __VA_ARGS__ }) / 4, (uint32_t[]){ __VA_ARGS__ }
#define CALL(site, callee, ...) gcn(site, callee, ARGS(__VA_ARGS__))
#define COM(site, o, slot, ...) gcn(site, W(W(o) + (slot)), ARGS(o, ##__VA_ARGS__))      /* a method of a COM object */
#define FAILED(r) ((int32_t)(r) < 0)
#define NONE 0xffffffffu

#define NO_DATA 0x88760b5au                                  /* D3DXERR_LOADEDMESHASNODATA: this object holds no mesh, go on */
#define INVALID_DATA 0x88760b59u                             /* D3DXERR_INVALIDDATA */
/* d3dxof.dll */
#define S_D3DXOF 0x4d7044u
#define S_CREATE 0x4d7030u                                   /* DirectXFileCreate */
#define IMPORT_GET_MODULE 0x4d117cu
#define IMPORT_LOAD_LIBRARY 0x4d1178u
#define IMPORT_GET_PROC 0x4d1174u
#define IMPORT_LAST_ERROR 0x4d1170u
#define TEMPLATES 0x532828u                                  /* the standard ones, in binary */
#define TEMPLATES_SKIN 0x4d6ad8u                             /* XSkinMeshHeader and its like, as text */
#define TEMPLATES_FVF 0x4d6640u                              /* FVFData and its like, as text */
/* what an object is */
#define ID_MESH 0x4d6518u
#define ID_FRAME 0x4d6538u
#define ID_TRANSFORM 0x4d6548u
#define ID_FILE_DATA 0x4d5cd4u                               /* IID_IDirectXFileData */
enum { LOCK_READONLY = 0x10, LOCK_NOSYSLOCK = 0x800 };

static void copied(uint32_t to, uint32_t from, uint32_t n) { __asm__ volatile("rep movsb" : "+D"(to), "+S"(from), "+c"(n) : : "memory"); }
static void words(uint32_t to, uint32_t from, uint32_t n) { __asm__ volatile("rep movsl" : "+D"(to), "+S"(from), "+c"(n) : : "memory"); }
static int same_id(uint32_t a, uint32_t b) { return W(a) == W(b) && W(a + 4) == W(b + 4) && W(a + 8) == W(b + 8) && W(a + 12) == W(b + 12); }
static uint32_t length(uint32_t text)
{
    uint32_t n = 0;
    while (AT(text)[n] != 0) n++;
    return n;
}

/* FUN_00494e91: the structs as they are, their names behind them in the materials' order; each struct's name pointer is moved to its copy. 72 * n
 * is taken as it wraps (but n that large never gets past the walk over the names) */
uint32_t dx_materials_pack(uint32_t materials, uint32_t n, uint32_t out)
{
    uint32_t buffer = 0, names = 0;
    for (uint32_t i = 0; i < n; i++) {
        const uint32_t name = W(materials + 72 * i + 0x44);
        if (name != 0) names += length(name) + 1;
    }
    const uint32_t structs = 72 * n;
    const uint32_t result = CALL(0x494edb, 0x4834e3u, structs + names, P(&buffer));      /* D3DXCreateBuffer */
    if (!FAILED(result)) {
        const uint32_t data = COM(0x494ef1, buffer, XBUFFER_POINTER);
        copied(data, materials, structs);
        uint32_t at = structs;
        for (uint32_t i = 0; i < n; i++) {
            const uint32_t source = materials + 72 * i + 0x44;
            if (W(source) == 0) continue;
            const uint32_t to = data + at;
            W(data + 72 * i + 0x44) = to;
            const uint32_t name = W(source), bytes = length(name) + 1;
            copied(to, name, bytes);
            at += bytes;
        }
        W(out) = buffer;
        buffer = 0;
    }
    if (buffer != 0) COM(0x494f82, buffer, COM_RELEASE);
    return result;
}

/* FUN_00494f8a: with one of the two missing, the other one itself (a reference more). Else both arrays side by side in a block of their own, packed
 * into a new buffer: the names are read where they are, in the two old buffers */
uint32_t dx_materials_join(uint32_t buffer1, uint32_t n1, uint32_t buffer2, uint32_t n2, uint32_t out)
{
    uint32_t block = 0, result = 0;
    if (buffer1 == 0) {
        if (buffer2 == 0)
            W(out) = 0;
        else {
            W(out) = buffer2;
            COM(0x494fb4, buffer2, COM_ADDREF);
        }
    } else if (buffer2 == 0) {
        W(out) = buffer1;
        COM(0x494fcd, buffer1, COM_ADDREF);
    } else {
        const uint32_t data1 = COM(0x494fd4, buffer1, XBUFFER_POINTER);
        const uint32_t data2 = COM(0x494fdc, buffer2, XBUFFER_POINTER);
        const uint32_t n = n1 + n2;
        block = gc1(0x494ff2, 0x4c2132u, 72 * n);            /* operator new */
        if (block == 0)
            result = DX_E_OUTOFMEMORY;
        else {
            copied(block, data1, 72 * n1);
            copied(block + 72 * n1, data2, 72 * n2);
            result = CALL(0x495044, 0x494e91u, block, n, out);
        }
    }
    gc1(0x495053, 0x4c20ecu, block);                         /* operator delete, also of 0 */
    return result;
}

/* FUN_0049125c: both meshes are first brought to one format: the first's options (32-bit indices if either has them or a count reaches 0xffff) and
 * the two vertex formats' union, by cloning. A clone that fails returns at once: nothing is released, the first's clone stays. The second's
 * indices move up by the first's vertices, its adjacency by the first's faces, its attribute numbers by the first's material count; all ones stays
 * all ones. The result is that of the last lock */
uint32_t dx_meshes_join(uint32_t mesh1, uint32_t adjacency1, uint32_t materials1, uint32_t n1, uint32_t mesh2, uint32_t adjacency2,
                        uint32_t materials2, uint32_t n2, uint32_t device, uint32_t mesh_out, uint32_t adjacency_out, uint32_t materials_out,
                        uint32_t n_out)
{
    uint32_t mesh = 0, adjacency = 0, materials = 0, clone1 = 0, clone2 = 0;             /* what is made here */
    uint32_t attributes1 = 0, attributes2 = 0, ib1 = 0, ib2 = 0, vb1 = 0, vb2 = 0;       /* the two sources, locked */
    uint32_t attributes = 0, ib = 0, vb = 0;                                             /* the new mesh, locked */
    uint32_t result;
    if (mesh1 == 0 || mesh2 == 0 || mesh_out == 0) return INVALID_DATA;

    const uint32_t vertices1 = COM(0x4912b8, mesh1, XMESH_NUM_VERTICES);
    const uint32_t vertices2 = COM(0x4912c3, mesh2, XMESH_NUM_VERTICES);
    const uint32_t vertices = vertices1 + vertices2;
    const uint32_t faces1 = COM(0x4912d1, mesh1, XMESH_NUM_FACES);
    const uint32_t faces2 = COM(0x4912dc, mesh2, XMESH_NUM_FACES);
    const uint32_t faces = faces1 + faces2;
    uint32_t options = COM(0x4912ea, mesh1, XMESH_OPTIONS);
    if (faces >= 0xffff || vertices >= 0xffff || (COM(0x491301, mesh2, XMESH_OPTIONS) & MESH_32BIT) != 0) options |= MESH_32BIT;
    const uint32_t narrow = ~options & MESH_32BIT;

    uint32_t fvf;
    const uint32_t first = COM(0x49131a, mesh1, XMESH_FVF);
    if (first != COM(0x491322, mesh2, XMESH_FVF)) {
        const uint32_t other = COM(0x49132c, mesh2, XMESH_FVF);
        fvf = dx_fvf_union(COM(0x491333, mesh1, XMESH_FVF), other);
    } else
        fvf = COM(0x491343, mesh1, XMESH_FVF);

    if (COM(0x49134c, mesh1, XMESH_OPTIONS) != options || COM(0x491359, mesh1, XMESH_FVF) != fvf) {
        result = COM(0x49136f, mesh1, XMESH_CLONE_FVF, options, fvf, device, P(&clone1));
        if (FAILED(result)) return result;
        mesh1 = clone1;
    }
    if (COM(0x491380, mesh2, XMESH_OPTIONS) != options || COM(0x49138a, mesh2, XMESH_FVF) != fvf) {
        result = COM(0x4913a0, mesh2, XMESH_CLONE_FVF, options, fvf, device, P(&clone2));
        if (FAILED(result)) return result;
        mesh2 = clone2;
    }

    result = COM(0x4913ba, mesh1, XMESH_LOCK_ATTRIBUTES, LOCK_READONLY, P(&attributes1));
    if (FAILED(result)) goto out;
    result = COM(0x4913d4, mesh2, XMESH_LOCK_ATTRIBUTES, LOCK_READONLY, P(&attributes2));
    if (FAILED(result)) goto out;
    result = COM(0x4913eb, mesh1, XMESH_LOCK_IB, LOCK_READONLY, P(&ib1));
    if (FAILED(result)) goto out;
    result = COM(0x491405, mesh2, XMESH_LOCK_IB, LOCK_READONLY, P(&ib2));
    if (FAILED(result)) goto out;
    const uint32_t width = narrow != 0 ? 2 : 4;              /* of an index */
    result = CALL(0x491432, 0x494f8au, materials1, n1, materials2, n2, P(&materials));
    if (FAILED(result)) goto out;
    result = CALL(0x491456, 0x48c4ddu, faces, vertices, options, fvf, device, P(&mesh));     /* D3DXCreateMeshFVF */
    if (FAILED(result)) goto out;
    result = COM(0x491472, mesh, XMESH_LOCK_IB, 0, P(&ib));
    if (FAILED(result)) goto out;
    result = COM(0x49148c, mesh, XMESH_LOCK_ATTRIBUTES, 0, P(&attributes));
    if (FAILED(result)) goto out;
    result = CALL(0x4914a8, 0x4834e3u, faces * 3 * 4, P(&adjacency));                    /* D3DXCreateBuffer */
    if (FAILED(result)) goto out;
    {
        const uint32_t next = COM(0x4914be, adjacency, XBUFFER_POINTER);
        const uint32_t bytes1 = width * faces1 * 3, points1 = faces1 * 3, points = faces * 3;
        copied(ib, ib1, bytes1);
        copied(attributes, attributes1, faces1 * 4);
        for (uint32_t k = 0; k < points1; k++) W(next + 4 * k) = adjacency1 != 0 ? W(adjacency1 + 4 * k) : NONE;
        copied(ib + bytes1, ib2, width * faces2 * 3);
        words(attributes + faces1 * 4, attributes2, faces2);
        for (uint32_t k = points1, from = adjacency2; k < points; k++, from += 4) {
            uint32_t face = adjacency2 != 0 ? W(from) : NONE;
            if (face != NONE) face += faces1;
            W(next + 4 * k) = face;
        }
    }
    if (narrow != 0) {
        for (uint32_t k = faces1 * 3; k < faces * 3; k++) {
            const uint16_t v = H(ib + 2 * k);
            if (v != 0xffff) H(ib + 2 * k) = (uint16_t)(v + vertices1);
        }
    } else {
        for (uint32_t k = faces1 * 3; k < faces * 3; k++) {
            const uint32_t v = W(ib + 4 * k);
            if (v != NONE) W(ib + 4 * k) = v + vertices1;
        }
    }
    for (uint32_t i = faces1; i < faces; i++) W(attributes + 4 * i) += n1;

    result = COM(0x4915fb, mesh, XMESH_LOCK_VB, 0, P(&vb));
    if (FAILED(result)) goto out;
    result = COM(0x491612, mesh1, XMESH_LOCK_VB, LOCK_READONLY, P(&vb1));
    if (FAILED(result)) goto out;
    result = COM(0x49162c, mesh2, XMESH_LOCK_VB, LOCK_READONLY, P(&vb2));
    if (FAILED(result)) goto out;
    {
        dx_fvf layout;
        dx_fvf_init(&layout, fvf);                           /* only the stride is read */
        copied(vb, vb1, layout.stride * vertices1);
        copied(vb + layout.stride * vertices1, vb2, layout.stride * vertices2);
    }
    W(mesh_out) = mesh;
    COM(0x491698, mesh, COM_ADDREF);
    if (adjacency_out != 0) {
        W(adjacency_out) = adjacency;
        adjacency = 0;
    }
    if (materials_out != 0) {
        W(materials_out) = materials;
        materials = 0;
    }
    if (n_out != 0) W(n_out) = n1 + n2;
out:
    if (ib != 0) COM(0x4916d9, mesh, XMESH_UNLOCK_IB);
    if (attributes != 0) COM(0x4916e7, mesh, XMESH_UNLOCK_ATTRIBUTES);
    if (attributes1 != 0) COM(0x4916f2, mesh1, XMESH_UNLOCK_ATTRIBUTES);
    if (attributes2 != 0) COM(0x491700, mesh2, XMESH_UNLOCK_ATTRIBUTES);
    if (ib1 != 0) COM(0x49170b, mesh1, XMESH_UNLOCK_IB);
    if (ib2 != 0) COM(0x491716, mesh2, XMESH_UNLOCK_IB);
    if (vb != 0) COM(0x491724, mesh, XMESH_UNLOCK_VB);
    if (vb1 != 0) COM(0x49172f, mesh1, XMESH_UNLOCK_VB);
    if (vb2 != 0) COM(0x49173a, mesh2, XMESH_UNLOCK_VB);
    if (mesh != 0) COM(0x491747, mesh, COM_RELEASE);
    if (adjacency != 0) COM(0x491757, adjacency, COM_RELEASE);
    if (materials != 0) COM(0x491767, materials, COM_RELEASE);
    if (clone1 != 0) COM(0x491777, clone1, COM_RELEASE);
    if (clone2 != 0) COM(0x491787, clone2, COM_RELEASE);
    return result;
}

/* FUN_00492ace. A mesh: read, its vertices (and normals, by the same matrix, then brought to length 1) transformed, joined. A frame: its children
 * in the file's order under a copy of the matrix, which a FrameTransformMatrix child changes (matrix = child's * matrix) for the children behind it
 * only. Anything else: nothing. What comes back is the last HRESULT looked at: a frame whose last child is no data object (a reference {name}) fails
 * with that child's QueryInterface, and the whole load with it */
uint32_t dx_x_walk(uint32_t data, uint32_t matrix, uint32_t options, uint32_t device, uint32_t mesh_out, uint32_t adjacency_out,
                   uint32_t materials_out, uint32_t n_out)
{
    uint32_t child = 0, object = 0, vb = 0, locked = 0, mesh = 0, adjacency = 0, materials = 0;
    uint32_t n;                                              /* of materials; later where the joined mesh goes. Both are written before they are read */
    uint32_t id, result;

    result = COM(0x492b06, data, XDATA_TYPE, P(&id));
    if (FAILED(result)) goto out;
    if (same_id(id, ID_MESH)) {
        uint32_t joined_materials = 0, joined_adjacency, joined_n;
        result = CALL(0x492b52, 0x49179cu, data, options, device, P(&adjacency), P(&materials), P(&n), P(&mesh), 0, 0, 0, 0, 0, 0);
        if (result == NO_DATA) {
            result = 0;
            goto drop;
        }
        if (FAILED(result)) goto drop;
        dx_fvf layout;
        dx_fvf_init(&layout, COM(0x492b7a, mesh, XMESH_FVF));
        result = COM(0x492ba1, mesh, XMESH_VERTEX_BUFFER, P(&vb));
        if (FAILED(result)) goto drop;
        result = COM(0x492bc3, vb, BUF8_LOCK, 0, 0, P(&locked), LOCK_NOSYSLOCK);
        if (FAILED(result)) goto drop;
        const uint32_t count = COM(0x492bd5, mesh, XMESH_NUM_VERTICES);
        for (uint32_t i = 0, offset = 0; i < count; i++, offset += layout.stride) {
            uint32_t at = locked + offset;
            CALL(0x492bf4, 0x4800e7u, at, at, matrix);       /* D3DXVec3TransformCoord */
            if (layout.normal != 0) {
                at += layout.normal;
                CALL(0x492c08, 0x4800fau, at, at, matrix);   /* D3DXVec3TransformNormal */
                CALL(0x492c0f, 0x47fdd7u, at, at);           /* D3DXVec3Normalize */
            }
        }
        COM(0x492c29, vb, BUF8_UNLOCK);
        locked = 0;
        if (vb != 0) {
            COM(0x492c3b, vb, COM_RELEASE);
            vb = 0;
        }
        if (W(mesh_out) == 0) {                              /* the first: it is the mesh so far */
            W(mesh_out) = mesh;
            W(adjacency_out) = adjacency;
            W(materials_out) = materials;
            W(n_out) = n;
            adjacency = 0;
            materials = 0;
            goto out;
        }
        const uint32_t so_far = W(adjacency_out);
        const uint32_t next2 = COM(0x492c9a, adjacency, XBUFFER_POINTER);
        const uint32_t materials1 = W(materials_out), n1 = W(n_out);
        const uint32_t next1 = COM(0x492caf, so_far, XBUFFER_POINTER);
        result = CALL(0x492cb5, 0x49125cu, W(mesh_out), next1, materials1, n1, mesh, next2, materials, n, device, P(&n), P(&joined_adjacency),
                      P(&joined_materials), P(&joined_n));
        if (FAILED(result)) goto drop;
        if (W(mesh_out) != 0) {
            COM(0x492cd2, W(mesh_out), COM_RELEASE);
            W(mesh_out) = 0;
        }
        if (W(adjacency_out) != 0) {
            COM(0x492ce3, W(adjacency_out), COM_RELEASE);
            W(adjacency_out) = 0;
        }
        if (W(materials_out) != 0) {
            COM(0x492cf4, W(materials_out), COM_RELEASE);
            W(materials_out) = 0;
        }
        W(mesh_out) = n;
        W(adjacency_out) = joined_adjacency;
        W(materials_out) = joined_materials;
        W(n_out) = joined_n;
    } else if (same_id(id, ID_TRANSFORM)) {
        uint32_t size, values;
        result = COM(0x492d3f, data, XDATA_DATA, 0, P(&size), P(&values));
        if (FAILED(result)) goto out;
        CALL(0x492d58, 0x4806e0u, matrix, values, matrix);   /* D3DXMatrixMultiply; the size is not looked at */
        goto out;
    } else if (same_id(id, ID_FRAME)) {
        uint32_t under[16] __attribute__((aligned(16)));
        words(P(under), matrix, 16);
        if (FAILED(COM(0x492d92, data, XDATA_NEXT_OBJECT, P(&child)))) goto out;
        do {
            result = COM(0x492dae, child, COM_QUERY, ID_FILE_DATA, P(&object));
            if (!FAILED(result)) {
                result = CALL(0x492dd6, 0x492aceu, object, P(under), options, device, mesh_out, adjacency_out, materials_out, n_out);
                if (FAILED(result)) goto out;
                if (object != 0) {
                    COM(0x492df1, object, COM_RELEASE);
                    object = 0;
                }
            }
            if (child != 0) {
                COM(0x492e03, child, COM_RELEASE);
                child = 0;
            }
        } while (!FAILED(COM(0x492e12, data, XDATA_NEXT_OBJECT, P(&child))));
    } else
        goto out;
drop:
    if (mesh != 0) COM(0x492e24, mesh, COM_RELEASE);
out:
    if (adjacency != 0) COM(0x492e32, adjacency, COM_RELEASE);
    if (materials != 0) COM(0x492e44, materials, COM_RELEASE);
    if (object != 0) COM(0x492e56, object, COM_RELEASE);
    if (child != 0) COM(0x492e68, child, COM_RELEASE);
    if (locked != 0) COM(0x492e7c, vb, BUF8_UNLOCK);
    if (vb != 0) COM(0x492e8a, vb, COM_RELEASE);
    return result;
}

/* FUN_00492e98. A file without any mesh is E_FAIL; one without any material gets a grey one. A failure releases only what was not asked for: the
 * mesh of the objects already read stays in *mesh (and adjacency and materials in theirs). If d3dxof.dll or its function is missing but the last
 * error says nothing, the result is success with no output written */
uint32_t dx_mesh_from_x(uint32_t filename, uint32_t options, uint32_t device, uint32_t adjacency_out, uint32_t materials_out, uint32_t n_out,
                        uint32_t mesh_out)
{
    uint32_t file = 0, objects = 0, data = 0, own_adjacency = 0, own_materials = 0;
    uint32_t own_n;                                          /* written by the first mesh, and read only when there is one */
    uint32_t result;
    if (mesh_out == 0 || filename == 0) {
        result = DX_E_INVALIDCALL;
        goto out;
    }
    if (adjacency_out == 0) adjacency_out = P(&own_adjacency);
    if (materials_out == 0) materials_out = P(&own_materials);
    if (n_out == 0) n_out = P(&own_n);

    uint32_t module = CALL(0x492ef8, W(IMPORT_GET_MODULE), S_D3DXOF);
    if (module == 0) module = CALL(0x492f03, W(IMPORT_LOAD_LIBRARY), S_D3DXOF);
    uint32_t create = 0;
    if (module != 0) create = CALL(0x492f13, W(IMPORT_GET_PROC), module, S_CREATE);
    if (create == 0) {                                       /* HRESULT_FROM_WIN32(GetLastError()), which asks twice */
        const uint32_t get = W(IMPORT_LAST_ERROR);
        if ((int32_t)gcn(0x492f23, get, 0, 0) > 0) result = (gcn(0x492f32, get, 0, 0) & 0xffff) | 0x80070000u;
        else result = gcn(0x492f29, get, 0, 0);
        goto out;
    }
    result = CALL(0x492f4c, create, P(&file));
    if (FAILED(result)) goto out;
    result = COM(0x492f69, file, XOF_REGISTER_TEMPLATES, TEMPLATES, 0xcce);
    if (FAILED(result)) goto out;
    result = COM(0x492f87, file, XOF_REGISTER_TEMPLATES, TEMPLATES_SKIN, 0x556);
    if (FAILED(result)) goto out;
    result = COM(0x492fa5, file, XOF_REGISTER_TEMPLATES, TEMPLATES_FVF, 0x497);
    if (FAILED(result)) goto out;
    result = COM(0x492fc2, file, XOF_CREATE_ENUM, filename, 0 /* DXFILELOAD_FROMFILE */, P(&objects));
    if (FAILED(result)) goto out;
    W(mesh_out) = 0;
    while (!FAILED(COM(0x493082, objects, XENUM_NEXT, P(&data)))) {
        uint32_t matrix[16] __attribute__((aligned(16)));
        for (uint32_t k = 0; k < 16; k++) matrix[k] = k % 5 == 0 ? 0x3f800000u : 0;         /* identity */
        result = CALL(0x493052, 0x492aceu, data, P(matrix), options, device, mesh_out, adjacency_out, materials_out, n_out);
        if (FAILED(result)) goto out;
        if (data != 0) {
            COM(0x49306f, data, COM_RELEASE);
            data = 0;
        }
    }
    if (W(mesh_out) == 0) {
        result = DX_E_FAIL;
        goto out;
    }
    if (W(n_out) == 0) {
        dx_material grey = { { 0 }, { 0 }, { 0 }, { 0 }, 0, 0 };
        grey.diffuse[0] = grey.diffuse[1] = grey.diffuse[2] = 0.5f;
        words(P(grey.specular), P(grey.diffuse), 4);
        result = CALL(0x4930de, 0x494e91u, P(&grey), 1, materials_out);
        if (!FAILED(result)) W(n_out) = 1;
    }
out:
    if (own_adjacency != 0) COM(0x4930fb, own_adjacency, COM_RELEASE);
    if (own_materials != 0) COM(0x49310d, own_materials, COM_RELEASE);
    if (data != 0) COM(0x49311f, data, COM_RELEASE);
    if (objects != 0) COM(0x493131, objects, COM_RELEASE);
    if (file != 0) COM(0x493143, file, COM_RELEASE);
    return result;
}

/* FUN_004929b6. Options is not looked at: the mesh is read with system memory buffers (0x110). The place of the skin mesh argument holds the bone
 * count afterwards. On failure every output is released where it is, so one that was not asked for is read through 0 (retail faults there) */
uint32_t dx_skin_mesh_from_xof(uint32_t object, uint32_t options, uint32_t device, uint32_t adjacency_out, uint32_t materials_out,
                               uint32_t n_out, uint32_t names_out, uint32_t offsets_out, uint32_t skin_out)
{
    uint32_t mesh = 0, bones = 0, skin = 0, result;
    (void)options;
    if (adjacency_out != 0) W(adjacency_out) = 0;
    if (materials_out != 0) W(materials_out) = 0;
    if (names_out != 0) W(names_out) = 0;
    if (offsets_out != 0) W(offsets_out) = 0;
    if (skin_out == 0) return DX_E_INVALIDCALL;
    uint32_t n_bones = skin_out;
    W(skin_out) = 0;
    result = CALL(0x492a1d, 0x49179cu, object, MESH_VB_SYSTEMMEM | MESH_IB_SYSTEMMEM, device, adjacency_out, materials_out, n_out, P(&mesh), 0, 0,
                  names_out, offsets_out, P(&bones), P(&n_bones));
    if (!FAILED(result)) result = CALL(0x492a36, 0x48c43fu, mesh, n_bones, bones, P(&skin));
    if (FAILED(result)) {
        if (W(adjacency_out) != 0) {
            COM(0x492a4b, W(adjacency_out), COM_RELEASE);
            W(adjacency_out) = 0;
        }
        if (W(materials_out) != 0) {
            COM(0x492a5c, W(materials_out), COM_RELEASE);
            W(materials_out) = 0;
        }
        if (mesh != 0) COM(0x492a6b, mesh, COM_RELEASE);
        if (W(names_out) != 0) {
            COM(0x492a7a, W(names_out), COM_RELEASE);
            W(names_out) = 0;
        }
        if (W(offsets_out) != 0) {
            COM(0x492a8b, W(offsets_out), COM_RELEASE);
            W(offsets_out) = 0;
        }
        if (bones != 0) gct1(0x492a99, 0x483c05u, bones, 3);     /* delete [] */
        if (skin != 0) COM(0x492aa8, skin, COM_RELEASE);
        return result;
    }
    COM(0x492ab6, mesh, COM_RELEASE);                        /* the skin mesh has a reference of its own */
    W(skin_out) = skin;
    return 0;
}
