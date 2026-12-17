/* save.h — save.dat: 0xc820 bytes at 0x9c4e140 (3 slots of 17068 bytes, then the settings), and its live copy 0x9c3c368 (the
 * game's slots, scene.h g_save_slot_dw). Each slot's +4 and 0x9c5a944 hold the magic 0x341843a9 (names: leads). */
#pragma once
#include <stdint.h>

uint32_t save_load(void);              /* FUN_004648b0: read save.dat (absent: blank), validate, copy over the live block */
uint32_t save_validate(void);          /* FUN_00464830: no magic → blank file + default settings; per slot no magic → a fresh slot */
uint32_t save_slot_fresh(uint32_t s);  /* FUN_004647b0: one slot's defaults; → s + 0x429c */
uint32_t file_size(uint32_t stream);   /* FUN_0042fd40 (recet lead 0x4341d4): fseek end, ftell, fseek 0 */
uint32_t save_commit(int32_t slot);   /* FUN_00464950 (recet lead save_io_commit_slot): slot (-1: none) from the live block, then the whole file written; -> fclose, 0 = no file */
