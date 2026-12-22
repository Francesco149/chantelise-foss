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
static void *s_thread(void *sa, uint32_t st, uint32_t start, void *arg, uint32_t fl, uint32_t *tid)
{ return CreateThread(sa, st, (LPTHREAD_START_ROUTINE)(uintptr_t)start, arg, fl, (DWORD *)tid); }
static int s_post(uint32_t w, uint32_t m, uint32_t a, uint32_t b) { return PostMessageA((HWND)(uintptr_t)w, m, a, (LPARAM)b); }
static int s_msgbox(uint32_t w, const char *t, const char *c, uint32_t ty) { return MessageBoxA((HWND)(uintptr_t)w, t, c, ty); }
static int s_wsprintf(char *o, const char *f, const char *s) { return wsprintfA(o, f, s); }
static uint32_t s_ccdc(uint32_t dc) { return (uint32_t)(uintptr_t)CreateCompatibleDC((HDC)(uintptr_t)dc); }
static uint32_t s_font(int32_t h, int32_t w, uint32_t cs, uint32_t q, uint32_t p, const char *face)
{ return (uint32_t)(uintptr_t)CreateFontA(h, 0, 0, 0, w, 0, 0, 0, cs, 0, 0, q, p, face); }
static uint32_t s_selobj(uint32_t dc, uint32_t o) { return (uint32_t)(uintptr_t)SelectObject((HDC)(uintptr_t)dc, (HGDIOBJ)(uintptr_t)o); }
static uint32_t s_delobj(uint32_t o) { return (uint32_t)DeleteObject((HGDIOBJ)(uintptr_t)o); }
static int s_ini(const char *sec, const char *k, int32_t d, const char *f) { return (int)GetPrivateProfileIntA(sec, k, d, f); }
static void s_cpuid(uint32_t leaf, uint32_t r[4])
{ __asm__ volatile("cpuid" : "=a"(r[0]), "=b"(r[1]), "=c"(r[2]), "=d"(r[3]) : "a"(leaf), "c"(0)); }
sysapi_t g_sys = { s_tgt, s_qpc, s_qpf, s_sleep, s_close, s_thread, s_msgbox, s_wsprintf, s_ccdc, s_font, s_selobj, s_delobj, s_post, s_ini, s_cpuid };
#else
sysapi_t g_sys;
#endif
