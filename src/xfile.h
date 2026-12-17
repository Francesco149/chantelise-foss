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
