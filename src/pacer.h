/* pacer.h — the frame pacer (WinMain 0x4662a0 calls FUN_004661a0 once per message-loop turn) and its helpers */
#pragma once
#include <stdint.h>

/* retail globals (src/pacer.c binds them) */
extern uint32_t g_pace_mode;        /* 0x9b27620: logic steps per pacer tick − 1 (0..2), latched from g_pace_mode_next */
extern uint32_t g_pace_mode_next;   /* 0x9b27624: the fps setting (chante.ini) */
extern const uint32_t g_pace_period[3];   /* 0x52bdf0: 50 / 100 / 150 — clock units (ms × 3) per tick */
extern uint32_t g_pace_now;         /* 0x9e6dff8: the clock at the tick (ms) */
extern uint32_t g_pace_prev;        /* 0x9e6dffc: the clock at the last due tick */
extern uint32_t g_pace_acc;         /* 0x9e6e000: units since the last due tick + the remainder */
extern uint32_t g_pace_rem;         /* 0x9e6e004: acc mod period at the last due tick */
extern int32_t g_app_active;        /* 0x9e6f684: 0 / 2 = step + render, other = paused (render + meters only); 2 → 1 after a render */
extern int32_t g_app_flag_next;     /* 0x9e6f690 → latched into g_app_flag (0x9e6f688) before the steps */
extern int32_t g_app_flag;
extern int32_t g_load_meter;        /* 0x9dc0fd0: (clock after − before the steps) × 3, ≤ 400 */
extern char g_dbg_text[];           /* 0x9dbf1b0: the debug text grid, 80 columns a row */

/* unported retail code the pacer still reaches: one pointer per call site (tools/rhost binds gates) */
typedef struct pacer_calls {
    uint32_t (*clock_read)(void);     /* 0x465fb0 → 0x465f30 (ms clock: QPC, else timeGetTime) */
    uint32_t (*clock_before)(void);   /* 0x4661d1 → 0x465f30 */
    uint32_t (*clock_after)(void);    /* 0x466228 → 0x465f30 */
    void (*scene_draw)(void);         /* 0x466058 → 0x45a180: the frame's render */
    int (*sprintf3)(int site, char *buf, const char *fmt, int32_t v);   /* 0x4660b6 … 0x46617c → 0x4c238f (CRT sprintf) */
    void (*sleep)(int site, uint32_t ms);   /* 0x46625d / 0x466285 → [0x4d1058] Sleep */
    char *(*dbg_buf)(int fn);         /* the 256-byte buffer of 0x4660a0 (fn 0) / 0x466120 (1): retail's frame under rhost */
} pacer_calls;
extern pacer_calls g_pacer_calls;

uint32_t pace_clock_read(void);        /* FUN_00465fb0 */
void pace_accumulate(void);            /* FUN_00465fc0 */
void pace_mark(void);                  /* FUN_00465ff0 */
void app_flag_latch(void);             /* FUN_00466020 */
int app_render(void);                  /* FUN_00466040: 0 without a D3D object / device */
void load_meter_set(uint32_t after, uint32_t before);   /* FUN_00466070 (cdecl) */
void dbg_counters_a(void);             /* FUN_004660a0: rows 0x34..0x36 */
void dbg_counters_b(void);             /* FUN_00466120: rows 0x37, 0x38, 0x3a */
int dbg_text_put(int col, int row, const char *s);   /* FUN_00457d20 (cdecl): ≤ 80 chars into the grid; → the count */
int pacer_tick(void);                  /* FUN_004661a0: 1 = keep running */
