/* fieldhp.h — hits on actors and on the player, drops, healing, the floating numbers, the item bag. Names: leads. */
#pragma once
#include <stdint.h>

void actor_hurt(uint8_t *e, int32_t n, int32_t how, int32_t by);      /* FUN_0042a210: by 0 a plain blow (a skeleton gets up again), 1 magic, 2 a crystal's; hp -= n, the number; at 0: state 2, coins, the drop */
void player_hurt(int32_t n);                       /* FUN_0046f950: hp -= n, her cry once below a fifth; at 0 an item of kind 50 saves her, once */
void player_heal(int32_t n, int32_t show);         /* FUN_0046e510 */
int32_t player_grow(int32_t item);                 /* FUN_0046e5b0: items 88..94: more maximum hp, healed by as much; -> how much */
void number_show(uint32_t x, uint32_t y, uint32_t z, int32_t n, int32_t kind);   /* FUN_00446a20: one of 32 floating numbers (floats raw) */
int32_t item_add(int32_t item);                    /* FUN_0046e700: one more in the bag; -> 0 when she has 99 */
