/* shoptick.h — Aira's shop: its step, the goods on sale, her lines (names: leads) */
#pragma once
#include <stdint.h>

int32_t shop_tick(void);                  /* FUN_00479b50: buy / sell / talk / exit; -> 1: left (the field's shop; the town's fades out itself) */
void shop_restock(int32_t kind);          /* FUN_00479570: the goods by shop kind: 0 Aira's pages by the chapter; 1, 2 what was sold there; 3, 4, others one page */
void shop_say(int32_t line, int32_t delay);   /* FUN_004798a0: a voice line in `delay` ticks, in every free slot (0x9e9e674: silent) */
int32_t item_room(int32_t item);          /* FUN_0046e6a0: 1 while the bag has fewer than 99 of it */
