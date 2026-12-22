/* d3dx_xtop's made-up system: d3dxof.dll (the file object, its enumerator, data objects, references), the reader of one mesh object, meshes,
 * buffers and the few library functions behind them. Every call and argument goes into the hash, a pointer to a caller's local by what is there.
 * The FAIL_ATth call that may fail does. All of it has to fit a probe line: kept small. */
typedef unsigned int u; typedef unsigned char b;
#define H (*(volatile u *)HASH)
#define F(k) (((volatile u *)FS)[k])
enum { COUNT, FAIL_AT, FAIL_WITH, ANSWER, ODD, NEWS, NEW_FAILS_AT, HEAP_TOP, TOP_, MODULE, LIBRARY, PROC, NLE, LE, FILE_ = LE + 3, ENUM_, LIST };
#define API __attribute__((stdcall, used))
#define OWN __attribute__((used))
#define NI static __attribute__((noinline))
NI void h(u v) { u x = H; H = (x << 5 | x >> 27) + v; }
NI void hs(u n, const u *a) { while (n--) h(*a++); }
#define HASHED(...) do { const u a_[] = { __VA_ARGS__ }; hs(sizeof a_ / 4, a_); } while (0)
NI int answer(void) { return ++F(COUNT) == F(FAIL_AT) ? (int)F(FAIL_WITH) : (int)F(ANSWER); }
NI int writes(int r) { return r >= 0 || F(ODD); }
/* memory: handed out in turn; small ones hold bytes that differ everywhere */
NI u taken(u n)
{
    u at = F(TOP_), m = n > 0x400 ? 0x400 : n;
    F(TOP_) = at + ((m + 19) & ~3u);
    for (u i = 0; i < m + 16; i++) ((volatile b *)at)[i] = (b)(i * 0x9du ^ at >> 2);
    return at;
}
NI u *object(u vt, u a, u c, u d)
{
    u *o = (u *)taken(48);
    o[0] = vt; o[1] = 1; o[2] = a; o[3] = c; o[4] = d;
    return o;
}
/* a method that hands something out: r, and if it writes, value into *to */
NI int gives(u *to, u value)
{
    int r = answer();
    h(*to);
    if (writes(r)) *to = value;
    return r;
}
API u f_AddRef(u *o) { HASHED(1, (u)o); return ++o[1]; }
API u f_Release(u *o) { HASHED(2, (u)o); return --o[1]; }
/* d3dxof.dll */
API u f_GetModuleHandleA(u name) { HASHED(3, name); return F(MODULE); }
API u f_LoadLibraryA(u name) { HASHED(4, name); return F(LIBRARY); }
API int f_Create(u *out) { h(5); return gives(out, F(FILE_)); }
API u f_GetProcAddress(u module, u name) { HASHED(6, module, name); return F(PROC) ? (u)f_Create : 0; }
API u f_GetLastError(void) { h(7); return F(LE + F(NLE)++); }
API int f_Register(u *o, u text, u size) { HASHED(8, (u)o, text, size); return answer(); }
API int f_CreateEnum(u *o, u source, u flags, u *out) { HASHED(9, (u)o, source, flags); return gives(out, F(ENUM_)); }
/* the enumerator: the top objects, a list ending in 0 */
API int f_NextTop(u *o, u **out)
{
    HASHED(10, (u)o, (u)*out);
    int r = answer();
    if (r < 0) return r;
    u *node = *(u **)F(LIST);
    if (!node) return (int)0x88780004;
    F(LIST) += 4;
    node[1]++;
    *out = node;
    return r;
}
/* a data object: vtable, refs, id, data, size, children (0 ends), the next child, what the reader finds */
API int f_GetType(u *o, u *out) { HASHED(11, (u)o); int r = answer(); if (writes(r)) *out = o[2]; return r; }
API int f_GetData(u *o, u name, u *size, u *data)
{
    HASHED(12, (u)o, name);
    int r = answer();
    if (writes(r)) { *size = o[4]; *data = o[3]; }
    return r;
}
API int f_NextChild(u *o, u **out)
{
    HASHED(13, (u)o, (u)*out);
    int r = answer();
    if (r < 0) return r;
    u *at = (u *)o[5] + o[6];
    if (!*at) return (int)0x88780004;
    o[6]++;
    *out = object(FDATA + 0xc0, *at == 1 ? 0 : *at, 0, 0);
    return r;
}
API int f_QueryInterface(u *o, const u *id, u **out)
{
    HASHED(14, (u)o, id[0], id[1], id[2], id[3], (u)*out);
    int r = answer();
    u *node = (u *)o[2];
    if (r >= 0 && !node) r = (int)0x80004002;
    if (r >= 0) { node[1]++; *out = node; }
    return r;
}
/* ID3DXBuffer */
API u f_Pointer(u *o) { HASHED(15, (u)o); return o[2]; }
NI u *buffer(u mem) { return object(FDATA + 0xd0, mem, 0, 0); }
API int f_CreateBuffer(u size, u **out)
{
    HASHED(16, size);
    return gives((u *)out, (u)buffer(taken(size)));
}
/* a mesh: vtable, refs, vertices, faces, fvf, options, the three blocks */
NI u *mesh(u nv, u nf, u fvf, u options, u vb, u ib, u attributes)
{
    u *o = object(FDATA, nv, nf, fvf);
    o[5] = options; o[6] = vb; o[7] = ib; o[8] = attributes;
    return o;
}
NI u *blank(u nv, u nf, u fvf, u options)
{
    u vb = taken(64 * nv), ib = taken(12 * nf);
    return mesh(nv, nf, fvf, options, vb, ib, taken(4 * nf));
}
API u f_NumFaces(u *o) { HASHED(17, (u)o); return o[3]; }
API u f_NumVertices(u *o) { HASHED(18, (u)o); return o[2]; }
API u f_FVF(u *o) { HASHED(19, (u)o); return o[4]; }
API u f_Options(u *o) { HASHED(20, (u)o); return o[5]; }
API int f_Clone(u *o, u options, u fvf, u device, u **out)
{
    HASHED(21, (u)o, options, fvf, device);
    return gives((u *)out, (u)blank(o[2], o[3] < 16 ? o[3] : 16, fvf, options));
}
API int f_GetVB(u *o, u **out) { HASHED(22, (u)o); return gives((u *)out, (u)object(FDATA + 0xe0, o[6], 0, 0)); }
NI int lock(u *o, u what, u flags, u *out) { HASHED(23, (u)o, what, flags); return gives(out, o[what]); }
NI int unlock(u *o, u what) { HASHED(24, (u)o, what); return answer(); }
API int f_LockVB(u *o, u flags, u *out) { return lock(o, 6, flags, out); }
API int f_LockIB(u *o, u flags, u *out) { return lock(o, 7, flags, out); }
API int f_LockAttributes(u *o, u flags, u *out) { return lock(o, 8, flags, out); }
API int f_UnlockVB(u *o) { return unlock(o, 6); }
API int f_UnlockIB(u *o) { return unlock(o, 7); }
API int f_UnlockAttributes(u *o) { return unlock(o, 8); }
/* IDirect3DVertexBuffer8 */
API int f_Lock(u *o, u from, u n, u *data, u flags) { HASHED(25, (u)o, from, n, flags); return gives(data, o[2]); }
API int f_Unlock(u *o) { HASHED(26, (u)o); return answer(); }
/* D3DXCreateMeshFVF */
API int f_CreateMesh(u nf, u nv, u options, u fvf, u device, u **out)
{
    HASHED(27, nf, nv, options, fvf, device);
    if (nf > 16 || nv > 16) return (int)0x8007000e;
    return gives((u *)out, (u)blank(nv, nf, fvf, options));
}
/* the reader of one mesh object. What it finds is at the object's eighth word: result, vertices, faces, fvf, options, materials, their array,
 * adjacency, vertex, index and attribute blocks, bones */
/* above the game's data is a stack, retail's or the port's */
#define STACK(p) ((u)(p) >= 0x0a000000u)
NI void local(u *p) { h(STACK(p) ? 1 : (u)p); }
API int f_Read(u *node, u options, u device, u **adjacency, u **materials, u *n, u **out, u **a7, u **a8, u **names, u **offsets, u **bones, u *nbones)
{
    HASHED(28, (u)node, options, device, (u)a7, (u)a8);
    u **to[9] = { adjacency, materials, out, a7, a8, names, offsets, bones, (u **)nbones };
    local((u *)n);
    if (n && !STACK(n)) h(*n);                       /* the walk's count is a local not yet written */
    for (u i = 0; i < 9; i++) {
        local((u *)to[i]);
        if (to[i]) { h((u)*to[i]); *to[i] = 0; }
    }
    int r = answer();
    const u *s = (const u *)node[7];
    if (r >= 0 && (int)s[0] < 0) r = (int)s[0];
    if (writes(r)) {
        if (out) *out = mesh(s[1], s[2], s[3], s[4], s[8], s[9], s[10]);
        if (adjacency) *adjacency = buffer(s[7]);
        if (materials) *materials = s[6] ? buffer(s[6]) : 0;
        if (n) *n = s[5];
        if (names) *names = buffer(0x11);
        if (offsets) *offsets = buffer(0x22);
        if (bones) *bones = (u *)s[11];
        if (nbones) *nbones = s[11] + 3;
    }
    return r;
}
/* D3DXCreateSkinMeshFromMesh, the bones' delete [] */
API int f_Skin(u *m, u nbones, u bones, u **out) { HASHED(29, (u)m, nbones, bones); return gives((u *)out, (u)buffer(0x33)); }
__attribute__((thiscall, used)) u f_Bones(u bones, u flags) { HASHED(30, bones, flags); return bones; }
/* the heap */
OWN u c_new(u n)
{
    HASHED(31, n);
    if (++F(NEWS) == F(NEW_FAILS_AT) || n > 0x1000) return 0;
    u at = F(HEAP_TOP);
    F(HEAP_TOP) = at + ((n + 19) & ~3u);
    for (u i = 0; i < n + 16; i++) ((volatile b *)at)[i] = 0xc3;
    return at;
}
OWN void c_delete(u p) { HASHED(32, p); }
