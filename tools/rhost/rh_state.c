/* rh_state.c — state hashing, dumps, shadow execution.
 *
 * "State" = retail .data/.bss (RT_DATA_LO..RT_DATA_HI) + the committed heap arena.
 * full hash     : every byte.
 * semantic hash : every dword except those at VOLATILE ADDRESSES: the game HWND +
 *                 <rundir>\volatile.txt (slots that hold system-DLL/COM pointers,
 *                 calibrated by `rhost.py calibrate` from a 2-run dump diff).
 *                 Masking is by ADDRESS only. Masking by VALUE ("points into a
 *                 DLL mapping") was tried and is inherently flaky: heap pixel/audio
 *                 data is effectively random bits, so ~10% of it lands in whatever
 *                 ranges DLLs occupy in THAT run (masked 580k dwords, differently
 *                 per run). The per-page value map is still written into dumps so
 *                 the offline differ can classify a diff as "external pointer".
 *                 Payloads of FREED heap blocks (rh_heap_free_payloads) are left out of it.
 * Dump (.rhs)   : "RHS2" frame x87cw nranges {lo,hi}* bytes* extpage-bitmap(128K)
 *                 nvol vol* ["FREE" nfree {lo,hi}*] — read by tools/rhost/rhs.py. */
#include "rhost.h"

#define MAXR 4096
static uint32_t g_vol[8192]; static int g_nvol, g_vol_sorted;
static uint8_t g_volpg[1u << 17];        /* pages holding any volatile address */
static uint8_t g_ext[1u << 17];          /* 1 bit per 4 KB page of the 4 GB space */

void rh_state_volatile_add(uint32_t va)
{
    if (g_nvol >= 8192) return;
    g_vol[g_nvol++] = va & ~3u; g_vol_sorted = 0;
    g_volpg[va >> 15] |= (uint8_t)(1u << ((va >> 12) & 7));
}
static int cmp_u32(const void *a, const void *b) { uint32_t x = *(const uint32_t *)a, y = *(const uint32_t *)b; return x < y ? -1 : x > y; }
static int is_vol(uint32_t a)
{
    if (!(g_volpg[a >> 15] >> ((a >> 12) & 7) & 1)) return 0;
    if (!g_vol_sorted) { qsort(g_vol, g_nvol, 4, cmp_u32); g_vol_sorted = 1; }
    int lo = 0, hi = g_nvol - 1;
    while (lo <= hi) { int m = (lo + hi) / 2; if (g_vol[m] == a) return 1; if (g_vol[m] < a) lo = m + 1; else hi = m - 1; }
    return 0;
}

static void build_ext_map(void)
{
    memset(g_ext, 0, sizeof g_ext);
    uint32_t a = 0x10000;
    for (;;) {
        MEMORY_BASIC_INFORMATION mi;
        if (!VirtualQuery((void *)(uintptr_t)a, &mi, sizeof mi)) break;
        uint32_t lo = (uint32_t)(uintptr_t)mi.BaseAddress, sz = (uint32_t)mi.RegionSize, hi = lo + sz;
        /* classification only (dumps): any non-free mapping this process does not lay
         * out deterministically — committed or reserved (a slot can point into a DLL
         * heap segment's reserved tail or a just-decommitted buffer) */
        if (mi.State != MEM_FREE && !rh_is_det_addr(lo))
            for (uint32_t p = lo >> 12; p < (hi ? hi >> 12 : 0x100000u); p++) g_ext[p >> 3] |= (uint8_t)(1u << (p & 7));
        if (!hi || hi <= a) break;
        a = hi;
    }
}
/* --log-ext: where do masked values point? (largest external committed regions) */
void rh_state_ext_report(void)
{
    struct { uint32_t lo, sz, type, hits; } top[12] = {0};
    static uint32_t r[MAXR][2];
    build_ext_map();
    uint32_t a = 0x10000;
    for (;;) {
        MEMORY_BASIC_INFORMATION mi;
        if (!VirtualQuery((void *)(uintptr_t)a, &mi, sizeof mi)) break;
        uint32_t lo = (uint32_t)(uintptr_t)mi.BaseAddress, sz = (uint32_t)mi.RegionSize;
        if (mi.State == MEM_COMMIT && !rh_is_det_addr(lo)) {
            int k = 11; if (sz > top[k].sz) { top[k].lo = lo; top[k].sz = sz; top[k].type = mi.Type; top[k].hits = 0;
                while (k && top[k].sz > top[k - 1].sz) { __typeof__(top[0]) t = top[k]; top[k] = top[k - 1]; top[k - 1] = t; k--; } }
        }
        if (!(lo + sz) || lo + sz <= a) break;
        a = lo + sz;
    }
    int n = 1 + rh_heap_ranges(r + 1, MAXR - 1); r[0][0] = RT_DATA_LO; r[0][1] = RT_DATA_HI & ~3u;
    for (int i = 0; i < n; i++)
        for (const uint32_t *p = (const uint32_t *)(uintptr_t)r[i][0]; p < (const uint32_t *)(uintptr_t)r[i][1]; p++)
            for (int k = 0; k < 12; k++) if (*p >= top[k].lo && *p - top[k].lo < top[k].sz) { top[k].hits++; break; }
    for (int k = 0; k < 12 && top[k].sz; k++)
        rh_log("ext region %08x +%7uK type=%s masked-hits=%u\n", top[k].lo, top[k].sz >> 10,
               top[k].type == MEM_IMAGE ? "image" : top[k].type == MEM_MAPPED ? "mapped" : "private", top[k].hits);
}
static int is_ext(uint32_t v) { return v >= 0x10000u && (g_ext[v >> 15] >> ((v >> 12) & 7) & 1); }

static int state_ranges(uint32_t (*r)[2])
{
    r[0][0] = RT_DATA_LO; r[0][1] = RT_DATA_HI & ~3u;
    return 1 + rh_heap_ranges(r + 1, MAXR - 1);
}

/* Volatile BY TYPE (heap objects, addresses vary per scenario): a dword equal to a retail vtable marks an object
 * start; its COM-pointer fields are masked. D3DX8 mesh (ctor 0x48a95e, dtor 0x4839cd releases dwords 8, 9, 10, 15).
 * docs/findings/rhost-boot.md "Device pointers retail keeps". Mirrored in rhs.py (TYPED). */
#define TYPED_VT_MESH 0x4d6320u
static int typed_vol(const uint32_t *p, const uint32_t **obj)
{
    if (*p == TYPED_VT_MESH) { *obj = p; return 0; }
    if (!*obj) return 0;
    ptrdiff_t k = p - *obj;
    if (k > 15) { *obj = 0; return 0; }
    return k == 8 || k == 9 || k == 10 || k == 15;
}

/* Volatile BY WALK: xfile model texture arrays (IDirect3DTexture8* per material). Model record (stride 0x2f0, loader
 * FUN_00402820) +0x204 → root object (new 0x1AC, ctor sub_402750: +0 name, +4 / +8 frames) → frame tree (new 0x140,
 * ctor sub_401820: +0 mesh-container list, +0x130 sibling, +0x134 first child; sub_402230) → mesh container (new 0x54,
 * ctor sub_4016C0, FUN_00402ED0: +0x08 texture array = new(4 * +0x10 material count), +0x18 next; sub_402270) → array
 * dwords filled by sub_45E4B0 → D3DX 0x49459B. Objects are recognised by their MSVC6 small-block-heap headers
 * (in-use size | 1: 0x1c1 / 0x151 / 0x61). Roots = .data/.bss dwords pointing at a 0x1c1 block with a frame at +4 / +8.
 * Dumps append these slots to their volatile list (rhs.py reads them there). docs/findings/rhost-boot.md "Device pointers retail keeps". */
#define MT_MAX 4096
static uint32_t g_mt[MT_MAX]; static int g_nmt;
static uint32_t (*g_mt_r)[2]; static int g_mt_n;
static int mt_in(uint32_t a, uint32_t len)
{
    for (int i = 0; i < g_mt_n; i++) if (a >= g_mt_r[i][0] && a + len <= g_mt_r[i][1] && a + len > a) return 1;
    return 0;
}
static uint32_t mt_rd(uint32_t a) { return mt_in(a, 4) ? *(const uint32_t *)(uintptr_t)a : 0; }
static int mt_blk(uint32_t a, uint32_t hdr) { return a > 4 && !(a & 3) && mt_in(a - 4, 4) && mt_rd(a - 4) == hdr; }
static void mt_frame(uint32_t fr, int depth)
{
    for (int guard = 0; fr && guard < 4096 && depth < 64; guard++) {       /* siblings iteratively, children recursively */
        if (!mt_blk(fr, 0x151)) return;
        uint32_t c = mt_rd(fr);
        for (int g2 = 0; c && g2 < 4096 && mt_blk(c, 0x61); g2++) {
            uint32_t arr = mt_rd(c + 8), cnt = mt_rd(c + 0x10);
            if (arr && cnt <= 1024 && mt_in(arr, 4 * cnt))
                for (uint32_t k = 0; k < cnt && g_nmt < MT_MAX; k++) g_mt[g_nmt++] = arr + 4 * k;
            c = mt_rd(c + 0x18);
        }
        mt_frame(mt_rd(fr + 0x134), depth + 1);
        fr = mt_rd(fr + 0x130);
    }
}
static int mt_seen(uint32_t root, uint32_t *roots, int nr) { for (int i = 0; i < nr; i++) if (roots[i] == root) return 1; return 0; }
static void model_tex_slots(uint32_t (*r)[2], int n)
{
    static uint32_t roots[1024]; int nr = 0;
    g_mt_r = r; g_mt_n = n; g_nmt = 0;
    for (const uint32_t *p = (const uint32_t *)(uintptr_t)r[0][0]; p < (const uint32_t *)(uintptr_t)r[0][1]; p++) {
        uint32_t v = *p;
        if (v < RT_DATA_HI || !mt_blk(v, 0x1c1) || mt_seen(v, roots, nr)) continue;
        uint32_t f1 = mt_rd(v + 4), f2 = mt_rd(v + 8);
        if (!mt_blk(f1, 0x151) && !mt_blk(f2, 0x151)) continue;
        if (nr < 1024) roots[nr++] = v;
        mt_frame(f1, 0); mt_frame(f2, 0);
    }
    qsort(g_mt, g_nmt, 4, cmp_u32);
}
static int is_mt(uint32_t a, int *cur)
{
    while (*cur < g_nmt && g_mt[*cur] < a) ++*cur;
    return *cur < g_nmt && g_mt[*cur] == a;
}

void rh_state_hash(rh_hash_t *h)
{
    static uint32_t r[MAXR][2];
    int n = state_ranges(r);
    model_tex_slots(r, n);
    uint32_t (*fr)[2]; int nfr = rh_heap_free_payloads(&fr);
    uint64_t f = 1469598103934665603ull, s = f;
    uint32_t masked = 0, bytes = 0, freed = 0;
    for (int i = 0; i < n; i++) {
        const uint32_t *obj = 0;
        int lo = 0, hi = g_nmt;                       /* cursor = lower bound of this range in g_mt */
        while (lo < hi) { int m = (lo + hi) / 2; if (g_mt[m] < r[i][0]) lo = m + 1; else hi = m; }
        int cur = lo;
        int fc = 0;                                   /* free-payload cursor (ascending ranges) */
        { int a = 0, b = nfr; while (a < b) { int m = (a + b) / 2; if (fr[m][1] <= r[i][0]) a = m + 1; else b = m; } fc = a; }
        for (const uint32_t *p = (const uint32_t *)(uintptr_t)r[i][0]; p < (const uint32_t *)(uintptr_t)r[i][1]; p++) {
            uint32_t v = *p, va = (uint32_t)(uintptr_t)p;
            f ^= v; f *= 1099511628211ull;
            while (fc < nfr && va >= fr[fc][1]) fc++;
            if (fc < nfr && va >= fr[fc][0]) { freed++; continue; }   /* freed payload: not state (undefined data) */
            if (typed_vol(p, &obj) || is_mt(va, &cur) || (g_nvol && is_vol(va))) { v = 0x9e3779b9u; masked++; }
            s ^= v; s *= 1099511628211ull;
        }
        bytes += r[i][1] - r[i][0];
    }
    h->full = f; h->semantic = s; h->masked = masked; h->freed = freed; h->ranges = (uint32_t)n; h->bytes = bytes;
}

uint64_t rh_state_dev_hash(void)
{
    uint32_t lo, hi;
    if (!rh_dev_range(&lo, &hi)) return 0;
    uint64_t f = 1469598103934665603ull;
    for (const uint32_t *p = (const uint32_t *)(uintptr_t)lo; p < (const uint32_t *)(uintptr_t)hi; p++) { f ^= *p; f *= 1099511628211ull; }
    return f;
}

int rh_state_dump(const char *path)
{
    static uint32_t r[MAXR][2];
    int n = state_ranges(r);
    build_ext_map();
    FILE *f = fopen(path, "wb");
    if (!f) { rh_log("dump: cannot open %s\n", path); return -1; }
    uint16_t cw; __asm__ volatile("fnstcw %0" : "=m"(cw));
    uint32_t hdr[4] = { 0x32534852u /* "RHS2" */, g_frame, cw, (uint32_t)n };
    fwrite(hdr, 4, 4, f);
    fwrite(r, 8, n, f);
    for (int i = 0; i < n; i++) fwrite((void *)(uintptr_t)r[i][0], 1, r[i][1] - r[i][0], f);
    fwrite(g_ext, 1, sizeof g_ext, f);
    model_tex_slots(r, n);
    uint32_t nv = (uint32_t)(g_nvol + g_nmt); fwrite(&nv, 4, 1, f); fwrite(g_vol, 4, g_nvol, f); fwrite(g_mt, 4, g_nmt, f);
    { uint32_t (*fr)[2]; uint32_t nfr = (uint32_t)rh_heap_free_payloads(&fr), tag = 0x45455246u /* "FREE" */;
      fwrite(&tag, 4, 1, f); fwrite(&nfr, 4, 1, f); fwrite(fr, 8, nfr, f); }
    fclose(f);
    rh_log("dump frame=%u ranges=%d -> %s\n", g_frame, n, path);
    return 0;
}

/* ---- shadow execution: retail fn and port fn on the identical state ----
 * snapshot(state + allocator metadata) → retail → save → restore → port →
 * compare. Retail's result stays authoritative (restored when they differ).
 * External effects (D3D/file calls) inside the function run twice — use for
 * sim/logic functions. Never while a retail worker thread is live (caller gates). */
static uint8_t *g_pre, *g_ret; static size_t g_cap;
int rh_shadow(uint32_t va, const char *name, void (*port)(void), char *why, size_t whyn)
{
    static uint32_t r[MAXR][2], r2[MAXR][2];
    int n = state_ranges(r);
    size_t tot = 0;
    for (int i = 0; i < n; i++) tot += r[i][1] - r[i][0];
    if (tot > g_cap) { free(g_pre); free(g_ret); g_cap = tot + (16u << 20); g_pre = malloc(g_cap); g_ret = malloc(g_cap); }
    #define COPY_OUT(buf) { size_t o = 0; for (int i = 0; i < n; i++) { size_t l = r[i][1] - r[i][0]; memcpy((buf) + o, (void *)(uintptr_t)r[i][0], l); o += l; } }
    #define COPY_IN(buf)  { size_t o = 0; for (int i = 0; i < n; i++) { size_t l = r[i][1] - r[i][0]; memcpy((void *)(uintptr_t)r[i][0], (buf) + o, l); o += l; } }
    uint16_t cw; __asm__ volatile("fnstcw %0" : "=m"(cw));
    void *meta = rh_heap_meta_save();
    COPY_OUT(g_pre);
    ((void (__cdecl *)(void))(uintptr_t)va)();
    int n2 = state_ranges(r2);
    if (n2 != n || memcmp(r, r2, n * 8)) {     /* retail committed new arena pages: grow the view */
        snprintf(why, whyn, "%s: arena commit changed during call (ranges %d->%d); not compared", name, n, n2);
        rh_heap_meta_free(meta);
        return -1;
    }
    COPY_OUT(g_ret);
    void *meta_ret = rh_heap_meta_save();
    COPY_IN(g_pre);
    rh_heap_meta_restore(meta);
    __asm__ volatile("fldcw %0" : : "m"(cw));
    if (port) port(); else ((void (__cdecl *)(void))(uintptr_t)va)();
    long diff = 0; uint32_t first = 0, fv_r = 0, fv_p = 0;
    size_t o = 0;
    for (int i = 0; i < n; i++) {
        size_t l = r[i][1] - r[i][0];
        const uint32_t *a = (const uint32_t *)(g_ret + o), *b = (const uint32_t *)(uintptr_t)r[i][0];
        if (memcmp(a, b, l))
            for (size_t k = 0; k < l / 4; k++)
                if (a[k] != b[k]) { if (!diff++) { first = r[i][0] + (uint32_t)k * 4; fv_r = a[k]; fv_p = b[k]; } }
        o += l;
    }
    if (diff) {
        COPY_IN(g_ret);
        snprintf(why, whyn, "%s: %ld dwords differ; first %08x retail=%08x port=%08x", name, diff, first, fv_r, fv_p);
    }
    rh_heap_meta_restore(meta_ret);   /* retail's allocator view stays authoritative either way */
    __asm__ volatile("fldcw %0" : : "m"(cw));
    rh_heap_meta_free(meta); rh_heap_meta_free(meta_ret);
    return diff ? 1 : 0;
    #undef COPY_OUT
    #undef COPY_IN
}
