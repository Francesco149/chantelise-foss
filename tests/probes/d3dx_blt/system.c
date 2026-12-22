/* what d3dx_blt's probes put in place of the codecs, the heap and the callees: rows made of (y, z) by a rule, every row asked for or handed on into the
 * hash H, a heap that gives one block after the other and refuses the one it is told to, stand-ins that hash what they are given and return what the probe
 * says. State at FS, answers and odd floats at FDATA, set by probes.py */
typedef unsigned int u; typedef unsigned char b;
#define H (*(volatile u *)HASH)
#define F(k) (((volatile u *)FS)[k])
#define A(k) (((volatile u *)FDATA)[16 + (k)])
#define THIS __attribute__((thiscall, used))
#define OWN __attribute__((used))
enum { KIND, SEED, NEXT_BLOCK, END, COUNT, REFUSED, BIG, MADE };
static __attribute__((noinline)) void h(u v) { u x = H; H = ((x << 5 | x >> 27) ^ v) * 0x9e3779b1u + 1; }
static __attribute__((noinline)) u mix(u x) { x ^= x >> 15; x *= 0x2c1b3c6du; x ^= x >> 12; x *= 0x297a2d39u; return x ^ x >> 15; }
/* the bits of a float. 0: 0.5 .. 1; 1: 2^-7 .. 2^8, both signs; 2: any; 3: like 1, one in eight odd (NaNs, some signalling, infinities, -0); 4: 0 or 1; 5: near the largest */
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
/* the codec's width (dword 1046) pixels, but no more than 40 */
static __attribute__((noinline)) u floats(const u *self) { return 4 * (self[1046] > 40 ? 40 : self[1046]); }
THIS void c_decode(u *self, u y, u z, u *row)
{
    h(0x11); h((u)self); h(y); h(z); h((u)row);
    u r = mix(F(SEED) + y * 0x10001 + z * 0x1000003);
    for (u i = 0; i < floats(self); i++) row[i] = bits(r = mix(r + 0x9e3779b9u));
}
THIS void c_encode(u *self, u y, u z, u *row)
{
    h(0x12); h((u)self); h(y); h(z); h((u)row);
    for (u i = 0; i < floats(self); i++) h(row[i]);
}
THIS void c_dtor(u *self, u flag) { h(0x15); h((u)self); h(flag); }
OWN u c_new(u size)
{
    h(0x13); h(size);
    const u at = F(NEXT_BLOCK);
    if (++F(COUNT) == F(REFUSED)) return 0;
    if (size >= 0x8000) return F(BIG);                       /* 0, or a block for sizes of which only the start is used */
    if (at + size + 8 > F(END)) return 0;
    F(NEXT_BLOCK) = at + (size + 7 & ~7u) + 8;
    return at;
}
OWN void c_delete(u block) { h(0x14); h(block); }
__attribute__((stdcall, used)) void c_construct(u at, u size, u n, u ctor) { h(0x16); h(at); h(size); h(n); h(ctor); }
/* a box filter: six arguments. What it returns: answer 0 */
OWN u c_box(u a, u c, u d, u e, u f, u g) { h(0x17); h(a); h(c); h(d); h(e); h(f); h(g); return A(0); }
OWN u c_box2(u a, u c, u d, u e, u f, u g) { h(0x18); h(a); h(c); h(d); h(e); h(f); h(g); return A(0); }
OWN u c_box3(u a, u c, u d, u e, u f, u g) { h(0x19); h(a); h(c); h(d); h(e); h(f); h(g); return A(0); }
OWN u c_mmx(void) { h(0x1a); return A(1); }
/* 0x4a3fe8: the answers 1 and 2 in turn. 0x49fe3d: the answer 3 */
OWN u c_create(const u *side) { h(0x1b); h((u)side); h(side[16]); return A(1 + F(MADE)++); }
THIS u c_convert(u *self, u *other) { h(0x1c); h((u)self); h((u)other); return A(3); }
/* every other thiscall without arguments: one each, so that they are told apart. The box filters of the other formats all return the answer 0; way k of
 * the whole blt returns the answer 4 + k (and sees what the blt and its codecs are by then) */
static __attribute__((noinline)) u other(u who, const u *self) { h(0x20 + who); h((u)self); return A(0); }
static __attribute__((noinline)) u way(u k, const u *blt) { h(0x40 + k); h((u)blt); h(blt[0]); h(blt[1]); h(blt[2]); return A(4 + k); }
THIS u c_49bda8(u *self) { return other(0, self); }
THIS u c_49c03e(u *self) { return other(1, self); }
THIS u c_49c06f(u *self) { return other(2, self); }
THIS u c_49c1bf(u *self) { return other(3, self); }
THIS u c_49c2e3(u *self) { return other(4, self); }
THIS u c_49c432(u *self) { return other(5, self); }
THIS u c_49c585(u *self) { return other(6, self); }
THIS u c_49c6c4(u *self) { return other(7, self); }
THIS u c_49c75f(u *self) { return other(8, self); }
THIS u c_49c8ab(u *self) { return other(9, self); }
THIS u c_49c9cc(u *self) { return other(10, self); }
THIS u c_49cb18(u *self) { return other(11, self); }
THIS u c_49baf4(u *self) { return other(12, self); }
THIS u c_49cc57(u *self) { return way(0, self); }
THIS u c_49cd8f(u *self) { return way(1, self); }
THIS u c_49ce80(u *self) { return way(2, self); }
THIS u c_49d082(u *self) { return way(3, self); }
THIS u c_49d286(u *self) { return way(4, self); }
THIS u c_49d6a9(u *self) { return way(5, self); }
THIS u c_49dc3b(u *self) { return way(6, self); }
THIS u c_49e021(u *self) { return way(7, self); }
THIS u c_49e752(u *self) { return way(8, self); }
THIS u c_49b680(u *self) { return way(9, self); }
