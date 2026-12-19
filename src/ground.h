/* ground.h — the collision meshes' ground query */
#pragma once
#include <stdint.h>

typedef struct ground_hit {
    float n[3];          /* the triangle's unit normal (from its edges) */
    float y;             /* the ground's height */
    int32_t tri, mesh;
    int32_t water;       /* 1: below a kind-5 surface, 2: over / in a kind-6 one */
    float water_y;
    int32_t pad[4];      /* not written here */
    float plane[4];      /* the triangle's plane as stored */
} ground_hit;

int32_t ground_at(float x, float y, float z, ground_hit *h);   /* FUN_0042ebd0: the highest walkable triangle under (x, y + 1.5, z), retried 0.001 off
                                                                * its edges; -> 1 found (h filled), 0 */
uint32_t mesh_select(int32_t mesh);                            /* FUN_0042e010: 0x50fcf0 = the mesh's triangles; -> its EAX (mesh) */
int32_t wall_ray(float x, float y, float z, float dx, float dy, float dz, float *at, ground_hit *h);   /* FUN_0042f110: the nearest wall on
                                                                * p + [0, 1] d; -> 1 found (at; h's normal, tri, mesh, plane), 0 (both untouched) */
int32_t wall_ray_tiled(float x, float y, float z, float dx, float dy, float dz, float *at);   /* FUN_0042f5d0: the same for the camera and the
                                                                * markers; the mesh repeats along z (2 passes) unless the map record's kind is 2 */
void map_markers(void);   /* FUN_0042e060: the places marked by kind 8..15 triangles */
void tri_set(void *tri, int32_t a, int32_t b, int32_t c);   /* FUN_0042e900 */
void tris_build(int32_t skip, int32_t faces);               /* FUN_0042e380: the faces read -> the collision meshes */
int32_t collision_load(const char *path, int32_t mesh);     /* FUN_0045e6d0 */
