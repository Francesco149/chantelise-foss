/* inputpoll.h — the pads and the keyboard into the two players' buttons; the rest of the loaders' threads and host-side odds and ends (names: leads).
 * Checked by rhost's --probe with made-up devices, files and threads */
#pragma once
#include <stdint.h>

void input_poll(void);                         /* FUN_00465850 */
void key_file(uint32_t name, int32_t which);   /* FUN_00460000: a camera's path from an .x file: its turns, its looks, its places */
void font_name(void);                          /* FUN_00406230: the names' font, remade when its size is another */
void font_gone(void);                          /* FUN_00405ee0 */
uint32_t exe_folder(void);                     /* FUN_004649e0 -> 0x9e6ddf4, with its last backslash */
uint32_t loader_shop(void);                    /* FUN_00458a10: thread entries, as src/loader.h's; -> 1 */
uint32_t loader_exchange(void);                /* FUN_00458a60 */
uint32_t loader_dungeon(void);                 /* FUN_00458ab0 */
uint32_t loader_start_shop(int32_t how);       /* FUN_00458b80 -> the thread */
uint32_t loader_start_exchange(int32_t how);   /* FUN_00458bc0 */
uint32_t loader_start_dungeon(int32_t how);    /* FUN_00458c00 */
