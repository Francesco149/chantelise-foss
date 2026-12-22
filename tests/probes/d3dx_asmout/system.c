/* what d3dx_asmout's callees are in its probes: an allocator that hands out one block after another and can fail (at the n-th call, or from it on), the
 * assembler's error list and its `def`, which only say what they were given. State at FS (tools/port/probelib.py): FS[0] the next block, FS[1]
 * allocations so far, FS[2] the first that fails (0: none), FS[3] 1: all after it fail too */
typedef unsigned int u;
#define H (*(volatile u *)HASH)
#define F(k) (((volatile u *)FS)[k])
#define OWN __attribute__((used))
static __attribute__((noinline)) void h(u v) { u x = H; H = (x << 5 | x >> 27) + v; }
static void text(const char *s) { if (!s) { h(0x6e756c6c); return; } for (u n = 0; n < 300 && s[n]; n++) h((unsigned char)s[n]); h(0); }
OWN u c_new(u n)
{
    h(0x21); h(n);
    u k = ++F(1);
    if (F(2) && (k == F(2) || (F(3) && k > F(2)))) return 0;
    u p = F(0); F(0) = p + ((n + 31) & ~15u); return p;
}
OWN void c_delete(u p) { h(0x22); h(p); }
/* (assembler, format, ..): what it was given, and the lines it would name. It does not set `failed`, so that who else does is seen */
OWN void c_error(u self, u format, u a, u b)
{
    h(0x23); h(self); h(format);
    h(*(u *)(self + 0x1d0)); h(*(u *)(self + 0x3e0)); h(*(u *)(self + 0x3e4));
    if (format == 0x4d7aa8u || format == 0x4d7abcu || format == 0x4d7b14u) text((const char *)a);
    if (format == 0x4d7af0u || format == 0x4d7ad4u) { text((const char *)a); h(b); }
    if (format == 0x4d7bf8u) h(a);
}
__attribute__((thiscall, used)) void c_def(u self, u constant, const u *value)
{
    h(0x24); h(self); h(constant);
    for (u i = 0; i < 4; i++) h(value[i]);
}
