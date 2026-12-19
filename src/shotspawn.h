/* shotspawn.h — spells leaving her hand (names: leads) */
#pragma once
#include <stdint.h>

void shot_spawn(uint32_t who, int32_t kind, int32_t from);   /* FUN_00441450: as many shots as the gems ask for; from: -1 herself, else what she carries */
void lasting_start(int32_t kind);         /* FUN_0046fb50: one of the four that stay with her, in the first free of ten places */
