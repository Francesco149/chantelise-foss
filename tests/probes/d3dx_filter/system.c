/* what d3dx_filter's probes put in place of the codecs and the heap: rows made of (y, z, x, channel) by a rule, every row asked for or handed on into
 * the hash H, a heap that gives one block after the other and refuses the one it is told to. State at FS, set by probes.py */
typedef unsigned int u; typedef unsigned char b;
#define H (*(volatile u *)HASH)
#define F(k) (((volatile u *)FS)[k])
#define THIS __attribute__((thiscall, used))
#define OWN __attribute__((used))
enum { KIND, SEED, NEXT_BLOCK, END, COUNT, REFUSED, FLOATS_IN, FLOATS_OUT };
static __attribute__((noinline)) void h(u v) { u x = H; H = ((x << 5 | x >> 27) ^ v) * 0x9e3779b1u + 1; }
static __attribute__((noinline)) u mix(u x) { x ^= x >> 15; x *= 0x2c1b3c6du; x ^= x >> 12; x *= 0x297a2d39u; return x ^ x >> 15; }
/* the bits of a float (the odd ones: probes.py ODD, only code is taken from here). 0: 0.5 .. 1; 1: 2^-7 .. 2^8, both signs; 2: any; 3: like 1, one in eight odd; 4: 0 or 1; 5: near the largest */
static __attribute__((noinline)) u bits(u r)
{
    const u k = F(KIND);
    if (k == 0) return 0x3f000000 | r >> 9;
    if (k == 2) return r;
    if (k == 4) return r & 1 ? 0x3f800000 : 0;
    if (k == 5) return (r & 0x80000000) | 0x7e800000 | (r & 0xffffff);
    if (k == 3 && (r & 0x700) == 0) return ((const u *)FDATA)[r >> 4 & 7];
    return (r & 0x807fffff) | (0x78 + (r >> 27 & 15)) << 23;
}
THIS void c_decode(u *self, u y, u z, u *row)
{
    h(0x11); h((u)self); h(y); h(z); h((u)row);
    u r = mix(F(SEED) + y * 0x10001 + z * 0x1000003);
    for (u i = 0; i < F(FLOATS_IN); i++) row[i] = bits(r = mix(r + 0x9e3779b9u));
}
THIS void c_encode(u *self, u y, u z, u *row)
{
    h(0x12); h((u)self); h(y); h(z); h((u)row);
    for (u i = 0; i < F(FLOATS_OUT); i++) h(row[i]);
}
/* 0x49db3b (not ported: behind a gate) keeps the FPU's control word in 16 bits of a dword of its stack and all 32 in the global 0x9e9fe3c: the rest is
 * whatever lay there. Written here, in the caller's frame, so that both sides find the same */
OWN u c_new(u size)
{
    if ((u)__builtin_return_address(0) == 0x49db4d) ((volatile u *)&size)[7] = 0x55555555;
    h(0x13); h(size);
    const u at = F(NEXT_BLOCK);
    if (++F(COUNT) == F(REFUSED) || at + size + 8 > F(END)) return 0;
    F(NEXT_BLOCK) = at + (size + 7 & ~7u) + 8;
    return at;
}
OWN void c_delete(u block) { h(0x14); h(block); }
