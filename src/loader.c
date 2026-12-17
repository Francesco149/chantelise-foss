/* loader.c — the loader thread entries (src/loader.h) */
#include "loader.h"
#include "gate.h"
#include "scene.h"
#include "sysapi.h"
#include "retail_data.h"

RETAIL_STATIC(0x9dc0f80, void *, s_loader_thread, );   /* hObject: the loader's thread handle */
RETAIL_STATIC(0x9dc0fdc, int32_t, s_hold, );           /* busy: the scene update only runs 0x458e80 meanwhile (scene.c) */
RETAIL_STATIC(0x9dc0fe0, int32_t, s_9dc0fe0, );
RETAIL_STATIC(0x9dc0dd0, uint32_t, s_loader_tid, );     /* ThreadId */
RETAIL_STATIC(0x9b2742c, int32_t, s_9b2742c, );
RETAIL_STATIC(0x9b277c4, int32_t, s_9b277c4, );
RETAIL_STATIC(0x9dc0fe4, int32_t, s_9dc0fe4, );
RETAIL_STATIC(0x9dc0fe8, int32_t, s_9dc0fe8, );
RETAIL_STATIC(0x9b2728c, int32_t, s_event, );
RETAIL_STATIC(0x9dc1000, int32_t, s_event_fade, );
RETAIL_STATIC(0x9b272b8, int32_t, s_map_reload, );     /* nonzero: a map change inside the field (else the field's first load) */

static uint32_t unbound_call(uint32_t site, uint32_t callee, int n, const uint32_t *a) { (void)site; (void)callee; (void)n; (void)a; return 0; }
loader_calls g_loader_calls = { unbound_call };

static void rc(uint32_t site, uint32_t callee) { g_loader_calls.call(site, callee, 0, 0); }
static void rc1(uint32_t site, uint32_t callee, uint32_t a0) { g_loader_calls.call(site, callee, 1, &a0); }

/* FUN_00458880 */
uint32_t loader_scene(void)
{
    switch (g_scene) {
    case 0: rc(0x4588a2, 0x45f950u); rc(0x4588a7, 0x47c4f0u); break;   /* title */
    case 1: rc(0x458891, 0x4612c0u); rc1(0x458898, 0x437740u, 0); break;   /* field */
    case 2: break;   /* nullsub_1 0x4303e0 */
    case 3: rc(0x4588e9, 0x45fc30u); rc(0x4588ee, 0x41b070u); break;
    case 4: rc(0x4588c6, 0x45fbd0u); break;
    case 5: rc(0x4588fc, 0x45ab70u); rc(0x458901, 0x45aa90u); break;
    case 6: rc(0x4588db, 0x45fd60u); break;
    case 7: rc(0x4588f5, 0x45fb00u); break;
    case 8: rc1(0x4588b7, 0x476da0u, 0); rc(0x4588bf, 0x45fb20u); break;
    case 9: rc(0x4588e2, 0x45ff00u); break;
    case 10: rc(0x4588cd, 0x45f9d0u); break;   /* prologue */
    case 11: rc(0x4588d4, 0x45fdf0u); break;
    default: break;
    }
    g_sys.CloseHandle(s_loader_thread);
    s_hold = 0;
    return 1;
}

/* FUN_004589b0 */
uint32_t loader_event(void)
{
    rc(0x4589b1, 0x45ab70u);
    rc(0x4589b6, 0x45aa90u);
    if (s_9b2742c == 1) {
        s_9b2742c = 0;
        rc(0x4589cd, 0x460690u);
        s_9b277c4 = 0;
    }
    g_sys.CloseHandle(s_loader_thread);
    s_9dc0fe4 = 0;
    s_9dc0fe8 = 0;
    s_event = 1;
    s_event_fade = 1;
    return 1;
}

/* FUN_00458960 */
uint32_t loader_map(void)
{
    if (s_map_reload != 0) {
        rc(0x458969, 0x461640u);
        rc(0x45896e, 0x4612c0u);
        rc(0x458973, 0x429d90u);
        rc(0x458978, 0x429df0u);
    } else {
        rc(0x45897f, 0x461210u);
        rc(0x458984, 0x460750u);
    }
    rc1(0x45898b, 0x437740u, 1);
    g_sys.CloseHandle(s_loader_thread);
    s_hold = 0;
    return 1;
}

/* FUN_00458b10 / FUN_00458c40: busy on, then a loader thread (CreateThread(0, 0, entry, 0, 0, &tid) → hObject) */
static void *loader_start(uint32_t entry)
{
    s_hold = 1;
    s_9dc0fe0 = 1;
    return s_loader_thread = g_sys.CreateThread(0, 0, entry, 0, 0, &s_loader_tid);
}
void *loader_start_scene(void) { return loader_start(0x458880u); }   /* FUN_00458b10 */
void *loader_start_map(void) { return loader_start(0x458960u); }     /* FUN_00458c40 */

/* FUN_00458b40: the event loader's thread; how = scene.c's s_event_end */
RETAIL_STATIC(0x9dc0ffc, int32_t, s_event_end, );
void *loader_start_event(int32_t how)
{
    s_9dc0fe4 = 1;
    s_9dc0fe8 = 1;
    s_event_end = how;
    return s_loader_thread = g_sys.CreateThread(0, 0, 0x4589b0u, 0, 0, &s_loader_tid);
}

RETAIL_STATIC(0x5dbc24, int32_t, s_tab1, [1024][2]);
RETAIL_STATIC(0x5ddc94, int32_t, s_tab1_n, );
RETAIL_STATIC(0x5ddc98, int32_t, s_tab2, [1024][2]);
RETAIL_STATIC(0x5dfc98, int32_t, s_tab2_n, );

/* FUN_00429d90 */
uint32_t map_tables_reset(void)
{
    for (int i = 0; i < 1024; i++) s_tab1[i][0] = -1;
    s_tab1_n = 0;
    return gc0(0x429daf, 0x429df0u);   /* tail jmp */
}

/* FUN_00429df0 */
uint32_t map_tables_reset2(void)
{
    for (int i = 0; i < 1024; i++) s_tab2[i][0] = -1;
    s_tab2_n = 0;
    return (uint32_t)(uintptr_t)&s_tab2_n;
}

RETAIL_STATIC(0x9b27388, int32_t, s_9b27388, );
RETAIL_STATIC(0x9b2742c, int32_t, s_9b2742c, );
RETAIL_STATIC(0x9b277c4, int32_t, s_9b277c4, );

/* FUN_00437710 */
uint32_t map_state_reset(void)
{
    s_9b27388 = 1;
    gc0(0x43771a, 0x429d90u);
    gc0(0x43771f, 0x429df0u);
    s_9b2742c = 0; s_9b277c4 = 0;
    return 0;
}
