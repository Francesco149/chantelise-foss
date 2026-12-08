/* app.h — the main loop's frame pieces (WinMain 0x4662a0 → the pacer 0x4661a0 → logic steps + render) */
#pragma once
#include <stdint.h>

/* Retail call sites the port still reaches unported code through: one pointer per call site, which tools/rhost binds
 * to a retail call gate (the callee runs on retail's stack at the ESP retail's own call would have). Defaults = the
 * retail VAs (the standalone traps there: its worklist). */
typedef struct app_calls {
    void (*pad_poll)(void);      /* 0x466030 → 0x465850: DInput pads + keyboard → the mask words (rhost: the scripted input) */
    void (*scene_update)(void);  /* 0x466035 → 0x459170: input edges + the scene dispatcher */
    uint32_t (*audio_update)(void); /* 0x46603a (tail jmp) → 0x47b790: bgm / SE requests, the menu sounds */
} app_calls;
extern app_calls g_app_calls;

uint32_t app_step(void);   /* FUN_00466030: one logic step */
