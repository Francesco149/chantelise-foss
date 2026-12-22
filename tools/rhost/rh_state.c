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
#include <emmintrin.h>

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

/* Full-state shadow, split for the hook trampoline (rh_hooks.c): rh_fs_pre before retail's call, rh_fs_post after it:
 * save retail's outcome → restore the pre-state → run the port → compare every dword of .data + the arena → retail's
 * outcome restored either way (it stays authoritative). External effects (D3D / file calls) inside the function run
 * twice: use on sim / logic functions. Not reentrant (one live snapshot): a pre while one is live — retail's run of an outer
 * shadowed call — or while an outer's port re-runs (g_fs_inport) is refused (→ 0: the inner call is skipped). 2026-12-08: the
 * second case was open — an inner sampled shadow hit inside the outer's re-run overwrote g_pre / g_ret / the heap meta, and the
 * outer compared against the inner's mid-call state (scene f29352 / step f183600: the scene tick 0x9b273ac off by one). */
static uint8_t *g_pre, *g_ret; static size_t g_cap;
static uint32_t g_fs_r[MAXR][2]; static int g_fs_n, g_fs_live; static void *g_fs_meta; static uint16_t g_fs_cw; static int g_fs_inport;
#define FS_COPY_OUT(buf) { size_t o = 0; for (int i = 0; i < g_fs_n; i++) { size_t l = g_fs_r[i][1] - g_fs_r[i][0]; memcpy((buf) + o, (void *)(uintptr_t)g_fs_r[i][0], l); o += l; } }
#define FS_COPY_IN(buf)  { size_t o = 0; for (int i = 0; i < g_fs_n; i++) { size_t l = g_fs_r[i][1] - g_fs_r[i][0]; memcpy((void *)(uintptr_t)g_fs_r[i][0], (buf) + o, l); o += l; } }
/* --probe's own way through the same compare (a full one costs eight passes over the state): the state at the frame's boundary is copied once
 * (g_pb: rh_probe_save), each probe is undone, so what a run wrote = the blocks that differ from that copy. Same verdict, two compare passes. */
#define PB_BLK 4096u
static uint8_t *g_pb; static size_t g_pb_cap, g_pb_tot; static uint32_t g_pb_r[MAXR][2]; static int g_pb_n; static void *g_pb_meta;
static int g_pb_on;                                  /* between rh_probe_save and rh_probe_restore */
typedef struct { uint32_t *at, n, cap; uint8_t *b; } pb_set;   /* blocks (offsets into g_pb, ascending), with their contents */
static pb_set g_pb_pre, g_pb_ret; static uint16_t g_pb_cwret;
static void pb_add(pb_set *s, uint32_t o, const uint8_t *from, uint32_t l)
{
    if (s->n == s->cap) {
        s->cap = s->cap ? 2 * s->cap : 8;             /* small: --mutants keeps a set a probe, thousands of them */
        s->at = realloc(s->at, s->cap * sizeof *s->at); s->b = realloc(s->b, (size_t)s->cap * PB_BLK);
        if (!s->at || !s->b) rh_fatal("probe: no memory for %u blocks", s->cap);
    }
    s->at[s->n] = o; memcpy(s->b + (size_t)s->n++ * PB_BLK, from, l);
}
static __attribute__((target("sse2"))) int pb_same(const uint8_t *a, const uint8_t *b, uint32_t l)
{
    uint32_t i = 0;
    for (; i + 64 <= l; i += 64) {
        const __m128i *p = (const __m128i *)(a + i), *q = (const __m128i *)(b + i);
        __m128i x = _mm_and_si128(_mm_and_si128(_mm_cmpeq_epi8(_mm_loadu_si128(p), _mm_loadu_si128(q)), _mm_cmpeq_epi8(_mm_loadu_si128(p + 1), _mm_loadu_si128(q + 1))),
                                  _mm_and_si128(_mm_cmpeq_epi8(_mm_loadu_si128(p + 2), _mm_loadu_si128(q + 2)), _mm_cmpeq_epi8(_mm_loadu_si128(p + 3), _mm_loadu_si128(q + 3))));
        if (_mm_movemask_epi8(x) != 0xffff) return 0;
    }
    for (; i < l; i++) if (a[i] != b[i]) return 0;
    return 1;
}
/* Which pages were written since rh_probe_save: under wine the Linux kernel knows (soft-dirty bits: /proc/PID/clear_refs, pagemap bit 55; it sees the
 * system's own writes too). A pass then looks at those pages instead of 207 MB: 0.1 s → a few ms. PID = the process whose command line names this
 * run's directory and whose page map notices a write of ours. On Windows, or if anything is refused: every page.
 * The kernel loses a written page once in some 4 million (measured on 7.3.6 without wine or us: tools/rhost/softdirty.c). It happens while pages are being
 * moved (compaction): a page on its way when the bits are cleared comes back writable and unmarked, and no write to it shows until the next clearing. So
 * every page that was EVER seen written in this run is looked at too, marked or not (a few hundred; g_pb_ever; a planted change that writes wild adds none), the bits are cleared twice, and a planted
 * step's first runs compare everything once a probe: what turns up there is put back and the probe run again. */
extern volatile int32_t chf_mut;                     /* rh_mutants.h: the planted change that is on, 0: none */
static uint8_t *g_pb_ever; static uint32_t g_pb_lost;
static uint8_t *g_pb_mark; static uint32_t g_pb_nmark; static int g_pb_track = -1; static HANDLE g_pb_map, g_pb_clear;
static int pb_clear(void) { DWORD n; return WriteFile(g_pb_clear, "4", 1, &n, 0) && n == 1; }
static int pb_map(uint32_t pg, uint32_t n, uint64_t *to) { OVERLAPPED o; DWORD got; memset(&o, 0, sizeof o); o.Offset = pg * 8; return ReadFile(g_pb_map, to, n * 8, &got, &o) && got == n * 8; }
static int pb_ours(void)                             /* the page map is this process's: a page of ours, clean, then written */
{
    static uint8_t room[2 * PB_BLK]; volatile uint8_t *p = (uint8_t *)(((uintptr_t)room + PB_BLK - 1) & ~(uintptr_t)(PB_BLK - 1)); uint64_t a = 0, b = 0;
    *p = 1;
    return pb_clear() && pb_map((uint32_t)(uintptr_t)p / PB_BLK, 1, &a) && (*p = 2) && pb_map((uint32_t)(uintptr_t)p / PB_BLK, 1, &b) && !(a >> 55 & 1) && (b >> 55 & 1);
}
static int pb_find_self(void)
{
    WIN32_FIND_DATAA d; HANDLE h; int ok = 0;
    if (!GetProcAddress(GetModuleHandleA("ntdll.dll"), "wine_get_version") || !O.rundir || (h = FindFirstFileA("Z:\\proc\\*", &d)) == INVALID_HANDLE_VALUE) return 0;
    do {
        static char b[65536]; char p[64]; DWORD n = 0; const size_t want = strlen(O.rundir);
        if (d.cFileName[0] < '1' || d.cFileName[0] > '9' || strlen(d.cFileName) > 10) continue;
        snprintf(p, sizeof p, "Z:\\proc\\%s\\cmdline", d.cFileName);
        HANDLE f = CreateFileA(p, GENERIC_READ, 7, 0, OPEN_EXISTING, 0, 0);
        if (f == INVALID_HANDLE_VALUE) continue;
        if (!ReadFile(f, b, sizeof b, &n, 0)) n = 0;
        CloseHandle(f);
        int named = 0; for (DWORD i = 0; i + want <= n && !named; i++) named = !memcmp(b + i, O.rundir, want);
        if (!named) continue;
        snprintf(p, sizeof p, "Z:\\proc\\%s\\pagemap", d.cFileName); g_pb_map = CreateFileA(p, GENERIC_READ, 7, 0, OPEN_EXISTING, 0, 0);
        snprintf(p, sizeof p, "Z:\\proc\\%s\\clear_refs", d.cFileName); g_pb_clear = CreateFileA(p, GENERIC_WRITE, 7, 0, OPEN_EXISTING, 0, 0);
        if (g_pb_map != INVALID_HANDLE_VALUE && g_pb_clear != INVALID_HANDLE_VALUE && pb_ours()) ok = 1;
        else { if (g_pb_map != INVALID_HANDLE_VALUE) CloseHandle(g_pb_map); if (g_pb_clear != INVALID_HANDLE_VALUE) CloseHandle(g_pb_clear); }
    } while (!ok && FindNextFileA(h, &d));
    FindClose(h);
    return ok;
}
static void pb_track_start(void)                     /* the state equals the copy now */
{
    if (g_pb_track < 0) { g_pb_track = pb_find_self(); rh_log("probe-state written pages: %s\n", g_pb_track ? "from the kernel" : "by compare"); }
    if (g_pb_track && !(pb_clear() && pb_clear())) g_pb_track = 0;
}
static const pb_set *g_pb_also;                      /* looked at in any case: what retail wrote and the port did not */
static void pb_marks(void)                           /* g_pb_mark[block]: written since */
{
    static uint64_t buf[4096]; uint32_t k = 0;
    if (!g_pb_track) return;
    if (g_pb_nmark < g_pb_tot / PB_BLK + MAXR) { g_pb_nmark = (uint32_t)(g_pb_tot / PB_BLK) + MAXR; free(g_pb_mark); free(g_pb_ever); g_pb_mark = malloc(g_pb_nmark); g_pb_ever = calloc(g_pb_nmark, 1); if (!g_pb_mark || !g_pb_ever) rh_fatal("probe: no memory"); }
    for (int i = 0; i < g_pb_n; i++)
        for (uint32_t pg = g_pb_r[i][0] / PB_BLK, end = (g_pb_r[i][1] + PB_BLK - 1) / PB_BLK; pg < end; ) {
            const uint32_t n = end - pg < 4096 ? end - pg : 4096;
            if (!pb_map(pg, n, buf)) { g_pb_track = 0; rh_log("probe-state the kernel's page map failed: by compare\n"); return; }
            for (uint32_t q = 0; q < n; q++, k++) { const uint8_t now = (uint8_t)(buf[q] >> 55 & 1); g_pb_mark[k] = now | g_pb_ever[k]; if (now && !chf_mut) g_pb_ever[k] = 1; }
            pg += n;
        }
    for (uint32_t q = 0; g_pb_also && q < g_pb_also->n; q++) {
        uint32_t ro = 0, b = 0, o = g_pb_also->at[q];
        for (int i = 0; i < g_pb_n; i++) { const uint32_t rl = g_pb_r[i][1] - g_pb_r[i][0]; if (o < ro + rl) { g_pb_mark[b + (o - ro) / PB_BLK] = 1; break; } ro += rl; b += (rl + PB_BLK - 1) / PB_BLK; }
    }
}
/* every block that may have been written: LIVE = its place in the state, O = its offset in the copy, L = its length */
#define PB_EACH(LIVE, O, L, ...) { uint32_t ro_ = 0, b_ = 0; pb_marks(); for (int i_ = 0; i_ < g_pb_n; i_++) { const uint32_t rl_ = g_pb_r[i_][1] - g_pb_r[i_][0]; \
    for (uint32_t k_ = 0; k_ < rl_; k_ += PB_BLK, b_++) { if (g_pb_track && !g_pb_mark[b_]) continue; uint8_t *LIVE = (uint8_t *)(uintptr_t)(g_pb_r[i_][0] + k_); const uint32_t O = ro_ + k_, L = rl_ - k_ < PB_BLK ? rl_ - k_ : PB_BLK; __VA_ARGS__ } ro_ += rl_; } }
static const uint8_t *pb_find(const pb_set *s, uint32_t o)     /* a block's contents in the set, else 0 */
{
    uint32_t lo = 0, hi = s->n;
    while (lo < hi) { const uint32_t m = (lo + hi) / 2; if (s->at[m] < o) lo = m + 1; else hi = m; }
    return lo < s->n && s->at[lo] == o ? s->b + (size_t)lo * PB_BLK : 0;
}
static uint32_t g_pb_poked[4096], g_pb_npoked;       /* offsets of the blocks the probe's line writes */
static int g_pb_known;                               /* after a whole compare: g_pb_ret's and g_pb_live's blocks are all that may differ from the copy */
static uint32_t *g_pb_live, g_pb_nlive, g_pb_clive;
static uint32_t pb_off(uint32_t va)                  /* the offset of va's block, ~0: not state */
{
    uint32_t ro = 0;
    for (int i = 0; i < g_pb_n; i++) { if (va >= g_pb_r[i][0] && va < g_pb_r[i][1]) return ro + (va - g_pb_r[i][0]) / PB_BLK * PB_BLK; ro += g_pb_r[i][1] - g_pb_r[i][0]; }
    return ~0u;
}
static uint8_t *pb_place(uint32_t o, uint32_t *l)    /* the block at offset o */
{
    uint32_t ro = 0;
    for (int i = 0; i < g_pb_n; i++) { const uint32_t rl = g_pb_r[i][1] - g_pb_r[i][0]; if (o < ro + rl) { *l = rl - (o - ro) < PB_BLK ? rl - (o - ro) : PB_BLK; return (uint8_t *)(uintptr_t)(g_pb_r[i][0] + (o - ro)); } ro += rl; }
    rh_fatal("probe: no block at %08x", o); return 0;
}
void rh_probe_poke(uint32_t va)
{
    const uint32_t o = pb_off(va); uint32_t k = g_pb_npoked;
    if (o == ~0u) return;
    while (k && g_pb_poked[k - 1] > o) k--;          /* ascending, each once */
    if (k && g_pb_poked[k - 1] == o) return;
    if (g_pb_npoked == 4096) rh_fatal("probe: more than 4096 blocks poked");
    memmove(g_pb_poked + k + 1, g_pb_poked + k, (g_pb_npoked - k) * 4); g_pb_poked[k] = o; g_pb_npoked++;
}
static int pb_pre(void)                              /* what the probe's line poked */
{
    static uint32_t r2[MAXR][2];
    g_pb_pre.n = g_pb_ret.n = 0;
    if (state_ranges(r2) != g_pb_n || memcmp(r2, g_pb_r, (size_t)g_pb_n * 8)) rh_fatal("probe: the state's ranges moved before the call");
    for (uint32_t k = 0; k < g_pb_npoked; k++) { uint32_t l; const uint8_t *live = pb_place(g_pb_poked[k], &l); pb_add(&g_pb_pre, g_pb_poked[k], live, l); }
    return 1;
}
static void pb_to_pre(void)                          /* keep retail's outcome, put the state before the call back */
{
    PB_EACH(live, o, l, { const uint8_t *pre = pb_find(&g_pb_pre, o); if (!pre) pre = g_pb + o;
        if (!pb_same(live, pre, l)) { pb_add(&g_pb_ret, o, live, l); memcpy(live, pre, l); } })
}
static long pb_diff(uint32_t *first, uint32_t *fv_r, uint32_t *fv_p)
{
    long diff = 0;
    g_pb_nlive = 0;
    PB_EACH(live, o, l, { const uint8_t *ret = pb_find(&g_pb_ret, o); if (!ret && !(ret = pb_find(&g_pb_pre, o))) ret = g_pb + o;
        const int same = pb_same(live, ret, l);
        if (!same || ret != g_pb + o) {              /* not the copy's: to be undone */
            if (g_pb_nlive == g_pb_clive && !(g_pb_live = realloc(g_pb_live, (g_pb_clive = g_pb_clive ? 2 * g_pb_clive : 256) * 4))) rh_fatal("probe: no memory");
            g_pb_live[g_pb_nlive++] = o; }
        if (!same) { const uint32_t *a = (const uint32_t *)ret, *b = (const uint32_t *)live;
            for (uint32_t k = 0; k < l / 4; k++) if (a[k] != b[k] && !diff++) { *first = (uint32_t)(uintptr_t)(b + k); *fv_r = a[k]; *fv_p = b[k]; } } })
    g_pb_known = 1;
    return diff;
}
int rh_fs_pre(void)
{
    if (g_fs_live || g_fs_inport) return 0;
    if (g_pb_on) {
        __asm__ volatile("fnstcw %0" : "=m"(g_fs_cw));
        g_fs_n = g_pb_n; memcpy(g_fs_r, g_pb_r, (size_t)g_pb_n * 8);
        g_fs_meta = rh_heap_meta_save();
        return g_fs_live = pb_pre();
    }
    g_fs_n = state_ranges(g_fs_r);
    size_t tot = 0;
    for (int i = 0; i < g_fs_n; i++) tot += g_fs_r[i][1] - g_fs_r[i][0];
    if (tot > g_cap) { free(g_pre); free(g_ret); g_cap = tot + (16u << 20); g_pre = malloc(g_cap); g_ret = malloc(g_cap); }
    __asm__ volatile("fnstcw %0" : "=m"(g_fs_cw));
    g_fs_meta = rh_heap_meta_save();
    FS_COPY_OUT(g_pre);
    g_fs_live = 1;
    return 1;
}
int rh_fs_post(void (*port)(void *), void *u, char *why, size_t whyn)
{
    if (!g_fs_live) { snprintf(why, whyn, "no pre-state (nested full-state shadow)"); return -1; }
    g_fs_live = 0;
    if (!port) { rh_heap_meta_free(g_fs_meta); snprintf(why, whyn, "dropped"); return -1; }   /* drop the snapshot, compare nothing */
    static uint32_t r2[MAXR][2];
    int n2 = state_ranges(r2);
    if (n2 != g_fs_n || memcmp(g_fs_r, r2, (size_t)g_fs_n * 8)) {     /* retail committed new arena pages: not comparable */
        snprintf(why, whyn, "arena commit changed during the call (ranges %d->%d); not compared", g_fs_n, n2);
        rh_heap_meta_free(g_fs_meta);
        return -1;
    }
    if (!g_pb_on) FS_COPY_OUT(g_ret);
    uint16_t cw_ret; __asm__ volatile("fnstcw %0" : "=m"(cw_ret));
    g_pb_cwret = cw_ret;
    void *meta_ret = rh_heap_meta_save();
    if (g_pb_on) pb_to_pre();
    else FS_COPY_IN(g_pre);
    rh_heap_meta_restore(g_fs_meta);
    __asm__ volatile("fldcw %0" : : "m"(g_fs_cw));
    g_fs_inport = 1;
    port(u);
    g_fs_inport = 0;
    uint16_t cw_port; __asm__ volatile("fnstcw %0" : "=m"(cw_port));
    long diff = 0; uint32_t first = 0, fv_r = 0, fv_p = 0;
    size_t o = 0;
    if (g_pb_on) diff = pb_diff(&first, &fv_r, &fv_p);
    else for (int i = 0; i < g_fs_n; i++) {
        size_t l = g_fs_r[i][1] - g_fs_r[i][0];
        const uint32_t *a = (const uint32_t *)(g_ret + o), *b = (const uint32_t *)(uintptr_t)g_fs_r[i][0];
        if (memcmp(a, b, l))
            for (size_t k = 0; k < l / 4; k++)
                if (a[k] != b[k]) { if (!diff++) { first = g_fs_r[i][0] + (uint32_t)k * 4; fv_r = a[k]; fv_p = b[k]; } }
        o += l;
    }
    if (diff) {
        if (!g_pb_on) FS_COPY_IN(g_ret);             /* a probe is undone whole anyway */
        snprintf(why, whyn, "%ld dwords differ; first %08x retail=%08x port=%08x", diff, first, fv_r, fv_p);
    } else if (cw_port != cw_ret) {
        diff = 1; snprintf(why, whyn, "x87 control word retail=%04x port=%04x", cw_ret, cw_port);
    }
    rh_heap_meta_restore(meta_ret);   /* retail's allocator view stays authoritative either way */
    __asm__ volatile("fldcw %0" : : "m"(cw_ret));
    rh_heap_meta_free(g_fs_meta); rh_heap_meta_free(meta_ret);
    return diff ? 1 : 0;
}
#undef FS_COPY_OUT
#undef FS_COPY_IN

/* --probe: the whole state put aside and back (rh_hooks.c rh_probe_boundary), with what lies dead below the game's stack pointer */
extern uint32_t g_gesp;
#define PROBE_DEAD 0x10000u
static uint8_t g_pb_dead[PROBE_DEAD]; static uint16_t g_pb_cw;
void rh_probe_save(void)
{
    size_t tot = 0, o = 0;
    static uint32_t r2[MAXR][2], frame = ~0u;
    const int n2 = state_ranges(r2);
    __asm__ volatile("fnstcw %0" : "=m"(g_pb_cw));
    g_pb_on = 1; g_pb_npoked = 0; g_pb_known = 0;
    if (frame == g_frame && n2 == g_pb_n && !memcmp(r2, g_pb_r, (size_t)n2 * 8)) { g_pb_meta = rh_heap_meta_save(); pb_track_start(); return; }   /* the last probe was undone: the copy stands */
    frame = g_frame; g_pb_n = n2; memcpy(g_pb_r, r2, (size_t)n2 * 8);
    for (int i = 0; i < g_pb_n; i++) tot += g_pb_r[i][1] - g_pb_r[i][0];
    DWORD old;
    if (tot > g_pb_cap) { if (g_pb) VirtualFree(g_pb, 0, MEM_RELEASE); g_pb_cap = tot + (16u << 20); g_pb = VirtualAlloc(0, g_pb_cap, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE); }
    else VirtualProtect(g_pb, g_pb_cap, PAGE_READWRITE, &old);
    if (!g_pb) rh_fatal("probe: no memory for the state");
    g_pb_tot = tot; rh_log("probe-state frame=%u bytes=%u esp=%08x\n", g_frame, (unsigned)g_pb_tot, g_gesp);
    for (int i = 0; i < g_pb_n; i++) { size_t l = g_pb_r[i][1] - g_pb_r[i][0]; memcpy(g_pb + o, (void *)(uintptr_t)g_pb_r[i][0], l); o += l; }
    if (O.mutants) VirtualProtect(g_pb, g_pb_cap, PAGE_READONLY, &old);      /* a mutant's stray write faults: this is a 20th of all addresses, and a copy that is wrong looks like a page changed unseen */
    memcpy(g_pb_dead, (void *)(uintptr_t)(g_gesp - PROBE_DEAD), PROBE_DEAD);
    g_pb_meta = rh_heap_meta_save();
    pb_track_start();
}
void rh_probe_restore(void)
{
    if (g_pb_known) for (uint32_t k = 0; k < g_pb_nlive; k++) { uint32_t l; uint8_t *live = pb_place(g_pb_live[k], &l); memcpy(live, g_pb + g_pb_live[k], l); }
    else PB_EACH(live, o, l, { if (!pb_same(live, g_pb + o, l)) memcpy(live, g_pb + o, l); })   /* a skipped one */
    g_pb_on = 0;
    __asm__ volatile("fnclex\n\tfldcw %0" : : "m"(g_pb_cw));
    memcpy((void *)(uintptr_t)(g_gesp - PROBE_DEAD), g_pb_dead, PROBE_DEAD);
    rh_heap_meta_restore(g_pb_meta); rh_heap_meta_free(g_pb_meta);
}

int rh_probe_in_copy(uint32_t va) { return va - (uint32_t)(uintptr_t)g_pb < g_pb_cap; }
/* --mutants (rh_hooks.c): retail's half of a probe never changes from one mutant to the next, so its outcome is kept and the port run alone against it */
typedef struct { pb_set ret; uint16_t cw; } pb_kept;
void *rh_probe_keep(void)
{
    pb_kept *k = calloc(1, sizeof *k);
    if (!k) rh_fatal("probe: no memory");
    k->ret.cap = g_pb_ret.n ? g_pb_ret.n : 1;        /* just what it needs: thousands are kept, and this process has 4 GB of addresses */
    k->ret.at = malloc(k->ret.cap * sizeof *k->ret.at); k->ret.b = malloc((size_t)k->ret.cap * PB_BLK);
    if (!k->ret.at || !k->ret.b) rh_fatal("probe: no memory to keep an outcome of %u blocks", k->ret.cap);
    for (uint32_t i = 0; i < g_pb_ret.n; i++) pb_add(&k->ret, g_pb_ret.at[i], g_pb_ret.b + (size_t)i * PB_BLK, PB_BLK);
    k->cw = g_pb_cwret;
    return k;
}
int rh_probe_unseen(void)                            /* once a probe: pages that changed and that the kernel did not name → how many; from now on they are looked at */
{
    uint32_t ro = 0, b = 0, n = 0;
    for (int i = 0; g_pb_track && i < g_pb_n; i++) { const uint32_t rl = g_pb_r[i][1] - g_pb_r[i][0];
        for (uint32_t q = 0; q < rl; q += PB_BLK, b++) if (!g_pb_mark[b] && !pb_same((uint8_t *)(uintptr_t)(g_pb_r[i][0] + q), g_pb + ro + q, rl - q < PB_BLK ? rl - q : PB_BLK)) {
            rh_log("probe-state %08x changed, unseen by the kernel's page map (%u so far): the probe again\n", g_pb_r[i][0] + q, ++g_pb_lost);
            g_pb_ever[b] = 1; n++; }
        ro += rl; }
    if (n) g_pb_known = 0;                           /* rh_probe_restore looks again, at these too */
    return (int)n;
}
static int pb_moved(void) { static uint32_t r2[MAXR][2]; return state_ranges(r2) != g_pb_n || memcmp(r2, g_pb_r, (size_t)g_pb_n * 8) != 0; }
int rh_probe_again(const void *kept, void (*port)(void *), void *u, char *why, size_t whyn)
{
    const pb_kept *k = kept; const pb_set was = g_pb_ret;
    uint32_t first = 0, fv_r = 0, fv_p = 0;
    pb_pre();
    g_fs_inport = 1;
    port(u);
    g_fs_inport = 0;
    uint16_t cw; __asm__ volatile("fnstcw %0" : "=m"(cw));
    if (pb_moved()) { snprintf(why, whyn, "pages committed or freed"); rh_probe_broken(); return 1; }
    g_pb_ret = k->ret; g_pb_also = &k->ret;
    const long diff = pb_diff(&first, &fv_r, &fv_p);
    g_pb_ret = was; g_pb_also = 0;
    if (diff) snprintf(why, whyn, "%ld dwords; %08x retail=%08x port=%08x", diff, first, fv_r, fv_p);
    else if (cw != k->cw) snprintf(why, whyn, "x87 control word retail=%04x port=%04x", k->cw, cw);
    return diff || cw != k->cw;
}
void rh_probe_broken(void)
{
    g_fs_inport = g_fs_live = g_pb_known = 0;
    if (!pb_moved()) return;
    static uint32_t r2[MAXR][2]; const int n2 = state_ranges(r2);
    for (int i = 1; i < n2; i++) for (uint32_t a = r2[i][0]; a < r2[i][1]; a += PB_BLK) if (pb_off(a) == ~0u) VirtualFree((void *)(uintptr_t)a, PB_BLK, MEM_DECOMMIT);
    for (int i = 1; i < g_pb_n; i++) VirtualAlloc((void *)(uintptr_t)g_pb_r[i][0], g_pb_r[i][1] - g_pb_r[i][0], MEM_COMMIT, PAGE_READWRITE);
    if (pb_moved()) rh_fatal("probe: the state's ranges cannot be put back");
}
