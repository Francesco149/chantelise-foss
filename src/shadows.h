/* shadows.h — the round shadows on the ground (names: leads) */
#pragma once
#include <stdint.h>

void shadows_draw(void);                  /* FUN_00434af0: under the party, what she carries along, actors, flying things, objects, drops; the ring at 0x9c48d90 */
void quad_shade(uint32_t quad, uint32_t colour);   /* FUN_0040b880: the four corners' colour */
