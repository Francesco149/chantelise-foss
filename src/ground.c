/* ground.c — src/ground.h */
#include "ground.h"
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
