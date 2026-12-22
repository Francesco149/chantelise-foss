/* gate.c — host builds: no retail behind the shared gate (tools/rhost binds it) */
#include "gate.h"

static uint32_t unbound_call(uint32_t site, uint32_t callee, uint32_t ecx, int n, const uint32_t *a) { (void)site; (void)callee; (void)ecx; (void)n; (void)a; return 0; }
static double unbound_callf(uint32_t site, uint32_t callee, int n, const uint32_t *a) { (void)site; (void)callee; (void)n; (void)a; return 0.0; }
static char s_host_buf[0x400];   /* the biggest frame: 0x45c6e0's */
static char *host_buf(uint32_t fn) { (void)fn; return s_host_buf; }
static void host_mark(port_mark *m) { (void)m; }
static void host_unwind(const port_mark *m) { (void)m; }
static void host_leave(uint32_t esp) { (void)esp; }
port_gate g_gate = { unbound_call, unbound_callf, host_buf, 0, 0, 0, 0, 0, host_mark, host_unwind, host_leave };
