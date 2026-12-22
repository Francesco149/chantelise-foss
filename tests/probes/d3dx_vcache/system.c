/* the system as d3dx_vcache's probes make it: an allocator that hands out one block after another and can fail at the n-th call, and the strip order,
 * which is not ported (it says what it was given). State at FS, set by probes.py (tools/port/probelib.py): FS[0] the next block, FS[1] allocations so far,
 * FS[2] the one that fails (0: none), FS[3] what the strip order answers */
typedef unsigned int u; typedef unsigned short w;
#define H (*(volatile u *)HASH)
#define F(k) (((volatile u *)FS)[k])
#define OWN __attribute__((used))
#define THIS __attribute__((thiscall, used))
static __attribute__((noinline)) void h(u v) { u x = H; H = (x << 5 | x >> 27) + v; }
OWN u c_new(u n) { h(0x21); h(n); if (++F(1) == F(2)) return 0; u p = F(0); F(0) = p + ((n + 31) & ~15u); return p; }
OWN void c_delete(u p) { h(0x22); h(p); }
/* of the lists only what the driver sets: the others are its stack's leftovers, and so is their address */
THIS u c_strips(const u *mesh, const u *lists, const u *place, const u *face_at)
{
    h(0x23); h((u)mesh); h(lists[0]); h(lists[1]); h(lists[4]); h(lists[8]); h((w)lists[6]); h((u)place); h((u)face_at);
    const w *adjacent = (const w *)lists[1];
    for (u i = 0; i < mesh[0x58 / 4]; i++) { h(adjacent[3 * i]); h(adjacent[3 * i + 1]); h(adjacent[3 * i + 2]); h(place[i]); h(face_at[i]); }
    return F(3);
}
