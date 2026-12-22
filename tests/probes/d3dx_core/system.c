/* the system as d3dx_core's probes make it: registry, Windows version, the two Direct3D DLLs, and what stands behind a vtable or the math table.
 * State at FS, set by probes.py; every argument goes into the hash H (tools/port/probelib.py), a pointer to a caller's local by what is there */
typedef unsigned int u; typedef unsigned char b;
#define H (*(volatile u *)HASH)
#define F(k) (((volatile u *)FS)[k])
#define API __attribute__((stdcall, used))
#define OWN __attribute__((used))
#define THIS __attribute__((thiscall, used))
static __attribute__((noinline)) void h(u v) { u x = H; H = (x << 5 | x >> 27) + v; }
static __attribute__((noinline)) void text(const b *s) { h((u)s); while (*s) h(*s++); }
API u f_RegOpenKeyA(u key, const b *sub, u *out) { h(0x21); h(key); text(sub); if (F(5)) h(*out); if (F(0) == 0) *out = F(1); return F(0); }
API u f_RegQueryValueExA(u key, const b *name, u r, u *type, u *data, u *size) { h(0x22); h(key); text(name); h(r); h(*size); if (F(28)) h(*data); if (F(2) == 0 || F(27)) { *type = F(3); *data = F(4); } return F(2); }
API u f_RegCloseKey(u key) { h(0x23); h(key); return F(6); }
API u f_GetVersionExA(u *v) { h(0x24); for (u i = 0; i < 37; i++) h(v[i]); for (u i = 0; i < 4; i++) v[1 + i] = F(8 + i); return F(7); }
API u f_IsProcessorFeaturePresent(u n) { h(0x25); h(n); return F(12); }
static u debug(const b *name) { return name[4] == 'd'; }
API u f_GetModuleHandleA(const b *name) { h(0x26); text(name); return F(13 + debug(name)); }
API u f_LoadLibraryA(const b *name) { h(0x27); text(name); return F(15 + debug(name)); }
API u f_GetProcAddress(u dll, const b *name) { h(0x28); h(dll); text(name); return dll == F(15) ? F(17) : F(18); }
OWN u c_mute(u on) { h(0x29); h(on); return F(19); }
OWN u c_mute_debug(u on) { h(0x2a); h(on); return F(20); }
OWN u c_feature(u n) { h(0x2b); h(n); return n == 6 ? F(21) : n == 7 ? F(22) : n == 10 ? F(23) : 0; }
API u f_normal(u out, u v, u m) { h(0x2c); h(out); h(v); h(m); return F(24); }
API u f_matrix(u a, u e, u c, u d, u i, u j, u k) { h(0x2d); h(a); h(e); h(c); h(d); h(i); h(j); h(k); return F(25); }
THIS u c_ctor(u *self) { h(0x2e); h((u)self); *self = H; return 0; }
THIS u c_dtor(u *self, u flag) { h(0x2f); h((u)self); h(self[3]); h(flag); return 0; }
THIS u c_init(u *self, u size) { h(0x30); h((u)self); h(size); for (u i = 0; i < 4; i++) h(self[i]); return F(26); }
