/* gate.h — the shared retail call gate for port functions that reach unported code at a few sites (batch 2 on; the bigger
 * functions keep their own: scene / audio / loader / pacer). site = the call's VA, callee = its target, a[0..n) = the cdecl
 * arguments. tools/rhost binds it: a table site → (the port function's VA, retail's ESP offset there: spdelta). */
#pragma once
#include <stdint.h>

typedef struct port_gate {
    uint32_t (*call)(uint32_t site, uint32_t callee, int n, const uint32_t *a);
    char *(*buf)(uint32_t fn);   /* fn's local buffer (retail's frame under rhost) */
} port_gate;
extern port_gate g_gate;

static inline uint32_t gc0(uint32_t site, uint32_t callee) { return g_gate.call(site, callee, 0, 0); }
static inline uint32_t gc1(uint32_t site, uint32_t callee, uint32_t a0) { return g_gate.call(site, callee, 1, &a0); }
static inline uint32_t gc3(uint32_t site, uint32_t callee, uint32_t a0, uint32_t a1, uint32_t a2)
{
    uint32_t a[3] = { a0, a1, a2 };
    return g_gate.call(site, callee, 3, a);
}
