/* what d3dx_adjacency's probes stand in for: a vertex and an index buffer with memory behind them, the heap, new T[n]'s helper, the mesh's slot 19 (when the made-up
 * vtable is used) and the sort of the unported 0x48a770. An object: vtable, references, memory, bytes, how often locked. State at FS, set by
 * probes.py; every call and argument goes into the hash H (tools/port/probelib.py), a pointer to a caller's local by what is there. The
 * FAIL_ATth call of a buffer does. */
typedef unsigned int u; typedef unsigned char b;
#define H (*(volatile u *)HASH)
#define F(k) (((volatile u *)FS)[k])
enum { COUNT, FAIL_AT, FAIL_WITH, ANSWER, ODD, NEWS, NEW_FAILS_AT, HEAP_TOP, CONVERT, ORDER, GIVEN };
enum { FAILS_BUT_WRITES = 1, LOCKS_TO_0 = 2 };               /* ODD */
#define API __attribute__((stdcall, used))
#define OWN __attribute__((used))
static __attribute__((noinline)) void h(u v) { u x = H; H = (x << 5 | x >> 27) + v; }
static __attribute__((noinline)) void hs(u n, const u *a) { while (n--) h(*a++); }
#define HASHED(...) do { const u a_[] = { __VA_ARGS__ }; hs(sizeof a_ / 4, a_); } while (0)
static __attribute__((noinline)) int answer(void) { return ++F(COUNT) == F(FAIL_AT) ? F(FAIL_WITH) : F(ANSWER); }
static int writes(int r) { return r >= 0 || (F(ODD) & FAILS_BUT_WRITES); }
/* buffers */
API int f_Lock(u *o, u from, u n, u *data, u flags)
{
    HASHED(0x23, (u)o, from, n, *data, flags);
    int r = answer();
    if (writes(r)) { *data = (F(ODD) & LOCKS_TO_0) && F(COUNT) == F(FAIL_AT) ? 0 : o[2]; o[4]++; }
    return r;
}
API int f_Unlock(u *o) { HASHED(0x24, (u)o, o[4]); o[4]--; return answer(); }
/* the heap: a DWORD read before it is written is some 0x3b......, which as an index or a pointer points at no memory. The room between a block's
 * end and the next block is filled too, with bytes that differ at every address: what reaches past a block reads and overwrites something known */
OWN u c_new(u n)
{
    HASHED(0x2f, n);
    if (++F(NEWS) == F(NEW_FAILS_AT)) return 0;
    u at = F(HEAP_TOP), m = n > 0x1800 ? 0x1800 : n, room = (m + 31) & ~15u;
    F(HEAP_TOP) = at + room;
    for (u i = 0; i < m; i++) ((volatile b *)at)[i] = i % 4 == 3 ? 0x3b : 0xc3 + i;
    for (u i = at + m; i < at + room; i++) *(volatile b *)i = i % 4 == 3 ? 0x3b : (b)(i * 0x9du ^ i >> 6);
    return at;
}
OWN void c_delete(u p) { HASHED(0x30, p); }
/* 0x483be3, new T[n]'s helper: the constructor it is given sets nothing, so only what it is called with can be seen */
API void f_Construct(u at, u size, u n, u constructor) { HASHED(0x42, at, size, n, constructor); }
/* ID3DXMesh::ConvertPointRepsToAdjacency: what it is given, the representatives of all the vertices */
API int f_Convert(const u *mesh, const u *reps, u *adjacency)
{
    HASHED(0x40, (u)mesh, (u)reps, (u)adjacency);
    for (u i = 0; i < mesh[0x30 / 4]; i++) h(reps[i]);
    return F(CONVERT);
}
/* 0x48a770: the order of the sweep. ORDER: 0 as it is, 1 backwards, 2 by x, the largest first, 3 the smallest first, 4 the list at GIVEN.
 * It says first what order it was given to fill and the x of every vertex */
OWN void c_sort(u *order, const float *xs, u n)
{
    HASHED(0x41, (u)order, (u)xs, n);
    for (u i = 0; i < n; i++) h(((const u *)xs)[i]);
    u how = F(ORDER);
    for (u i = 0; i < n; i++) order[i] = how == 1 ? n - 1 - i : how == 4 ? ((const u *)F(GIVEN))[i] : i;
    if (how != 2 && how != 3) return;
    for (u i = 1; i < n; i++)
        for (u j = i; j > 0; j--) {
            float a = xs[order[j - 1]], c = xs[order[j]];
            if (!(how == 2 ? a < c : a > c)) break;
            u keep = order[j - 1];
            order[j - 1] = order[j];
            order[j] = keep;
        }
}
