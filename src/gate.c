/* gate.c — host builds: no retail behind the shared gate (tools/rhost binds it) */
#include "gate.h"

static uint32_t unbound_call(uint32_t site, uint32_t callee, uint32_t ecx, int n, const uint32_t *a) { (void)site; (void)callee; (void)ecx; (void)n; (void)a; return 0; }
static char s_host_buf[256];
static char *host_buf(uint32_t fn) { (void)fn; return s_host_buf; }
port_gate g_gate = { unbound_call, host_buf };
