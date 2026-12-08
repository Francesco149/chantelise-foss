/* sysapi.c — g_sys bound to the real APIs (tools/rhost rebinds it: rh_hooks.c bind_port) */
#include "sysapi.h"
#ifdef _WIN32
#include <windows.h>
#include <mmsystem.h>
static uint32_t s_tgt(void) { return timeGetTime(); }
static int s_qpc(int64_t *o) { LARGE_INTEGER v; int r = QueryPerformanceCounter(&v); *o = v.QuadPart; return r; }
static int s_qpf(int64_t *o) { LARGE_INTEGER v; int r = QueryPerformanceFrequency(&v); *o = v.QuadPart; return r; }
static void s_sleep(uint32_t ms) { Sleep(ms); }
static int s_close(void *h) { return CloseHandle(h); }
sysapi_t g_sys = { s_tgt, s_qpc, s_qpf, s_sleep, s_close };
#else
sysapi_t g_sys;
#endif
