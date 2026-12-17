/* loader.h — the loader thread entries retail hands CreateThread (rhost: DEFER workers, run to completion at the next tick
 * boundary). Each loads one scene's assets, closes its own thread handle and clears the busy flag the scene update waits on. */
#pragma once
#include <stdint.h>

/* unported retail code: site = the call's VA, callee its target, a = the cdecl arguments (tools/rhost: the callee runs on
 * the worker's retail stack at the site's depth: spdelta) */
typedef struct loader_calls {
    uint32_t (*call)(uint32_t site, uint32_t callee, int n, const uint32_t *a);
} loader_calls;
extern loader_calls g_loader_calls;

uint32_t loader_scene(void);   /* FUN_00458880: the scene's assets by g_scene; → 1 */
uint32_t loader_event(void);   /* FUN_004589b0: an event's assets, then the event starts (0x9b2728c = 1); → 1 */
void *loader_start_scene(void);   /* FUN_00458b10: busy (0x9dc0fdc = 0x9dc0fe0 = 1), thread → loader_scene; → the handle */
void *loader_start_map(void);     /* FUN_00458c40: the same → loader_map */
void *loader_start_event(int32_t how);   /* FUN_00458b40: 0x9dc0fe4 = 0x9dc0fe8 = 1, 0x9dc0ffc = how, thread → loader_event; → the handle */
uint32_t loader_map(void);     /* FUN_00458960: a map (or the field's first load); → 1 */
uint32_t map_tables_reset(void);    /* FUN_00429d90: 1024 8-byte records at 0x5dbc24 = -1, count 0, then map_tables_reset2 (tail jmp) */
uint32_t map_tables_reset2(void);   /* FUN_00429df0: the same for 0x5ddc98; -> 0x5dfc98 */
uint32_t map_state_reset(void);      /* FUN_00437710: before a map load: both map tables and three flags; -> 0 */
