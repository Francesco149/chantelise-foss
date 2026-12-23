/* d3dx_sse2.c — src/d3dx_sse2.h. The maths routines the linked D3DX 8.1 puts into its table (0x532658) on a processor with SSE2 and
 * without 3DNow!, which is every x86 of today. Written by hand in SSE by their authors; their results differ from the C and x87 ones in the
 * last bits, so these are what the original computes on a modern machine.
 *
 * Bit for bit, which C arithmetic does not promise:
 *  - every arithmetic instruction is written out, the first operand first: of two NaNs the first one's payload survives, and gcc would
 *    swap the operands of an intrinsic as it likes;
 *  - rcpss / rcpps / rsqrtss are those very instructions, with retail's own refinement (their answers are the processor's own);
 *  - sums are added in retail's order;
 *  - most routines take a matrix that lies at a multiple of 16 by another path, which multiplies the other way round: the same numbers,
 *    but another NaN.
 * Every input is read before the first byte of the output is written, except where a comment says otherwise. Constants are retail's, read
 * where they lie. The callers' stacks are aligned to 4 only, hence force_align_arg_pointer. MXCSR is not touched; no MMX register. */
#include "d3dx_sse2.h"
#include "x87.h"
#include <emmintrin.h>

#define IN static inline __attribute__((always_inline, target("sse2")))
#define FN __attribute__((target("sse2"), force_align_arg_pointer))
typedef __m128 v4;

#define OP(name, insn) IN v4 name(v4 a, v4 b) { __asm__(insn " %1, %0" : "+x"(a) : "x"(b)); return a; }
OP(add4, "addps")                                    /* a op b, four lanes; a is the destination */
OP(sub4, "subps")
OP(mul4, "mulps")
OP(add1, "addss")                                    /* lane 0 only, the others are a's */
OP(sub1, "subss")
OP(mul1, "mulss")
OP(rcp1, "rcpss")                                    /* a's lanes 1 .. 3 stay, b is the argument */
OP(rsqrt1, "rsqrtss")
IN v4 rcp4(v4 a) { v4 r; __asm__("rcpps %1, %0" : "=x"(r) : "x"(a)); return r; }
#define SHUF(a, b, n) _mm_shuffle_ps(a, b, n)        /* two lanes of a, two of b */
#define SWIZ(a, n) _mm_shuffle_ps(a, a, n)
#define HIGH(a, b) _mm_movehl_ps(a, b)               /* movhlps: b's lanes 2, 3 into a's 0, 1 */

/* a <= b in lane 0, or either is a NaN (comiss, jbe) */
IN int not_above(v4 a, v4 b) { uint8_t r; __asm__("comiss %2, %1\n\tsetbe %0" : "=q"(r) : "x"(a), "x"(b) : "cc"); return r; }
/* a == b in lane 0, or either is a NaN (comiss, je) */
IN int same(v4 a, v4 b) { uint8_t r; __asm__("comiss %2, %1\n\tsete %0" : "=q"(r) : "x"(a), "x"(b) : "cc"); return r; }

#define K(va) ((const float *)(uintptr_t)(va))       /* a constant of retail's */
IN v4 quad(const void *p) { return _mm_loadu_ps(p); }
IN v4 one(const void *p) { return _mm_load_ss(p); }  /* the others 0 */
IN v4 all(const void *p) { const v4 x = one(p); return SWIZ(x, 0); }
IN v4 value(uint32_t bits) { return _mm_castsi128_ps(_mm_cvtsi32_si128((int)bits)); }   /* a float argument, as bits */
IN v4 pair(const float *p) { return _mm_loadl_pi(_mm_setzero_ps(), (const __m64 *)(const void *)p); }       /* p0, p1, 0, 0 */
IN v4 upper(v4 low, const float *p) { return _mm_loadh_pi(low, (const __m64 *)(const void *)p); }          /* low0, low1, p0, p1 */
IN v4 pairs(const float *a, const float *b) { return upper(pair(a), b); }                                  /* a0, a1, b0, b1 */
IN v4 zxy(const float *p) { return upper(one(p + 2), p); }                                                  /* p2, 0, p0, p1 */
IN void put4(float *p, v4 x) { _mm_storeu_ps(p, x); }
IN void put_low(float *p, v4 x) { _mm_storel_pi((__m64 *)(void *)p, x); }                                  /* lanes 0, 1 */
IN void put_high(float *p, v4 x) { _mm_storeh_pi((__m64 *)(void *)p, x); }                                 /* lanes 2, 3 */
IN void put1(float *p, v4 x) { _mm_store_ss(p, x); }
IN int aligned16(const void *p) { return ((uintptr_t)p & 15) == 0; }
IN void rows(v4 r[4], const float *m) { for (int i = 0; i != 4; i++) r[i] = quad(m + 4 * i); }

/* ---- vectors through a matrix ---- */
/* FUN_004abda0: D3DXVec2Transform */
FN float *dx_sse2_vec2_transform(float *out, const float *v, const float *m)
{
    const v4 r0 = quad(m), x = all(v), r1 = quad(m + 4), y = all(v + 1), r3 = quad(m + 12);
    put4(out, add4(add4(mul4(x, r0), r3), mul4(y, r1)));
    return out;
}
/* FUN_004abde0: D3DXVec2TransformCoord. The division by w goes wrong in retail: the reciprocal is refined into one register and the result is
 * multiplied by what another holds, rcp * rcp * w: nearly 1 / w, less exact than rcpps alone. No test whether w is 1 */
FN float *dx_sse2_vec2_transform_coord(float *out, const float *v, const float *m)
{
    const v4 r0 = quad(m), x = all(v), r1 = quad(m + 4), y = all(v + 1), r3 = quad(m + 12);
    const v4 h = add4(add4(mul4(x, r0), r3), mul4(y, r1));
    const v4 rough = rcp4(h);
    const v4 by = mul4(mul4(rough, rough), h);
    put_low(out, mul4(h, SWIZ(by, 0xff)));
    return out;
}
/* FUN_004abe40: D3DXVec2TransformNormal */
FN float *dx_sse2_vec2_transform_normal(float *out, const float *v, const float *m)
{
    const v4 x = all(v), r0 = quad(m), r1 = quad(m + 4), y = all(v + 1);
    put_low(out, add4(mul4(x, r0), mul4(y, r1)));
    return out;
}
/* (x, y, z, 1) through m: the tree of sums is one, the products' operands are the other way round where m is not aligned */
IN v4 point(const float *v, const float *m)
{
    const v4 x = all(v), y = all(v + 1), z = all(v + 2);
    v4 r[4];
    rows(r, m);
    if (aligned16(m)) return add4(add4(mul4(x, r[0]), mul4(y, r[1])), add4(mul4(z, r[2]), r[3]));
    return add4(add4(mul4(r[0], x), mul4(r[1], y)), add4(mul4(r[2], z), r[3]));
}
/* FUN_004ad4d0: D3DXVec3Transform */
FN float *dx_sse2_vec3_transform(float *out, const float *v, const float *m)
{
    put4(out, point(v, m));
    return out;
}
/* h divided by its own w: rcpps and one step of Newton's, three lanes written */
IN void put_divided(float *out, v4 h)
{
    const v4 rough = rcp4(h);
    const v4 error = mul4(mul4(rough, h), rough);
    const v4 by = sub4(add4(rough, rough), error);
    const v4 r = mul4(h, SWIZ(by, 0xff));
    put_low(out, r);
    put1(out + 2, HIGH(r, r));
}
/* FUN_004abe80: D3DXVec3TransformCoord. Divides always, also where w is 1 */
FN float *dx_sse2_vec3_transform_coord(float *out, const float *v, const float *m)
{
    put_divided(out, point(v, m));
    return out;
}
/* FUN_004ad410: D3DXVec3TransformNormal */
FN float *dx_sse2_vec3_transform_normal(float *out, const float *v, const float *m)
{
    const v4 x = all(v), y = all(v + 1), z = all(v + 2);
    v4 r;
    if (aligned16(m)) {
        const v4 last = mul4(z, quad(m + 8));
        r = add4(add4(mul4(x, quad(m)), mul4(y, quad(m + 4))), last);
    } else {
        const v4 sum = add4(mul4(quad(m), x), mul4(quad(m + 4), y));
        r = add4(sum, mul4(quad(m + 8), z));
    }
    put_low(out, r);
    put1(out + 2, HIGH(r, r));
    return out;
}
/* FUN_004ad590: D3DXVec4Transform */
FN float *dx_sse2_vec4_transform(float *out, const float *v, const float *m)
{
    const v4 h = quad(v), x = SWIZ(h, 0x00), y = SWIZ(h, 0x55), z = SWIZ(h, 0xaa), w = SWIZ(h, 0xff);
    v4 r[4];
    rows(r, m);
    if (aligned16(m)) put4(out, add4(add4(mul4(x, r[0]), mul4(y, r[1])), add4(mul4(z, r[2]), mul4(w, r[3]))));
    else put4(out, add4(add4(mul4(r[0], x), mul4(r[1], y)), add4(mul4(r[2], z), mul4(r[3], w))));
    return out;
}

/* ---- matrices ---- */
/* a row of a times the matrix b: ((a0 b0 + a1 b1) + a2 b2) + a3 b3, a's element first in each product */
IN v4 row(const float *a, const v4 b[4])
{
    return add4(add4(add4(mul4(all(a), b[0]), mul4(all(a + 1), b[1])), mul4(all(a + 2), b[2])), mul4(all(a + 3), b[3]));
}
IN void product(v4 r[4], const float *a, const float *b)
{
    v4 by[4];
    rows(by, b);
    for (int i = 0; i != 4; i++) r[i] = row(a + 4 * i, by);
}
/* FUN_004abf80: D3DXMatrixMultiply */
FN float *dx_sse2_mat_mul(float *out, const float *a, const float *b)
{
    v4 r[4];
    product(r, a, b);
    for (int i = 0; i != 4; i++) put4(out + 4 * i, r[i]);
    return out;
}
/* FUN_004ad800: D3DXMatrixMultiplyTranspose */
FN float *dx_sse2_mat_mul_transpose(float *out, const float *a, const float *b)
{
    v4 r[4];
    product(r, a, b);
    const v4 low01 = _mm_unpacklo_ps(r[0], r[1]), high01 = _mm_unpackhi_ps(r[0], r[1]);
    const v4 low23 = _mm_unpacklo_ps(r[2], r[3]), high23 = _mm_unpackhi_ps(r[2], r[3]);
    put_low(out, low01); put_high(out + 4, low01); put_low(out + 8, high01); put_high(out + 12, high01);
    put_low(out + 2, low23); put_high(out + 6, low23); put_low(out + 10, high23); put_high(out + 14, high23);
    return out;
}
/* FUN_004acc50: D3DXMatrixfDeterminant. Cofactors of the first row times it, the sum as (m0 + m2) - (m1 + m3) */
FN float dx_sse2_mat_determinant(const float *m)
{
    const v4 first = quad(m), b = SWIZ(quad(m + 4), 0x39), c = SWIZ(quad(m + 8), 0x39), d = quad(m + 12);
    const v4 d2 = SWIZ(d, 0x4e);
    const v4 cd = mul4(d, c), cd2 = mul4(d2, c), cd3 = mul4(c, SWIZ(d2, 0x39));
    const v4 u = mul4(sub4(SWIZ(cd3, 0x4e), cd3), SWIZ(b, 0x39));
    const v4 b1 = SWIZ(b, 0x39), b2 = SWIZ(b1, 0x39);
    v4 x = mul4(b, sub4(SWIZ(cd2, 0x39), SWIZ(cd, 0x4e)));
    const v4 y = mul4(b2, sub4(cd2, SWIZ(cd, 0x39)));
    x = add4(add4(x, u), y);
    x = mul4(x, first);
    const v4 two = add4(x, HIGH(x, x));
    float r;
    put1(&r, sub1(two, SWIZ(two, 0x01)));
    return r;
}

/* FUN_004ac280: D3DXMatrixInverse, by cofactors as in Intel's AP-928, on the matrix's columns (c1 and c3 with their halves swapped). No
 * inverse where the determinant is 0 or a NaN: 0 comes back and nothing is written. 1 / det is rcpss and one step of Newton's. The
 * determinant is written before the matrix.
 * t = the six products of two columns, lanes swapped by pairs; t_ = the same, halves swapped too. o0 .. o3 = the rows of the adjugate */
FN float *dx_sse2_mat_inverse(float *out, float *determinant, const float *m)
{
    const v4 a = pairs(m + 2, m + 6), b = pairs(m + 10, m + 14), c = pairs(m + 8, m + 12), d = pairs(m, m + 4);
    const v4 c2 = SHUF(a, b, 0x88), c3 = SHUF(b, a, 0xdd), c1 = SHUF(c, d, 0xdd), c0 = SHUF(d, c, 0x88);
    v4 o0, o1, o2, o3, t, t_;

    t = SWIZ(mul4(c3, c2), 0xb1);
    t_ = SWIZ(t, 0x4e);
    const v4 one_a = mul4(t_, c0), one_b = mul4(t, c0);              /* kept for o1 */
    o0 = sub4(mul4(c1, t_), mul4(c1, t));

    const v4 c2_ = SWIZ(c2, 0x4e);
    t = SWIZ(mul4(c1, c2), 0xb1);
    o0 = add4(mul4(c3, t), o0);
    t_ = SWIZ(t, 0x4e);
    const v4 three_a = mul4(t, c0);                                  /* kept for o3 */
    o0 = sub4(o0, mul4(c3, t_));
    const v4 three_b = mul4(t_, c0);

    const v4 c1_ = SWIZ(c1, 0x4e);
    t = SWIZ(mul4(c1_, c3), 0xb1);
    o0 = add4(mul4(c2_, t), o0);
    t_ = SWIZ(t, 0x4e);
    const v4 two_a = mul4(t, c0);                                    /* o2 */
    const v4 two_b = mul4(c2_, t_);
    const v4 two_c = mul4(t_, c0);
    o0 = sub4(o0, two_b);
    o2 = SWIZ(sub4(two_c, two_a), 0x4e);

    v4 det = mul4(c0, o0);
    det = add4(SWIZ(det, 0x4e), det);
    det = add1(SWIZ(det, 0xb1), det);

    t = SWIZ(mul4(c0, c1), 0xb1);
    t_ = SWIZ(t, 0x4e);
    o2 = add4(mul4(c3, t), o2);
    o2 = sub4(mul4(c3, t_), o2);

    const v4 u = SWIZ(mul4(c3, c0), 0xb1), u_ = SWIZ(u, 0x4e);       /* t of columns 0 and 3 */
    o2 = add4(mul4(c1, u), o2);
    o2 = sub4(o2, mul4(c1, u_));
    o1 = SWIZ(sub4(one_a, one_b), 0x4e);
    o1 = sub4(o1, mul4(u, c2_));
    o1 = add4(o1, mul4(u_, c2_));

    const v4 w = SWIZ(mul4(c0, c2_), 0xb1), w_ = SWIZ(w, 0x4e);      /* … of 0 and 2 */
    const v4 one_c = mul4(c3, w), one_d = mul4(c3, w_);
    o1 = add4(o1, one_c);
    o1 = sub4(o1, one_d);
    o3 = SWIZ(sub4(three_b, three_a), 0x4e);
    o3 = sub4(mul4(t, c2_), o3);
    o3 = sub4(o3, mul4(c2_, t_));
    o3 = sub4(o3, mul4(w, c1));
    o3 = add4(mul4(c1, w_), o3);

    if (same(det, _mm_setzero_ps())) return 0;
    if (determinant != 0) put1(determinant, det);
    const v4 rough = rcp1(det, det);
    v4 by = sub1(add1(rough, rough), mul1(det, mul1(rough, rough)));
    by = SWIZ(by, 0x00);
    put4(out, mul4(o0, by));
    put4(out + 4, mul4(o1, by));
    put4(out + 8, mul4(o2, by));
    put4(out + 12, mul4(by, o3));
    return out;
}

/* ---- quaternions ---- */
/* FUN_004ad080: D3DXQuaternionMultiply: b's x, y, z, w each times a shuffled a with its signs, summed w, x, y, z */
FN float *dx_sse2_quat_mul(float *out, const float *a, const float *b)
{
    const v4 q = quad(b), p = quad(a);
    const v4 by_w = mul4(SWIZ(q, 0xff), p);
    const v4 backwards = SWIZ(p, 0x1b);
    v4 sum = add4(by_w, mul4(_mm_xor_ps(SWIZ(q, 0x00), quad(K(0x9ea2100u))), backwards));
    const v4 second = SWIZ(backwards, 0xb1);
    sum = add4(sum, mul4(_mm_xor_ps(SWIZ(q, 0x55), quad(K(0x9ea20f0u))), second));
    sum = add4(sum, mul4(_mm_xor_ps(SWIZ(q, 0xaa), quad(K(0x9ea20e0u))), SWIZ(second, 0x1b)));
    put4(out, sum);
    return out;
}

/* ---- normalizing: 1 / sqrt by rsqrtss and one step of Newton's, k = 1/2 s (3 - n s s) ---- */
/* three of them; 0 where the squared length is under the floor (2^-46). out3: a plane's d is scaled with its normal, and read after the three
 * are written */
IN void normalize3(float *out, const float *v, uint32_t floor, uint32_t half, uint32_t three, int plane)
{
    const v4 x = one(v), y = one(v + 1), z = one(v + 2);
    const v4 least = one(K(floor));
    const v4 length = add1(add1(mul1(x, x), mul1(y, y)), mul1(z, z));
    if (!not_above(least, length)) {
        for (int i = 0; i != 3 + plane; i++) put1(out + i, _mm_setzero_ps());
        return;
    }
    const v4 three_ = one(K(three)), half_ = one(K(half));
    const v4 s = rsqrt1(length, length);
    const v4 h = mul1(half_, s);
    const v4 d = sub1(three_, mul1(mul1(length, s), s));
    const v4 k = mul1(h, d);
    put1(out, mul1(k, x));
    put1(out + 1, mul1(k, y));
    put1(out + 2, mul1(k, z));
    if (plane) put1(out + 3, mul1(k, one(v + 3)));
}
/* FUN_004ad650: D3DXVec3Normalize */
FN float *dx_sse2_vec3_normalize(float *out, const float *v)
{
    normalize3(out, v, 0x9ea2180u, 0x9ea2184u, 0x9ea2188u, 0);
    return out;
}
/* FUN_004ad720: D3DXPlaneNormalize */
FN float *dx_sse2_plane_normalize(float *out, const float *p)
{
    normalize3(out, p, 0x9ea218cu, 0x9ea2190u, 0x9ea2194u, 1);
    return out;
}
/* four of them; no floor: a length of 0 gives NaNs. Here the value is the first operand of the last product, not k */
IN void normalize4(float *out, const float *v, uint32_t half, uint32_t three)
{
    const v4 x = one(v), y = one(v + 1), z = one(v + 2), w = one(v + 3);
    const v4 length = add1(add1(mul1(x, x), mul1(y, y)), add1(mul1(z, z), mul1(w, w)));
    const v4 s = rsqrt1(y, length);
    const v4 squared = mul1(s, s);
    const v4 d = sub1(one(K(three)), mul1(length, squared));
    const v4 k = mul1(mul1(d, one(K(half))), s);
    put1(out, mul1(x, k));
    put1(out + 1, mul1(y, k));
    put1(out + 2, mul1(z, k));
    put1(out + 3, mul1(w, k));
}
/* FUN_004ac5f0: D3DXVec4Normalize */
FN float *dx_sse2_vec4_normalize(float *out, const float *v)
{
    normalize4(out, v, 0x5353b0u, 0x5353c0u);
    return out;
}
/* FUN_004ad110: D3DXQuaternionNormalize */
FN float *dx_sse2_quat_normalize(float *out, const float *q)
{
    normalize4(out, q, 0x535560u, 0x535570u);
    return out;
}

/* ---- planes ---- */
/* FUN_004adb20: D3DXPlaneFromPoints: the unit normal of (a - c) x (a - b) and -(normal . a). The vectors are loaded as (z, 0, x, y) */
FN float *dx_sse2_plane_from_points(float *out, const float *a, const float *b, const float *c)
{
    const v4 pa = zxy(a), pc = zxy(c), pb = zxy(b);
    const v4 ac = sub4(pa, pc), ab = sub4(pa, pb);
    const v4 three = quad(K(0x5355c0u));
    v4 n = sub4(mul4(SWIZ(ac, 0x78), SWIZ(ab, 0x63)), mul4(SWIZ(ab, 0x78), SWIZ(ac, 0x63)));
    const v4 half = quad(K(0x5355d0u));
    const v4 turned = SWIZ(pa, 0x0e);
    const v4 squares = mul4(n, n);
    const v4 sum = add4(squares, HIGH(squares, squares));
    const v4 length = add1(sum, SWIZ(sum, 0x01));
    const v4 s = rsqrt1(length, length);
    const v4 d = sub1(three, mul1(mul1(length, s), s));
    const v4 k = mul1(mul1(half, s), d);
    n = mul4(n, SWIZ(k, 0x00));
    const v4 dot = mul4(turned, n);
    put4(out, n);
    const v4 high = HIGH(length, dot);
    const v4 both = add1(dot, add1(high, SWIZ(dot, 0x55)));
    put1(out + 3, _mm_xor_ps(both, quad(K(0x5355b0u))));
    return out;
}
/* FUN_004acb90: D3DXPlaneIntersectLine. 0, and nothing written, where the line lies along the plane (or a NaN) */
FN float *dx_sse2_plane_intersect_line(float *out, const float *plane, const float *v1, const float *v2)
{
    const v4 p = quad(plane), a = zxy(v1), b = zxy(v2);
    const v4 pz = SWIZ(p, 0x4e);                     /* (p2, p3, p0, p1) */
    const v4 ap = mul4(a, pz), bp = mul4(pz, b);
    const v4 ap_high = HIGH(ap, ap), bp_high = HIGH(bp, bp);
    v4 at_a = add4(ap, ap_high), at_b = add4(bp, bp_high);
    at_a = add1(at_a, SHUF(ap_high, at_a, 0x55));
    at_b = add1(at_b, SHUF(bp_high, at_b, 0x55));
    const v4 apart = sub1(at_a, at_b);
    at_a = add1(at_a, SWIZ(p, 0xff));
    if (same(apart, one(K(0x9e9fe80u)))) return 0;
    const v4 rough = rcp1(apart, apart);
    const v4 by = sub1(add1(rough, rough), mul1(mul1(apart, rough), rough));
    const v4 t = SWIZ(mul1(at_a, by), 0x00);
    const v4 r = add4(a, mul4(t, sub4(b, a)));
    put_high(out, r);
    put1(out + 2, r);
    return out;
}

/* ---- vectors ---- */
/* FUN_004ad960: D3DXVec4Cross */
FN float *dx_sse2_vec4_cross(float *out, const float *v1, const float *v2, const float *v3)
{
    const v4 c = quad(v3), b = SWIZ(quad(v2), 0x39), a = SWIZ(quad(v1), 0x39);
    const v4 c2 = SWIZ(c, 0x4e);
    const v4 t = mul4(SWIZ(c2, 0x39), b), u = mul4(c2, b), w = mul4(b, c);
    const v4 first = mul4(sub4(SWIZ(t, 0x4e), t), SWIZ(a, 0x39));
    const v4 a1 = SWIZ(a, 0x39), a2 = SWIZ(a1, 0x39);
    const v4 second = mul4(a, sub4(SWIZ(u, 0x39), SWIZ(w, 0x4e)));
    v4 r = add4(second, first);
    r = add4(r, mul4(a2, sub4(u, SWIZ(w, 0x39))));
    put4(out, _mm_xor_ps(r, quad(K(0x5355a0u))));
    return out;
}
/* (b - a) f + a + (c - a) g */
IN v4 barycentric(v4 a, v4 b, v4 c, uint32_t f, uint32_t g)
{
    const v4 first = SWIZ(value(f), 0), second = SWIZ(value(g), 0);
    return add4(add4(mul4(sub4(b, a), first), a), mul4(sub4(c, a), second));
}
/* FUN_004acb30: D3DXVec2BaryCentric */
FN float *dx_sse2_vec2_barycentric(float *out, const float *v1, const float *v2, const float *v3, uint32_t f, uint32_t g)
{
    const v4 zero = _mm_setzero_ps();
    put_high(out, barycentric(upper(zero, v1), upper(zero, v2), upper(zero, v3), f, g));
    return out;
}
/* FUN_004aca80: D3DXVec3BaryCentric */
FN float *dx_sse2_vec3_barycentric(float *out, const float *v1, const float *v2, const float *v3, uint32_t f, uint32_t g)
{
    const v4 r = barycentric(zxy(v1), zxy(v2), zxy(v3), f, g);
    put1(out + 2, r);
    put_high(out, r);
    return out;
}
/* FUN_004acae0: D3DXVec4BaryCentric */
FN float *dx_sse2_vec4_barycentric(float *out, const float *v1, const float *v2, const float *v3, uint32_t f, uint32_t g)
{
    put4(out, barycentric(quad(v1), quad(v2), quad(v3), f, g));
    return out;
}

/* ---- splines ---- */
/* the four weights at s, one a lane: c1 s + c0 + c2 s^2 + c3 s^3, the constants' lanes. Hermite's constant term is added to lane 0 only */
IN v4 weights(uint32_t s, uint32_t c1, uint32_t c0, uint32_t c2, uint32_t c3, int low)
{
    const v4 x = value(s), square = mul1(x, x), cube = mul1(x, square);
    v4 w = mul4(SWIZ(x, 0), quad(K(c1)));
    const v4 second = mul4(SWIZ(square, 0), quad(K(c2)));
    w = low ? add1(w, one(K(c0))) : add4(w, quad(K(c0)));
    const v4 third = mul4(SWIZ(cube, 0), quad(K(c3)));
    return add4(add4(w, second), third);
}
#define HERMITE(s) weights(s, 0x535440u, 0x535420u, 0x535430u, 0x535410u, 1)
#define CATMULL(s) weights(s, 0x535400u, 0x5353e0u, 0x5353f0u, 0x5353d0u, 0)
/* two components: the four points two to a register */
IN void spline2(float *out, const float *p1, const float *p2, const float *p3, const float *p4, v4 w)
{
    const v4 late = SHUF(w, w, 0xfa), early = SWIZ(w, 0x50);
    v4 r = mul4(pairs(p1, p2), early);
    r = add4(r, mul4(pairs(p3, p4), late));
    put_low(out, add4(r, HIGH(r, r)));
}
IN v4 blend(v4 p1, v4 p2, v4 p3, v4 p4, v4 w)
{
    const v4 r = add4(mul4(p1, SWIZ(w, 0x00)), mul4(p2, SWIZ(w, 0x55)));
    return add4(add4(r, mul4(p3, SWIZ(w, 0xaa))), mul4(p4, SWIZ(w, 0xff)));
}
IN void spline3(float *out, const float *p1, const float *p2, const float *p3, const float *p4, v4 w)
{
    const v4 r = blend(zxy(p1), zxy(p2), zxy(p3), zxy(p4), w);
    put_high(out, r);
    put1(out + 2, r);
}
/* FUN_004ac9f0: D3DXVec2Hermite(out, position, tangent, position, tangent, s) */
FN float *dx_sse2_vec2_hermite(float *out, const float *p1, const float *t1, const float *p2, const float *t2, uint32_t s)
{
    spline2(out, p1, t1, p2, t2, HERMITE(s));
    return out;
}
/* FUN_004ac750: D3DXVec2CatmullRom */
FN float *dx_sse2_vec2_catmull_rom(float *out, const float *p1, const float *p2, const float *p3, const float *p4, uint32_t s)
{
    spline2(out, p1, p2, p3, p4, CATMULL(s));
    return out;
}
/* FUN_004ac890: D3DXVec3Hermite */
FN float *dx_sse2_vec3_hermite(float *out, const float *p1, const float *t1, const float *p2, const float *t2, uint32_t s)
{
    spline3(out, p1, t1, p2, t2, HERMITE(s));
    return out;
}
/* FUN_004ac690: D3DXVec3CatmullRom */
FN float *dx_sse2_vec3_catmull_rom(float *out, const float *p1, const float *p2, const float *p3, const float *p4, uint32_t s)
{
    spline3(out, p1, p2, p3, p4, CATMULL(s));
    return out;
}
/* FUN_004ac950: D3DXVec4Hermite */
FN float *dx_sse2_vec4_hermite(float *out, const float *p1, const float *t1, const float *p2, const float *t2, uint32_t s)
{
    const v4 w = HERMITE(s);
    put4(out, blend(quad(p1), quad(t1), quad(p2), quad(t2), w));
    return out;
}
/* FUN_004ac7e0: D3DXVec4CatmullRom */
FN float *dx_sse2_vec4_catmull_rom(float *out, const float *p1, const float *p2, const float *p3, const float *p4, uint32_t s)
{
    const v4 w = CATMULL(s);
    put4(out, blend(quad(p1), quad(p2), quad(p3), quad(p4), w));
    return out;
}

/* ---- sine and cosine, four at a time (the method of Cephes): n = |a| 2 / pi rounded by adding 2^23, the quarter turns taken off a in
 * four parts of pi / 2, two polynomials, the quadrant from n's lowest bits. Each lane of retail's constants is its own ---- */
IN v4 bits_and(v4 a, uint32_t mask) { return _mm_and_ps(a, quad(K(mask))); }
IN v4 and_word(v4 a, v4 mask) { return _mm_castsi128_ps(_mm_and_si128(_mm_castps_si128(a), _mm_castps_si128(mask))); }
IN v4 add_word(v4 a, v4 b) { return _mm_castsi128_ps(_mm_add_epi32(_mm_castps_si128(a), _mm_castps_si128(b))); }
IN v4 sub_word(v4 a, v4 b) { return _mm_castsi128_ps(_mm_sub_epi32(_mm_castps_si128(a), _mm_castps_si128(b))); }
IN v4 shift_word(v4 a, int n) { return _mm_castsi128_ps(_mm_slli_epi32(_mm_castps_si128(a), n)); }
IN v4 either(v4 mask, v4 set, v4 clear) { return _mm_or_ps(_mm_and_ps(mask, set), _mm_andnot_ps(mask, clear)); }
/* 0x4b7a60 (cited in the header: a FUN_ here would take these lines away from the rotations' planted changes): the rotations'. Both polynomials run side by side in one register, over (r, r^2, r, r^2) of the first two lanes: of an angle
 * broadcast into all four comes (cos, sin, cos, sin). The four lanes take pi / 2's parts off in four different orders */
IN v4 cos_sin(v4 angle)
{
    const v4 magnitude = and_word(angle, quad(K(0x535aa0u))), sign = and_word(angle, quad(K(0x535a90u)));
    const v4 big = quad(K(0x535a60u));
    const v4 rounded = add4(mul4(magnitude, quad(K(0x535a80u))), big);
    const v4 n = sub4(rounded, big);
    v4 part = mul4(quad(K(0x535a70u)), n);
    v4 r = sub4(magnitude, part);
    for (int i = 0; i != 3; i++) {
        part = SWIZ(part, 0x39);
        r = sub4(r, part);
    }
    const v4 square = mul4(r, r);
    const v4 whole = bits_and(rounded, 0x535a50u);
    const v4 odd = bits_and(whole, 0x535a40u);
    const v4 minus_sin = _mm_xor_ps(shift_word(bits_and(sub_word(whole, odd), 0x535a30u), 30), sign);
    const v4 minus_cos = shift_word(bits_and(add_word(whole, odd), 0x535a30u), 30);
    const v4 swap = _mm_cmpneq_ps(shift_word(odd, 30), _mm_setzero_ps());
    v4 p = mul4(quad(K(0x535a20u)), square);
    p = mul4(add4(p, quad(K(0x535a10u))), square);
    p = mul4(add4(p, quad(K(0x535a00u))), square);
    p = add4(p, quad(K(0x5359f0u)));
    p = add4(mul4(p, _mm_unpacklo_ps(r, square)), quad(K(0x5359e0u)));
    const v4 other = _mm_andnot_ps(swap, p);
    const v4 chosen = _mm_or_ps(_mm_and_ps(swap, p), SWIZ(other, 0xb1));
    return _mm_xor_ps(chosen, _mm_unpacklo_ps(minus_cos, minus_sin));
}
/* 0x4b7b50: the quaternion's: each lane's own sine and cosine */
IN void sines_cosines(v4 angle, v4 *sines, v4 *cosines)
{
    const v4 magnitude = and_word(angle, quad(K(0x535be0u))), sign = and_word(angle, quad(K(0x535bd0u)));
    const v4 big = quad(K(0x535b70u));
    const v4 rounded = add4(mul4(magnitude, quad(K(0x535bc0u))), big);
    const v4 n = sub4(rounded, big);
    v4 r = sub4(magnitude, mul4(quad(K(0x535bb0u)), n));
    r = sub4(r, mul4(quad(K(0x535ba0u)), n));
    r = sub4(r, mul4(quad(K(0x535b90u)), n));
    r = sub4(r, mul4(quad(K(0x535b80u)), n));
    const v4 square = mul4(r, r);
    const v4 whole = bits_and(rounded, 0x535b40u);
    const v4 odd = bits_and(whole, 0x535b30u);
    const v4 minus_sin = _mm_xor_ps(shift_word(bits_and(sub_word(whole, odd), 0x535b20u), 30), sign);
    const v4 minus_cos = shift_word(bits_and(add_word(whole, odd), 0x535b20u), 30);
    const v4 swap = _mm_cmpneq_ps(shift_word(odd, 30), _mm_setzero_ps());
    v4 s = mul4(quad(K(0x535b60u)), square), c = mul4(quad(K(0x535b50u)), square);
    s = mul4(add4(s, quad(K(0x535b10u))), square);
    c = mul4(add4(c, quad(K(0x535b00u))), square);
    s = mul4(add4(s, quad(K(0x535af0u))), square);
    c = mul4(add4(c, quad(K(0x535ae0u))), square);
    s = mul4(add4(s, quad(K(0x535ad0u))), r);
    c = add4(mul4(add4(c, quad(K(0x535ac0u))), square), quad(K(0x535ab0u)));
    *sines = _mm_xor_ps(either(swap, c, s), minus_sin);
    *cosines = _mm_xor_ps(either(swap, s, c), minus_cos);
}

/* FUN_004ada10: D3DXMatrixRotationX */
FN float *dx_sse2_mat_rotation_x(float *out, uint32_t angle)
{
    const v4 cs = cos_sin(SWIZ(value(angle), 0));
    const v4 first = quad(K(0x9ea21d0u)), negate = quad(K(0x9ea21b0u)), last = quad(K(0x9ea21c0u));   /* (1,0,0,0), (-0,0,0,0), (0,0,0,1) */
    put4(out, first);
    put1(out + 4, last);
    put_low(out + 5, cs);
    put_low(out + 7, last);
    put1(out + 11, last);
    put_low(out + 9, _mm_xor_ps(SWIZ(cs, 0x11), negate));
    put4(out + 12, last);
    return out;
}
/* FUN_004ada90: D3DXMatrixRotationY */
FN float *dx_sse2_mat_rotation_y(float *out, uint32_t angle)
{
    const v4 cs = cos_sin(SWIZ(value(angle), 0));
    const v4 mask = quad(K(0x9ea2210u)), negate = quad(K(0x9ea2200u));
    const v4 kept = _mm_and_ps(SWIZ(cs, 0x50), mask);                /* (c, 0, s, 0) */
    put4(out, _mm_xor_ps(negate, kept));
    put4(out + 4, quad(K(0x9ea21f0u)));
    put4(out + 8, SWIZ(kept, 0x46));
    put4(out + 12, quad(K(0x9ea21e0u)));
    return out;
}
/* FUN_004adfa0: D3DXQuaternionRotationYawPitchRoll */
FN float *dx_sse2_quat_yaw_pitch_roll(float *out, uint32_t yaw, uint32_t pitch, uint32_t roll)
{
    const v4 low = _mm_unpacklo_ps(value(pitch), value(roll)), high = _mm_unpacklo_ps(one(K(0x9ea22c0u)), value(yaw));
    const v4 half = mul4(SHUF(low, high, 0x11), quad(K(0x9ea22b0u)));  /* (roll, pitch, yaw, 0) / 2 */
    v4 s, c;
    sines_cosines(half, &s, &c);
    const v4 both = SHUF(s, c, 0x00);
    v4 a = SWIZ(both, 0x8a);
    v4 b = SHUF(s, c, 0x99);
    v4 first = a;
    a = SWIZ(a, 0x8a);
    v4 d = SWIZ(b, 0xa8);
    b = SWIZ(b, 0xf7);
    first = mul4(first, b);
    a = mul4(a, SWIZ(b, 0x51));
    first = mul4(first, d);
    a = mul4(a, SWIZ(d, 0x01));
    put4(out, add4(first, _mm_xor_ps(a, quad(K(0x9ea22a0u)))));
    return out;
}

/* ---- matrices from a quaternion's or a plane's side ---- */
#define W8(va) (*(uint8_t *)(uintptr_t)(va))
#define SHADOW_MADE 0x9ea0280u                       /* bits 1, 2: the two vectors below are filled */
#define SHADOW_HALF 0x9ea0260u
#define SHADOW_THREE 0x9ea0270u
/* FUN_004adc10: D3DXMatrixShadow(out, light, plane): dot(n, light) 1 - n light, n the plane by its normal's length. A normal of length 0 (or a
 * NaN) is not divided: the register that holds the squared length is used for the plane. 1/2 and 3 are made vectors the first time the
 * division runs, into globals */
FN float *dx_sse2_mat_shadow(float *out, const float *light, const float *plane)
{
    const v4 p = quad(plane);
    const v4 masked = _mm_and_ps(quad(K(0x535620u)), p);             /* x, y, z */
    const v4 squares = mul4(masked, masked);
    const v4 sum = add4(squares, HIGH(_mm_setzero_ps(), squares));
    v4 n = add1(SWIZ(sum, 0x01), sum);                               /* (x^2 + y^2 + z^2, x^2 + z^2, …) */
    if (!same(n, _mm_setzero_ps())) {
        uint8_t made = W8(SHADOW_MADE);
        v4 half, three;
        if ((made & 1) == 0) {
            made |= 1;
            half = one(K(0x9ea2220u));
            W8(SHADOW_MADE) = made;
            put4((float *)(uintptr_t)SHADOW_HALF, half);
        } else half = quad(K(SHADOW_HALF));
        if ((made & 2) == 0) {
            made |= 2;
            three = one(K(0x9ea2224u));
            W8(SHADOW_MADE) = made;
            put4((float *)(uintptr_t)SHADOW_THREE, three);
        } else three = quad(K(SHADOW_THREE));
        const v4 s = rsqrt1(n, n);
        const v4 t = mul1(mul1(n, s), s);
        const v4 h = mul1(half, s);
        n = mul4(p, SWIZ(mul1(h, sub1(three, t)), 0x00));
    }
    const v4 l = quad(light);
    const v4 minus = _mm_xor_ps(quad(K(0x5355e0u)), n);
    const v4 each = mul4(n, l);
    const v4 two = add4(each, HIGH(each, each));
    const v4 odd = SWIZ(two, 0x01);
    const v4 sum4 = add1(two, odd);
    const v4 dot = SWIZ(sum4, 0x00);
    const v4 row1 = add4(mul4(SWIZ(minus, 0x55), l), _mm_and_ps(quad(K(0x5355f0u)), dot));
    const v4 row2 = add4(mul4(SWIZ(minus, 0xaa), l), _mm_and_ps(quad(K(0x535600u)), dot));
    const v4 row3 = add4(mul4(SWIZ(minus, 0xff), l), _mm_and_ps(quad(K(0x535610u)), dot));
    const v4 row0 = add1(mul4(SWIZ(minus, 0x00), l), dot);
    put4(out, row0);
    put4(out + 4, row1);
    put4(out + 8, row2);
    put4(out + 12, row3);
    return out;
}
/* FUN_004adda0: D3DXMatrixReflect: 1 - 2 n n, n the plane by its normal's length. A normal of length 0 gives NaNs */
FN float *dx_sse2_mat_reflect(float *out, const float *plane)
{
    const v4 p = quad(plane);
    const v4 masked = _mm_and_ps(quad(K(0x5356a0u)), p);
    const v4 squares = mul4(masked, masked);
    const v4 three = one(K(0x535680u)), half = one(K(0x535690u));
    const v4 sum = add4(squares, HIGH(squares, squares));
    const v4 length = add1(sum, SWIZ(sum, 0x01));                    /* x^2 + z^2 first: shadow's adds y^2 first */
    const v4 minus_two = quad(K(0x535670u));
    const v4 s = rsqrt1(length, length);
    const v4 d = sub1(three, mul1(mul1(length, s), s));
    const v4 n = mul4(p, SWIZ(mul1(mul1(half, s), d), 0x00));
    const v4 by = mul4(minus_two, n);
    const v4 row0 = add4(mul4(SWIZ(n, 0x00), by), quad(K(0x535660u)));
    const v4 row3 = add4(mul4(SWIZ(n, 0xff), by), quad(K(0x535630u)));
    const v4 row2 = add4(mul4(SWIZ(n, 0xaa), by), quad(K(0x535640u)));
    const v4 row1 = add4(mul4(by, SWIZ(n, 0x55)), quad(K(0x535650u)));
    put4(out, row0);
    put4(out + 4, row1);
    put4(out + 8, row2);
    put4(out + 12, row3);
    return out;
}

/* FUN_004ade80: D3DXQuaternionRotationMatrix, the one routine of the set in x87. Trace over 0 (or a NaN): from the trace; else from the
 * largest of the diagonal. The diagonal is copied at the start; the rest is read as it is needed, between the writes of q */
float *dx_sse2_quat_from_matrix(float *q, const float *m)
{
    typedef long double ld;
    const ld trace = x87_adds(x87_adds(m[0], &m[5]), &m[10]);
    uint32_t diagonal[3];
    for (int i = 0; i != 3; i++) diagonal[i] = ((const uint32_t *)(const void *)m)[5 * i];
    const float *d = (const float *)(const void *)diagonal;
    if (!((ld)*K(0x9ea227cu) >= trace)) {
        const ld root = x87_muls(x87_fsqrt(x87_adds(trace, K(0x9ea2280u))), K(0x9ea2284u));
        const ld quarter = *K(0x9ea2288u);
        q[3] = (float)root;
        const ld by = quarter / root;
        q[0] = (float)(x87_subs(m[6], &m[9]) * by);
        q[1] = (float)(x87_subs(m[8], &m[2]) * by);
        q[2] = (float)(x87_subs(m[1], &m[4]) * by);
        return q;
    }
    int i = d[1] > d[0];
    i = d[i] >= d[2] ? i : 2;
    const int32_t *next = (const int32_t *)(uintptr_t)0x9ea2270u;    /* 1, 2, 0 */
    const int j = next[i], k = next[j];
    const ld root = x87_muls(x87_fsqrt(x87_subs(x87_subs(x87_adds(*K(0x9ea2290u), &d[i]), &d[j]), &d[k])), K(0x9ea2294u));
    const ld quarter = *K(0x9ea2298u);
    q[i] = (float)root;
    const ld by = quarter / root;
    q[j] = (float)(x87_adds(m[4 * i + j], &m[4 * j + i]) * by);
    q[k] = (float)(x87_adds(m[4 * k + i], &m[4 * i + k]) * by);
    q[3] = (float)(x87_subs(m[4 * j + k], &m[4 * k + j]) * by);
    return q;
}

/* ---- the table ---- */
/* FUN_004a48a0: the 34 slots, each the entry of one routine here; the other 23 keep what they have */
uint32_t dx_math_sse2(uint32_t *table)
{
    static const struct { uint8_t slot; uint32_t va; } own[34] = {
        { 28, 0x4adda0u }, {  0, 0x4abda0u }, { 13, 0x4adb20u }, { 27, 0x4adc10u }, { 11, 0x4acc50u }, { 48, 0x4acb30u }, { 47, 0x4ac750u },
        { 17, 0x4ac9f0u }, { 54, 0x4acae0u }, { 53, 0x4ac7e0u }, { 52, 0x4ac950u }, { 51, 0x4aca80u }, { 50, 0x4ac690u }, { 49, 0x4ac890u },
        { 18, 0x4ac280u }, { 22, 0x4acb90u }, { 25, 0x4adfa0u }, { 24, 0x4ade80u }, { 31, 0x4ada90u }, { 30, 0x4ada10u }, { 19, 0x4ad080u },
        { 20, 0x4ad110u }, { 16, 0x4ad960u }, { 21, 0x4ad720u }, {  8, 0x4ac5f0u }, {  7, 0x4ad650u }, { 10, 0x4abe80u }, {  9, 0x4abde0u },
        {  6, 0x4ad410u }, {  5, 0x4abe40u }, {  4, 0x4ad800u }, {  3, 0x4abf80u }, {  2, 0x4ad590u }, {  1, 0x4ad4d0u },
    };
    for (int i = 0; i != 34; i++) table[own[i].slot] = own[i].va;
    return (uint32_t)(uintptr_t)table;
}
