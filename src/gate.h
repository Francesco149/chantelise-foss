/* gate.h — the shared retail call gate for port functions that reach unported code at a few sites (batch 2 on; the bigger
 * functions keep their own: scene / audio / loader / pacer). site = the call's VA, callee = its target, a[0..n) = the cdecl
 * arguments (ECX = ecx: thiscall callees). tools/rhost binds it: a table site → (the port function's VA, retail's ESP offset there: spdelta). */
#pragma once
#include <stdint.h>

/* what a jump that leaves gates behind must have undone (mark / unwind): tools/rhost's own, opaque to the port */
typedef struct port_mark { uint32_t w[4]; } port_mark;

typedef struct port_gate {
    uint32_t (*call)(uint32_t site, uint32_t callee, uint32_t ecx, int n, const uint32_t *a);   /* ecx: thiscall's this */
    double (*callf)(uint32_t site, uint32_t callee, int n, const uint32_t *a);                  /* … a callee returning in st0 */
    char *(*buf)(uint32_t fn);   /* fn's local buffer (retail's frame under rhost) */
    uint32_t ebx, edi, esi;      /* what the next call finds in EBX, EDI and ESI (0 again once it is made): gcr0, gcr1 */
    uint32_t edx, has_edx;       /* … and in EDX, when has_edx says so: gce */
    void (*mark)(port_mark *);   /* before a setjmp of the port's */
    void (*unwind)(const port_mark *);   /* after it has been jumped back to: the gates and hooks entered since are gone */
    void (*leave)(uint32_t esp); /* before a jump into a frame of retail's at esp (its _setjmp3's buffer): those below it are gone */
} port_gate;
extern port_gate g_gate;

static inline uint32_t gc0(uint32_t site, uint32_t callee) { return g_gate.call(site, callee, 0, 0, 0); }
static inline uint32_t gc1(uint32_t site, uint32_t callee, uint32_t a0) { return g_gate.call(site, callee, 0, 1, &a0); }
static inline uint32_t gc2(uint32_t site, uint32_t callee, uint32_t a0, uint32_t a1)
{
    uint32_t a[2] = { a0, a1 };
    return g_gate.call(site, callee, 0, 2, a);
}
static inline uint32_t gc3(uint32_t site, uint32_t callee, uint32_t a0, uint32_t a1, uint32_t a2)
{
    uint32_t a[3] = { a0, a1, a2 };
    return g_gate.call(site, callee, 0, 3, a);
}
static inline uint32_t gc4(uint32_t site, uint32_t callee, uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3)
{
    uint32_t a[4] = { a0, a1, a2, a3 };
    return g_gate.call(site, callee, 0, 4, a);
}
static inline uint32_t gc5(uint32_t site, uint32_t callee, uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4)
{
    uint32_t a[5] = { a0, a1, a2, a3, a4 };
    return g_gate.call(site, callee, 0, 5, a);
}
static inline uint32_t gcn(uint32_t site, uint32_t callee, int n, const uint32_t *a) { return g_gate.call(site, callee, 0, n, a); }
static inline uint32_t gct3(uint32_t site, uint32_t callee, uint32_t ecx, uint32_t a0, uint32_t a1, uint32_t a2)
{
    uint32_t a[3] = { a0, a1, a2 };
    return g_gate.call(site, callee, ecx, 3, a);
}
static inline uint32_t gct1(uint32_t site, uint32_t callee, uint32_t ecx, uint32_t a0) { return g_gate.call(site, callee, ecx, 1, &a0); }
static inline uint32_t gct0(uint32_t site, uint32_t callee, uint32_t ecx) { return g_gate.call(site, callee, ecx, 0, 0); }   /* thiscall, no args */
/* a callee that takes its argument in a register: EBX and / or ESI */
static inline uint32_t gcr0(uint32_t site, uint32_t callee, uint32_t ebx, uint32_t esi)
{
    g_gate.ebx = ebx;
    g_gate.esi = esi;
    return g_gate.call(site, callee, 0, 0, 0);
}
/* a callee with a calling convention of its own: more arguments in EBX and EDI (what the linker's code generation makes of a static function) */
static inline uint32_t gcr1(uint32_t site, uint32_t callee, uint32_t ebx, uint32_t edi, uint32_t a0)
{
    g_gate.ebx = ebx;
    g_gate.edi = edi;
    return g_gate.call(site, callee, 0, 1, &a0);
}
/* a callee that takes an argument in EDX too */
static inline uint32_t gce(uint32_t site, uint32_t callee, uint32_t edx, int n, const uint32_t *a)
{
    g_gate.edx = edx;
    g_gate.has_edx = 1;
    return g_gate.call(site, callee, 0, n, a);
}
static inline double gcf1(uint32_t site, uint32_t callee, uint32_t a0) { return g_gate.callf(site, callee, 1, &a0); }
