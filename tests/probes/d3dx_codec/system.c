/* what stands behind the calls d3dx_codec does not have itself: the 35 other constructors, the type conversion 0x49f421 and the slots of a
 * made-up vtable. State at FS, set by probes.py; every argument goes into the hash H (tools/port/probelib.py), and the object's fields */
typedef unsigned int u;
#define H (*(volatile u *)HASH)
#define F(k) (((volatile u *)FS)[k])
#define THIS __attribute__((thiscall, used))
static __attribute__((noinline)) void h(u v) { u x = H; H = (x << 5 | x >> 27) + v; }
/* the fields a call may find changed: vtable, format, kind, packed, key, palettised, pixels, dither; box, the other side, pitches, sizes */
static __attribute__((noinline)) void fields(const u *self) { for (int i = 0; i < 12; i++) if (i < 7 || i == 11) h(self[i]); for (int i = 1036; i < 1051; i++) h(self[i]); }
/* a constructor of another format: FS 0 what it returns (0: this), 1 the key it leaves, 2 the vtable */
static __attribute__((noinline)) u made(u which, u *self, const u *side) { h(0x40 + which); h((u)self); h((u)side); self[0] = F(2); self[4] = F(1); return F(0) == 0 ? (u)self : F(0) == 1 ? 0 : F(0); }
THIS u c_4a3034(u *self, const u *side) { return made(0, self, side); }
THIS u c_4a3050(u *self, const u *side) { return made(1, self, side); }
THIS u c_4a3258(u *self, const u *side) { return made(2, self, side); }
THIS u c_4a3274(u *self, const u *side) { return made(3, self, side); }
THIS u c_4a3561(u *self, const u *side) { return made(4, self, side); }
THIS u c_4a357d(u *self, const u *side) { return made(5, self, side); }
THIS u c_4a3599(u *self, const u *side) { return made(6, self, side); }
THIS u c_4a35b5(u *self, const u *side) { return made(7, self, side); }
THIS u c_4a35d1(u *self, const u *side) { return made(8, self, side); }
THIS u c_4a367a(u *self, const u *side) { return made(9, self, side); }
THIS u c_4a3705(u *self, const u *side) { return made(10, self, side); }
THIS u c_4a3913(u *self, const u *side) { return made(11, self, side); }
THIS u c_4a392f(u *self, const u *side) { return made(12, self, side); }
THIS u c_4a394b(u *self, const u *side) { return made(13, self, side); }
THIS u c_4a3967(u *self, const u *side) { return made(14, self, side); }
THIS u c_4a399f(u *self, const u *side) { return made(15, self, side); }
THIS u c_4a3abc(u *self, const u *side) { return made(16, self, side); }
THIS u c_4a3ad8(u *self, const u *side) { return made(17, self, side); }
THIS u c_4a3af4(u *self, const u *side) { return made(18, self, side); }
THIS u c_4a3b15(u *self, const u *side) { return made(19, self, side); }
THIS u c_4a3b31(u *self, const u *side) { return made(20, self, side); }
THIS u c_4a3b4d(u *self, const u *side) { return made(21, self, side); }
THIS u c_4a3b69(u *self, const u *side) { return made(22, self, side); }
THIS u c_4a3b85(u *self, const u *side) { return made(23, self, side); }
THIS u c_4a3ed6(u *self, const u *side) { return made(24, self, side); }
THIS u c_4a3eee(u *self, const u *side) { return made(25, self, side); }
THIS u c_4a3fd0(u *self, const u *side) { return made(26, self, side); }
THIS u c_4a3f06(u *self, const u *side) { return made(27, self, side); }
THIS u c_4a3f1e(u *self, const u *side) { return made(28, self, side); }
THIS u c_4a3f36(u *self, const u *side) { return made(29, self, side); }
THIS u c_4a3ba1(u *self, const u *side) { return made(30, self, side); }
THIS u c_4a3e66(u *self, const u *side) { return made(31, self, side); }
THIS u c_4a3e82(u *self, const u *side) { return made(32, self, side); }
THIS u c_4a3eba(u *self, const u *side) { return made(33, self, side); }
THIS u c_4a3fb8(u *self, const u *side) { return made(34, self, side); }
/* 0x49f421: FS 3 the row it gives back (0: the one it got) */
THIS u c_convert(u *self, u *row) { h(0x80); h((u)self); h((u)row); fields(self); for (int i = 0; i < 4; i++) h(row[i]); return F(3) ? F(3) : (u)row; }
/* slot 1 and 2: what the object is like then, the row; encode may swap the vtable (FS 4): decode is looked up after it */
static __attribute__((noinline)) void row_call(u who, const u *self, u y, u z, const u *row) { h(who); h((u)self); h(y); h(z); h((u)row); fields(self); for (int i = 0; i < 4; i++) h(row[i]); }
THIS u c_encode(u *self, u y, u z, u *row) { row_call(0x81, self, y, z, row); row[0] += 0x11; if (F(4)) self[0] = F(4); return 0; }
THIS u c_decode(u *self, u y, u z, u *row) { row_call(0x82, self, y, z, row); row[1] += 0x22; return 0; }
THIS u c_decode2(u *self, u y, u z, u *row) { row_call(0x83, self, y, z, row); row[2] += 0x33; return 0; }
THIS u c_quantise(u *self) { h(0x84); h((u)self); fields(self); return 0; }
/* 0x483be3 (the constructor loop, its element constructor empty) and 0x49fbd5 (the base constructor) as the callers see them: their arguments */
__attribute__((stdcall, used)) u c_construct(u at, u size, u n, u ctor) { h(0x85); h(at); h(size); h(n); h(ctor); return 0; }
THIS u c_base(u *self, u side, u bits, u kind) { h(0x86); h((u)self); h(side); h(bits); h(kind); return (u)self; }
