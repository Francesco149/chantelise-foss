/* the device as d3dx_optimize's probes make it (d3dx_mesh's): IDirect3D8, its device, vertex and index buffers with memory behind them, an outer object, the heap.
 * An object: vtable, references, memory, bytes, how often locked. State at FS, set by probes.py; every call and argument goes into the hash H
 * (tools/port/probelib.py), a pointer to a caller's local by what is there. The FAIL_ATth call that may fail does. */
typedef unsigned int u; typedef unsigned char b;
#define H (*(volatile u *)HASH)
#define F(k) (((volatile u *)FS)[k])
enum { COUNT, FAIL_AT, FAIL_WITH, ANSWER, ODD, NEWS, NEW_FAILS_AT, HEAP_TOP, MEMORY_TOP, OBJECT_TOP, ADAPTER, VENDOR, CHIP, INFO_ANSWER, INFO, D3D = INFO + 4,
       GROWS, GROW_FAILS_AT, LATE_ANSWER };
enum { FAILS_BUT_WRITES = 1, LOCKS_TO_0 = 2 };               /* ODD */
#define API __attribute__((stdcall, used))
#define OWN __attribute__((used))
static __attribute__((noinline)) void h(u v) { u x = H; H = (x << 5 | x >> 27) + v; }
static __attribute__((noinline)) void hs(u n, const u *a) { while (n--) h(*a++); }
#define THIS __attribute__((thiscall, used))
#define HASHED(...) do { const u a_[] = { __VA_ARGS__ }; hs(sizeof a_ / 4, a_); } while (0)
static __attribute__((noinline)) int answer(void) { return ++F(COUNT) == F(FAIL_AT) ? F(FAIL_WITH) : F(ANSWER); }
static int writes(int r) { return r >= 0 || (F(ODD) & FAILS_BUT_WRITES); }
/* the room behind a block, up to the next one: bytes that differ at every address, so that one row too many copied from gap to gap shows. As a DWORD they
 * point at no memory */
static void gap(u at, u m) { for (u i = at + m; i < at + ((m + 31) & ~15u); i++) *(volatile b *)i = i % 4 == 3 ? 0x3b : (b)(i * 0x9du ^ i >> 6); }
static __attribute__((noinline)) u taken(u which, u n, b with)
{
    u at = F(which), m = n > 0x1800 ? 0x1800 : n;            /* none of a probe's is larger */
    F(which) = at + ((m + 31) & ~15u);
    /* a DWORD read before it is written is some 0x3b......: as an index it points at no memory, so that a planted change that uses one faults and writes nowhere */
    for (u i = 0; i < m; i++) ((volatile b *)at)[i] = i % 4 == 3 ? 0x3b : with + i;
    gap(at, m);
    return at;
}
/* any object */
API u f_AddRef(u *o) { HASHED(0x21, (u)o); return ++o[1]; }
API u f_Release(u *o) { HASHED(0x22, (u)o); return --o[1]; }
/* buffers */
API int f_Lock(u *o, u from, u n, u *data, u flags)
{
    HASHED(0x23, (u)o, from, n, *data, flags);
    int r = answer();
    if (writes(r)) { *data = F(ODD) & LOCKS_TO_0 ? 0 : o[2]; o[4]++; }
    return r;
}
API int f_Unlock(u *o) { HASHED(0x24, (u)o, o[4]); o[4]--; return answer(); }
/* the device */
static __attribute__((noinline)) int made(u n, u *out)
{
    int r = answer();
    h(*out);
    if (r < 0) return r;
    u *o = (u *)taken(OBJECT_TOP, 20, 0);
    o[0] = BUFFER_VT; o[1] = 1; o[2] = taken(MEMORY_TOP, n, 0xa1); o[3] = n; o[4] = 0;
    *out = (u)o;
    return r;
}
API int f_CreateVertexBuffer(u *d, u n, u usage, u fvf, u pool, u *out) { HASHED(0x25, (u)d, n, usage, fvf, pool); return made(n, out); }
API int f_CreateIndexBuffer(u *d, u n, u usage, u format, u pool, u *out) { HASHED(0x26, (u)d, n, usage, format, pool); return made(n, out); }
API int f_GetDirect3D(u *d, u *out)
{
    HASHED(0x27, (u)d, *out);
    int r = answer();
    if (writes(r)) { u *o = (u *)F(D3D); *out = (u)o; if (o) o[1]++; }
    return r;
}
API int f_GetDeviceCaps(u *d, u *caps) { HASHED(0x28, (u)d); for (u i = 0; i < 53; i++) caps[i] = 0x1000 + i; caps[1] = F(ADAPTER); return answer(); }   /* all of it: the 32-bit mesh looks at the limits */
API int f_GetInfo(u *d, u what, u *to, u n)
{
    HASHED(0x29, (u)d, what, n, to[0], to[1], to[2], to[3]);
    for (u i = 0; i < 4; i++) to[i] = F(INFO + i);
    int r = answer();
    return F(INFO_ANSWER) ? F(INFO_ANSWER) : r;
}
API int f_SetVertexShader(u *d, u s) { HASHED(0x2a, (u)d, s); return answer(); }
API int f_SetStreamSource(u *d, u n, u vb, u stride) { HASHED(0x2b, (u)d, n, vb, stride); return answer(); }
API int f_SetIndices(u *d, u ib, u base) { HASHED(0x2c, (u)d, ib, base); return answer(); }
API int f_DrawIndexedPrimitive(u *d, u kind, u low, u nv, u start, u n) { HASHED(0x2d, (u)d, kind, low, nv, start, n); return answer(); }
/* IDirect3D8 */
API int f_GetAdapterIdentifier(u *o, u adapter, u flags, u *to)
{
    HASHED(0x2e, (u)o, adapter, flags);
    to[257] = to[260] = 0x1002; to[258] = F(VENDOR); to[259] = F(CHIP);
    return answer();
}
/* the heap */
OWN u c_new(u n) { HASHED(0x2f, n); return ++F(NEWS) == F(NEW_FAILS_AT) ? 0 : taken(HEAP_TOP, n, 0xc3); }
OWN void c_delete(u p) { HASHED(0x30, p); }
API u f_GetProcessHeap(void) { h(0x31); return 0x5678; }
API u f_HeapValidate(u heap, u flags, u p) { HASHED(0x32, heap, flags, p); return 0; }
OWN void c_mute(u on) { HASHED(0x33, on); }
/* ---- what is not ported: stand-ins that say what they were given ---- */
typedef unsigned short w;
/* 0x484844, 0x4848e2: a value appended to an array that has room (the made-up meshes never need more than the first 256) */
OWN u c_grow_dwords(u **array, const u *value, u *n, const u *room)
{
    HASHED(0x34, *value, *n, *room);
    if (++F(GROWS) == F(GROW_FAILS_AT)) return 0;
    (*array)[(*n)++] = *value;
    return 1;
}
OWN u c_grow_words(w **array, const w *value, u *n, const u *room)
{
    HASHED(0x35, *value, *n, *room);
    if (++F(GROWS) == F(GROW_FAILS_AT)) return 0;
    (*array)[(*n)++] = *value;
    return 1;
}
/* 0x4896db: the vertex buffer in place */
THIS u c_in_place(const u *mesh, const u *vertex_map, u vertices)
{
    HASHED(0x36, (u)mesh, vertices);
    for (u i = 0; i < mesh[0x30 / 4]; i++) h(vertex_map[i]);
    return F(LATE_ANSWER);
}
/* 0x4833df: adjacency rewritten in place */
OWN u c_adjacency(const u *place, u *adjacency, u faces)
{
    HASHED(0x37, (u)adjacency, faces);
    for (u i = 0; i < faces; i++) h(place[i]);
    adjacency[0] ^= 0x5a5a5a5a;
    return F(LATE_ANSWER);
}
