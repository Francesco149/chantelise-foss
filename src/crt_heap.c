/* crt_heap.c — src/crt_heap.h: MSVC 6's heap (libcmt), over retail's own globals. From ../OpenSummoners/src/msvc_crt.c (the same library code,
 * proven there by replacing retail's), checked function by function against this exe's.
 * Blocks up to __sbh_threshold come from 1 MB regions (VirtualAlloc, reserved), each 32 groups of 32 KB committed on demand; a group = 8 pages,
 * 64 free lists (by size / 16, the last one open-ended). An entry = sizeFront (bit 0: in use) | next | prev ... sizeBack; list i's head is a made-up
 * entry at group + 8 i. Bits: a header's hi (lists 0 .. 31) / lo (32 .. 63) = some group has list i not empty; per group the same; commit = not committed. */
#include "crt_heap.h"
#include "gate.h"
#include <string.h>

#define G32(a) (*(int32_t *)(uintptr_t)(a))
#define SLOT(a) (*(uint32_t *)(uintptr_t)(a))
#define ARGS(...) (int)(sizeof((uint32_t[]){ __VA_ARGS__ }) / 4), (const uint32_t[]){ __VA_ARGS__ }
#define SYS(site, slot, ...) gcn(site, SLOT(slot), ARGS(__VA_ARGS__))   /* through the exe's import table */
#define HEAP_ALLOC 0x4d1190u
#define HEAP_REALLOC 0x4d10e4u
#define HEAP_FREE 0x4d118cu
#define VIRTUAL_ALLOC 0x4d111cu
#define VIRTUAL_FREE 0x4d1120u
#define V_HHEAP      0x9ea15fcu   /* _crtheap */
#define V_SBH_LIST   0x9ea15f8u   /* __sbh_pHeaderList: the region headers (20 B each) */
#define V_SBH_CNT    0x9ea15f4u   /* __sbh_cntHeaderList */
#define V_SBH_DEFER  0x9ea15f0u   /* __sbh_pHeaderDefer: the header of the group to decommit next */
#define V_SBH_SCAN   0x9ea15ecu   /* __sbh_pHeaderScan: where the next search starts */
#define V_SBH_DGRP   0x9ea15e8u   /* __sbh_indGroupDefer */
#define V_SBH_SIZE   0x9ea15e4u   /* __sbh_sizeHeaderList (capacity, +16 per grow) */
#define V_SBH_THRESH 0x5372b4u    /* __sbh_threshold */
#define V_NEWMODE    0x9e9ff4cu   /* _newmode: malloc calls the new handler too */
enum { H_HI = 0, H_LO = 4, H_COMMIT = 8, H_DATA = 12, H_REGION = 16, H_SIZE = 20 };   /* region header */
enum { R_GRPUSE = 0, R_CNT = 4, R_GHI = 68, R_GLO = 196, R_GROUP = 324, R_GSIZE = 516 };   /* REGION */
enum { E_SIZE = 0, E_NEXT = 4, E_PREV = 8 };   /* a free entry */
#define HA(x) ((uint8_t *)(uintptr_t)(uint32_t)(x))
#define HV(p) ((uint32_t)(uintptr_t)(p))
#define HW(p, o) (*(uint32_t *)((uint8_t *)(p) + (o)))
#define HS(p, o) (*(int32_t *)((uint8_t *)(p) + (o)))
#define HHEAP SLOT(V_HHEAP)
#define ROUNDED(n) ((n) ? ((n) + 15u) & ~15u : 16u)

static uint32_t sbh_list_of(int32_t size)   /* the free list of a block size (capped at the open-ended 63) */
{
    uint32_t i = (uint32_t)((size >> 4) - 1);
    return i > 63 ? 63 : i;
}
static void sbh_list_emptied(uint8_t *hdr, uint8_t *rgn, uint32_t g, uint32_t i)
{
    uint32_t m = i >= 32 ? ~(0x80000000u >> (i - 32)) : ~(0x80000000u >> i);
    HW(rgn, (i >= 32 ? R_GLO : R_GHI) + 4 * g) &= m;
    if (rgn[R_CNT + i]-- == 1) HW(hdr, i >= 32 ? H_LO : H_HI) &= m;
}
static void sbh_unlink(uint8_t *hdr, uint8_t *rgn, uint32_t g, uint8_t *e, uint32_t i)
{
    if (HW(e, E_NEXT) == HW(e, E_PREV)) sbh_list_emptied(hdr, rgn, g, i);
    HW(HA(HW(e, E_PREV)), E_NEXT) = HW(e, E_NEXT);
    HW(HA(HW(e, E_NEXT)), E_PREV) = HW(e, E_PREV);
}
static void sbh_link(uint8_t *hdr, uint8_t *rgn, uint32_t g, uint8_t *e, uint32_t i)   /* at the list's head */
{
    uint8_t *head = rgn + R_GROUP + R_GSIZE * g + 8 * i;
    HW(e, E_NEXT) = HW(head, E_NEXT);
    HW(e, E_PREV) = HV(head);
    HW(head, E_NEXT) = HV(e);
    HW(HA(HW(e, E_NEXT)), E_PREV) = HV(e);
    if (HW(e, E_NEXT) == HW(e, E_PREV)) {   /* the list was empty */
        uint8_t was = rgn[R_CNT + i]++;
        uint32_t m = i >= 32 ? 0x80000000u >> (i - 32) : 0x80000000u >> i;
        if (!was) HW(hdr, i >= 32 ? H_LO : H_HI) |= m;
        HW(rgn, (i >= 32 ? R_GLO : R_GHI) + 4 * g) |= m;
    }
}
static void sbh_set_size(uint8_t *e, int32_t size) { HS(e, E_SIZE) = size; HS(e, size - 4) = size; }   /* a FREE entry */

/* FUN_004c5c1b */
uint32_t crt_heap_init(int32_t mt)
{
    const uint32_t h = SYS(0x4c5c2c, 0x4d1124u, mt == 0, 0x1000, 0);
    G32(V_HHEAP) = (int32_t)h;
    if (!h) return 0;
    if (gc0(0x4c5c3b, 0x4c5c57u) == 0) { SYS(0x4c5c4a, 0x4d1128u, HHEAP); return 0; }
    return 1;
}
/* FUN_004c5c57 */
uint32_t crt_sbh_heap_init(void)
{
    const uint32_t l = SYS(0x4c5c64, HEAP_ALLOC, HHEAP, 0, 0x140);
    G32(V_SBH_LIST) = (int32_t)l;
    if (!l) return 0;
    G32(V_SBH_DEFER) = 0;
    G32(V_SBH_CNT) = 0;
    G32(V_SBH_SCAN) = (int32_t)l;
    G32(V_SBH_SIZE) = 16;
    return 1;
}
/* FUN_004c5c95 */
uint8_t *crt_sbh_find_block(const void *p)
{
    for (uint8_t *h = HA(G32(V_SBH_LIST)); h < HA(G32(V_SBH_LIST)) + H_SIZE * G32(V_SBH_CNT); h += H_SIZE)
        if (HV(p) - HW(h, H_DATA) < 0x100000u) return h;
    return 0;
}
/* FUN_004c5cc0 */
void crt_sbh_free_block(uint8_t *hdr, uint8_t *p)
{
    uint8_t *rgn = HA(HW(hdr, H_REGION)), *e = p - 4;
    uint32_t g = (HV(p) - HW(hdr, H_DATA)) >> 15;
    uint8_t *grp = rgn + R_GROUP + R_GSIZE * g;
    int32_t size = HS(e, E_SIZE) - 1, prevsz = HS(p, -8);
    uint8_t *nx = e + size;
    int32_t nxsz = HS(nx, E_SIZE);
    if (!(nxsz & 1)) {   /* the next block is free: absorb it */
        sbh_unlink(hdr, rgn, g, nx, sbh_list_of(nxsz));
        size += nxsz;
    }
    uint32_t li = sbh_list_of(size), pli = 0;
    if (!(prevsz & 1)) {   /* the previous one is free: merge into it (it keeps its list if the size class holds) */
        uint8_t *pv = e - prevsz;
        pli = sbh_list_of(prevsz);
        size += prevsz;
        li = sbh_list_of(size);
        if (pli != li) sbh_unlink(hdr, rgn, g, pv, pli);
        e = pv;
    }
    if ((prevsz & 1) || pli != li) sbh_link(hdr, rgn, g, e, li);
    sbh_set_size(e, size);
    if (HS(grp, 0)-- == 1) {   /* the group is empty: decommit the PREVIOUSLY deferred one, defer this one */
        uint8_t *res = hdr, *dh = HA(G32(V_SBH_DEFER));
        if (dh) {
            uint32_t dg = (uint32_t)G32(V_SBH_DGRP);
            uint8_t *drg = HA(HW(dh, H_REGION));
            SYS(0x4c5f17, VIRTUAL_FREE, HW(dh, H_DATA) + (dg << 15), 0x8000, 0x4000)   /* MEM_DECOMMIT */;
            HW(dh, H_COMMIT) |= 0x80000000u >> dg;
            HW(drg, R_GLO + 4 * dg) = 0;
            if (--drg[R_CNT + 63] == 0) HW(dh, H_LO) &= ~1u;
            if (HW(dh, H_COMMIT) == 0xffffffffu) {   /* the region's last group: release the region */
                uint8_t *list = HA(G32(V_SBH_LIST));
                SYS(0x4c5f72, VIRTUAL_FREE, HW(dh, H_DATA), 0, 0x8000)   /* MEM_RELEASE */;
                SYS(0x4c5f84, HEAP_FREE, HHEAP, 0, HW(dh, H_REGION));
                memmove(dh, dh + H_SIZE, (size_t)(list + H_SIZE * G32(V_SBH_CNT) - dh - H_SIZE));
                G32(V_SBH_CNT)--;
                if (hdr > dh) res = hdr - H_SIZE;
                G32(V_SBH_SCAN) = (int32_t)HV(list);
            }
        }
        G32(V_SBH_DEFER) = (int32_t)HV(res);
        G32(V_SBH_DGRP) = (int32_t)g;
    }
}
/* FUN_004c5feb */
void *crt_sbh_alloc_block(int32_t n)
{
    uint8_t *list = HA(G32(V_SBH_LIST)), *end = list + H_SIZE * G32(V_SBH_CNT), *scan = HA(G32(V_SBH_SCAN));
    int32_t esz = (n + 23) & ~15;   /* + sizeFront / sizeBack, to the paragraph */
    int32_t idx = (esz >> 4) - 1;
    uint32_t mhi = idx >= 32 ? 0 : 0xffffffffu >> idx, mlo = idx >= 32 ? 0xffffffffu >> (idx - 32) : 0xffffffffu;
#define FITS(h) ((mhi & HW(h, H_HI)) | (mlo & HW(h, H_LO)))
    uint8_t *h = scan;
    while (h < end && !FITS(h)) h += H_SIZE;
    if (h == end) {
        for (h = list; h < scan && !FITS(h); h += H_SIZE) ;
        if (h == scan) {   /* no list fits anywhere: commit a group (in a region with room, else a new region) */
            while (h < end && !HW(h, H_COMMIT)) h += H_SIZE;
            if (h == end) {
                for (h = list; h < scan && !HW(h, H_COMMIT); h += H_SIZE) ;
                if (h == scan && !(h = HA(gc0(0x4c60b7, 0x4c62f4u)))) return 0;
            }
            HS(HA(HW(h, H_REGION)), R_GRPUSE) = (int32_t)gc1(0x4c60c6, 0x4c63a5u, HV(h));
            if (HS(HA(HW(h, H_REGION)), R_GRPUSE) == -1) return 0;
        }
    }
#undef FITS
    G32(V_SBH_SCAN) = (int32_t)HV(h);
    uint8_t *rgn = HA(HW(h, H_REGION));
    int32_t g = HS(rgn, R_GRPUSE);
#define GFITS(g) ((mhi & HW(rgn, R_GHI + 4 * (g))) | (mlo & HW(rgn, R_GLO + 4 * (g))))
    if (g == -1 || !GFITS(g))
        for (g = 0; !GFITS(g); g++) ;
#undef GFITS
    uint8_t *grp = rgn + R_GROUP + R_GSIZE * g;
    uint32_t m = mhi & HW(rgn, R_GHI + 4 * g), li = 0;
    if (!m) { m = mlo & HW(rgn, R_GLO + 4 * g); li = 32; }
    while (!(m & 0x80000000u)) { m <<= 1; li++; }   /* the smallest fitting non-empty list */
    uint8_t *e = HA(HW(grp + 8 * li, E_NEXT));
    int32_t rest = HS(e, E_SIZE) - esz;
    int32_t rli = (rest >> 4) - 1;   /* signed (jle): an exact fit is -1, never list 63 */
    if (rli > 63) rli = 63;
    if (rli != (int32_t)li) {   /* the remainder changes size class (or is nothing) */
        sbh_unlink(h, rgn, (uint32_t)g, e, li);
        if (rest) sbh_link(h, rgn, (uint32_t)g, e, (uint32_t)rli);
    }
    if (rest) sbh_set_size(e, rest);   /* the remainder stays at the front, the block is the tail */
    uint8_t *b = e + rest;
    HS(b, E_SIZE) = esz + 1;   /* in use: the size word carries bit 0, its position doesn't */
    HS(b, esz - 4) = esz + 1;
    if (HS(grp, 0)++ == 0 && h == HA(G32(V_SBH_DEFER)) && g == G32(V_SBH_DGRP)) G32(V_SBH_DEFER) = 0;
    HS(rgn, R_GRPUSE) = g;
    return b + 4;
}
/* FUN_004c62f4 */
uint8_t *crt_sbh_alloc_new_region(void)
{
    if (G32(V_SBH_CNT) == G32(V_SBH_SIZE)) {
        const uint32_t l = SYS(0x4c631c, HEAP_REALLOC, HHEAP, 0, SLOT(V_SBH_LIST),
                                                         4u * (5u * (uint32_t)G32(V_SBH_SIZE) + 80u));
        if (!l) return 0;
        G32(V_SBH_SIZE) += 16;
        G32(V_SBH_LIST) = (int32_t)l;
    }
    uint8_t *h = HA(G32(V_SBH_LIST)) + H_SIZE * G32(V_SBH_CNT);
    const uint32_t r = SYS(0x4c6350, HEAP_ALLOC, HHEAP, 8, 0x41c4)   /* zeroed */;
    HW(h, H_REGION) = r;
    if (!r) return 0;
    const uint32_t d = SYS(0x4c636a, VIRTUAL_ALLOC, 0, 0x100000, 0x2000, 4)   /* MEM_RESERVE, PAGE_READWRITE */;
    HW(h, H_DATA) = d;
    if (!d) { SYS(0x4c6381, HEAP_FREE, HHEAP, 0, HW(h, H_REGION)); return 0; }
    HW(h, H_COMMIT) = 0xffffffffu;
    HW(h, H_HI) = 0;
    HW(h, H_LO) = 0;
    G32(V_SBH_CNT)++;
    HS(HA(r), R_GRPUSE) = -1;
    return h;
}
/* FUN_004c63a5 */
int32_t crt_sbh_alloc_new_group(uint8_t *hdr)
{
    uint8_t *rgn = HA(HW(hdr, H_REGION));
    uint32_t c = HW(hdr, H_COMMIT), g = 0;
    while (!(c & 0x80000000u)) { c <<= 1; g++; }   /* the first uncommitted group */
    uint8_t *grp = rgn + R_GROUP + R_GSIZE * g;
    for (int i = 0; i < 63; i++) HW(grp + 8 * i, E_PREV) = HW(grp + 8 * i, E_NEXT) = HV(grp + 8 * i);
    uint8_t *pg = HA(HW(hdr, H_DATA) + (g << 15));
    if (SYS(0x4c63f6, VIRTUAL_ALLOC, HV(pg), 0x8000, 0x1000, 4) == 0) return -1;
    for (uint8_t *q = pg; q <= pg + 0x7000; q += 0x1000) {   /* each page: one 4080-byte free block between -1 guards */
        HW(q, 8) = 0xffffffffu;
        HW(q, 4092) = 0xffffffffu;
        HW(q, 12) = 4080;
        HW(q, 16) = HV(q + 0x1000 + 12);
        HW(q, 20) = HV(q - 0x1000 + 12);
        HW(q, 4088) = 4080;
    }
    uint8_t *head = grp + 8 * 63;   /* the 8 blocks are list 63 */
    HW(head, E_NEXT) = HV(pg + 12);
    HW(pg + 12, E_PREV) = HV(head);
    HW(head, E_PREV) = HV(pg + 0x7000 + 12);
    HW(pg + 0x7000 + 12, E_NEXT) = HV(head);
    HW(rgn, R_GHI + 4 * g) = 0;
    HW(rgn, R_GLO + 4 * g) = 1;
    if (rgn[R_CNT + 63]++ == 0) HW(hdr, H_LO) |= 1u;   /* (list 63's count doubles as the committed groups) */
    HW(hdr, H_COMMIT) &= ~(0x80000000u >> g);
    return (int32_t)g;
}
/* FUN_004c64a0 */
int32_t crt_sbh_resize_block(uint8_t *hdr, uint8_t *p, int32_t n)
{
    uint8_t *rgn = HA(HW(hdr, H_REGION));
    int32_t nsz = (n + 23) & ~15;
    uint32_t g = (HV(p) - HW(hdr, H_DATA)) >> 15;
    int32_t osz = HS(p, -4) - 1;
    uint8_t *nx = p - 4 + osz;
    int32_t nxsz = HS(nx, E_SIZE);
    if (nsz <= osz) {
        if (nsz < osz) {   /* shrink: the tail becomes a free block (merged with a free next one) */
            int32_t rest = osz - nsz;
            uint8_t *e = p - 4 + nsz;
            HS(p, -4) = nsz + 1;
            HS(e, -4) = nsz + 1;
            if (!(nxsz & 1)) {
                sbh_unlink(hdr, rgn, g, nx, sbh_list_of(nxsz));
                rest += nxsz;
            }
            sbh_link(hdr, rgn, g, e, sbh_list_of(rest));
            sbh_set_size(e, rest);
        }
        return 1;
    }
    if ((nxsz & 1) || nsz > osz + nxsz) return 0;   /* grow: only into a free next block big enough */
    sbh_unlink(hdr, rgn, g, nx, sbh_list_of(nxsz));
    int32_t rest = osz - nsz + nxsz;
    if (rest > 0) {
        uint8_t *e = p - 4 + nsz;
        sbh_link(hdr, rgn, g, e, sbh_list_of(rest));
        sbh_set_size(e, rest);
    }
    HS(p, -4) = nsz + 1;
    HS(p, nsz - 8) = nsz + 1;
    return 1;
}

/* FUN_004c22eb */
void *crt_heap_alloc(uint32_t n)
{
    if (n <= SLOT(V_SBH_THRESH)) {
        void *p = HA(gc1(0x4c22f9, 0x4c5febu, n));
        if (p) return p;
    }
    return HA(SYS(0x4c2319, HEAP_ALLOC, HHEAP, 0, ROUNDED(n)));
}
/* FUN_004c22bf: again: ask the new handler and try once more */
void *crt_nh_malloc(uint32_t n, uint32_t again)
{
    if (n > 0xffffffe0u) return 0;
    for (;;) {
        void *p = HA(gc1(0x4c22ca, 0x4c22ebu, n));
        if (p || !again) return p;
        if (gc1(0x4c22de, 0x4c6f85u, n) == 0) return 0;
    }
}
/* FUN_004c22ad */
void *crt_malloc(uint32_t n) { return HA(gc2(0x4c22b7, 0x4c22bfu, n, SLOT(V_NEWMODE))); }
/* FUN_004c2132 */
void *crt_new(uint32_t n) { return HA(gc2(0x4c2138, 0x4c22bfu, n, 1)); }
/* FUN_004c2140 */
void crt_free(void *p)
{
    if (!p) return;
    uint8_t *h = crt_sbh_find_block(p);
    if (h) gc2(0x4c2156, 0x4c5cc0u, HV(h), HV(p));
    else SYS(0x4c2167, HEAP_FREE, HHEAP, 0, HV(p));
}
/* FUN_004c20ec */
void crt_delete(void *p) { gc1(0x4c20f0, 0x4c2140u, HV(p)); }
/* FUN_004c7eec */
uint32_t crt_msize(void *p) { return crt_sbh_find_block(p) ? HW(p, -4) - 9 : SYS(0x4c7f0d, 0x4d10ccu, HHEAP, 0, HV(p)); }
/* FUN_004c453f */
void *crt_calloc(uint32_t count, uint32_t size)
{
    const uint32_t asked = count * size, n = asked <= 0xffffffe0u ? ROUNDED(asked) : asked;
    do {
        void *p = 0;
        if (n <= 0xffffffe0u) {
            if (asked <= SLOT(V_SBH_THRESH) && (p = HA(gc1(0x4c456f, 0x4c5febu, asked))) != 0) return memset(p, 0, asked);
            if ((p = HA(SYS(0x4c4584, HEAP_ALLOC, HHEAP, 8, n))) != 0) return p;
        }
        if (SLOT(V_NEWMODE) == 0) return p;
    } while (gc1(0x4c459a, 0x4c6f85u, n) != 0);
    return 0;
}
/* what fits of a block into a new one, then the old one goes */
static void *moved(uint32_t site, uint8_t *h, void *p, uint8_t *q, uint32_t n)
{
    const uint32_t had = HW(p, -4) - 1;              /* the entry's whole size, 8 more than the block holds */
    memcpy(q, p, had < n ? had : n);
    gc2(site, 0x4c5cc0u, HV(h), HV(p));
    return q;
}
/* FUN_004c7dcc */
void *crt_realloc(void *p, uint32_t n)
{
    if (!p) return HA(gc1(0x4c7ddc, 0x4c22adu, n));
    if (!n) { gc1(0x4c7df0, 0x4c2140u, HV(p)); return 0; }
    for (;;) {
        uint8_t *q = 0;
        if (n <= 0xffffffe0u) {
            uint8_t *h = crt_sbh_find_block(p);
            if (!h) {
                n = ROUNDED(n);
                q = HA(SYS(0x4c7ebc, HEAP_REALLOC, HHEAP, 0, HV(p), n));
            } else {
                if (n <= SLOT(V_SBH_THRESH)) {
                    if (crt_sbh_resize_block(h, p, (int32_t)n)) return p;
                    if ((q = HA(gc1(0x4c7e35, 0x4c5febu, n))) != 0) return moved(0x4c7e55, h, p, q, n);
                }
                n = ROUNDED(n);
                if ((q = HA(SYS(0x4c7e7b, HEAP_ALLOC, HHEAP, 0, n))) != 0) return moved(0x4c7e9b, h, p, q, n);
            }
            if (q) return q;
        }
        if (SLOT(V_NEWMODE) == 0) return q;
        if (gc1(0x4c7ed2, 0x4c6f85u, n) == 0) return 0;
    }
}
