/* d3dx_sse2.h — the linked D3DX 8.1's maths for a processor with SSE2 (src/d3dx_sse2.c): what 0x4a48a0 puts into the table. Every routine
 * takes its arguments on the stack, pops them and answers with out. A float argument comes as its bits. Matrices: float[16], by rows. */
#pragma once
#include <stdint.h>

uint32_t dx_math_sse2(uint32_t *table);                                                            /* FUN_004a48a0: table comes back */

/* static in the .c, behind the rotations and the quaternion of three angles: four sines and cosines at a time, FUN_004b7a60 and FUN_004b7b50 */
float *dx_sse2_vec2_transform(float *out, const float *v, const float *m);                         /* FUN_004abda0, slot 0 */
float *dx_sse2_vec3_transform(float *out, const float *v, const float *m);                         /* FUN_004ad4d0, 1 */
float *dx_sse2_vec4_transform(float *out, const float *v, const float *m);                         /* FUN_004ad590, 2 */
float *dx_sse2_mat_mul(float *out, const float *a, const float *b);                                /* FUN_004abf80, 3 */
float *dx_sse2_mat_mul_transpose(float *out, const float *a, const float *b);                      /* FUN_004ad800, 4 */
float *dx_sse2_vec2_transform_normal(float *out, const float *v, const float *m);                  /* FUN_004abe40, 5 */
float *dx_sse2_vec3_transform_normal(float *out, const float *v, const float *m);                  /* FUN_004ad410, 6 */
float *dx_sse2_vec3_normalize(float *out, const float *v);                                         /* FUN_004ad650, 7 */
float *dx_sse2_vec4_normalize(float *out, const float *v);                                         /* FUN_004ac5f0, 8 */
float *dx_sse2_vec2_transform_coord(float *out, const float *v, const float *m);                   /* FUN_004abde0, 9 */
float *dx_sse2_vec3_transform_coord(float *out, const float *v, const float *m);                   /* FUN_004abe80, 10 */
float dx_sse2_mat_determinant(const float *m);                                                     /* FUN_004acc50, 11 */
float *dx_sse2_plane_from_points(float *out, const float *a, const float *b, const float *c);      /* FUN_004adb20, 13 */
float *dx_sse2_vec4_cross(float *out, const float *v1, const float *v2, const float *v3);          /* FUN_004ad960, 16 */
float *dx_sse2_vec2_hermite(float *out, const float *p1, const float *t1, const float *p2, const float *t2, uint32_t s);          /* FUN_004ac9f0, 17 */
float *dx_sse2_mat_inverse(float *out, float *determinant, const float *m);                        /* FUN_004ac280, 18; determinant may be 0 */
float *dx_sse2_quat_mul(float *out, const float *a, const float *b);                               /* FUN_004ad080, 19 */
float *dx_sse2_quat_normalize(float *out, const float *q);                                         /* FUN_004ad110, 20 */
float *dx_sse2_plane_normalize(float *out, const float *p);                                        /* FUN_004ad720, 21 */
float *dx_sse2_plane_intersect_line(float *out, const float *plane, const float *v1, const float *v2);                            /* FUN_004acb90, 22 */
float *dx_sse2_quat_from_matrix(float *q, const float *m);                                         /* FUN_004ade80, 24 */
float *dx_sse2_quat_yaw_pitch_roll(float *out, uint32_t yaw, uint32_t pitch, uint32_t roll);      /* FUN_004adfa0, 25 */
float *dx_sse2_mat_shadow(float *out, const float *light, const float *plane);                     /* FUN_004adc10, 27 */
float *dx_sse2_mat_reflect(float *out, const float *plane);                                        /* FUN_004adda0, 28 */
float *dx_sse2_mat_rotation_x(float *out, uint32_t angle);                                         /* FUN_004ada10, 30 */
float *dx_sse2_mat_rotation_y(float *out, uint32_t angle);                                         /* FUN_004ada90, 31 */
float *dx_sse2_vec2_catmull_rom(float *out, const float *p1, const float *p2, const float *p3, const float *p4, uint32_t s);      /* FUN_004ac750, 47 */
float *dx_sse2_vec2_barycentric(float *out, const float *v1, const float *v2, const float *v3, uint32_t f, uint32_t g);           /* FUN_004acb30, 48 */
float *dx_sse2_vec3_hermite(float *out, const float *p1, const float *t1, const float *p2, const float *t2, uint32_t s);          /* FUN_004ac890, 49 */
float *dx_sse2_vec3_catmull_rom(float *out, const float *p1, const float *p2, const float *p3, const float *p4, uint32_t s);      /* FUN_004ac690, 50 */
float *dx_sse2_vec3_barycentric(float *out, const float *v1, const float *v2, const float *v3, uint32_t f, uint32_t g);           /* FUN_004aca80, 51 */
float *dx_sse2_vec4_hermite(float *out, const float *p1, const float *t1, const float *p2, const float *t2, uint32_t s);          /* FUN_004ac950, 52 */
float *dx_sse2_vec4_catmull_rom(float *out, const float *p1, const float *p2, const float *p3, const float *p4, uint32_t s);      /* FUN_004ac7e0, 53 */
float *dx_sse2_vec4_barycentric(float *out, const float *v1, const float *v2, const float *v3, uint32_t f, uint32_t g);           /* FUN_004acae0, 54 */
