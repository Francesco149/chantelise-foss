/* d3dxmath.h — the matrix and vector functions of the D3DX8 linked into the exe, as they run on a processor without 3DNow! / SSE
 * (the reference: docs/findings/rhost-boot.md "CPUID"). Row vectors, right-handed; every one returns `out`. */
#pragma once
#include <stdint.h>

float *mat_mul(float *out, const float *a, const float *b);                     /* FUN_004806e0: D3DXMatrixMultiply */
float *mat_mul_transpose(float *out, const float *a, const float *b);           /* FUN_004809a9 */
float *mat_transpose(float *out, const float *m);                               /* FUN_00480929 */
float *mat_inverse(float *out, float *determinant, const float *m);             /* FUN_00480bf2: 0 = there is none, out untouched */
float *mat_scaling(float *out, float x, float y, float z);                      /* FUN_00480fb3 */
float *mat_translation(float *out, float x, float y, float z);                  /* FUN_00481043 */
float *mat_rotation_x(float *out, float angle);                                 /* FUN_004810c1 */
float *mat_rotation_y(float *out, float angle);                                 /* FUN_0048115d */
float *mat_rotation_z(float *out, float angle);                                 /* FUN_004811fa */
float *mat_rotation_axis(float *out, const float *axis, float angle);           /* FUN_0048129c */
float *mat_rotation_quat(float *out, const float *q);                           /* FUN_004813b1 */
float *mat_shadow(float *out, const float *light, const float *plane);          /* FUN_004817d4 */
float *mat_look_at(float *out, const float *eye, const float *at, const float *up);                /* FUN_004815eb: D3DXMatrixLookAtRH */
float *mat_perspective(float *out, float fov, float aspect, float from, float to);                 /* FUN_00481733: D3DXMatrixPerspectiveFovRH */
float *quat_slerp(float *out, const float *a, const float *b, float t);         /* FUN_00481eda */
float *plane_normalize(float *out, const float *p);                             /* FUN_0048211c */
float *plane_from_point(float *out, const float *point, const float *normal);   /* FUN_00482282 */
float *vec_normalize(float *out, const float *v);                               /* FUN_0047fdd7 */
float *vec_transform(float *out, const float *v, const float *m);               /* FUN_00480049: D3DXVec3Transform: 4 out */
float *vec_transform_coord(float *out, const float *v, const float *m);         /* FUN_004800e7: D3DXVec3TransformCoord */
