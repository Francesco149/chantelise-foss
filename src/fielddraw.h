/* fielddraw.h — a field frame's drawing: states, lights, the map's meshes, the passes in order (names: leads) */
#pragma once
#include <stdint.h>

void field_draw(void);                    /* FUN_00434000: the whole frame */
uint32_t objects_draw_0(void);            /* FUN_00433fe0: 0x433a60(0) */
uint32_t objects_draw_1(void);            /* FUN_00433ff0: 0x433a60(1) */
void light_set(void);                     /* FUN_00432f10: the sun from the camera's side, or the map's own pulsing light; a dimmed copy at 0x9c4e0d8 */
void light_again(void);                   /* FUN_00432ea0: back on after the passes that change it */
void map_draw(void);                      /* FUN_004332f0: the map's solid materials (0x9e6f6cc: its collision triangles instead) */
void map_draw_clear(void);                /* FUN_00433790: … the see-through ones */
void water_draw(void);                    /* FUN_00432780: the moving picture on the two water kinds, then the see-through objects */
void map_blend(int32_t kind);             /* FUN_00431340: the stage's colour op */
void map_states(void);                    /* FUN_00431410: what map_material remembers, reset */
void map_material(int32_t m);             /* FUN_00431480: cull, mip filter, addressing of one material */
void mesh_draw(uint32_t mesh);            /* FUN_00431690: one mesh record by material (the sky) */
void sort_pairs(int32_t *key, int32_t *with, int32_t n);   /* FUN_00431780: ascending */
void flat_actors_draw(void);              /* FUN_004317f0: the actors that are one textured sheet, by depth in the view, fading from -70 to -75 */
int32_t map_parts(void);                  /* FUN_0042e000 */
