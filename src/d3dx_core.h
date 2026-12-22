/* d3dx_core.h — the core of the linked D3DX 8.1: vertex formats and their conversion, ID3DXBuffer, which processor this is, the table of math functions.
 * Objects: src/d3dx.h. self = the object (thiscall in retail). */
#pragma once
#include "d3dx.h"

/* vertex formats */
uint32_t dx_fvf_size(uint32_t fvf);                                  /* FUN_00483536: D3DXGetFVFVertexSize */
dx_fvf *dx_fvf_init(dx_fvf *self, uint32_t fvf);                     /* FUN_0048374d; pops 4 */
uint32_t dx_fvf_stride(uint32_t fvf);                                /* FUN_00485567 */
uint32_t dx_fvf_union(uint32_t a, uint32_t b);                       /* FUN_004911e4: a format that holds what either has */
void dx_fvf_texcoord_sizes(const dx_fvf *self, uint32_t *sizes);     /* FUN_00483871: 8 of them, in bytes; pops 4 */
void dx_put_normal(const dx_fvf *self, uint32_t vertex, const uint32_t *normal);   /* FUN_00483815; pops 8 */
void dx_put_index(const dx_fvf *self, uint32_t vertex, uint32_t index);            /* FUN_00483831: the matrix indices, where the last weight would be; pops 8 */
void dx_put_uv(const dx_fvf *self, uint32_t vertex, const uint32_t *uv);           /* FUN_0049505e: the first texture coordinates; pops 8 */
dx_converter *dx_converter_init(dx_converter *self, uint32_t from, uint32_t to);   /* FUN_004851d4; pops 8 */
void dx_convert(const dx_converter *self, const uint8_t *from, uint8_t *to);       /* FUN_0048533c: one vertex; pops 8 */
uint32_t dx_bounding_sphere(const uint8_t *points, uint32_t n, uint32_t fvf, float *centre, float *radius);   /* FUN_0048557d: D3DXComputeBoundingSphere */

/* arrays */
void dx_construct(uint32_t at, uint32_t size, int32_t n, uint32_t constructor);    /* FUN_00483be3 */
uint32_t dx_no_constructor(uint32_t self);                           /* FUN_00483c8e */

/* ID3DXBuffer */
uint32_t dx_create_buffer(uint32_t size, uint32_t *out);             /* FUN_004834e3: D3DXCreateBuffer */
dx_buffer *dx_buffer_ctor(dx_buffer *self);                          /* FUN_00494bdb */
void dx_buffer_dtor(dx_buffer *self);                                /* FUN_00494963 */
uint32_t dx_buffer_init(dx_buffer *self, uint32_t size);             /* FUN_00494978; pops 4 */
uint32_t dx_buffer_delete(dx_buffer *self, uint32_t flags);          /* FUN_00494b78: 1 = the object's memory too; pops 4 */
uint32_t dx_buffer_release(dx_buffer *self);                         /* FUN_004949ab */
uint32_t dx_buffer_pointer(const dx_buffer *self);                   /* FUN_004949cb */

/* the processor and the system */
uint32_t dx_registry(uint32_t type, uint32_t name, uint32_t data, uint32_t room);  /* FUN_004945db: a value of HKLM\Software\Microsoft\Direct3D -> 1 */
uint32_t dx_cpu_mmx(void);                                           /* FUN_00494637 */
int32_t dx_use_mmx(void);                                            /* FUN_0049465c */
uint32_t dx_cpu_sse(void);                                           /* FUN_0049472d: 4 SSE, 8 SSE2 */
uint32_t dx_cpu_feature(uint32_t feature);                           /* FUN_004947d2: 6 SSE, 7 3DNow!, 10 SSE2 (IsProcessorFeaturePresent's numbers) */
void dx_debug_mute(uint32_t on);                                     /* FUN_00494cd2 */

/* the math table (DX_MATH_TABLE; the C functions: src/d3dxmath.c) */
uint32_t dx_math_init(uint32_t choose);                              /* FUN_00494886: 0 = the C functions, else what the processor is best at */
uint32_t dx_math_x87(uint32_t *table);                               /* FUN_004a5107 */
uint32_t dx_transform_normal(uint32_t out, uint32_t v, uint32_t m);  /* FUN_004800fa: D3DXVec3TransformNormal, through the table */
uint32_t dx_transform_normal_first(uint32_t out, uint32_t v, uint32_t m);          /* FUN_004800ed: what its slot holds before the first call */
float *dx_transform_normal_x87(float *out, const float *v, const float *m);        /* FUN_004a4dd4: … and after it */
typedef struct dx_transformation { uint32_t out, scaling_centre, scaling_rotation, scaling, rotation_centre, rotation, translation; } dx_transformation;
uint32_t dx_transformation_matrix(const dx_transformation *a);       /* FUN_004814d8: D3DXMatrixTransformation, through the table */
uint32_t dx_transformation_matrix_first(const dx_transformation *a); /* FUN_004814c7 */
float *dx_transformation_matrix_c(float *out, const float *scaling_centre, const float *scaling_rotation, const float *scaling,
                                  const float *rotation_centre, const float *rotation, const float *translation);   /* FUN_00482b53 */
