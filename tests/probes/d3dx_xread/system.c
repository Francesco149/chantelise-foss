/* d3dx_xread's made-up system: IDirectXFileData objects and references made of blobs, the heap, the locale, and stand-ins for the mesh builder
 * (0x495890) and the material packer (0x494e91). An object: vtable, references, data (a reference: its target), size, type, the list of its
 * children (ends with 0), how far it has been walked. State at FS, set by probes.py; every call goes into the hash H. Method call number
 * FAIL_AT answers FAIL_WITH; allocation number NEW_FAILS_AT is refused, and any above TOO_MUCH bytes. */
typedef unsigned int u; typedef unsigned char b;
#define H (*(volatile u *)HASH)
#define F(k) (((volatile u *)FS)[k])
enum { COUNT, FAIL_AT, FAIL_WITH, ANSWER, ODD, NEWS, NEW_FAILS_AT, HEAP_TOP, LOCALE, NO_DUP, BUILD, PACK, MESH };
#define API __attribute__((stdcall, used))
#define OWN __attribute__((used))
static __attribute__((noinline)) void h(u v) { u x = H; H = (x << 5 | x >> 27) + v; }
static __attribute__((noinline)) void h3(u a, u v, u w) { h(a); h(v); h(w); }
/* 1 = the method does what it does; else *r is what it answers without (a failure that is a success writes all the same) */
static __attribute__((noinline)) int goes(int *r)
{
    int fails = ++F(COUNT) == F(FAIL_AT);
    *r = fails ? F(FAIL_WITH) : F(ANSWER);
    return !fails || *r >= 0;
}
API u f_AddRef(u *o) { h3(0x21, (u)o, 0); return ++o[1]; }
API u f_Release(u *o) { h3(0x22, (u)o, 0); return --o[1]; }
static __attribute__((noinline)) void given(u *o, u *out) { *out = (u)o; o[1]++; }
API int f_QueryInterface(u *o, const u *iid, u *out)
{
    h3(0x23, (u)o, iid[0]);
    int r;
    if (!goes(&r)) return r;
    if ((iid[0] == 0x3d82ab44u) != (o[0] == VT_DATA) || !o[2]) { if (F(ODD)) *out = 0; return 0x80004002; }
    given(o, out);
    return r;
}
API int f_GetData(u *o, u name, u *size, u *data)
{
    h3(0x24, (u)o, name);
    int r;
    if (goes(&r)) { *size = o[3]; *data = o[2]; }
    return r;
}
API int f_GetType(u *o, u *type)
{
    h3(0x25, (u)o, 0);
    int r;
    if (goes(&r)) *type = o[4];
    return r;
}
API int f_GetNextObject(u *o, u *out)
{
    h3(0x26, (u)o, o[6]);
    int r;
    if (!goes(&r)) return r;
    u *list = (u *)o[5];
    if (!list || !list[o[6]]) { o[6] = 0; return 0x887603f2; }
    given((u *)list[o[6]++], out);
    return r;
}
API int f_Resolve(u *o, u *out)
{
    h3(0x27, (u)o, 0);
    int r;
    if (goes(&r)) given((u *)o[2], out);
    return r;
}
/* the heap: what a block holds and the room behind it differ at every address */
static __attribute__((noinline)) u taken(u n)
{
    u at = F(HEAP_TOP), end = at + ((n + 31) & ~15u);
    F(HEAP_TOP) = end;
    for (u i = at; i < end; i++) *(volatile b *)i = i % 4 == 3 ? 0x3b : (b)(i * 0x9du ^ i >> 6);
    return at;
}
OWN u c_new(u n)
{
    h3(0x28, n, 0);
    return ++F(NEWS) == F(NEW_FAILS_AT) || n > TOO_MUCH ? 0 : taken(n);
}
OWN void c_delete(u p) { h3(0x29, p, 0); }
OWN void c_free(u p) { h3(0x2a, p, 0); }
static __attribute__((noinline)) u text(const b *s) { u n = 0; while (s[n]) h(s[n++]); return n; }
OWN u c_setlocale(u category, const b *name)
{
    h3(0x2b, category, (u)name);
    if (name) text(name);
    return F(LOCALE);
}
OWN u c_strdup(const b *s)
{
    h3(0x2c, (u)s, 0);
    if (F(NO_DUP)) return 0;
    u n = text(s) + 1, at = taken(n);
    for (u i = 0; i < n; i++) ((b *)at)[i] = s[i];
    return at;
}
/* the builder: the arrays stay in the heap, which is compared; what it is told goes into the hash */
OWN int c_build(u *faces, u nf, u *vertices, u nv, u corners, u nc, u fvfdata, u reps, u adjacency, u options, u fvf, u device, u *mesh, u adjacency_out)
{
    h3(*faces, nf, *vertices); h3(nv, corners, nc); h3(fvfdata, reps, adjacency); h3(options, fvf, device); h3(adjacency_out, *mesh, 0x2d);
    int r = F(BUILD);
    if (r >= 0) { *mesh = F(MESH); if (adjacency_out) *(u *)adjacency_out = 0xad1; }
    return r;
}
OWN int c_pack(u materials, u n, u *out)
{
    h3(0x2e, materials, n);
    h3((u)out, *out, 0);
    int r = F(PACK);
    if (r >= 0) *out = 0x7700 + n;
    return r;
}
