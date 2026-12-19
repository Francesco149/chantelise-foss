/* ground.c — src/ground.h */
#include "ground.h"
#include "gate.h"
#include "x87.h"
#include "retail_data.h"

/* a triangle (152 bytes): the mesh is stored with x negated */
typedef struct tri {
    float plane[4];
    int32_t w10[2];
    float x[3], w24, y[3], w34, z[3], w44;      /* +0x18 +0x28 +0x38 */
    float ex[3], w54, ey[3], w64, ez[3], w74;   /* +0x48 +0x58 +0x68: edge vectors */
    float lo[3], hi[3];                         /* +0x78 +0x84 */
    int32_t kind;                               /* +0x90 */
    int32_t w94;
} tri;
typedef struct mesh {
    tri t[20480];
    int32_t n, w4;
    float lo[3], hi[3];
} mesh;
_Static_assert(sizeof(tri) == 152 && sizeof(mesh) == 4 * 778248, "retail layout");

RETAIL_STATIC(0x5e1490, mesh, s_mesh, [50]);         /* (up to the count) */
RETAIL_STATIC(0x9aa1b70, int32_t, s_mesh_n, );
RETAIL_STATIC(0x50fcf0, const tri *, s_tris, );      /* the selected mesh */
RETAIL_STATIC(0x9b27418, int32_t, s_kind7_solid, );  /* 0: kind-7 triangles are skipped (lead: a switchable wall / floor) */

/* FUN_0042e010 */
uint32_t mesh_select(int32_t m) { s_tris = s_mesh[m].t; return (uint32_t)m; }

/* unordered compares fall where retail's fnstsw tests put them: hence the negations */
static int in_tri(const tri *t, float x, float z)
{
    for (int k = 0; k != 3; k++)
        if (!(((long double)z - t->z[k]) * t->ex[k] - ((long double)x - t->x[k]) * t->ez[k] >= 0.0f)) return 0;
    return 1;
}

typedef struct best { float y; int32_t tri, mesh; } best;

static void probe(const tri *t, int32_t i, int32_t m, float x, float y, float z, best *b, ground_hit *h)
{
    if (t->lo[0] > x || !(t->hi[0] >= x) || t->lo[1] > y || !(t->hi[1] >= y) || t->lo[2] > z || !(t->hi[2] >= z)) return;
    if (s_kind7_solid == 0 && t->kind == 7) return;
    if (t->kind >= 8 && t->kind <= 15) return;
    float cz = (float)((long double)z * t->plane[2]), ax = (float)((long double)x * t->plane[0]);
    float ny = t->plane[1];
    if (t->kind == 5 || t->kind == 6) {              /* water */
        if (!(((long double)y + 1.5f) * ny + t->plane[3] + ax + cz > 0.0f) || !in_tri(t, x, z)) return;
        if (ny < 0.0f || ny > 0.0f) h->water_y = (float)-(((long double)ax + t->plane[3] + cz) / ny);
        if (t->kind == 5) {
            if (!((long double)y - 1.5f >= h->water_y)) h->water = 1;
        } else h->water = 2;
        return;
    }
    if (!((long double)y * ny + t->plane[3] + ax + cz > 0.0f) || !in_tri(t, x, z)) return;
    if (!(ny < 0.0f || ny > 0.0f)) return;
    long double g = -(((long double)ax + t->plane[3] + cz) / ny);
    if (!(b->y >= g)) { b->y = (float)g; b->tri = i; b->mesh = m; }
}

/* FUN_0042ebd0 */
int32_t ground_at(float x0, float y0, float z0, ground_hit *h)
{
    best b;
    long double x = x0;
    float z = z0;
    for (int tries = 0;;) {
        float y = (float)((long double)y0 + 1.5f), nx = (float)-x;
        b.y = -10000.0f; b.tri = 0; b.mesh = 0;
        h->water = 0;
        for (int32_t m = 0; m != s_mesh_n; m++) {
            const mesh *s = &s_mesh[m];
            if (s->lo[0] > nx || !(s->hi[0] >= nx) || s->lo[2] > z || !(s->hi[2] >= z)) continue;
            mesh_select(m);
            for (int32_t i = 0; i != s->n; i++) probe(&s_tris[i], i, m, nx, y, z, &b, h);
        }
        if (tries == 0) {
            if (!((long double)y0 - 5.0f >= b.y)) break;
            x = (long double)x0 + 0.001f;
            z = z0;
            tries = 1;
            continue;
        }
        tries++;                                     /* the 2nd and 3rd answers are dropped (quirk) */
        if (tries == 3) { x = x0; z = z0; continue; }
        if (tries != 2) {
            if (b.y < -10000.0f || b.y > -10000.0f) break;
            if (tries != 4) return 0;
        }
        x = (long double)x0 + 0.001f;
        z = (float)((long double)z0 + 0.001f);
    }
    h->y = b.y; h->mesh = b.mesh; h->tri = b.tri;
    mesh_select(b.mesh);
    const tri *t = &s_tris[b.tri];
    h->n[0] = (float)((long double)t->ez[1] * t->ey[0] - (long double)t->ey[1] * t->ez[0]);
    h->n[1] = (float)((long double)t->ex[1] * t->ez[0] - (long double)t->ez[1] * t->ex[0]);
    long double n2 = (long double)t->ey[1] * t->ex[0] - (long double)t->ex[1] * t->ey[0];
    h->n[2] = (float)n2;
    long double len = x87_fsqrt((long double)h->n[1] * h->n[1] + n2 * n2 + (long double)h->n[0] * h->n[0]);
    h->n[0] = (float)(h->n[0] / len);
    h->n[1] = (float)-(h->n[1] / len);
    h->n[2] = (float)(h->n[2] / len);
    for (int k = 0; k < 4; k++) h->plane[k] = t->plane[k];
    return 1;
}

/* ---- the wall rays ---- */
RETAIL_STATIC(0x9b27468, const float, s_mesh_at, [3][20]);   /* each mesh's offset: x, y, z */
RETAIL_STATIC(0x9c5af10, const uint8_t *, s_map, );          /* the current map's record (loader.c) */
RETAIL_STATIC(0x5e1440, float, s_wall_n, [3]);               /* 0x42f5d0's last wall: its normal */
#define MAPF(o) (*(const float *)(const void *)(s_map + (o)))

static long double mag(long double v) { return !(v >= 0.0f) ? -v : v; }
static int wall_kind(const tri *t) { return !(s_kind7_solid == 0 && t->kind == 7) && t->kind != 5 && t->kind != 6 && !(t->kind >= 8 && t->kind <= 15); }
typedef struct box { float lo[3], hi[3]; } box;
static box ray_box(long double x, long double y, long double z, float dx, float dy, float dz)
{
    box b;
    long double ax = mag(dx), ay = mag(dy), az = mag(dz);
    b.hi[0] = (float)(ax + x); b.lo[0] = (float)(x - ax);
    b.hi[1] = (float)(ay + y); b.lo[1] = (float)(y - ay);
    b.hi[2] = (float)(az + z); b.lo[2] = (float)(z - az);
    return b;
}
static int mesh_off(const mesh *s, const box *b)     /* x and z only */
{ return s->lo[0] > b->hi[0] || !(s->hi[0] >= b->lo[0]) || s->lo[2] > b->hi[2] || !(s->hi[2] >= b->lo[2]); }
static int tri_off(const tri *t, const box *b)
{
    for (int k = 0; k != 3; k++) if (t->lo[k] > b->hi[k] || !(t->hi[k] >= b->lo[k])) return 1;
    return 0;
}
/* the segment p + [0, 1] d against the triangle's front -> 1 and where. tiled: 0x42f5d0's copy adds the edge terms in another order */
static int seg_tri(const tri *t, float x, float y, long double z, float dx, float dy, float dz, int tiled, long double *at)
{
    long double side = (long double)y * t->plane[1] + z * t->plane[2] + (long double)x * t->plane[0] + t->plane[3];
    float s = (float)side;
    if (!(side >= 0.0f)) return 0;
    long double into = (long double)dy * t->plane[1] + (long double)dz * t->plane[2] + (long double)dx * t->plane[0];
    if (into >= 0.0f) return 0;
    for (int k = 0; k != 3; k++) {
        long double a = ((long double)dx * t->ey[k] - (long double)dy * t->ex[k]) * (z - t->z[k]);
        long double b = ((long double)dz * t->ex[k] - (long double)dx * t->ez[k]) * ((long double)y - t->y[k]);
        long double c = ((long double)dy * t->ez[k] - (long double)dz * t->ey[k]) * ((long double)x - t->x[k]);
        if (!((tiled ? c + a + b : a + b + c) >= 0.0f)) return 0;
    }
    *at = -(s / into);
    return !(*at > 1.0f);
}

/* FUN_0042f110 */
int32_t wall_ray(float x0, float y0, float z0, float dx0, float dy, float dz, float *at, ground_hit *h)
{
    float dx = -dx0, nx = -x0, best = 1000.0f;
    box b = ray_box(nx, y0, z0, dx, dy, dz);
    int32_t bm = 0, bt = 0;
    if (s_mesh_n == 0) return 0;
    for (int32_t m = 0; m != s_mesh_n; m++) {
        const mesh *s = &s_mesh[m];
        mesh_select(m);
        float x = (float)((long double)nx + s_mesh_at[0][m]), y = (float)((long double)y0 - s_mesh_at[1][m]), z = (float)((long double)z0 - s_mesh_at[2][m]);
        if (mesh_off(s, &b)) continue;
        for (int32_t i = 0; i != s->n; i++) {
            const tri *t = &s_tris[i];
            long double u;
            if (!wall_kind(t) || tri_off(t, &b) || !seg_tri(t, x, y, z, dx, dy, dz, 0, &u)) continue;
            if (best > u) { best = (float)u; bm = m; bt = i; }
        }
    }
    if (!(best < 1000.0f || best > 1000.0f)) return 0;
    *at = best;
    h->tri = bt; h->mesh = bm;
    mesh_select(bm);
    const tri *t = &s_tris[bt];
    h->n[0] = (float)((long double)t->ez[1] * t->ey[0] - (long double)t->ey[1] * t->ez[0]);
    h->n[1] = (float)((long double)t->ex[1] * t->ez[0] - (long double)t->ez[1] * t->ex[0]);
    long double n2 = (long double)t->ey[1] * t->ex[0] - (long double)t->ex[1] * t->ey[0];
    h->n[2] = (float)n2;
    long double len = x87_fsqrt((long double)h->n[1] * h->n[1] + (long double)h->n[0] * h->n[0] + n2 * n2);
    h->n[0] = (float)(h->n[0] / len);
    h->n[1] = (float)-(h->n[1] / len);
    h->n[2] = (float)(h->n[2] / len);
    for (int k = 0; k < 4; k++) h->plane[k] = t->plane[0];   /* all four the plane's x (quirk) */
    return 1;
}

/* FUN_0042f5d0 */
int32_t wall_ray_tiled(float x0, float y0, float z0, float dx0, float dy, float dz, float *at)
{
    int one = *(const int32_t *)(const void *)s_map == 2;
    long double zl = z0, yl = y0;
    if (!one) {
        while (zl > MAPF(0x1a34)) zl = zl - MAPF(0x1a34);
        yl = yl - MAPF(0x1a70);
    }
    float dx = -dx0, nx = -x0, best = 1000.0f;
    box b = ray_box(nx, yl, zl, dx, dy, dz);
    float ny = (float)yl, nz = (float)zl;
    for (int pass = 0; pass != 2; pass++) {
        for (int32_t m = 0; m != s_mesh_n; m++) {
            const mesh *s = &s_mesh[m];
            if (one && mesh_off(s, &b)) continue;
            mesh_select(m);
            float x = (float)((long double)nx + s_mesh_at[0][m]), y = (float)((long double)ny - s_mesh_at[1][m]);
            long double z = (long double)nz - s_mesh_at[2][m];
            for (int32_t i = 0; i != s->n; i++) {
                const tri *t = &s_tris[i];
                long double u;
                if (!wall_kind(t) || (one && tri_off(t, &b)) || !seg_tri(t, x, y, z, dx, dy, dz, 1, &u)) continue;
                float *n = s_wall_n;                 /* the last one crossed, not the nearest (quirk) */
                n[0] = (float)((long double)t->ey[0] * t->ez[1] - (long double)t->ey[1] * t->ez[0]);
                n[1] = (float)((long double)t->ez[0] * t->ex[1] - (long double)t->ez[1] * t->ex[0]);
                n[2] = (float)((long double)t->ey[1] * t->ex[0] - (long double)t->ey[0] * t->ex[1]);
                if (n[0] < 0.0f || n[0] > 0.0f || n[1] < 0.0f || n[1] > 0.0f || n[2] < 0.0f || n[2] > 0.0f) {
                    long double len = x87_fsqrt((long double)n[2] * n[2] + (long double)n[1] * n[1] + (long double)n[0] * n[0]);
                    for (int k = 0; k != 3; k++) n[k] = (float)(n[k] / len);
                }
                if (best > u) best = (float)u;
            }
        }
        if (one) break;
        nz = (float)((long double)nz - MAPF(0x1a34));
    }
    if (!(best < 1000.0f || best > 1000.0f)) return 0;
    *at = best;
    return 1;
}

/* FUN_0042e060: triangles of kinds 8..15 in a map's mesh are not walls but places: one marker on each, lying on the ground below its lowest corner,
 * turned and sized by the edge between the other two */
void map_markers(void)
{
    static const struct { uint32_t what; float size; } K[8] = { { 0, 1.0f }, { 1, 1.0f }, { 2, 1.0f }, { 3, 5.0f }, { 4, 7.0f }, { 7, 0.7f }, { 14, 1.5f }, { 21, 3.0f } };
    for (int32_t m = 0; m != s_mesh_n; m++)
        for (int32_t i = 0; i != s_mesh[m].n; i++) {
            const tri *t = &s_mesh[m].t[i];
            if (t->kind < 8 || t->kind > 15) continue;
            const float *y = t->y;
            int lo, a, b;
            if (!(y[0] >= y[1]) && !(y[0] >= y[2])) { lo = 0; a = 1; b = 2; }
            else if (!(y[1] >= y[0]) && !(y[1] >= y[2])) { lo = 1; a = 0; b = 2; }
            else { lo = 2; a = 0; b = 1; }
            float at[3] = { -t->x[lo], y[lo], t->z[lo] }, down = 0.0f;
            if (wall_ray_tiled(at[0], (float)((long double)at[1] + 3.0f), at[2], 0.0f, -1000.0f, 0.0f, &down) != 0)
                at[1] = (float)(at[1] - (long double)down * 1000.0f + 3.0f);
            float yaw = (float)x87_fpatan((long double)t->x[a] - t->x[b], (long double)t->z[a] - t->z[b]);
            long double dx = (long double)t->x[b] - t->x[a], dz = (long double)t->z[b] - t->z[a];
            float h = (float)(((long double)y[a] - y[lo]) * 0.083333336f), w = (float)(x87_fsqrt(dz * dz + dx * dx) * 0.083333336f), size[3] = { w, h, w };
            uint32_t k = (uint32_t)t->kind - 8, turn;
            if (K[k].size != 1.0f) { size[0] = size[2] = (float)((long double)w * K[k].size); size[1] = (float)((long double)h * K[k].size); }
            __builtin_memcpy(&turn, &yaw, 4);
            gc4(0x42e32a, 0x4465a0u, (uint32_t)(uintptr_t)at, (uint32_t)(uintptr_t)size, turn, K[k].what);
        }
}
