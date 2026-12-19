/* actordraw.h — an actor's model, and what the camera sees (names: leads) */
#pragma once
#include <stdint.h>

void actor_model_draw(uint32_t e);        /* FUN_00431ad0: tint, light, place, pose, meshes */
int32_t in_sight(float x, float y, float z, float r);   /* FUN_00478b10: a ball against the view: 0 behind, 1 / 2 outside left-right / up-down, else its depth (< 0) */
