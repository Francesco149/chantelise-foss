/* menu.h — item-list menus: the pause menu, the shop's list (names: leads) */
#pragma once
#include <stdint.h>

int32_t pause_menu_init(void);      /* FUN_00468540: the magic-item list, the 7 / 8 menu rows, the hand at (368, 158); → the row count */
uint32_t shop_list_refresh(void);   /* FUN_00479480: after a sale: the list again, the cursor kept inside; → 0x430740's EAX */
uint32_t pause_menu_tick(void);     /* FUN_004687a0: open / close, the leave prompt (row 2 restart, 5 title, 8 out of the dungeon), the rows' pages; → ticks */
