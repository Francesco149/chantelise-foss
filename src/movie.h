/* movie.h — the DirectShow .wma / movie player's poll (the render's first call; names: leads, recet 0x40cea6) */
#pragma once
#include <stdint.h>

uint32_t movie_poll(void);   /* FUN_0040b5f0: volume from the MUSIC option, WaitForCompletion(0); → AL 1 while a movie is up (else a
                              * finished .wma bgm restarts: 0x40b6d0(its name); AL 0) */
