/* the system as crt_init's probes make it: state at FS, set by probes.py (fos); every argument goes into the hash H (tools/port/probelib.py) */
typedef unsigned int u; typedef unsigned char b; typedef unsigned short w;
#define H (*(volatile u *)HASH)
#define F(k) (((volatile u *)FS)[k])
#define API __attribute__((stdcall, used))
static __attribute__((noinline)) void h(u v) { u x = H; H = (x << 5 | x >> 27) + v; }
static __attribute__((noinline)) void cp_(volatile b *to, const volatile b *from, u n) { while (n--) *to++ = *from++; }
API int f_GetCPInfo(u cp, b *p) { h(0x21); h(cp); cp_(p, (b *)FS + 0xc0, 20); return F(30); }
API u f_GetOEMCP(void) { h(0x22); return F(28); }
API u f_GetACP(void) { h(0x23); return F(29); }
API void f_GetStartupInfoA(u *p) { h(0x24); for (u k = 0; k < 17; k++) p[k] = 0; p[12] = F(31) << 16 | F(44); p[13] = F(32); }
API u f_GetStdHandle(u n) { h(0x25); h(n); return F(33 + (0xfffffff6u - n)); }
API u f_GetFileType(u n) { h(0x26); h(n); return (F(36) >> (n & 7) * 4) & 15; }
API u f_SetHandleCount(u n) { h(0x27); h(n); return n; }
API u f_GetModuleFileNameA(u m, b *to, u n) { h(0x28); h(m); h(n); cp_(to, (b *)FS + 0xe0, 16); return 11; }
API int f_WideCharToMultiByte(u cp, u fl, const w *s, int n, b *to, int nd, u def, u *odd) { h(0x29); h(cp); h(fl); h(n); h(nd); h(def); if (n < 0) { n = 0; while (s[n]) n++; n++; } if (odd) *odd = F(38); if (F(37) & (to ? 2 : 1)) return 0; if (!to) return n; if (n > nd) n = nd; for (int k = 0; k < n; k++) to[k] = (b)s[k]; return n; }
API u f_GetEnvironmentStringsW(void) { h(0x2a); u r = F(39); if (F(41) & 1) F(39) = 0; return r; }
API u f_GetEnvironmentStrings(void) { h(0x2b); return F(40); }
API u f_FreeEnvironmentStringsW(u p) { h(0x2c); h(p); return 1; }
API u f_FreeEnvironmentStringsA(u p) { h(0x2d); h(p); return 1; }
API u f_GetTimeZoneInformation(b *p) { h(0x2e); cp_(p, (b *)FDATA, 172); return F(42); }
__attribute__((used)) u c_StringType(u info, const b *s, u n, w *to, u cp, u lcid, u err) { h(0x2f); h(info); h(n); h(cp); h(lcid); h(err); if (n < 4) h(s[n]); /* a short text: _isctype ends it */ for (u k = 0; k < n; k++) { h(s[k]); to[k] = s[k] >= 'A' && s[k] <= 'Z' ? 0x101 : s[k] >= 'a' && s[k] <= 'z' ? 2 : s[k] >= 0xc0 ? s[k] & 7 : 0; } return F(43); }
__attribute__((used)) u c_LCMap(u lcid, u fl, const b *s, u n, b *to, u nd, u cp, u err) { h(0x30); h(lcid); h(fl); h(n); h(nd); h(cp); h(err); for (u k = 0; k < n; k++) to[k] = s[k] ^ (b)(fl >> 3); return n; }
