/* xfile.h — freeing a loaded model (the 0x2f0-byte records 0x9e69d30..0x9e6d7f0, and others; names: leads). Layouts: only
 * the fields these functions touch are known. Replace only under rhost: they Release device objects. */
#pragma once
#include <stdint.h>

uint32_t model_free(uint32_t model);          /* FUN_00405530 (ecx): the frame tree's meshes, then the tree + the aligned block; → 0 */
uint32_t model_release_meshes(uint32_t model);   /* FUN_00405550 (ecx): 0x4055c0 on the root frame (model +0x204 → +4); → 0 */
uint32_t model_free_tree(uint32_t model);     /* FUN_00405570 (ecx): 0x402770 + delete on +0x204 (then 0), delete the aligned block +0x2e4; → 0 */
uint32_t frame_release_meshes(uint32_t frame);   /* FUN_004055c0 (ecx): per mesh with +0x20 set: Release +0, +0x48 = 4; child, then siblings; → 0 */
uint32_t tree_free(uint32_t tree);            /* FUN_00402770 (ecx): the root frame (+4) and +0 deleted, not the tree itself */
void mesh_free(uint32_t mesh);                /* FUN_00401710 (ecx): its arrays, textures and device objects, then the next mesh (+0x18) */
void frame_free(uint32_t frame);              /* FUN_00401950 (ecx): its keys and mesh, the child (+0x134) and sibling (+0x130) frames */
int32_t model_load(uint32_t model, const char *path, uint32_t a, uint32_t b);   /* FUN_00404330 (ecx; recet lead model_render_loader_state):
                                               * path -> model +4, its directory -> 0x539c28 (the textures' prefix); -> 0, < 0 failed */
uint32_t model_render_state(uint32_t model, uint32_t dev);   /* FUN_00404480 (ecx; pops 4): the render states + vertex shader constant 1 every model is drawn with; -> 0 */
void model_projection(uint32_t model);        /* FUN_004043f0 (ecx): a vertex-shader model (+0x204): the projection: SetTransform, and transposed -> constants 2..5 */
int32_t model_shaders(uint32_t model);        /* FUN_004040a0 (ecx): the 4 vertex shaders of its kind (+0x2ec) -> +0x214 */
int32_t model_open(uint32_t model, uint32_t dev);   /* FUN_00402820 (ecx; pops 4): the .x file model +4 -> a frame tree at +0x204; < 0: failed */
uint32_t tree_init(uint32_t tree);            /* FUN_00402750 (ecx) */
uint32_t frame_init(uint32_t frame);          /* FUN_00401820 (ecx): three identity matrices, the rest 0 */
int32_t frame_bind_bones(uint32_t frame, uint32_t tree);   /* FUN_00402b60 (ecx; pops 4): each skinned mesh's bone -> that frame's +0xc4 matrix */
uint32_t model_drop_tree(uint32_t model);     /* FUN_00405620 (ecx) */
int32_t tree_bounds(uint32_t tree);           /* FUN_00402580 (ecx): the vertices' mean -> +0xc, the radius -> +0x18 */
uint32_t frame_add_child(uint32_t frame, uint32_t child);   /* FUN_00402230 (ecx; pops 4): after the first child; -> child */
uint32_t tree_find(uint32_t tree, uint32_t name);   /* FUN_004027c0 (ecx; pops 4): the frame of that name, 0 */
int32_t xobj_parse(uint32_t frame, uint32_t obj, uint32_t tree, uint32_t opt, uint32_t model);     /* FUN_00402bf0 (ecx; pops 16): one .x object into the frame */
int32_t xobj_animset(uint32_t frame, uint32_t obj, uint32_t tree, uint32_t opt, uint32_t model);   /* FUN_004033b0 (the same) */
int32_t xobj_anim(uint32_t frame, uint32_t obj, uint32_t tree, uint32_t opt, uint32_t model);      /* FUN_00403540: a frame's key lists +0x108 .. +0x124 */
int32_t frame_sum(uint32_t frame, uint32_t parent, uint32_t sum, uint32_t n);          /* FUN_00402280 (ecx; pops 12): adds its vertices and children's */
int32_t frame_farthest(uint32_t frame, uint32_t parent, uint32_t from, uint32_t d2);   /* FUN_004023f0 (ecx; pops 12): the largest distance squared */
uint32_t mesh_init(uint32_t mesh);            /* FUN_004016c0 (ecx) */
uint32_t frame_add_mesh(uint32_t frame, uint32_t mesh);   /* FUN_00402270 (ecx; pops 4): first in its list; -> mesh */
uint32_t tree_add_anim(uint32_t tree, uint32_t frame);    /* FUN_004027a0 (ecx; pops 4): first in +8; -> frame */
uint32_t frame_find(uint32_t frame, uint32_t name);       /* FUN_004021b0 (ecx; pops 4): the frame of that name in the subtree, 0 */
int32_t mesh_skin(uint32_t model, uint32_t mesh);         /* FUN_00403ef0 (ecx; pops 4) */
int32_t mesh_load(uint32_t frame, uint32_t obj, uint32_t opt, uint32_t model);   /* FUN_00402ed0 (ecx; pops 12) */
void texture_load(uint32_t rec, const char *name);        /* FUN_0045e4b0 */
int32_t map_mesh_load(uint32_t *rec, const char *path);   /* FUN_0045efa0 */
