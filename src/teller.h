/* teller.h — the equipment box (its places, what is worn) and the fortune teller's map screen. Names: leads. */
#pragma once
#include <stdint.h>

void equip_box_draw(int32_t x, int32_t y, int32_t chosen);   /* FUN_004072a0: chosen -1: none */
void map_teller_tick(void);                          /* FUN_00477800 */
