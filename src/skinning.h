/* skinning.h — a model's keyframes and its meshes (names: leads) */
#pragma once
#include <stdint.h>

void part_pose(uint32_t part, float t0, float t1, float by);   /* FUN_00401a30 (ecx; pops 12): one part's frame between its poses at t0 and t1 */
uint32_t mesh_show(uint32_t self, uint32_t mesh);      /* FUN_00405160 (ecx; pops 4): plain, or skinned the way the model asks for (+0x210) */
uint32_t mesh_plain(uint32_t self, uint32_t mesh);     /* FUN_00404720 (ecx; pops 4) */
uint32_t mesh_skinned(uint32_t self, uint32_t mesh);   /* FUN_00404790 (ecx; pops 4): the device's matrix blending, software where it has too few */
