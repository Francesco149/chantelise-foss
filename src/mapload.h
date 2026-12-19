/* mapload.h — a map's files: meshes, pictures, the characters its actors need, its bosses' models. Names: leads. */
#pragma once
#include <stdint.h>

void map_load(void);                           /* FUN_00460750: the current map's (0x9b272dc) */
void meshes_reset(void);                       /* FUN_0042e040 */
void chars_used(int32_t *used);                /* FUN_0042df80: used[character] = 1 for each sprite actor placed on the map */
void floor_mask(const char *path);             /* FUN_004604f0: a 24-bit BMP -> a byte per pixel (512 a row): 1 green, 2 blue, 3 red, 0 else */
int32_t object_place(const uint32_t *at, const uint32_t *size, uint32_t yaw, int32_t kind);   /* FUN_004465a0: a map object -> its number; none free: 0 */
