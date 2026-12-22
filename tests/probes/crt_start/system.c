/* the system as crt_start's probes make it: state at FS (probes.py names the fields), every argument and text into the hash H (tools/port/probelib.py).
 * F(0) counts the calls that can fail, F(1) says which do (bit k: the kth) */
typedef unsigned int u; typedef unsigned char b;
#define H (*(volatile u *)HASH)
#define F(k) (((volatile u *)FS)[k])
#define API __attribute__((stdcall, used))
#define C __attribute__((used))
#define NI static __attribute__((noinline))
#define LEAVE(code) (*(void(__attribute__((stdcall)) * volatile *)(u))EXIT)(code)
NI void h(u v) { u x = H; H = (x << 5 | x >> 27) + v; }
NI u step(u tag) { h(tag); u k = F(0); F(0) = k + 1; return !(F(1) >> k & 1); }
NI void hs(const b *s) { if (!s) { h(0x5a5a); return; } while (*s) h(*s++); h(0x100); }
API u f_IsProcessorFeaturePresent(u k) { h(1); h(k); if (F(24)) __asm__("fldcw %0" : : "m"(F(24))); return F(2); }
API u f_GetActiveWindow(void) { h(2); return F(3); }
API u f_GetLastActivePopup(u w) { h(3); h(w); return F(4); }
API u f_MessageBoxA(u w, const b *text, const b *title, u type) { h(4); h(w); hs(text); hs(title); h(type); return F(5); }
API u f_GetModuleHandleA(const b *n) { hs(n); return step(5) ? 0x400000 : 0; }
API u f_LoadLibraryA(const b *n) { hs(n); return step(6) ? 0x7000 : 0; }
API u f_GetProcAddress(u m, const b *n)
{
    h(m); hs(n);
    if (!step(7)) return 0;
    return n[0] == 'I' ? (u)f_IsProcessorFeaturePresent : n[0] == 'M' ? (u)f_MessageBoxA : n[3] == 'A' ? (u)f_GetActiveWindow : (u)f_GetLastActivePopup;
}
API u f_SetUnhandledExceptionFilter(u f) { h(8); h(f); return F(6); }
API u f_UnhandledExceptionFilter(const u *info) { h(9); h(*(const u *)info[0]); h(*(volatile u *)0x9e9ff7c); return F(7); }
API u f_prev(const u *info) { h(30); h(info[0]); return F(23); }
API u f_IsBadCodePtr(u f) { h(10); h(f); return F(8); }
API u f_TerminateProcess(u p, u code) { h(11); h(p); h(code); return 1; }
API u f_GetCurrentProcess(void) { h(12); return 0xffffffff; }
API u f_GetModuleFileNameA(u m, b *to, u n) { h(13); h(m); h(n); const b *s = (const b *)FDATA; u k = 0; while ((to[k] = s[k])) k++; return F(9) ? k : 0; }
API u f_GetStdHandle(u n) { h(14); h(n); return F(10); }
API u f_WriteFile(u f, const b *s, u n, u *done, u o) { h(15); h(f); h(n); while (n--) h(*s++); h(*done); h(o); *done = 0; return 1; }
API u f_GetVersion(void) { h(16); return F(11); }
API u f_GetCommandLineA(void) { h(17); return F(12); }
API void f_GetStartupInfoA(u *p) { h(18); h(p[11]); if (F(13)) { p[11] = F(14); p[12] = F(15); } }
/* raises F(16) where F(17) says */
NI void raise(u where) { if (F(17) == where) { (*(void(__attribute__((stdcall)) * volatile *)(u, u, u, const u *))0x4d10a8)(F(16), 0, 0, 0); h(19); } }
/* the way out taken past every handler: RtlUnwind(0, back here, 0, 0) */
NI void unwound(void) { __asm__ volatile("push %%ebp\n\tpush $0\n\tpush $0\n\tpush $1f\n\tpush $0\n\tcall *0x4d112c\n1:\tpop %%ebp" : : : "eax", "ecx", "edx", "ebx", "esi", "edi", "memory"); LEAVE(88); }
API u f_WinMain(u self, u before, u line, u show) { h(20); h(self); h(before); h(line); h(show); raise(1); if (F(17) == 4) unwound(); return F(18); }
C u c_heap_init(u k) { h(21); h(k); raise(2); return F(19); }
C u c_ioinit(void) { h(22); raise(3); return 0; }
/* an _exit in which it happens again, the first three times */
C void c_quick(u code) { h(31); h(code); F(17) = F(25) < 3 ? 5 : 0; F(25)++; raise(5); LEAVE(code); }
C u c_box(const b *text, const b *title, u type) { h(23); hs(text); hs(title); h(type); return 1; }
C void c_terminate(void) { h(24); LEAVE(77); }
C void c_handler(u sig, u kind) { h(25); h(sig); if (sig == 8) h(kind); h(*(volatile u *)0x9e9ff7c); h(*(volatile u *)0x537684); for (u k = 0; k < 12; k++) h(((volatile u *)0x537600)[3 * k + 2]); }
/* functions of an exit list: one asks for an exit itself (once), one takes the list's first away, one ends all */
C void c_again(void) { h(26); h(*(volatile u *)0x9e9fef4); h(*(volatile b *)0x9e9fef0); if (F(20)) { F(20) = 0; ((void (*)(u, u, u))0x4c2d3a)(5, F(21), F(22)); h(27); } }
C void c_shorter(void) { h(28); *(volatile u *)0x9ea1610 += 4; }
C void c_leave(void) { h(29); LEAVE(99); }
