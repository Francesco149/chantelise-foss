/* the system as crt_text's probes make it: state at FS (probes.py names the fields), every argument and text into the hash H (tools/port/probelib.py).
 * Pointers into a caller's stack are not hashed, what they point at is. F(0) counts the calls that can fail, F(1) says which do (bit k: the kth) */
typedef unsigned int u; typedef unsigned char b; typedef unsigned short w;
#define H (*(volatile u *)HASH)
#define F(k) (((volatile u *)FS)[k])
#define API __attribute__((stdcall, used))
#define C __attribute__((used))
#define NI static __attribute__((noinline))
NI void h(u v) { u x = H; H = (x << 5 | x >> 27) + v; }
NI u step(u tag) { h(tag); u k = F(0); F(0) = k + 1; return !(F(1) >> k & 1); }
NI void h4(u a, u c, u d, u e) { h(a); h(c); h(d); h(e); }
NI u hs(const b *s, int n) { u k = 0; if (!s) { h(0x5a5a); return 0; } while (n < 0 ? s[k] : k < (u)n) h(s[k++]); h(0x100); return n < 0 ? k + 1 : k; }
NI u hw(const w *s, int n) { u k = 0; while (n < 0 ? s[k] : k < (u)n) h(s[k++]); h(0x200); return n < 0 ? k + 1 : k; }
NI void cp_(volatile b *to, const volatile b *from, u n) { while (n--) *to++ = *from++; }
API u f_MultiByteToWideChar(u cp, u fl, const b *s, int n, w *to, u room)
{
    h4(cp, fl, n, room); h(to != 0); const u m = hs(s, n);
    if (!step(1)) return 0;
    if (!room) return m + F(2);
    for (u k = 0; k + F(33) < m && k < room; k++) to[k] = s[k] + F(3);
    return m - F(4);
}
API u f_WideCharToMultiByte(u cp, u fl, const w *s, int n, b *to, u room, u def, u *odd)
{
    h4(cp, fl, n, room); h4(def, to != 0, odd != 0, 2); const u m = hw(s, n);
    if (odd && F(5) != 2) *odd = F(5);
    if (!step(2)) return 0;
    for (u k = 0; k < m && k < room; k++) to[k] = s[k];
    return m;
}
API u f_GetStringTypeW(u info, const w *s, u n, w *to) { h(info); const u m = hw(s, n); if (!step(3)) return 0; for (u k = 0; k < m; k++) to[k] = s[k] ^ info; return 5; }
API u f_GetStringTypeA(u lcid, u info, const b *s, u n, w *to) { h(lcid); h(info); h((u)s); const u m = hs(s, n); if (!step(4)) return 0; for (u k = 0; k < m; k++) to[k] = s[k] ^ info; return 6; }
API u f_LCMapStringW(u lcid, u fl, const w *s, u n, w *to, u room)
{
    h4(lcid, fl, room, to != 0); const u m = hw(s, n);
    if (!step(5)) return 0;
    if (room) for (u k = 0; k < F(6); k++) { if (fl & 0x400) ((b *)to)[k] = s[k % m] + 1; else to[k] = s[k % m] ^ 0x20; }
    return F(6);
}
API u f_LCMapStringA(u lcid, u fl, const b *s, u n, b *to, u room) { h4(lcid, fl, room, (u)to); h((u)s); hs(s, n); return step(6) ? F(6) : 0; }
API u f_CompareStringW(u lcid, u fl, const w *a, u na, const w *c, u nc) { h(lcid); h(fl); hw(a, na); hw(c, nc); return step(7) ? F(7) : 0; }
API u f_CompareStringA(u lcid, u fl, const b *a, u na, const b *c, u nc) { h4(lcid, fl, (u)a, (u)c); hs(a, na); hs(c, nc); return step(8) ? F(7) : 0; }
API u f_GetCPInfo(u cp, b *p) { h(cp); cp_(p, (b *)&F(8), 20); return step(9); }
API u f_SetEndOfFile(u f) { h(f); return step(10) * 7; }
API u f_GetLastError(void) { h(11); return F(13); }
API u f_SetEnvironmentVariableA(const b *n, const b *v) { hs(n, -1); hs(v, -1); return step(12); }
API u f_IsValidCodePage(u cp) { h(cp); return step(13); }
API u f_IsValidLocale(u l, u fl) { h(l); h(fl); return step(14); }
API u f_GetUserDefaultLCID(void) { h(15); return F(14); }
API u f_GetVersionExA(u *v) { h(v[0]); v[4] = F(15); return step(16); }
/* the installed locales: F(16) of them at LOCALES: lcid, code pages, language and country in full (from + 0x10, + 0x28), in short (+ 0x40, + 0x44) */
struct loc { u lcid; b oem[4], ansi[8], lang[24], country[24], l3[4], c3[4]; };
#define L ((struct loc *)LOCALES)
NI void hex(b *to, u v, int n) { to[n] = 0; while (n--) { to[n] = (v & 15) + ((v & 15) > 9 ? 'a' - 10 : '0'); v >>= 4; } }
API u f_EnumSystemLocalesA(u (API *proc)(b *), u fl)
{
    b t[12]; h((u)proc); h(fl);
    if (F(34)) { *(volatile u *)0x9ea010c = F(34) - 1; return 1; }
    for (u k = 0; k < F(16); k++) { hex(t, L[k].lcid, 8); u r = proc(t); h(r); if (!r) break; }
    return 1;
}
API u f_GetLocaleInfoA(u lcid, u what, b *to, u room)
{
    h4(lcid, what, room, 17);
    const u good = step(17);                         /* a failure writes all the same */
    for (u k = 0; k < F(16); k++) if (L[k].lcid == lcid) {
        const b *t = what == 0x1001 ? L[k].lang : what == 0x1002 ? L[k].country : what == 3 ? L[k].l3 : what == 7 ? L[k].c3 : what == 0xb ? L[k].oem : L[k].ansi;
        if (what == 1) { hex(to, lcid + F(29), 4); return good * 5; }
        u n = 0; while (n < room && (to[n] = t[n])) n++;
        return good * (n + 1);
    }
    return 0;
}
/* the library's own functions, where retail's would do too much or get a pointer into the stack */
C u c_malloc(u n) { h(n); if (!step(20)) return 0; u p = F(30); F(30) = p + ((n + 7) & ~7); return p; }
C u c_realloc(u p, u n) { h(p); h(n); return step(21) ? F(31) ? F(31) : p : 0; }
C void c_free(u p) { h(22); h(p); }
C u c_strdup(const b *s) { hs(s, -1); return (u)s ^ F(32); }
C u c_lseek(u fd, u to, u how) { h(fd); h(to); h(how); return !step(23) ? ~0u : how == 1 ? F(17) : how == 2 ? F(18) : to; }
C u c_write(u fd, const b *s, u n) { u z = 0; h(fd); h(n); for (u k = 0; k < n; k++) z |= s[k]; h(z); if (!step(24)) { *(volatile u *)0x9e9feb4 = F(19); return ~0u; } return n < F(20) ? n : F(20); }
C u c_set_cat(u k, const b *name) { h(k); hs(name, -1); return step(25) ? F(24) : 0; }
C u c_expand(const b *name, b *to, b *id, u *cp, u k)
{
    hs(name, -1); h(k); h(id != 0); h(cp != 0);
    if (!step(26)) return 0;
    for (const b *s = (const b *)NAMED; (*to++ = *s++);) ;
    if (id) cp_(id, (b *)&F(21), 6);
    if (cp) *cp = F(23);
    return 1;
}
C u c_lcmap(u lcid, u fl, const b *s, u n, b *to, u room, u cp, u strict) { h4(lcid, fl, room, cp); h(strict); hs(s, n); to[0] = F(25); to[1] = F(26); return F(27); }
C u c_qualified(b *parts, b *id, b *out) { h((u)id); h(out == parts); hs(parts, -1); hs(parts + 0x40, -1); hs(parts + 0x80, -1); cp_(id, (b *)&F(21), 6); if (F(23)) parts[0] = 'Q'; return step(27); }
C u c_translate(u table, u last, u *name) { h(table); h(last); h((u)name); hs((const b *)*name, -1); if (F(35) == (u)name) *name = 0; return 0; }
C u c_tolower(u c) { h(28); h(c); return (((c & 0xff) - 'A' < 26u ? c + 32 : c) & 0xff) | F(28); }
