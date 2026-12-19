/* posing.h — an animated model posed and drawn (names: leads) */
#pragma once
#include <stdint.h>

uint32_t model_pose(uint32_t self, uint32_t from, uint32_t to, uint32_t t);   /* FUN_00404570 (ecx; pops 12): each part between its two keys, by t */
uint32_t model_place(uint32_t self, int32_t first);   /* FUN_004052a0 (ecx; pops 4): the matrices; the ten points "point_NN" after `first` into the actor */
uint32_t model_show(uint32_t self);                   /* FUN_004054f0 (ecx) */
uint32_t parts_show(uint32_t self, uint32_t frame, uint32_t faces);   /* FUN_004051f0 (ecx; pops 8): a frame's meshes and its children's */
uint32_t frame_matrices(uint32_t frame, uint32_t parent);   /* FUN_00404680 (ecx; pops 4) */
uint32_t frame_cleared(uint32_t frame);               /* FUN_004046e0 (ecx) */
void pose_actor(uint32_t actor);                      /* FUN_00405290: whose points model_place fills; 0: nobody's */
