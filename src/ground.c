/* ground.c — src/ground.h */
#include "ground.h"
#include "gate.h"
#include "event.h"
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

/* ---- the collision mesh from a map's .x file (batch 19) ---- */
typedef struct face { int32_t v[3], kind; uint8_t flag[4]; } face;
RETAIL_STATIC(0x9a51b70, float, s_vert, [10240][3]);
RETAIL_STATIC(0x9a6fb70, face, s_face, [10240]);
_Static_assert(sizeof(face) == 20, "retail layout");
#define HALF 10240                                   /* a mesh record holds each triangle twice: for the queries, and from here on for its bounds */

static void span(const float *v, float *lo, float *hi)
{
    *lo = v[0]; if (*lo > v[1]) *lo = v[1]; if (*lo > v[2]) *lo = v[2];
    *hi = v[0]; if (!(*hi >= v[1])) *hi = v[1]; if (!(*hi >= v[2])) *hi = v[2];
}

/* FUN_0042e900: the corners (b and c swapped), a box 10 wider (30 up), the edges, the plane */
void tri_set(void *to, int32_t a, int32_t b, int32_t c)
{
    tri *t = to;
    const int32_t v[3] = { a, c, b };
    for (int k = 0; k != 3; k++) { t->x[k] = s_vert[v[k]][0]; t->y[k] = s_vert[v[k]][1]; t->z[k] = s_vert[v[k]][2]; }
    span(t->x, &t->lo[0], &t->hi[0]); span(t->y, &t->lo[1], &t->hi[1]); span(t->z, &t->lo[2], &t->hi[2]);
    for (int k = 0; k != 3; k++) { t->lo[k] = (float)((long double)t->lo[k] - 10.0f); t->hi[k] = (float)((long double)t->hi[k] + (k == 1 ? 30.0f : 10.0f)); }
    /* the first edge and the second's z stay unrounded for the plane */
    long double x0 = (long double)t->x[1] - t->x[0], y0 = (long double)t->y[1] - t->y[0], z0 = (long double)t->z[1] - t->z[0];
    t->ex[0] = (float)x0; t->ey[0] = (float)y0; t->ez[0] = (float)z0;
    float x1 = (float)((long double)t->x[2] - t->x[1]), y1 = (float)((long double)t->y[2] - t->y[1]);
    long double z1 = (long double)t->z[2] - t->z[1];
    t->ex[1] = x1; t->ey[1] = y1; t->ez[1] = (float)z1;
    t->ex[2] = (float)((long double)t->x[0] - t->x[2]); t->ey[2] = (float)((long double)t->y[0] - t->y[2]); t->ez[2] = (float)((long double)t->z[0] - t->z[2]);
    float nx = (float)(y1 * z0 - z1 * y0), ny = (float)(z1 * x0 - x1 * z0);
    long double nz = x1 * y0 - y1 * x0;
    t->plane[0] = nx; t->plane[1] = ny; t->plane[2] = (float)nz;
    t->plane[3] = (float)-(nz * t->z[0] + (long double)nx * t->x[0] + (long double)ny * t->y[0]);
    *(float *)(void *)&t->w10[0] = (float)(nz * nz + (long double)ny * ny + (long double)nx * nx);
}

/* all three corners on one side of 0 along an axis (0: x, 2: z) */
static int beyond(const face *f, int axis, int above)
{
    for (int k = 0; k != 3; k++) { float p = s_vert[f->v[k]][axis]; if (above ? !(p > 0.0f) : p >= 0.0f) return 0; }
    return 1;
}
/* FUN_0042e380: the faces into up to four more meshes, one per quarter of the map; a face that crosses goes into each it touches */
void tris_build(int32_t skip, int32_t n)
{
    if (skip != 0) return;
    for (int q = 0; q != 4; q++) {
        mesh *m = &s_mesh[s_mesh_n];
        int32_t kept = 0;
        m->n = 0;
        for (int32_t i = 0; i != n; i++) {
            const face *f = &s_face[i];
            if (f->kind == 4) continue;
            if (f->kind >= 8 && f->kind <= 15) { if (q != 0) continue; }   /* places (map_markers): the first quarter only */
            else if (beyond(f, 0, !(q & 1)) || beyond(f, 2, q < 2)) continue;
            tri *all = &m->t[HALF + kept];
            tri_set(all, f->v[0], f->v[1], f->v[2]);
            all->kind = f->kind;
            for (int k = 0; k != 3; k++) ((uint8_t *)&all->w94)[k] = f->flag[k];
            tri_set(&m->t[m->n], f->v[0], f->v[1], f->v[2]);
            m->t[m->n++].kind = f->kind;
            kept++;
        }
        m->w4 = kept;
        const tri *t = &m->t[HALF];
        m->lo[0] = m->hi[0] = t->x[0]; m->lo[2] = m->hi[2] = t->z[0];
        for (int32_t i = 0; i < n; i++, t++)         /* n, not `kept`: what earlier maps left behind them counts too (quirk) */
            for (int k = 0; k != 6; k++) {
                float v = k < 3 ? t->x[k] : t->z[k - 3], *lo = &m->lo[k < 3 ? 0 : 2], *hi = &m->hi[k < 3 ? 0 : 2];
                if (*lo > v) *lo = v;
                if (!(*hi >= v)) *hi = v;
            }
        if (m->n > 0) s_mesh_n++;
    }
    char *b = g_gate.buf(0x42e380u);
    gc3(0x42e8d3, 0x4c238fu, (uint32_t)(uintptr_t)b, 0x50fcf4u, (uint32_t)s_mesh_n);
    gc3(0x42e8e1, 0x457d20u, 35, 32, (uint32_t)(uintptr_t)b);
}

#define AT(p) ((uint32_t)(uintptr_t)(p))
static int is(const char *p, uint32_t what, int32_t n) { return str_prefix(p, (const char *)(uintptr_t)what, n) != 0; }
static const char *past(const char *p, char c) { while (*p != c) p++; return p + 1; }
/* a material's name says what its faces are */
static int32_t material(const char *p)
{
    static const struct { uint32_t name; uint8_t n, kind; } K[17] = {
        { 0x52aa04, 4, 5 }, { 0x52a9fc, 4, 1 }, { 0x52a9f4, 6, 7 }, { 0x52a9ec, 4, 7 }, { 0x52a9e4, 5, 6 }, { 0x52a9dc, 4, 2 }, { 0x52a9d4, 5, 2 }, { 0x52a9d0, 3, 3 }, { 0x52a9c8, 5, 4 },
        { 0x52a9c0, 4, 8 }, { 0x52a9b8, 7, 15 }, { 0x52a9b0, 7, 10 }, { 0x52a9a8, 7, 11 }, { 0x52a9a0, 6, 13 }, { 0x52a998, 4, 12 }, { 0x52a98c, 8, 14 }, { 0x52a984, 4, 9 },
    };
    for (int i = 0; i != 17; i++) if (is(p, K[i].name, K[i].n)) return K[i].kind;
    return 0;
}

/* FUN_0045e6d0: reads the .x text line by line (its layout is taken for granted) -> 1, 0: no such file */
int32_t collision_load(const char *path, int32_t k)
{
    enum { TOP = -1, FRAME, SKIP, ROW0, ROW3 = 5, MESH, VERTS, VERTEX, FACES, FACE, MATS, LIST, NAME };
    char *line = g_gate.buf(0x45e6d0u);
    float mat[16], v[3];
    uint32_t out[4], rot[16];
    int32_t s = TOP, nvert = 0, vi = 0, verts = 0, vbase = 0, nface = 0, fi = 0, faces = 0, fbase = 0, stage = 0, nlist = 0, most = 0, names = 0, kinds[256];
    for (int i = 0; i != 10240; i++) s_face[i].kind = 0;
    uint32_t f = gc2(0x45e72c, 0x4c2341u, AT(path), 0x52aa34u);
    if (f == 0) return 0;
    for (uint32_t site = 0x45e759; gc3(site, 0x4c291eu, AT(line), 512, f) != 0; site = 0x45ef30) {
        const char *p = line;
        if (*p == 13 || *p == 10) continue;
        while (*p == ' ') p++;
        if (s == TOP || s == FRAME) { if (str_prefix((const char *)(uintptr_t)0x52aa2cu, p, 6)) s++; }
        else if (s == SKIP) s = ROW0;
        else if (s <= ROW3) {
            for (int i = 0; i != 4; i++) { mat[4 * (s - ROW0) + i] = (float)gcf1(0x45e80a, 0x4c2813u, AT(p)); if (i != 3) p = past(p, ','); }
            s++;
        } else if (s == MESH) { if (str_prefix((const char *)(uintptr_t)0x52aa24u, p, 5)) s = VERTS; }
        else if (s == VERTS) {
            nvert = (int32_t)gc1(0x45e938, 0x4c28ebu, AT(p));
            vi = 0; s = VERTEX;
            if (is(path, 0x52aa0cu, 22)) {  /* this one map is modelled lying down */
                gc2(0x45e97a, 0x48115du, AT(rot), 0x3fc90fdbu); gc3(0x45e991, 0x4806e0u, AT(mat), AT(rot), AT(mat));
                gc2(0x45e9a3, 0x4811fau, AT(rot), 0x40490fdbu); gc3(0x45e9ba, 0x4806e0u, AT(mat), AT(rot), AT(mat));
            }
        } else if (s == VERTEX) {
            for (int i = 0; i != 3; i++) { v[i] = (float)gcf1(0x45e9d0, 0x4c2813u, AT(p)); p = past(p, ';'); }
            gc3(0x45ea1b, 0x480049u, AT(out), AT(v), AT(mat));   /* D3DXVec3Transform (lead) */
            __builtin_memcpy(s_vert[verts++], out, 12);
            if (++vi == nvert) s = FACES;
        } else if (s == FACES) {
            nface = (int32_t)gc1(0x45ea7b, 0x4c28ebu, AT(p));
            if (nface > 0) { fi = 0; s = FACE; s_mesh[k].w4 = nface; }
        } else if (s == FACE) {
            p = past(p, ';');
            for (int i = 0; i != 3; i++) { s_face[faces].v[i] = (int32_t)gc1(0x45ead9, 0x4c28ebu, AT(p)) + vbase; p = past(p, ','); }
            faces++;
            if (++fi >= nface) { fi = 0; s = MATS; vbase += vi; }
        } else if (s == MATS) { s = LIST; stage = 0; }
        else if (s == LIST) {                        /* the number of materials, of entries, then a material per face */
            for (int eol = 0; !eol;) {
                int32_t n = (int32_t)gc1(0x45eb6e, 0x4c28ebu, AT(p));
                while (*p != ';' && *p != ',' && *p != 13 && *p != 10) p++;
                p++;
                if (*p == 13 || *p == 10 || *p == ' ') eol = 1;
                if (stage == 0) stage = 1;
                else if (stage == 1) {
                    stage = 2; nlist = n; names = 0; most = 0;
                    for (int i = 0; i != nface; i++) s_face[fbase + i].kind = 0;
                } else {
                    if (most < n) most = n;
                    s_face[fbase + fi].kind = n;
                    if (++fi >= nlist) { s = NAME; break; }
                }
            }
        } else {
            kinds[names++] = material(past(p, '{'));
            if (most != 0) { most--; continue; }
            for (int i = 0; i != nface; i++) s_face[fbase + i].kind = kinds[s_face[fbase + i].kind];
            fbase += nface; fi = 0; s = FRAME;
        }
    }
    gc1(0x45ef48, 0x4c216fu, f);
    gc3(0x45ef5c, 0x42e380u, 0, (uint32_t)faces, 4 * (uint32_t)k);   /* (the third argument is not read) */
    return 1;
}
