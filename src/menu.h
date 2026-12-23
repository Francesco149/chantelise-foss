/* menu.h — item-list menus: the pause menu, the shop's list (names: leads) */
#pragma once
#include <stdint.h>

int32_t pause_menu_init(void);      /* FUN_00468540: the list of what can be worn, the 7 / 8 menu rows, the hand at (368, 158); → the row count */
uint32_t shop_list_refresh(void);   /* FUN_00479480: after a sale: the list again, the cursor kept inside; → 0x430740's EAX */
uint32_t pause_menu_tick(void);     /* FUN_004687a0: open / close, the leave prompt (row 2 restart, 5 title, 8 out of the dungeon), the rows' pages; → ticks */
void pause_hand_move(float x, float y);   /* FUN_00468af0 */
uint32_t item_stacks(int32_t all);  /* FUN_00478ee0: the slot's items stacked (all 0: without the worn ones; 1: a "nothing" row first); -> the item count */
void shuffle(int32_t *a, uint32_t n);   /* FUN_004790c0 */
void shop_stock(void);              /* FUN_00479100: the shop's random goods by its kind and the chapter reached */
uint32_t pause_rows_tick(void);     /* FUN_00469990: the pause menu's rows: up / down, 15 ticks after a choice its page, prompt or the save; -> 0x9e7bf14 */
void equip_page_tick(void);         /* FUN_00469510: the equipment page: equip slots and the list of what can be worn */
