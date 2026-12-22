/* d3dx_mesh's made-up device and heap, and for d3dx_xbuild stand-ins for what 0x495890 calls and the game never reaches: what they are given goes
 * into the hash, pointers to a caller's locals by what is there; MODE says what they do to the vertices. The two adjacency methods too. */
#include "../d3dx_mesh/system.c"
enum { MODE = D3D + 1, STEP };                               /* after the device's state at FS */
enum { ADDS_NORMALS = 1, GROWS = 2 };                        /* MODE */
static __attribute__((noinline)) void act(const u *face, u k, const u *array, u *n, u *room, const float *normal)
{
    if ((F(MODE) & ADDS_NORMALS) && normal) {
        b *v = (b *)(*array + 68 * face[k]);
        for (u i = 0; i < 3; i++) ((float *)(v + 0x24))[i] += normal[i];
        ++*(unsigned short *)(v + 0x3c);
    }
    if ((F(MODE) & GROWS) && !k) { ++*n; ++*room; }
}
OWN int c_normals(u *face, u k, u group, u *normal, u *array, u *n, u *room)
{
    HASHED(0x40, (u)face, k, group, normal[0], normal[1], normal[2], (u)array, *n, *room);
    int r = answer();
    if (r >= 0) act(face, k, array, n, room, (const float *)normal);
    return r;
}
OWN int c_colours(u *face, u k, u *colour, u *array, u *n, u *room)
{
    HASHED(0x41, (u)face, k, (u)colour, (u)array, *n, *room);
    int r = answer();
    if (r >= 0) act(face, k, array, n, room, 0);
    return r;
}
__attribute__((thiscall, used)) u f_offset(const u *self, u k)
{
    HASHED(0x42, self[0], self[1], self[15], k);
    return F(STEP) * (k + 1);
}
/* D3DXCreateMeshFVF, when only what it is asked for matters */
API int f_create(u nf, u nv, u options, u fvf, u device, u *out) { HASHED(0x43, nf, nv, options, fvf, device, *out); return 0x80004005; }
/* the mesh's two adjacency methods: a row a face */
static __attribute__((noinline)) int adjacent(const u *mesh, u *to)
{
    for (u i = 0; i < 3 * mesh[22]; i++) to[i] = 0x9100 + i;
    return answer();
}
API int f_reps(u *mesh, u *reps, u *to)
{
    HASHED(0x44, (u)mesh, (u)reps, reps[0], reps[1], reps[2], reps[3]);
    return adjacent(mesh, to);
}
API int f_adjacency(u *mesh, u epsilon, u *to)
{
    HASHED(0x45, (u)mesh, epsilon);
    return adjacent(mesh, to);
}
/* operator new with zeroes in the room behind a block (the heap's memory there holds what it holds) */
OWN u c_zeroed(u n)
{
    u p = c_new(n);
    if (p && n <= 0x800)
        for (u i = n; i < ((n + 31) & ~15u); i++) ((volatile b *)p)[i] = 0;
    return p;
}
/* the mesh's lock and unlock of the attributes, which never fail and give the mesh's own zeroed array: here they can, and give one that is not */
API int f_lock_attributes(u *mesh, u flags, u *out)
{
    HASHED(0x46, (u)mesh, flags, *out);
    int r = answer();
    if (writes(r)) *out = taken(MEMORY_TOP, 64, 0x5a);
    return r;
}
API int f_unlock_attributes(u *mesh)
{
    HASHED(0x47, (u)mesh);
    return answer();
}
