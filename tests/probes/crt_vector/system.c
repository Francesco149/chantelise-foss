/* a constructor and a destructor: which object, what was in it and in which order, into the hash; each leaves its mark in the object */
typedef unsigned int u;
#define H (*(volatile u *)HASH)
static __attribute__((noinline)) void h(u v) { u x = H; H = (x << 5 | x >> 27) + v; }
__attribute__((thiscall, used)) void c_make(u *o) { h(1); h((u)o); h(*o); *o = H; }
__attribute__((thiscall, used)) void c_unmake(u *o) { h(2); h((u)o); h(*o); *o = H; }
