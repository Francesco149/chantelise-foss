/* d3dxmath.c — src/d3dxmath.h. Retail reaches each through a table of pointers (0x532658) that the first call fills for the
 * processor it runs on (0x494886: src/d3dx_core.c dx_math_init). What retail keeps in an x87
 * register between two operations is a long double here, what it stores is a float: the order of the sums is retail's too.
 * The C and x87 routines are here. Where the table holds the processor's SSE2 one (src/d3dx_sse2.c), the public function runs that:
 * retail's is `jmp [slot]`. */
#include "d3dxmath.h"
#include "d3dx_sse2.h"
#include "gate.h"
#include "x87.h"
#include <string.h>

#define W(a) (*(uint32_t *)(uintptr_t)(a))
#define P(x) ((uint32_t)(uintptr_t)(x))
typedef long double ld;

/* the first call of all: the table still names the small function that has it filled */
static void ready(uint32_t site, uint32_t slot, uint32_t lazy) { if (W(slot) == lazy) gc1(site, 0x494886u, 1); }
static uint32_t bits(float f) { uint32_t u; memcpy(&u, &f, 4); return u; }

static void fsincos(ld x, float *sine, float *cosine)
{
    ld s, c;
    __asm__("fsincos" : "=t"(c), "=u"(s) : "0"(x));
    *cosine = (float)c;
    *sine = (float)s;
}
static float *identity(float *m)
{
    for (int i = 0; i != 16; i++) m[i] = i % 5 == 0 ? 1.0f : 0.0f;
    return m;
}
/* FUN_0047fb66 */
static int near_to(float a, float b)
{
    const ld d = (ld)a - b;
    return d >= -1.1920928955078125e-07f && d <= 1.1920928955078125e-07f;
}

static ld cell(const float *r, const float *b, int c)   /* a row with a column: the sum of the even terms and the odd */
{
    return ((ld)r[0] * b[c] + (ld)r[2] * b[c + 8]) + ((ld)r[1] * b[c + 4] + (ld)r[3] * b[c + 12]);
}
/* FUN_004806e0 */
float *mat_mul(float *out, const float *a, const float *b)
{
    float x[16], y[16];
    ready(0x4806d5, 0x532664u, 0x4806d3u);
    if (W(0x532664u) == 0x4abf80u) return dx_sse2_mat_mul(out, a, b);
    memcpy(x, a, 64); memcpy(y, b, 64);
    for (int i = 0; i != 16; i++) out[i] = (float)cell(x + (i & 12), y, i & 3);
    return out;
}
/* FUN_004809a9 */
float *mat_mul_transpose(float *out, const float *a, const float *b)
{
    float x[16], y[16];
    ready(0x48099e, 0x532668u, 0x48099cu);
    if (W(0x532668u) == 0x4ad800u) return dx_sse2_mat_mul_transpose(out, a, b);
    memcpy(x, a, 64); memcpy(y, b, 64);
    for (int i = 0; i != 16; i++) out[(i & 3) * 4 + i / 4] = (float)cell(x + (i & 12), y, i & 3);
    return out;
}
/* FUN_00480929 */
float *mat_transpose(float *out, const float *m)
{
    float x[16];
    ready(0x48091e, 0x5326ecu, 0x48091cu);
    memcpy(x, m, 64);
    for (int i = 0; i != 16; i++) out[(i & 3) * 4 + i / 4] = x[i];
    return out;
}

/* FUN_00480bf2: the cofactors, from the six 2 x 2 minors of columns 0, 1 (f) and of 2, 3 (g) */
float *mat_inverse(float *out, float *determinant, const float *m)
{
    float c[16];
    ready(0x480be7, 0x5326a0u, 0x480be5u);
    if (W(0x5326a0u) == 0x4ac280u) return dx_sse2_mat_inverse(out, determinant, m);
    const float f01 = (float)((ld)m[5] * m[0] - (ld)m[4] * m[1]), f02 = (float)((ld)m[9] * m[0] - (ld)m[8] * m[1]);
    const float f03 = (float)((ld)m[13] * m[0] - (ld)m[12] * m[1]), f12 = (float)((ld)m[9] * m[4] - (ld)m[8] * m[5]);
    const float f13 = (float)((ld)m[13] * m[4] - (ld)m[12] * m[5]), f23 = (float)((ld)m[13] * m[8] - (ld)m[12] * m[9]);
    c[15] = (float)(((ld)m[2] * f12 - (ld)m[6] * f02) + (ld)m[10] * f01);
    c[14] = (float)(((ld)m[6] * f03 - (ld)m[14] * f01) - (ld)m[2] * f13);
    c[13] = (float)(((ld)m[2] * f23 - (ld)m[10] * f03) + (ld)m[14] * f02);
    c[12] = (float)(((ld)m[10] * f13 - (ld)m[14] * f12) - (ld)m[6] * f23);
    c[11] = (float)(((ld)f02 * m[7] - (ld)f01 * m[11]) - (ld)f12 * m[3]);
    c[10] = (float)(((ld)f13 * m[3] - (ld)f03 * m[7]) + (ld)f01 * m[15]);
    c[9] = (float)(((ld)f03 * m[11] - (ld)f02 * m[15]) - (ld)f23 * m[3]);
    c[8] = (float)(((ld)f23 * m[7] - (ld)f13 * m[11]) + (ld)f12 * m[15]);
    const float g01 = (float)((ld)m[2] * m[7] - (ld)m[6] * m[3]), g02 = (float)((ld)m[2] * m[11] - (ld)m[10] * m[3]);
    const ld g03 = (ld)m[2] * m[15] - (ld)m[14] * m[3], g12 = (ld)m[6] * m[11] - (ld)m[10] * m[7];
    const ld g13 = (ld)m[6] * m[15] - (ld)m[14] * m[7], g23 = (ld)m[10] * m[15] - (ld)m[14] * m[11];
    c[3] = (float)(((ld)g02 * m[5] - (ld)g01 * m[9]) - g12 * m[1]);
    c[2] = (float)((g13 * m[1] - g03 * m[5]) + (ld)g01 * m[13]);
    c[1] = (float)((g03 * m[9] - (ld)g02 * m[13]) - g23 * m[1]);
    c[0] = (float)((g23 * m[5] - g13 * m[9]) + g12 * m[13]);
    c[7] = (float)((g12 * m[0] - (ld)g02 * m[4]) + (ld)g01 * m[8]);
    c[6] = (float)((g03 * m[4] - (ld)g01 * m[12]) - g13 * m[0]);
    c[5] = (float)((g23 * m[0] - g03 * m[8]) + (ld)g02 * m[12]);
    c[4] = (float)((g13 * m[8] - g12 * m[12]) - g23 * m[4]);
    const ld det = (((ld)c[3] * m[12] + (ld)c[2] * m[8]) + (ld)c[1] * m[4]) + (ld)c[0] * m[0];
    if (determinant != 0) *determinant = (float)det;
    const float by = (float)(1.0f / det);
    uint32_t bits;
    memcpy(&bits, &by, 4);
    if ((bits & 0x7f800000u) == 0x7f800000u) return 0;
    for (int i = 0; i != 16; i++) out[i] = (float)((ld)c[i] * by);
    return out;
}

/* FUN_00480fb3 */
float *mat_scaling(float *out, float x, float y, float z)
{
    ready(0x480f87, 0x5326dcu, 0x480f85u);
    identity(out);
    out[0] = x; out[5] = y; out[10] = z;
    return out;
}
/* FUN_00481043 */
float *mat_translation(float *out, float x, float y, float z)
{
    ready(0x481017, 0x5326c0u, 0x481015u);
    identity(out);
    out[12] = x; out[13] = y; out[14] = z;
    return out;
}
/* FUN_004810c1 */
float *mat_rotation_x(float *out, float angle)
{
    float s, c;
    ready(0x4810a7, 0x5326d0u, 0x4810a5u);
    if (W(0x5326d0u) == 0x4ada10u) return dx_sse2_mat_rotation_x(out, bits(angle));
    fsincos(angle, &s, &c);
    identity(out);
    out[5] = c; out[6] = s; out[9] = -s; out[10] = c;
    return out;
}
/* FUN_0048115d */
float *mat_rotation_y(float *out, float angle)
{
    float s, c;
    ready(0x481143, 0x5326d4u, 0x481141u);
    if (W(0x5326d4u) == 0x4ada90u) return dx_sse2_mat_rotation_y(out, bits(angle));
    fsincos(angle, &s, &c);
    identity(out);
    out[0] = c; out[2] = -s; out[8] = s; out[10] = c;
    return out;
}
/* FUN_004811fa */
float *mat_rotation_z(float *out, float angle)
{
    float s, c;
    ready(0x4811e0, 0x5326d8u, 0x4811deu);
    fsincos(angle, &s, &c);
    identity(out);
    out[0] = c; out[1] = s; out[4] = -s; out[5] = c;
    return out;
}

/* FUN_0047fdd7: 1 / sqrt from a table of lines (0x534340: slope, start), by the exponent's parity and the mantissa's top */
float *vec_normalize(float *out, const float *v)
{
    uint32_t e, part;
    float line, scale;
    ready(0x47fdcc, 0x532674u, 0x47fdcau);
    if (W(0x532674u) == 0x4ad650u) return dx_sse2_vec3_normalize(out, v);
    const ld square = ((ld)v[0] * v[0] + (ld)v[1] * v[1]) + (ld)v[2] * v[2];
    const float len = (float)square;
    memcpy(&e, &len, 4);
    if (e == 0) { memset(out, 0, 12); return out; }
    const float off = (float)(square - 1.0f);
    memcpy(&part, &off, 4);
    if ((part & 0x7fffffffu) <= 0x3727c5acu) {       /* within 1e-5 of 1 already */
        if (out != v) memmove(out, v, 12);
        return out;
    }
    part = (e & 0xffffffu) | 0x3f000000u;
    memcpy(&line, &part, 4);
    part = (0xbeffffffu - e) >> 1 & 0xff800000u;
    memcpy(&scale, &part, 4);
    const float *t = (const float *)(uintptr_t)(0x534340u + (e >> 12 & 0xff8u));
    const ld by = ((ld)line * t[0] + t[1]) * scale;
    const ld x = v[0] * by, y = v[1] * by, z = v[2] * by;
    out[0] = (float)x; out[1] = (float)y; out[2] = (float)z;
    return out;
}

/* FUN_0048129c */
float *mat_rotation_axis(float *out, const float *axis, float angle)
{
    float s, c, v[3];
    ready(0x48127e, 0x532700u, 0x48127cu);
    fsincos(angle, &s, &c);
    const float one = (float)(1.0f - (ld)c);
    memcpy(v, axis, 12);
    gc2(0x4812de, 0x47fdd7u, P(v), P(v));            /* vec_normalize */
    const ld x = v[0], y = v[1], z = v[2];
    const float xy = (float)(y * x * one), ys = (float)(y * s);
    const ld zs = z * s, xs = x * s, zx = z * x * one, yz = y * z * one;
    identity(out);
    out[0] = (float)(x * x * one + c);
    out[1] = (float)(xy + zs);
    out[2] = (float)(zx - y * s);
    out[4] = (float)(xy - zs);
    out[5] = (float)(y * y * one + c);
    out[6] = (float)(xs + yz);
    out[8] = (float)(ys + zx);
    out[9] = (float)(yz - xs);
    out[10] = (float)(z * z * one + c);
    return out;
}
/* FUN_004813b1 */
float *mat_rotation_quat(float *out, const float *q)
{
    ready(0x4813a6, 0x5326f0u, 0x4813a4u);
    const ld x = q[0], y = q[1], z = q[2], w = q[3];
    const float x2 = (float)(x * 2.0f), y2 = (float)(y * 2.0f);
    const ld z2 = z * 2.0f, xw = x2 * w, yw = y2 * w, zw = z2 * w, zz = z2 * z;
    const float xx = (float)(x2 * x), xy = (float)(y2 * x), xz = (float)(z2 * x), yy = (float)(y2 * y), yz = (float)(z2 * y);
    const float left = (float)(1.0f - (ld)xx);
    identity(out);
    out[0] = (float)(1.0f - (ld)yy - zz);
    out[1] = (float)(xy + zw);
    out[2] = (float)(xz - yw);
    out[4] = (float)(xy - zw);
    out[5] = (float)(1.0f - (ld)xx - zz);
    out[6] = (float)(yz + xw);
    out[8] = (float)(xz + yw);
    out[9] = (float)(yz - xw);
    out[10] = (float)((ld)left - yy);
    return out;
}

/* FUN_0048211c */
float *plane_normalize(float *out, const float *p)
{
    ready(0x482111, 0x5326acu, 0x48210fu);
    if (W(0x5326acu) == 0x4ad720u) return dx_sse2_plane_normalize(out, p);
    const float len = (float)(((ld)p[0] * p[0] + (ld)p[1] * p[1]) + (ld)p[2] * p[2]);
    if (near_to(len, 1.0f)) {
        if (out != p) memmove(out, p, 16);
        return out;
    }
    if (len > 1.1754943508222875e-38f) {
        const ld by = 1.0f / x87_fsqrt(len);
        for (int i = 0; i != 4; i++) out[i] = (float)(by * p[i]);
    } else memset(out, 0, 16);
    return out;
}
/* FUN_00482282 */
float *plane_from_point(float *out, const float *point, const float *normal)
{
    ready(0x482277, 0x532688u, 0x482275u);
    memmove(out, normal, 12);
    out[3] = (float)-(((ld)point[1] * normal[1] + (ld)point[2] * normal[2]) + (ld)point[0] * normal[0]);
    return out;
}
/* FUN_004817d4 */
float *mat_shadow(float *out, const float *light, const float *plane)
{
    float p[4];
    ready(0x4817c9, 0x5326c4u, 0x4817c7u);
    if (W(0x5326c4u) == 0x4adc10u) return dx_sse2_mat_shadow(out, light, plane);
    gc2(0x482e14, 0x48211cu, P(p), P(plane));        /* plane_normalize */
    const float l[4] = { light[0], light[1], light[2], light[3] };
    const ld dot = (((ld)p[1] * l[1] + (ld)p[0] * l[0]) + (ld)p[3] * l[3]) + (ld)p[2] * l[2];
    for (int r = 0; r != 4; r++)
        for (int c = 0; c != 4; c++) out[4 * r + c] = r == c ? (float)(-(ld)p[r] * l[c] + dot) : (float)(-(ld)p[r] * l[c]);
    return out;
}

/* FUN_004815eb: z from what is looked at to the eye, x across, y up */
float *mat_look_at(float *out, const float *eye, const float *at, const float *up)
{
    float z[3], x[3], t[3];
    for (int i = 0; i != 3; i++) z[i] = (float)((ld)eye[i] - at[i]);
    gc2(0x48161b, 0x47fdd7u, P(z), P(z));
    t[0] = (float)((ld)z[2] * up[1] - (ld)z[1] * up[2]);
    t[1] = (float)((ld)z[0] * up[2] - (ld)z[2] * up[0]);
    t[2] = (float)((ld)z[1] * up[0] - (ld)z[0] * up[1]);
    memcpy(x, t, 12);
    gc2(0x481665, 0x47fdd7u, P(x), P(x));
    const ld y0 = (ld)z[1] * x[2] - (ld)z[2] * x[1], y1 = (ld)z[2] * x[0] - (ld)z[0] * x[2], y2 = (ld)z[0] * x[1] - (ld)z[1] * x[0];
    const ld ex = eye[0], ey = eye[1], ez = eye[2];
    out[0] = x[0]; out[4] = x[1]; out[8] = x[2];
    out[12] = (float)-((x[0] * ex + x[1] * ey) + x[2] * ez);
    out[1] = (float)y0; out[5] = (float)y1; out[9] = (float)y2;
    out[13] = (float)-((y0 * ex + y1 * ey) + y2 * ez);
    out[2] = z[0]; out[6] = z[1]; out[10] = z[2];
    out[14] = (float)-((z[0] * ex + z[1] * ey) + z[2] * ez);
    out[3] = 0; out[7] = 0; out[11] = 0; out[15] = 1.0f;
    return out;
}
/* FUN_00481733 */
float *mat_perspective(float *out, float fov, float aspect, float from, float to)
{
    float s, c;
    const float half = (float)((ld)fov * 0.5f);
    fsincos(half, &s, &c);
    const ld high = (ld)c / s, deep = to / ((ld)from - to);
    memset(out, 0, 64);
    out[0] = (float)(high / aspect);
    out[5] = (float)high;
    out[10] = (float)deep;
    out[11] = -1.0f;
    out[14] = (float)(deep * from);
    return out;
}

/* FUN_00481eda */
float *quat_slerp(float *out, const float *a, const float *b, float t)
{
    ready(0x481eb8, 0x5326e4u, 0x481eb6u);
    ld pa = 1.0f - (ld)t, pb = t;
    const ld dot = (((ld)a[0] * b[0] + (ld)b[2] * a[2]) + (ld)b[1] * a[1]) + (ld)b[3] * a[3];
    const float sign = dot >= 0.0f ? 1.0f : -1.0f;
    const ld cosine = sign * dot;
    const float cf = (float)cosine;
    if (1.0f - cosine > 1.1920928955078125e-07f) {
        const ld sine = x87_fsqrt(1.0f - cosine * cosine);
        const float angle = (float)x87_fpatan(sine, cf), by = (float)(1.0f / sine);
        pa = x87_fsin(angle * pa) * by;
        pb = x87_fsin((ld)angle * t) * by;
    }
    pb *= sign;
    for (int i = 0; i != 4; i++) out[i] = (float)(pa * a[i] + pb * b[i]);
    return out;
}

/* FUN_00480049 */
float *vec_transform(float *out, const float *v, const float *m)
{
    ld r[4];
    ready(0x48003e, 0x53265cu, 0x48003cu);
    if (W(0x53265cu) == 0x4ad4d0u) return dx_sse2_vec3_transform(out, v, m);
    for (int i = 0; i != 4; i++) r[i] = (((ld)v[0] * m[i] + (ld)v[1] * m[i + 4]) + (ld)v[2] * m[i + 8]) + m[i + 12];
    for (int i = 0; i != 4; i++) out[i] = (float)r[i];
    return out;
}
/* FUN_004800e7 */
float *vec_transform_coord(float *out, const float *v, const float *m)
{
    ld r[4];
    ready(0x4800dc, 0x532680u, 0x4800dau);
    if (W(0x532680u) == 0x4abe80u) return dx_sse2_vec3_transform_coord(out, v, m);
    for (int i = 0; i != 4; i++) r[i] = (((ld)v[0] * m[i] + (ld)v[1] * m[i + 4]) + (ld)v[2] * m[i + 8]) + m[i + 12];
    for (int i = 0; i != 3; i++) out[i] = (float)r[i];
    const float w = (float)r[3];
    if (!near_to(w, 1.0f)) {
        const ld by = 1.0f / (ld)w;
        for (int i = 0; i != 3; i++) out[i] = (float)(by * out[i]);
    }
    return out;
}
