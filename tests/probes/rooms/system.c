/* what the map scripts call, as rooms' probes make it: every stand-in puts its number, its arguments and what the script has written so far into the
 * hash H (so the order of writes and calls counts), may change one dword of the state (the script must read it again), returns what FS says */
typedef unsigned int u; typedef unsigned char b;
#define H (*(volatile u *)HASH)
#define F(k) (((volatile u *)FS)[k])
#define V(a) (*(volatile u *)(a))
#define FN __attribute__((used))
static __attribute__((noinline)) void h(u v) { u x = H; H = (x << 5 | x >> 27) + v; }
static __attribute__((noinline)) u seen(u k, const u *a, u n)
{
    h(k);
    while (n--) h(*a++);
    for (volatile u *l = (volatile u *)FDATA; *l; l++) h(V(*l));          /* what to look at: probes.py */
    const u s = 0x9c3c368 + 17068 * V(0x9b272ac);
    for (u i = 0; i != 48; i += 4) { h(V(s + 0x3a70 + i)); h(V(s + 0x3ad4 + i)); }
    h(V(s + 0x37c9)); h(V(s + 0x37fd));
    h(V(0x9ce3728 + 668 * V(0x9dbe718) + 0x264));
    if (F(2 * k)) V(F(2 * k)) = F(2 * k + 1);
    return F(32 + k);
}
FN u c_warp(u a, u c, u d) { u v[] = { a, c, d }; return seen(0, v, 3); }
FN u c_carry(void) { return seen(1, 0, 0); }
FN u c_drawn(void) { return seen(2, 0, 0); }
FN u c_chest(void) { return seen(3, 0, 0); }
FN u c_held(u a) { return seen(4, &a, 1); }
FN u c_foes(u a, u c, u d) { u v[] = { a, c, d }; return seen(5, v, 3); }
FN u c_spawn(u a, u c, u d, u e) { u v[] = { a, c, d, e }; return seen(6, v, 4); }
FN u c_clip(u a, u c) { u v[] = { a, c }; return seen(7, v, 2); }
FN u c_event(u a, u c, u d) { u v[] = { a, c, d }; return seen(8, v, 3); }
FN u c_effect(u a, u c, u d, u e, u f) { u v[] = { a, c, d, e, f }; return seen(9, v, 5); }
FN u c_shake(u a, u c, u d, u e) { u v[] = { a, c, d, e }; return seen(10, v, 4); }
FN u c_sound(u a) { return seen(11, &a, 1); }
FN u c_wraiths(void) { return seen(12, 0, 0); }
