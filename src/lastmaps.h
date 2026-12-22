/* lastmaps.h — map scripts no recorded leg runs (names: leads; six more of them are in rooms.h): checked by rhost's --probe */
#pragma once
#include <stdint.h>

void map_tick_9(void);         /* FUN_0044ad80: foes without end from the first row, a clock on the screen */
void foes_kept(int32_t row, uint32_t kinds, uint32_t clips);   /* FUN_0044ae80: while one of the callers lives: up to five others */
void map_tick_32(void);        /* FUN_0044b150: thirteen places to have stood at */
void map_tick_42(void);        /* FUN_0044c000: the way to the dungeon: its keeper's shop, the one who talks, the gate */
void map_tick_43(void);        /* FUN_0044c750: while the kind 30 stands, the kind 18 come back */
void keeper_tick(void);        /* FUN_0044d540: a practice round's keeper: her talk to him, his shop */
void lord_gone(int32_t n);     /* FUN_0044d7d0: n ticks after a round's lord fell: the keeper comes, or the last round's result */
void map_tick_48(void);        /* FUN_0044d990: the first round: how it opens, its lord's end */
void wraiths_kept(void);       /* FUN_00451fc0: while a kind 82 lives: two of kind 88 round her */
int32_t dungeon_choice(void);  /* FUN_00476d60 */
void dungeon_menu_reset(void); /* FUN_00476d70 */
void list_menu_reset(void);    /* FUN_004308a0 */
void keeper_stock(void);       /* FUN_00479500 */
