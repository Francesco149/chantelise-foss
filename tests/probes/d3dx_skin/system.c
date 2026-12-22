/* the made-up world of d3dx_skin's probes: a device that answers about its matrices, the mesh a skin mesh wraps (every method), its index buffer,
 * the heap, and for the conversion a stand-in of the optimised clone (0x48fc31) that sorts the faces by their group. State at FS, set by probes.py;
 * every call and argument goes into the hash H (tools/port/probelib.py), a pointer to a caller's local by what is there. The FAIL_ATth call that may
 * fail does. An object: vtable, references, memory. */
typedef unsigned int u; typedef unsigned char b;
#define H (*(volatile u *)HASH)
#define F(k) (((volatile u *)FS)[k])
enum { COUNT, FAIL_AT, FAIL_WITH, ANSWER, ODD, NEWS, NEW_FAILS_AT, NEW_MAX, HEAP_TOP, BLEND, BLEND2, CAPS_CALLS, INDEXES, SHADERS, BEHAVIOUR, RS_VALUE,
       OPTIONS, FORMAT, N_ATTRIBUTES, REPS, VERTICES_A_GROUP, VERTICES_B, MUL, ADD, LATE,
       ONES_BEHIND };
enum { FAILS_BUT_WRITES = 1, NO_STATE = 2 };                 /* ODD */
#define API __attribute__((stdcall, used))
#define OWN __attribute__((used))
#define THIS __attribute__((thiscall, used))
static __attribute__((noinline)) void h(u v) { u x = H; H = (x << 5 | x >> 27) + v; }
static __attribute__((noinline)) void hs(u n, const u *a) { while (n--) h(*a++); }
#define HASHED(...) do { const u a_[] = { __VA_ARGS__ }; hs(sizeof a_ / 4, a_); } while (0)
static __attribute__((noinline)) int answer(void) { return ++F(COUNT) == F(FAIL_AT) ? F(FAIL_WITH) : F(ANSWER); }
static int writes(int r) { return r >= 0 || (F(ODD) & FAILS_BUT_WRITES); }
/* a block: junk whose DWORDs as indices point at no memory, the room to the next one marked */
static __attribute__((noinline)) u taken(u n)
{
    u at = F(HEAP_TOP), all = (n + 31) & ~15u;
    F(HEAP_TOP) = at + all;
    /* the room behind it differs at every address, so that one row too many shows; ONES_BEHIND: all ones, which a row of group numbers reads as
     * "not placed" */
    for (u i = 0; i < all; i++) ((volatile b *)at)[i] = i >= n && F(ONES_BEHIND) ? 0xff : i % 4 == 3 ? 0x3b : i >= n ? (b)((at + i) * 0x9du ^ (at + i) >> 6) : 0xc3 + i;
    return at;
}
OWN u c_new(u n)                                             /* never past HEAP_END, whatever a planted change asks for */
{
    HASHED(0x2f, n);
    return ++F(NEWS) == F(NEW_FAILS_AT) || n > F(NEW_MAX) || F(HEAP_TOP) + n > HEAP_END - 0x1000 ? 0 : taken(n);
}
OWN void c_delete(u p) { HASHED(0x30, p); }
API u f_AddRef(u *o) { HASHED(0x21, (u)o); return ++o[1]; }
API u f_Release(u *o) { HASHED(0x22, (u)o); return --o[1]; }
/* the mesh's methods: each its own number */
#define M1(k) API u f_m##k(u *o) { HASHED(k, (u)o); return answer(); }
#define M2(k) API u f_m##k(u *o, u a) { HASHED(k, (u)o, a); return answer(); }
#define M3(k) API u f_m##k(u *o, u a, u c) { HASHED(k, (u)o, a, c); return answer(); }
M1(0x10) M1(0x14) M1(0x3c) M1(0x44) M1(0x5c)
M2(0x1c) M2(0x24) M2(0x30) M2(0x34)
M3(0x38) M3(0x40) M3(0x58)
API u f_options(u *o) { HASHED(0x20, (u)o); return F(OPTIONS); }
API u f_fvf(u *o) { HASHED(0x18, (u)o); return F(FORMAT); }
API int f_clone(u *o, u options, u fvf, u device, u *out)
{
    HASHED(0x28, (u)o, options, fvf, device, *out);
    int r = answer();
    if (writes(r)) *out = 0x1234567;
    return r;
}
API int f_table(u *o, u rows, u *n)
{
    HASHED(0x48, (u)o, rows, *n);
    int r = answer();
    if (writes(r) && F(N_ATTRIBUTES) != 0x5a5a5a5a) *n = F(N_ATTRIBUTES);
    return r;
}
API int f_reps(u *o, u adjacency, u *to)
{
    HASHED(0x50, (u)o, adjacency);
    int r = answer();
    const u *from = (const u *)F(REPS);
    if (writes(r)) for (u i = 0; i < o[12]; i++) to[i] = from[i];
    return r;
}
/* the device */
API int f_caps(u *d, u *caps)
{
    HASHED(0x61, (u)d);
    for (u i = 0; i < 53; i++) caps[i] = 0x1000 + i;
    caps[42] = ++F(CAPS_CALLS) == 1 ? F(BLEND) : F(BLEND2);
    caps[43] = F(INDEXES);
    caps[49] = F(SHADERS);
    return answer();
}
API int f_created(u *d, u *to)
{
    HASHED(0x62, (u)d);
    to[0] = 3; to[1] = 1; to[2] = 0x77; to[3] = F(BEHAVIOUR);
    return answer();
}
API int f_get_state(u *d, u state, u *value)
{
    HASHED(0x63, (u)d, state, *value);
    int r = answer();
    if (!(F(ODD) & NO_STATE)) *value = F(RS_VALUE);
    return r;
}
API int f_set_state(u *d, u state, u value) { HASHED(0x64, (u)d, state, value); return answer(); }
/* buffers: the index buffer, the vertex remap; the new mesh's vertex buffer */
API int f_lock(u *o, u from, u n, u *data, u flags)
{
    HASHED(0x65, (u)o, from, n, *data, flags);
    int r = answer();
    *data = o[2];
    return r;
}
API int f_unlock(u *o) { HASHED(0x66, (u)o); return answer(); }
API u f_pointer(u *o) { HASHED(0x67, (u)o); return o[2]; }
API int f_lock_vertices(u *o, u flags, u *data)
{
    HASHED(0x68, (u)o, flags, *data);
    int r = answer();
    *data = o[17];
    return r;
}
/* 0x48fc31: faces by their attribute (the group), a range each, vertices a range, a remap that is any */
THIS int c_optimize(u *mesh, u flags, u adjacency, u adjacency_out, u *face_remap, u **vertex_remap, u fvf, u **out)
{
    HASHED(0x69, (u)mesh, flags, adjacency, adjacency_out, (u)face_remap, fvf, (u)*vertex_remap, (u)*out);
    const u faces = mesh[22], vertices = mesh[12], *attribute = (const u *)mesh[18];
    hs(faces, attribute);
    int r = answer();
    if (!writes(r)) return r;
    u *table = (u *)taken(20 * faces), *m = (u *)taken(0x48), *map, *to;
    u at = 0, rows = 0, total = 0;
    for (u g = 0; g < 64 && at < faces; g++) {
        u first = at;
        for (u f = 0; f < faces; f++)
            if (attribute[f] == g) face_remap[at++] = f;
        if (at == first) continue;
        u n = F(VERTICES_A_GROUP) + (g * F(VERTICES_B) & 3);
        u *row = table + 5 * rows++;
        row[0] = g; row[1] = first; row[2] = at - first; row[3] = total; row[4] = n;
        total += n;
    }
    map = (u *)taken(4 * total);
    for (u i = 0; i < total; i++) map[i] = vertices ? (i * F(MUL) + F(ADD)) % vertices : 0;
    to = (u *)taken(12);
    to[0] = VBUF_VT; to[1] = 1; to[2] = (u)map;
    m[0] = NEWMESH_VT; m[1] = 1; m[12] = total; m[17] = taken(total * 48); m[20] = (u)table; m[21] = rows;
    *vertex_remap = to;
    *out = m;
    return r;
}
/* the 32-bit class and the attach of a probe of the creation */
THIS u c_ctor32(u *self) { HASHED(0x6a, (u)self); self[0] = 0x32323232; return (u)self; }
THIS int c_attach(u *self, u mesh, u bones, u n) { HASHED(0x6b, (u)self, mesh, bones, n); return answer(); }
THIS u c_delete32(u *self, u flags) { HASHED(0x6c, (u)self, flags); return 0; }
THIS u c_delete16(u *self, u flags) { HASHED(0x6d, (u)self, flags); return 0; }
