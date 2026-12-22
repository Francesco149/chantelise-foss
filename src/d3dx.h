/* d3dx.h — the D3DX 8.1 linked into the exe: its objects in retail's layout, its vtables and tables by address, the slots of the COM interfaces
 * it has and calls. One header for all d3dx_*.c. Map: docs/findings/d3dx-map.md. Names are ours except the interfaces' methods.
 * Pointers are uint32_t (retail's 32 bits, compared state). unknown_xx = written or left alone by the code read so far, meaning not seen.
 * What each field is was read in the constructors and in the functions named beside the structs. */
#pragma once
#include <stddef.h>
#include <stdint.h>

#define DX_SIZE(T, n) _Static_assert(sizeof(T) == (n), #T " is " #n)
#define DX_AT(T, f, n) _Static_assert(offsetof(T, f) == (n), #T "." #f " at " #n)

/* ---- results ---- */
#define DX_E_FAIL 0x80004005u
#define DX_E_NOINTERFACE 0x80004002u
#define DX_E_OUTOFMEMORY 0x8007000eu
#define DX_E_INVALIDCALL 0x8876086cu                 /* D3DERR_INVALIDCALL */

/* ---- vtables, in .rdata: what an object holds (compared state) ---- */
#define VT_BUFFER 0x4d773cu
#define VT_BUFFER_ALIGNED 0x4d7758u
#define VT_BUFFER_NAMES 0x4d7778u
#define VT_MESH16 0x4d6320u
#define VT_MESH32 0x4d62b0u
#define VT_SKIN16 0x4d6408u
#define VT_SKIN32 0x4d6398u
#define VT_FONT 0x4d77dcu
#define VT_SPRITE 0x4d7808u
#define VT_CODEC 0x4d7e6cu                           /* the base: its constructor and destructor leave it */
#define VT_CODEC_DXT 0x4d7e7cu                       /* the base of the five DXT ones */
#define VT_CODEC_YUV 0x4d7ef8u                       /* … of the two YUV ones */
#define VT_CODEC_R8G8B8 0x4d7ee8u
#define VT_CODEC_A8R8G8B8 0x4d7f08u

/* ---- tables and globals ---- */
#define DX_MATH_TABLE 0x532658u                      /* 57 functions, called through; filled by 0x494886 */
#define DX_MATH_DEFAULTS 0x532740u                   /* … the C ones */
#define DX_MATH_SLOTS 57u
#define DX_FORMATS 0x4d7078u                         /* dx_format[43], up to what DX_FORMATS_END holds */
#define DX_FORMATS_END 0x533510u                     /* a pointer */
#define DX_FORMAT_UNKNOWN 0x4d7050u                  /* the row for a format that is not there */
#define DX_FORMAT_KINDS 0x4d7688u                    /* uint32_t[5][5]: may a format of this kind stand in for that */
#define DX_MMX_STATE 0x533514u                       /* 0x49465c: -1 not asked yet, 0, 1 */
#define DX_MATH_STATE 0x533518u                      /* 0x494886: 0xffff = the C table; 0 x87, 1 3DNow!, 2 SSE2, 3 SSE */
#define DX_BOX_FILTERS 0x534230u                     /* two pointers: a 2 x 2 box filter each, MMX or C as the first call finds (0x49bfd7, 0x49c00f) */
#define DX_DITHER_FLAT 0x534238u                     /* float[4][8], all one half */
#define DX_DITHER_ORDERED 0x5342b8u                  /* float[4][8]: a 4 x 4 pattern, each row twice */
#define DX_TEXCOORD_SIZES 0x4d6298u                  /* uint32_t[4], by the format's two bits: 2, 3, 4, 1 floats */
#define DX_DDS_FORMATS 0x533d68u
#define DX_RECIPROCAL_ROOT 0x534340u                 /* src/d3dxmath.c vec_normalize */
#define DX_VCACHE_DEVICE 0x9e9f248u                  /* the device whose vertex cache was asked last, +4 its size, +8 the restart length */
#define DX_DEBUG_MUTE_D 0x9e9f254u                   /* 0x494cd2: DebugSetMute of d3d8d.dll */
#define DX_DEBUG_MUTE 0x9e9f258u                     /* … of d3d8.dll */
#define DX_ASSEMBLER 0x9e9fe38u                      /* the dx_assembler at work: the parser is C */
#define DX_FPU_CONTROL 0x9e9fe40u                    /* 0x49fbb2 keeps the control word here */
#define DX_GLYPH_CACHES 0x9e9fe60u                   /* the first dx_glyph_cache */
/* 16-byte ids */
#define DX_IID_UNKNOWN 0x4dbec8u
#define DX_IID_BUFFER 0x4d5d54u
#define DX_IID_SKIN_MESH 0x4d5d64u
#define DX_IID_MESH_A 0x4d5d74u                      /* CMesh answers to both */
#define DX_IID_MESH_B 0x4d5d84u

/* ---- ID3DXBuffer ---- */
typedef struct dx_buffer {                           /* 0x494bdb, 0x494978 */
    uint32_t vtable, refs, size, data;
} dx_buffer;
DX_SIZE(dx_buffer, 0x10); DX_AT(dx_buffer, refs, 4); DX_AT(dx_buffer, size, 8); DX_AT(dx_buffer, data, 0xc);
/* aligned to 16 (VT_BUFFER_ALIGNED; 0x494a16, 0x4949df): a dx_buffer; size is 16 more than asked, the byte before data = how far data was moved (1 .. 16) */
typedef struct dx_name_buffer {                      /* 0x494a47, 0x494a6b: pointers grow up, their texts down */
    dx_buffer b;
    uint32_t next_pointer, lowest_text;
} dx_name_buffer;
DX_SIZE(dx_name_buffer, 0x18); DX_AT(dx_name_buffer, next_pointer, 0x10); DX_AT(dx_name_buffer, lowest_text, 0x14);

/* ---- FVF ---- */
#define FVF_POSITION 0xeu                            /* 2 xyz, 4 xyzrhw, 6 .. 0xe xyz + 1 .. 5 weights */
#define FVF_NORMAL 0x10u
#define FVF_POINT_SIZE 0x20u
#define FVF_DIFFUSE 0x40u
#define FVF_SPECULAR 0x80u
#define FVF_LAST_WEIGHT_IS_INDEX 0x1000u             /* D3DFVF_LASTBETA_UBYTE4 */
typedef struct dx_fvf {                              /* 0x48374d: offsets in a vertex, 0 = not there */
    uint32_t fvf, stride, normal, point_size, diffuse, specular;
    uint32_t texcoords[8];                           /* those past the count are left as they were */
    uint32_t weights, n_texcoords;                   /* numbers; the weights begin at 12 */
} dx_fvf;
DX_SIZE(dx_fvf, 0x40); DX_AT(dx_fvf, normal, 8); DX_AT(dx_fvf, point_size, 0xc); DX_AT(dx_fvf, diffuse, 0x10); DX_AT(dx_fvf, specular, 0x14);
DX_AT(dx_fvf, texcoords, 0x18); DX_AT(dx_fvf, weights, 0x38); DX_AT(dx_fvf, n_texcoords, 0x3c);
typedef struct dx_converter {                        /* 0x4851d4, read by 0x48533c */
    dx_fvf from;
    uint32_t from_sizes[8];                          /* of the texture coordinates, in bytes */
    dx_fvf to;
    uint32_t to_sizes[8];
    uint32_t n_texcoords;                            /* both have */
    uint32_t texcoord_copy[8], texcoord_zero[8];     /* bytes */
    uint32_t weights_copy, weights_zero;
    uint32_t normal, diffuse, specular, point_size;  /* both have it */
    uint32_t index;                                  /* the matrix indices: both have them */
    uint32_t last_weight;                            /* the weight the source leaves out: 1 - the others */
} dx_converter;
DX_SIZE(dx_converter, 0x124); DX_AT(dx_converter, from_sizes, 0x40); DX_AT(dx_converter, to, 0x60); DX_AT(dx_converter, to_sizes, 0xa0);
DX_AT(dx_converter, n_texcoords, 0xc0); DX_AT(dx_converter, texcoord_copy, 0xc4); DX_AT(dx_converter, texcoord_zero, 0xe4);
DX_AT(dx_converter, weights_copy, 0x104); DX_AT(dx_converter, weights_zero, 0x108); DX_AT(dx_converter, normal, 0x10c); DX_AT(dx_converter, diffuse, 0x110);
DX_AT(dx_converter, specular, 0x114); DX_AT(dx_converter, point_size, 0x118); DX_AT(dx_converter, index, 0x11c); DX_AT(dx_converter, last_weight, 0x120);

/* ---- ID3DXMesh ---- */
enum {                                               /* dx_mesh.flags */
    MESH_HAS_ADJACENCY = 1, MESH_HAS_VERTEX_REMAP = 2, MESH_HAS_ATTRIBUTES = 4, MESH_HAS_FACE_REMAP = 8,
    MESH_HAS_TABLE = 0x10, MESH_SHARES_VERTICES = 0x20,
    MESH_OVER_LIMITS = 0x40,                         /* 32-bit only (0x486e9f, read by its DrawSubset 0x486521): more than the card's MaxVertexIndex or MaxPrimitiveCount, or no 32-bit indices */
    MESH_ON_R100 = 0x80                              /* 0x487aa7: vendor 0x1002, devices 0x5144 .. 0x5147 */
};
enum {                                               /* dx_mesh.options (D3DXMESH_*), as 0x48a95e reads them */
    MESH_32BIT = 1, MESH_DONOTCLIP = 2, MESH_POINTS = 4, MESH_RTPATCHES = 8, MESH_VB_SYSTEMMEM = 0x10, MESH_VB_MANAGED = 0x20, MESH_VB_WRITEONLY = 0x40,
    MESH_VB_DYNAMIC = 0x80, MESH_IB_SYSTEMMEM = 0x100, MESH_IB_MANAGED = 0x200, MESH_IB_WRITEONLY = 0x400, MESH_IB_DYNAMIC = 0x800,
    MESH_VB_SHARE = 0x1000, MESH_NPATCHES = 0x4000, MESH_VB_SOFTWARE = 0x8000, MESH_IB_SOFTWARE = 0x10000
};
typedef struct dx_range {                            /* a row of the attribute table (D3DXATTRIBUTERANGE): 0x487547 */
    uint32_t attribute, first_face, n_faces, first_vertex, n_vertices;
} dx_range;
DX_SIZE(dx_range, 0x14);
typedef struct dx_mesh {                             /* 0x48a95e, 0x4839cd, 0x487aa7 */
    uint32_t vtable, fvf, options, flags;
    uint32_t ib_pool, vb_pool, ib_usage, vb_usage;
    uint32_t d3d, device;                            /* owned references */
    uint32_t vb, stride, n_vertices, max_vertices;
    uint32_t vertex_remap;                           /* index type [vertices] */
    uint32_t ib;
    uint32_t locked_indices;                         /* the index buffer while a function works on it, else 0 */
    uint32_t adjacency;                              /* index type [faces][3], all ones = none */
    uint32_t attributes;                             /* uint32_t [faces] */
    uint32_t face_remap;                             /* index type [faces] */
    uint32_t table, n_table;                         /* dx_range */
    uint32_t n_faces, max_faces;
    uint32_t refs;
    uint32_t outer;                                  /* QueryInterface goes to it when there is one: 0x483ae5 */
    uint32_t cache_size, cache_restart;              /* the device's vertex cache; 0 on an R100 */
} dx_mesh;
DX_SIZE(dx_mesh, 0x70); DX_AT(dx_mesh, flags, 0xc); DX_AT(dx_mesh, ib_pool, 0x10); DX_AT(dx_mesh, vb_pool, 0x14); DX_AT(dx_mesh, ib_usage, 0x18);
DX_AT(dx_mesh, vb_usage, 0x1c); DX_AT(dx_mesh, d3d, 0x20); DX_AT(dx_mesh, device, 0x24); DX_AT(dx_mesh, vb, 0x28); DX_AT(dx_mesh, stride, 0x2c);
DX_AT(dx_mesh, n_vertices, 0x30); DX_AT(dx_mesh, max_vertices, 0x34); DX_AT(dx_mesh, vertex_remap, 0x38); DX_AT(dx_mesh, ib, 0x3c);
DX_AT(dx_mesh, locked_indices, 0x40); DX_AT(dx_mesh, adjacency, 0x44); DX_AT(dx_mesh, attributes, 0x48); DX_AT(dx_mesh, face_remap, 0x4c);
DX_AT(dx_mesh, table, 0x50); DX_AT(dx_mesh, n_table, 0x54); DX_AT(dx_mesh, n_faces, 0x58); DX_AT(dx_mesh, max_faces, 0x5c); DX_AT(dx_mesh, refs, 0x60);
DX_AT(dx_mesh, outer, 0x64); DX_AT(dx_mesh, cache_size, 0x68); DX_AT(dx_mesh, cache_restart, 0x6c);

/* ---- ID3DXSkinMesh ---- */
typedef struct dx_bone {                             /* 0x4834b7, 0x4834c4; an array has its count in the dword before it (0x483c05) */
    uint32_t n, vertices, weights;                   /* uint32_t [n] vertex numbers, float [n] */
} dx_bone;
DX_SIZE(dx_bone, 0xc);
typedef struct dx_bone_set {                         /* 0x483483, 0x483493: 256 bits */
    uint32_t bits[8];
} dx_bone_set;
DX_SIZE(dx_bone_set, 0x20);
enum { SKIN_KNOWS_VERTEX_MOST = 1, SKIN_KNOWS_FACE_MOST = 2, SKIN_HAS_TABLES = 4 };   /* dx_skin_mesh.valid: 0x48594e, 0x486385, 0x485edb */
typedef struct dx_skin_mesh {                        /* 0x489efa, 0x483e6f, 0x48616d */
    uint32_t vtable, bones, n_bones;
    uint32_t vertex_most;                            /* the most influences a vertex has */
    uint32_t influences;                             /* uint32_t [vertices]: how many each has */
    uint32_t bone_table, weight_table;               /* uint32_t, float [vertices][vertex_most], the four largest first */
    uint32_t mesh;                                   /* an owned reference */
    uint32_t n_attributes;                           /* how many attributes the mesh has (rows of its table, else the ids in use): 0x4909d3 */
    uint32_t unknown_24;
    uint32_t face_most;                              /* the most different bones the three corners of a face have: 0x486385 */
    uint32_t valid, refs;
    uint32_t blend_matrices;                         /* D3DCAPS8.MaxVertexBlendMatrices */
    uint32_t mixed_processing;                       /* the caps were asked with software processing off */
    uint32_t indexed_blending;                       /* the card has indexed blending, or vertex shaders from 1.1 on */
    uint32_t matrices, matrices_room;                /* the GenerateSkinnedMesh form: 0x48f982, 0x4859e7 */
    uint32_t vertices, vertices_room, vertex_rest;   /* … bytes a vertex has after position (and normal) */
} dx_skin_mesh;
DX_SIZE(dx_skin_mesh, 0x54); DX_AT(dx_skin_mesh, n_bones, 8); DX_AT(dx_skin_mesh, vertex_most, 0xc); DX_AT(dx_skin_mesh, influences, 0x10);
DX_AT(dx_skin_mesh, bone_table, 0x14); DX_AT(dx_skin_mesh, weight_table, 0x18); DX_AT(dx_skin_mesh, mesh, 0x1c); DX_AT(dx_skin_mesh, n_attributes, 0x20);
DX_AT(dx_skin_mesh, face_most, 0x28); DX_AT(dx_skin_mesh, valid, 0x2c); DX_AT(dx_skin_mesh, refs, 0x30); DX_AT(dx_skin_mesh, blend_matrices, 0x34);
DX_AT(dx_skin_mesh, mixed_processing, 0x38); DX_AT(dx_skin_mesh, indexed_blending, 0x3c); DX_AT(dx_skin_mesh, matrices, 0x40);
DX_AT(dx_skin_mesh, matrices_room, 0x44); DX_AT(dx_skin_mesh, vertices, 0x48); DX_AT(dx_skin_mesh, vertices_room, 0x4c); DX_AT(dx_skin_mesh, vertex_rest, 0x50);

/* ---- the X reader's mesh ---- */
typedef struct dx_xvertex {                          /* 0x495090, 0x4954f8, 0x495667 */
    float position[3], colour[4], uv[2], normal[3];
    uint32_t first;                                  /* the vertex this is a copy of; its own number when it is none */
    uint32_t next;                                   /* the ring of all copies of one vertex */
    uint8_t set, unknown_39;                         /* a corner has given it its attributes already */
    uint16_t smooth_group, n_normals;                /* normals made up: the group, how many are summed */
    uint16_t unknown_3e;
    uint32_t row;                                    /* the row of the FVFData template: the vertex's number in the file */
} dx_xvertex;
DX_SIZE(dx_xvertex, 0x44); DX_AT(dx_xvertex, colour, 0xc); DX_AT(dx_xvertex, uv, 0x1c); DX_AT(dx_xvertex, normal, 0x24); DX_AT(dx_xvertex, first, 0x30);
DX_AT(dx_xvertex, next, 0x34); DX_AT(dx_xvertex, set, 0x38); DX_AT(dx_xvertex, smooth_group, 0x3a); DX_AT(dx_xvertex, n_normals, 0x3c); DX_AT(dx_xvertex, row, 0x40);
enum { XFACE_HAS_COLOUR = 1, XFACE_HAS_MATERIAL = 4, XFACE_NEEDS_NORMAL = 8 };   /* dx_xface.flags, the low four bits: the others are never written */
typedef struct dx_xface {                            /* 0x49507e, 0x49179c, 0x495890 */
    uint32_t points[3];                              /* all ones: no face */
    uint8_t flags, unknown_0d[3];
    float colour[4];
    uint32_t material, attribute;
    uint16_t smooth_group, unknown_2a;               /* 1 with XFACE_NEEDS_NORMAL */
} dx_xface;
DX_SIZE(dx_xface, 0x2c); DX_AT(dx_xface, flags, 0xc); DX_AT(dx_xface, colour, 0x10); DX_AT(dx_xface, material, 0x20); DX_AT(dx_xface, attribute, 0x24);
DX_AT(dx_xface, smooth_group, 0x28);
enum { XCORNER_HAS_NORMAL = 1, XCORNER_HAS_UV = 2 };
typedef struct dx_xcorner {                          /* 0x4957c8, 0x495890 */
    uint32_t point, face;
    uint8_t flags, unknown_09[3];
    float uv[2], normal[3];
} dx_xcorner;
DX_SIZE(dx_xcorner, 0x20); DX_AT(dx_xcorner, flags, 8); DX_AT(dx_xcorner, uv, 0xc); DX_AT(dx_xcorner, normal, 0x14);
typedef struct dx_xfvfdata {                         /* the FVFData template of a mesh: 0x49179c makes it, 0x495890 reads it */
    uint32_t fvf;                                    /* what a row holds; rows have no position */
    uint32_t row_bytes;                              /* from one row to the next, read in whole dwords */
    uint32_t data;                                   /* the rows: a vertex's is number dx_xvertex.row */
    uint32_t sets_before;                            /* texture coordinate sets of the mesh that the row's sets follow */
} dx_xfvfdata;
DX_SIZE(dx_xfvfdata, 0x10);

/* ---- adjacency: two hashes, chains through `next`, a chain's head the last one put in ---- */
typedef struct dx_hash_edge {                             /* 0x48766d, 0x486c7b, 0x486c2d: a face's edge, by its first end; table size: vertices / 3 */
    uint32_t v1, v2, v3;                             /* point representatives: the edge goes from v1 to v2, v3 is the face's third corner */
    uint32_t face;
    uint32_t next;
} dx_hash_edge;
DX_SIZE(dx_hash_edge, 0x14); DX_AT(dx_hash_edge, face, 0xc); DX_AT(dx_hash_edge, next, 0x10);
typedef struct dx_hash_point {                            /* 0x48b287, 0x48b705: a position that is a representative; by the sum of its three dwords */
    uint32_t position[3];                            /* the floats' bits */
    uint32_t vertex;
    uint32_t next;
} dx_hash_point;
DX_SIZE(dx_hash_point, 0x14); DX_AT(dx_hash_point, vertex, 0xc); DX_AT(dx_hash_point, next, 0x10);

/* ---- the vertex-cache order ---- */
typedef struct dx_valence_face {                     /* 0x4850d3, 0x485157, 0x489b87 */
    uint8_t taken, valence;                          /* neighbours that are not taken */
    uint16_t previous, next;                         /* in its valence's list, 0xffff = the end */
} dx_valence_face;
DX_SIZE(dx_valence_face, 6);
typedef struct dx_valence {                          /* 0x484d9b, 0x484dbe, 0x489b87 */
    uint32_t mesh;
    uint32_t adjacency;                              /* uint16_t [faces][3] */
    uint16_t heads[4];                               /* by valence */
    uint32_t faces;                                  /* dx_valence_face */
    uint16_t first, count, room, unknown_1a;         /* the faces looked at; room for as many */
    uint32_t unknown_1c;                             /* 0 with the next */
    uint32_t order;                                  /* uint32_t [faces] or 0; all ones when a face is taken */
} dx_valence;
DX_SIZE(dx_valence, 0x24); DX_AT(dx_valence, heads, 8); DX_AT(dx_valence, faces, 0x10); DX_AT(dx_valence, first, 0x14); DX_AT(dx_valence, count, 0x16);
DX_AT(dx_valence, room, 0x18); DX_AT(dx_valence, order, 0x20);
typedef struct dx_fifo {                             /* 0x484eaf, 0x484ef7, 0x484f1f: the simulated vertex cache */
    uint32_t unknown_00;                             /* set to 0 */
    uint32_t at, pushed, size;                       /* where the next one goes; how many ever; entries */
    uint32_t entries;                                /* uint16_t [size], 0xffff = empty */
} dx_fifo;
DX_SIZE(dx_fifo, 0x14); DX_AT(dx_fifo, at, 4); DX_AT(dx_fifo, pushed, 8); DX_AT(dx_fifo, size, 0xc); DX_AT(dx_fifo, entries, 0x10);

/* ---- images, blts ---- */
typedef struct dx_box { uint32_t left, top, right, bottom, front, back; } dx_box;   /* D3DBOX */
DX_SIZE(dx_box, 0x18);
typedef struct dx_format {                           /* a row of DX_FORMATS: 0x493302, 0x493326, 0x49339b */
    uint32_t format;                                 /* D3DFORMAT */
    uint32_t kind;                                   /* 0 colour, 1 palette, 2 luminance, 3 bumps, 4 depth: an index of DX_FORMAT_KINDS */
    uint32_t bits;                                   /* a pixel */
    uint32_t channels[5];                            /* bits: what is no colour (luminance of a bump map, lockable, …), A, R, G, B */
    uint32_t may_be_chosen;                          /* as the nearest one */
} dx_format;
DX_SIZE(dx_format, 0x24); DX_AT(dx_format, channels, 0xc); DX_AT(dx_format, may_be_chosen, 0x20);
typedef struct dx_image {                            /* 0x49968a, 0x4996a3, 0x49b164, 0x499718 */
    uint32_t format, pixels, palette;
    uint32_t width, height, depth;
    dx_box box;                                      /* the whole image */
    uint32_t pitch, slice_pitch;
    uint32_t owns_pixels, owns_palette;
    uint32_t load_pixels;                            /* 0: only the description is wanted */
    uint32_t resource_type, file_type;               /* D3DRESOURCETYPE, D3DXIMAGE_FILEFORMAT */
    uint32_t next_mip, next_face;                    /* owned dx_image */
} dx_image;
DX_SIZE(dx_image, 0x54); DX_AT(dx_image, width, 0xc); DX_AT(dx_image, box, 0x18); DX_AT(dx_image, pitch, 0x30); DX_AT(dx_image, owns_pixels, 0x38);
DX_AT(dx_image, load_pixels, 0x40); DX_AT(dx_image, resource_type, 0x44); DX_AT(dx_image, file_type, 0x48); DX_AT(dx_image, next_mip, 0x4c); DX_AT(dx_image, next_face, 0x50);
typedef struct dx_lock {                             /* 0x4a5143 (a dx_stack's constructor too), 0x49ec98, 0x49ec0e */
    uint32_t flags;                                  /* 1: read only, nothing goes back */
    uint32_t surface;                                /* not owned */
    uint32_t staging, device;                        /* owned, when the surface itself cannot be locked */
} dx_lock;
DX_SIZE(dx_lock, 0x10); DX_AT(dx_lock, staging, 8); DX_AT(dx_lock, device, 0xc);
typedef struct dx_side {                             /* one side of a blt: 0x49ec98, 0x4934ae, 0x49fbd5 */
    uint32_t pixels, format, pitch, slice_pitch;
    dx_box whole, box;                               /* the memory's, the part used */
    uint32_t dither, key, palette;                   /* key: the colour that becomes 0, as A8R8G8B8. 0x49eaf4 sets the target's dither to its filter's bit */
} dx_side;
DX_SIZE(dx_side, 0x4c); DX_AT(dx_side, whole, 0x10); DX_AT(dx_side, box, 0x28); DX_AT(dx_side, dither, 0x40); DX_AT(dx_side, key, 0x44); DX_AT(dx_side, palette, 0x48);
typedef struct dx_blt {                              /* 0x49b339, 0x49b343, 0x49eaf4 */
    uint32_t source, target, filter;                 /* two dx_codec, D3DX_FILTER_* */
} dx_blt;
DX_SIZE(dx_blt, 0xc);
typedef struct dx_lerp {                             /* 0x49db3b: what a target pixel is made of in one direction, an array of them */
    uint32_t from;
    float from_part;
    uint32_t to;                                     /* the pixel behind it, or over the edge: round to the first, or `from` again */
    float to_part;
} dx_lerp;
DX_SIZE(dx_lerp, 0x10); DX_AT(dx_lerp, to, 8);
typedef struct dx_share { uint32_t target; float weight; } dx_share;
/* 0x49b377, the triangle filter's weights in one direction: a DWORD (the bytes of all), then for each source pixel a DWORD (the bytes up to the next
 * one's) and the target pixels it goes into, a dx_share each */
DX_SIZE(dx_share, 8);
typedef struct dx_target_row {                       /* 0x49e752: a row of the target while it is summed up; the count before the array */
    uint32_t pixels;                                 /* float[width][4], owned; 0: not begun, or handed on */
    uint32_t next;                                   /* finished rows whose pixels may be taken over */
    uint32_t left;                                   /* source rows still to come */
} dx_target_row;
DX_SIZE(dx_target_row, 0xc); DX_AT(dx_target_row, left, 8);
enum {                                               /* D3DX_FILTER_*, the low word one of the first five */
    FILTER_NONE = 1, FILTER_POINT = 2, FILTER_LINEAR = 3, FILTER_TRIANGLE = 4, FILTER_BOX = 5,
    FILTER_MIRROR_U = 0x10000, FILTER_MIRROR_V = 0x20000, FILTER_MIRROR_W = 0x40000, FILTER_DITHER = 0x80000
};
enum { CODEC_DTOR = 0, CODEC_DECODE = 4, CODEC_ENCODE = 8, CODEC_QUANTISE_KEY = 0xc };   /* thiscall: (flag); (y, z, float[4] *); … ; () */
typedef struct dx_codec {                            /* 0x49fbd5, 0x49fe3d, 0x49feb8, 0x4a1d83, 0x49fff4 */
    uint32_t vtable, format, kind;
    uint32_t packed;                                 /* has whole bytes a pixel: pixels points at the box already */
    uint32_t key, palettised, pixels;
    float key_colour[4];
    uint32_t dither;                                 /* a table of float[4][8] */
    float palette[256][4];                           /* a constructor that fills none leaves it as it was */
    dx_box box;
    uint32_t other_kind, other_row;                  /* the other side's kind when it differs, a row to convert in (owned) */
    uint32_t pitch, slice_pitch;
    uint32_t width, height, depth;
    uint32_t row_bytes, pixel_bytes;
} dx_codec;
DX_SIZE(dx_codec, 0x106c); DX_AT(dx_codec, packed, 0xc); DX_AT(dx_codec, key, 0x10); DX_AT(dx_codec, palettised, 0x14); DX_AT(dx_codec, pixels, 0x18);
DX_AT(dx_codec, key_colour, 0x1c); DX_AT(dx_codec, dither, 0x2c); DX_AT(dx_codec, palette, 0x30); DX_AT(dx_codec, box, 0x1030); DX_AT(dx_codec, other_kind, 0x1048);
DX_AT(dx_codec, other_row, 0x104c); DX_AT(dx_codec, pitch, 0x1050); DX_AT(dx_codec, slice_pitch, 0x1054); DX_AT(dx_codec, width, 0x1058);
DX_AT(dx_codec, row_bytes, 0x1064); DX_AT(dx_codec, pixel_bytes, 0x1068);
#define DX_CODEC_YUV_SIZE 0x109cu                    /* a dx_codec and more: 0x4a2f20 */
#define DX_CODEC_DXT_SIZE 0x10c4u                    /* … 0x4a3721 */

/* ---- ID3DXFont, ID3DXSprite ---- */
typedef struct dx_font {                             /* 0x496294, 0x496108, 0x4960ce */
    uint32_t vtable, refs, font;                     /* an HFONT, owned */
    uint8_t logfont[60];                             /* LOGFONTA as given */
    uint32_t cache, device;
} dx_font;
DX_SIZE(dx_font, 0x50); DX_AT(dx_font, font, 8); DX_AT(dx_font, logfont, 0xc); DX_AT(dx_font, cache, 0x48); DX_AT(dx_font, device, 0x4c);
typedef struct dx_glyph_cache {                      /* one a device: 0x4a53ea, 0x4a576b, 0x4a5682, 0x4a5435 */
    uint32_t refs, device;
    uint32_t current;                                /* the texture used last */
    uint32_t sprite;
    uint32_t textures[8], surfaces[8];
    uint32_t dynamic;                                /* D3DCAPS2_DYNAMICTEXTURES: one texture instead of eight */
    uint32_t format, width, height;                  /* 64 x 16 asked */
    uint32_t begun, state_before, state_own;         /* state blocks */
    uint32_t dc;
    uint8_t bitmap_info[40];                         /* BITMAPINFOHEADER */
    uint32_t bitmap, bitmap_before, bits;            /* a DIB, what the DC held, the DIB's memory */
    uint32_t bits_format;                            /* D3DFORMAT of the DIB */
    uint32_t font_before;
    uint32_t next;                                   /* the next device's */
} dx_glyph_cache;
DX_SIZE(dx_glyph_cache, 0xb0); DX_AT(dx_glyph_cache, sprite, 0xc); DX_AT(dx_glyph_cache, textures, 0x10); DX_AT(dx_glyph_cache, surfaces, 0x30);
DX_AT(dx_glyph_cache, dynamic, 0x50); DX_AT(dx_glyph_cache, format, 0x54); DX_AT(dx_glyph_cache, width, 0x58); DX_AT(dx_glyph_cache, begun, 0x60);
DX_AT(dx_glyph_cache, state_before, 0x64); DX_AT(dx_glyph_cache, state_own, 0x68); DX_AT(dx_glyph_cache, dc, 0x6c); DX_AT(dx_glyph_cache, bitmap_info, 0x70);
DX_AT(dx_glyph_cache, bitmap, 0x98); DX_AT(dx_glyph_cache, bits, 0xa0); DX_AT(dx_glyph_cache, font_before, 0xa8); DX_AT(dx_glyph_cache, next, 0xac);
typedef struct dx_sprite {                           /* 0x496d3b, 0x4962ef, 0x4962af */
    uint32_t vtable, refs, device, begun, state_before, state_own;   /* two state blocks */
    uint32_t alpha_blend;                            /* the card blends by source alpha */
    uint32_t clips;                                  /* … clips transformed vertices (or the device is a pure one): vertices with rhw */
} dx_sprite;
DX_SIZE(dx_sprite, 0x20); DX_AT(dx_sprite, device, 8); DX_AT(dx_sprite, begun, 0xc); DX_AT(dx_sprite, state_before, 0x10); DX_AT(dx_sprite, alpha_blend, 0x18);
DX_AT(dx_sprite, clips, 0x1c);

/* ---- the shader assembler ---- */
typedef struct dx_stack {                            /* 0x4a5143, 0x4a5161, 0x4a51cf */
    uint32_t items, count, room, error;              /* uint32_t [room]; the HRESULT of a push or pop that failed */
} dx_stack;
DX_SIZE(dx_stack, 0x10);
typedef struct dx_strings {                          /* 0x4a520b, 0x4a524f */
    dx_stack s;                                      /* of owned texts, 0 allowed */
    uint32_t characters;                             /* in all, without their ends */
} dx_strings;
DX_SIZE(dx_strings, 0x14); DX_AT(dx_strings, characters, 0x10);
/* dx_assembler.stacks: the line of each name in `names`; numbers read; floats of a `def`; parameter tokens; opcodes and their modifiers (two
 * an instruction); the tokens of the `def`s; the tokens of everything else */
enum { DX_ASM_LINES, DX_ASM_INTS, DX_ASM_FLOATS, DX_ASM_PARAMS, DX_ASM_OPCODES, DX_ASM_CONSTANTS, DX_ASM_CODE };
typedef struct dx_assembler {                        /* 0x496d59, 0x4991c7, 0x497ebf, 0x4983d7, 0x497d48, 0x496e91 */
    dx_strings names;                                /* identifiers the grammar has not used yet: register names, masks, swizzles */
    dx_stack stacks[7];                              /* DX_ASM_*: what the grammar's rules hand on */
    dx_strings errors;
    uint32_t failed;
    uint32_t constant_bytes, code_bytes;             /* what stacks[DX_ASM_CONSTANTS] and [DX_ASM_CODE] hold: 4 bytes a token */
    uint32_t n_errors;
    uint32_t unknown_a8;
    uint32_t pixel_shader, debug;                    /* debug: file and line tokens too */
    uint32_t version;                                /* 0: none seen yet */
    uint32_t source, line_start, at, end;            /* pointers into the text */
    char token[256];
    uint32_t opcode, modifiers;                      /* of the instruction being read: 0x496fc7 */
    uint32_t line;
    char file[256];
    uint32_t debug_line;                             /* what the debug tokens said last */
    char debug_file[256];
    uint32_t in_statement, statement_line;           /* a token was read since the line's end; the line of the last whole one */
    uint32_t use_error_line, error_line;             /* errors name this line instead */
} dx_assembler;
DX_SIZE(dx_assembler, 0x3e8); DX_AT(dx_assembler, stacks, 0x14); DX_AT(dx_assembler, errors, 0x84); DX_AT(dx_assembler, failed, 0x98);
DX_AT(dx_assembler, constant_bytes, 0x9c); DX_AT(dx_assembler, code_bytes, 0xa0); DX_AT(dx_assembler, n_errors, 0xa4); DX_AT(dx_assembler, pixel_shader, 0xac);
DX_AT(dx_assembler, debug, 0xb0); DX_AT(dx_assembler, version, 0xb4); DX_AT(dx_assembler, source, 0xb8); DX_AT(dx_assembler, at, 0xc0); DX_AT(dx_assembler, end, 0xc4);
DX_AT(dx_assembler, token, 0xc8); DX_AT(dx_assembler, opcode, 0x1c8); DX_AT(dx_assembler, line, 0x1d0); DX_AT(dx_assembler, file, 0x1d4);
DX_AT(dx_assembler, debug_line, 0x2d4); DX_AT(dx_assembler, debug_file, 0x2d8); DX_AT(dx_assembler, in_statement, 0x3d8); DX_AT(dx_assembler, error_line, 0x3e4);

/* ---- COM: byte offsets in a vtable, for COM_FN (src/com.h). Every interface: 0 QueryInterface, 4 AddRef, 8 Release ---- */
enum { COM_QUERY = 0, COM_ADDREF = 4, COM_RELEASE = 8 };
/* the library's own objects */
enum { XBUFFER_POINTER = 0xc, XBUFFER_SIZE = 0x10, XBUFFER_DTOR = 0x14, XBUFFER_INIT = 0x18 };   /* the last two are thiscall: (flag), (size) */
enum {
    XMESH_DRAW_SUBSET = 0xc, XMESH_NUM_FACES = 0x10, XMESH_NUM_VERTICES = 0x14, XMESH_FVF = 0x18, XMESH_DECLARATION = 0x1c, XMESH_OPTIONS = 0x20,
    XMESH_DEVICE = 0x24, XMESH_CLONE_FVF = 0x28, XMESH_CLONE = 0x2c, XMESH_VERTEX_BUFFER = 0x30, XMESH_INDEX_BUFFER = 0x34, XMESH_LOCK_VB = 0x38,
    XMESH_UNLOCK_VB = 0x3c, XMESH_LOCK_IB = 0x40, XMESH_UNLOCK_IB = 0x44, XMESH_ATTRIBUTE_TABLE = 0x48, XMESH_POINTS_TO_ADJACENCY = 0x4c,
    XMESH_ADJACENCY_TO_POINTS = 0x50, XMESH_GENERATE_ADJACENCY = 0x54, XMESH_LOCK_ATTRIBUTES = 0x58, XMESH_UNLOCK_ATTRIBUTES = 0x5c,
    XMESH_OPTIMIZE = 0x60, XMESH_OPTIMIZE_INPLACE = 0x64, XMESH_INTERNAL = 0x68              /* thiscall (indices or 0): 0x487f5b, are the faces sound */
};
enum {
    XSKIN_NUM_FACES = 0xc, XSKIN_NUM_VERTICES = 0x10, XSKIN_FVF = 0x14, XSKIN_DECLARATION = 0x18, XSKIN_OPTIONS = 0x1c, XSKIN_DEVICE = 0x20,
    XSKIN_VERTEX_BUFFER = 0x24, XSKIN_INDEX_BUFFER = 0x28, XSKIN_LOCK_VB = 0x2c, XSKIN_UNLOCK_VB = 0x30, XSKIN_LOCK_IB = 0x34, XSKIN_UNLOCK_IB = 0x38,
    XSKIN_LOCK_ATTRIBUTES = 0x3c, XSKIN_UNLOCK_ATTRIBUTES = 0x40, XSKIN_NUM_BONES = 0x44, XSKIN_ORIGINAL_MESH = 0x48, XSKIN_SET_BONE = 0x4c,
    XSKIN_NUM_BONE_INFLUENCES = 0x50, XSKIN_GET_BONE = 0x54, XSKIN_MAX_VERTEX_INFLUENCES = 0x58, XSKIN_MAX_FACE_INFLUENCES = 0x5c,
    XSKIN_TO_BLENDED = 0x60, XSKIN_TO_INDEXED_BLENDED = 0x64, XSKIN_GENERATE = 0x68, XSKIN_UPDATE = 0x6c
};
enum {
    XFONT_DEVICE = 0xc, XFONT_LOGFONT = 0x10, XFONT_BEGIN = 0x14, XFONT_DRAW_TEXT_A = 0x18, XFONT_DRAW_TEXT_W = 0x1c, XFONT_END = 0x20,
    XFONT_LOST_DEVICE = 0x24, XFONT_RESET_DEVICE = 0x28
};
enum {
    XSPRITE_DEVICE = 0xc, XSPRITE_BEGIN = 0x10, XSPRITE_DRAW = 0x14, XSPRITE_DRAW_TRANSFORM = 0x18, XSPRITE_END = 0x1c,
    XSPRITE_LOST_DEVICE = 0x20, XSPRITE_RESET_DEVICE = 0x24
};
/* d3dxof.dll */
enum { XOF_CREATE_ENUM = 0xc, XOF_REGISTER_TEMPLATES = 0x14 };                               /* IDirectXFile */
enum { XENUM_NEXT = 0xc };                                                                   /* IDirectXFileEnumObject */
enum { XDATA_NAME = 0xc, XDATA_ID = 0x10, XDATA_DATA = 0x14, XDATA_TYPE = 0x18, XDATA_NEXT_OBJECT = 0x1c };   /* IDirectXFileData */
enum { XREF_RESOLVE = 0x14 };                                                                /* IDirectXFileDataReference */
/* Direct3D 8: the methods this library calls */
enum { D3D8_ADAPTER_IDENTIFIER = 0x14, D3D8_CHECK_DEVICE_FORMAT = 0x28 };
enum {
    DEV8_DIRECT3D = 0x18, DEV8_CAPS = 0x1c, DEV8_DISPLAY_MODE = 0x20, DEV8_CREATION_PARAMETERS = 0x24, DEV8_CREATE_TEXTURE = 0x50,
    DEV8_CREATE_VOLUME_TEXTURE = 0x54, DEV8_CREATE_CUBE_TEXTURE = 0x58, DEV8_CREATE_VERTEX_BUFFER = 0x5c, DEV8_CREATE_INDEX_BUFFER = 0x60,
    DEV8_CREATE_IMAGE_SURFACE = 0x6c, DEV8_COPY_RECTS = 0x70, DEV8_UPDATE_TEXTURE = 0x74, DEV8_SET_TRANSFORM = 0x94, DEV8_GET_VIEWPORT = 0xa4,
    DEV8_SET_RENDER_STATE = 0xc8, DEV8_GET_RENDER_STATE = 0xcc, DEV8_BEGIN_STATE_BLOCK = 0xd0, DEV8_END_STATE_BLOCK = 0xd4,
    DEV8_APPLY_STATE_BLOCK = 0xd8, DEV8_CAPTURE_STATE_BLOCK = 0xdc, DEV8_DELETE_STATE_BLOCK = 0xe0, DEV8_SET_TEXTURE = 0xf4,
    DEV8_SET_TEXTURE_STAGE_STATE = 0xfc, DEV8_GET_INFO = 0x104, DEV8_DRAW_INDEXED = 0x11c, DEV8_DRAW_UP = 0x120, DEV8_SET_VERTEX_SHADER = 0x130,
    DEV8_SET_STREAM_SOURCE = 0x14c, DEV8_SET_INDICES = 0x154
};
enum { TEX8_LEVEL_COUNT = 0x34, TEX8_LEVEL_DESC = 0x38, TEX8_SURFACE_LEVEL = 0x3c, TEX8_LOCK = 0x40, TEX8_UNLOCK = 0x44 };   /* 2D, cube, volume (Box) */
enum { SURF8_DEVICE = 0xc, SURF8_CONTAINER = 0x1c, SURF8_DESC = 0x20, SURF8_LOCK = 0x24, SURF8_UNLOCK = 0x28 };
enum { BUF8_LOCK = 0x2c, BUF8_UNLOCK = 0x30 };                                               /* vertex and index buffers */
