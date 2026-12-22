/* the three system functions as the probes make them: the arguments into the hash, the answer from FS */
typedef unsigned int u;
#define H (*(volatile u *)HASH)
#define API __attribute__((stdcall, used))
static __attribute__((noinline)) void h(u v) { u x = H; H = (x << 5 | x >> 27) + v; }
API u f_DirectInput8Create(u a, u b, u c, u d, u e) { h(1); h(a); h(b); h(c); h(d); h(e); return *(volatile u *)FS; }
API u f_Direct3DCreate8(u a) { h(2); h(a); return *(volatile u *)FS; }
API u f_DirectXFileCreate(u a) { h(3); h(a); return *(volatile u *)FS; }
