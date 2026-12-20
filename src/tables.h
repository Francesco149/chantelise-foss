/* tables.h — the text tables read once at start-up: the maps, things, fish, people's clips, lines (names: leads) */
#pragma once
#include <stdint.h>

void fish_line(const char *p, int32_t i);     /* FUN_004617e0: one line of fish.txt into 0x5109a8 */
void item_line(const char *p, int32_t i);     /* FUN_00478dd0: one line of item.txt into 0x9e8bc70 */
void clips_load(void);                        /* FUN_00463f30 (recet lead chr_meta_parse_idx): the 55 clip lists, into 0x9b27800 */
void tables_load(void);                       /* FUN_004619a0: clips_load, then idx/stage.idx, item.txt, fish.txt, serif.txt */
