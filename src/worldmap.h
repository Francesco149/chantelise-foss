/* worldmap.h — the world map (scene 8): 12 places, per place up to 5 doors (names: leads; map-exits.md) */
#pragma once
#include <stdint.h>

uint32_t worldmap_init(int32_t how);   /* FUN_00476da0: the place the current map belongs to, the list of open places; how 1: only place 11's row first;
                                        * then slot_reset 0x437690 (tail jmp, its EAX) */
uint32_t worldmap_tick(void);          /* FUN_00477530: pick a place / door; chosen: fade, then the field on its map; → 0x430770's EAX */
void worldmap_door_input(void);        /* FUN_00477030: up / down in the door window */
int32_t worldmap_is_open(int32_t place);   /* FUN_00477230 */
void worldmap_place_input(int32_t alt);    /* FUN_00477260: the pad moves between open places (alt: the small map's grid, 0.7 scale) */
