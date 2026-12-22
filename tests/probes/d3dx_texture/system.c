/* d3dx_texture's made-up world: a Direct3D 8 device with its textures and surfaces (memory behind them, a pitch wider than a row), a heap, and
 * stand-ins for the callees. Settings at FS (probes.py names them), the card's caps at FDATA, objects and memory in ROOM. Every call and what
 * it is handed goes into the hash H (tools/port/probelib.py); what a pointer into a caller's stack points at goes in, not the pointer. The
 * FAILth device call answers WITH and does nothing (with STRAY it still writes an object out); descriptions are written whether it fails or
 * not (retail reads them either way). Freestanding, and under 4 KB: a probe line carries it. */
typedef unsigned int u; typedef unsigned char b;
#define H (*(volatile u *)HASH)
#define F(k) (((volatile u *)FS)[k])
#define D(k) (((volatile u *)FDATA)[k])
#define W(a) (*(volatile u *)(a))
enum { COUNT, FAIL, WITH, STRAY, ACCEPT, SEED, LIMIT, OBJS, MEM, NEWS, NEWFAIL, BLOCKS, SCOUNT, SFAIL, SWITH, TOP, NSWAP, TXCOUNT, NEAR, LEVELS1, STYPE, SDITHER };
#define API __attribute__((stdcall, used))
#define THIS __attribute__((thiscall, used))
#define OWN __attribute__((used))
#define NI static __attribute__((noinline))
NI void h(u v) { u x = H; H = (x << 5 | x >> 27) + v; }
NI void hs(u n, const u *a) { h((u)!a); if (a) while (n--) h(*a++); }
static __attribute__((noinline, used)) void hv(int n, ...)
{
    __builtin_va_list a;
    __builtin_va_start(a, n);
    while (n--) h(__builtin_va_arg(a, u));
}
#define N_(a, b_, c, d, e, f, g, i_, j, k, l, m, o, p, q, r, s, v, t, ...) t
#define HASHED(...) hv(N_(__VA_ARGS__, 18, 17, 16, 15, 14, 13, 12, 11, 10, 9, 8, 7, 6, 5, 4, 3, 2, 1), __VA_ARGS__)
NI int answer(void) { return ++F(COUNT) == F(FAIL) ? F(WITH) : 0; }
NI int sanswer(void) { return ++F(SCOUNT) == F(SFAIL) ? F(SWITH) : 0; }

/* ---- objects: +0 vtable, +4 references ----
 * a surface: 2 what GetContainer gives as IDirect3DBaseTexture8, 3 what it gives as IDirect3DTexture8, 4 what retail reads at +0x10, 5 format, 6 type, 7 usage, 8 pool,
 * 9 width, 10 height, 11 memory, 12 pitch, 13 its size. A texture: 2 type, 3 levels, 4 faces, then a surface for every face and level */
NI u bpp(u f)
{
    volatile u v = f;                        /* else gcc makes a table of this, and only the code is taken */
    if (v == 20) return 3;
    if (v - 21 < 2 || v - 31 < 4 || v - 62 < 6) return 4;
    if (v == 27 || v == 28) return 1;
    if (v == 41 || v == 50 || v == 52) return 1;
    return 2;
}
NI u *object(u dwords)
{
    u *o = (u *)F(OBJS);
    if ((u)(o + dwords) > ROOM + 0x1000) return 0;
    F(OBJS) = (u)(o + dwords);
    for (u i = 0; i < dwords; i++) o[i] = 0;
    return o;
}
NI u *surface(u w, u hh, u fmt, u usage, u pool, u *tex)
{
    if (w > F(LIMIT) || hh > F(LIMIT)) return 0;
    u pitch, rows = hh;
    if ((fmt & 0xffffff) == 0x545844) { pitch = (w + 3 >> 2) * ((fmt >> 24) == '1' ? 8 : 16) + 8; rows = hh + 3 >> 2; }
    else pitch = w * bpp(fmt) + 8;
    const u size = pitch * (rows ? rows : 1), mem = F(MEM);
    u *s = object(14);
    if (!s || mem + size > ROOM + 0x3000) return 0;
    F(MEM) = mem + (size + 3 & ~3u);
    for (u i = 0; i < size + 3 >> 2; i++) W(mem + 4 * i) = 0x40302010u + 0x01010101u * (i & 63);
    s[0] = ROOM + 0x200; s[1] = 1; s[3] = (u)tex; s[5] = fmt; s[6] = 1; s[7] = usage; s[8] = pool; s[9] = w; s[10] = hh; s[11] = mem; s[12] = pitch; s[13] = size;
    return s;
}
API u f_AddRef(u *o) { HASHED(1, (u)o); return ++o[1]; }
API u f_Release(u *o) { HASHED(2, (u)o); return --o[1]; }
/* the device */
API int f_GetDirect3D(u *d, u *out) { HASHED(3, (u)d, *out); int r = answer(); *out = ROOM + 0x20; W(ROOM + 0x24)++; return r; }
API int f_GetDeviceCaps(u *d, u *caps) { HASHED(4, (u)d); for (u i = 0; i < 53; i++) caps[i] = D(i); return answer(); }
API int f_GetDisplayMode(u *d, u *mode) { HASHED(5, (u)d); for (u i = 0; i < 4; i++) mode[i] = D(53 + i); return answer(); }
NI int create(u *d, u kind, u type, u w, u hh, u depth, u levels, u usage, u fmt, u pool, u **out)
{
    HASHED(6, kind, (u)d, w, hh, depth, levels, usage, fmt, pool);
    int r = answer();
    if (r < 0 && !F(STRAY)) return r;
    u faces = type == 5 ? 6 : 1, n = levels ? levels : 1;
    if (n > 8) n = 8;
    u *t = object(5 + faces * n);
    if (!t || w > F(LIMIT) || hh > F(LIMIT)) goto full;
    t[0] = ROOM + (type == 5 ? 0x240 : 0x1c0); t[1] = 1; t[2] = type; t[3] = n; t[4] = faces;
    for (u f = 0; f < faces; f++)
        for (u l = 0; l < n; l++) {
            u *s = surface(w >> l ? w >> l : 1, hh >> l ? hh >> l : 1, fmt, usage, pool, t);
            if (!s) goto full;
            t[5 + f * n + l] = (u)s;
        }
    *out = t;
    return r;
full:
    *out = 0;
    return 0x8007000e;
}
API int f_CreateTexture(u *d, u w, u hh, u levels, u usage, u fmt, u pool, u **out) { return create(d, 3, 3, w, hh, 1, levels, usage, fmt, pool, out); }
API int f_CreateVolumeTexture(u *d, u w, u hh, u depth, u levels, u usage, u fmt, u pool, u **out) { return create(d, 4, 4, w, hh, depth, levels, usage, fmt, pool, out); }
API int f_CreateCubeTexture(u *d, u edge, u levels, u usage, u fmt, u pool, u **out) { return create(d, 5, 5, edge, edge, 1, levels, usage, fmt, pool, out); }
API int f_CreateImageSurface(u *d, u w, u hh, u fmt, u **out)
{
    HASHED(7, (u)d, w, hh, fmt);
    int r = answer();
    if (r < 0 && !F(STRAY)) return r;
    u *s = surface(w, hh, fmt, 0, 2, 0);
    *out = s;
    return s ? r : (int)0x8007000e;
}
API int f_CopyRects(u *d, u *src, const u *rects, u n, u *dst, const u *points)
{
    HASHED(8, (u)d, (u)src, n, (u)dst);
    hs(4 * n, rects);
    hs(2 * n, points);
    int r = answer();
    if (r >= 0 && !n && src[13] == dst[13])
        for (u i = 0; i < src[13] >> 2; i++) W(dst[11] + 4 * i) = W(src[11] + 4 * i);
    return r;
}
API int f_UpdateTexture(u *d, u *src, u *dst) { HASHED(9, (u)d, (u)src, (u)dst); return answer(); }
/* IDirect3D8: ACCEPT 0 = every format, 1 = those listed from FDATA + 64 on (0 ends), else a share of them by SEED */
API int f_CheckDeviceFormat(u *d3d, u adapter, u type, u against, u usage, u rtype, u fmt)
{
    HASHED(10, (u)d3d, adapter, type, against, usage, rtype, fmt);
    int r = answer();
    if (r < 0 || !F(ACCEPT)) return r;
    if (F(ACCEPT) == 1) {
        for (u i = 64; D(i); i++) if (D(i) == fmt) return r;
        return 0x8876086a;
    }
    u x = (fmt ^ F(SEED)) * 0x9e3779b1u;
    return (x >> 24) % F(ACCEPT) ? (int)0x8876086a : r;
}
/* textures */
API u f_GetType(u *t) { HASHED(11, (u)t); answer(); return F(STYPE) ? F(STYPE) : t[2]; }
API u f_GetLevelCount(u *t) { HASHED(12, (u)t); answer(); return F(LEVELS1) ? F(LEVELS1) : t[3]; }
API int f_GetLevelDesc(u *t, u level, u *desc)
{
    HASHED(13, (u)t, level);
    const u *s = (const u *)t[5 + level];
    for (u i = 0; i < 8; i++) desc[i] = 0x55000000 + i;
    u at = t[2] == 4 ? 5 : 6;
    desc[0] = s[5];
    desc[at] = D(57) ? D(57) : s[9];
    desc[at + 1] = D(58) ? D(58) : s[10];
    if (t[2] == 4) desc[7] = D(59);
    return answer();
}
NI int level_of(u *t, u face, u level, u **out)
{
    int r = answer();
    if (r < 0 && !F(STRAY)) return r;
    if (level >= t[3] || face >= t[4]) { *out = 0; return 0x8876086c; }
    u *s = (u *)t[5 + face * t[3] + level];
    s[1]++;
    *out = s;
    return r;
}
API int f_FlatLevel(u *t, u level, u **out) { HASHED(14, (u)t, level); return level_of(t, 0, level, out); }
API int f_CubeLevel(u *t, u face, u level, u **out) { HASHED(15, (u)t, face, level); return level_of(t, face, level, out); }
/* surfaces */
API int f_GetDevice(u *s, u *out) { HASHED(16, (u)s, *out); int r = answer(); *out = ROOM; W(ROOM + 4)++; return r; }
API int f_GetContainer(u *s, const u *iid, u **out)
{
    HASHED(17, (u)s, iid[0], iid[1], iid[2], iid[3]);
    int r = answer();
    u *c = iid[0] == 0xb4211cfau ? (u *)s[2] : (u *)s[3];
    if (r < 0) return r;
    if (!c) return 0x80004002;
    if ((u)c != 1) c[1]++;
    *out = (u)c == 1 ? 0 : c;
    return r;
}
API int f_GetDesc(u *s, u *desc)
{
    HASHED(18, (u)s);
    const u d[8] = { s[5], s[6], s[7], s[8], s[13], 0, s[9], s[10] };
    for (u i = 0; i < 8; i++) desc[i] = d[i];
    return answer();
}
API int f_LockRect(u *s, u *locked, const u *rect, u flags)
{
    HASHED(19, (u)s, flags);
    hs(4, rect);
    int r = answer();
    if (r < 0) return r;
    u at = s[11];
    if (rect) at += rect[1] * s[12] + rect[0] * bpp(s[5]);
    locked[0] = s[12];
    locked[1] = at;
    return r;
}
API int f_UnlockRect(u *s) { HASHED(20, (u)s); hs(s[13] >> 2, (const u *)s[11]); return answer(); }

/* ---- the heap: blocks are used again when the size fits; NEWFAIL = the how manyeth allocation gets nothing ---- */
OWN u c_new(u n)
{
    HASHED(21, n);
    if (++F(NEWS) == F(NEWFAIL) || n > 0x1400) return 0;
    u *t = (u *)(ROOM + 0x280), i, size = n + 15 & ~7u;
    for (i = 0; i < F(BLOCKS); i++)
        if (!t[3 * i + 2] && t[3 * i + 1] >= size) break;
    if (i == F(BLOCKS)) {
        if (F(TOP) + size > ROOM + 0x8000 || i >= 30) return 0;
        t[3 * i] = F(TOP);
        t[3 * i + 1] = size;
        F(TOP) += size;
        F(BLOCKS)++;
    }
    t[3 * i + 2] = 1;
    for (u k = 0; k < size >> 2; k++) W(t[3 * i] + 4 * k) = 0xc9c9c9c9u;
    return t[3 * i];
}
OWN void c_delete(u p)
{
    HASHED(22, p);
    u *t = (u *)(ROOM + 0x280);
    for (u i = 0; i < F(BLOCKS); i++)
        if (t[3 * i] == p) {
            t[3 * i + 2] = 0;
            /* a codec's dither table: from a dword of retail's frame that nothing writes, so what the two halves leave there differs where
             * retail's own 0x4934ae runs under a probed function (its source side). The probes of 0x4934ae see it there */
            if (t[3 * i + 1] >= 0x1000) W(p + 0x2c) = 0;
        }
}

/* ---- stand-ins for the callees ---- */
OWN void c_mute(u on) { HASHED(23, on); }
/* 0x49b164: the image at FDATA + 128 (21 dwords) and its D3DXIMAGE_INFO at FDATA + 160 */
THIS u c_load(u *img, u data, u size, u *info, u load)
{
    HASHED(24, data, size, !info, load);
    for (u i = 0; i < 21; i++) img[i] = D(128 + i);
    if (info) for (u i = 0; i < 7; i++) info[i] = D(160 + i);
    return sanswer();
}
/* a reader that finds nothing (the loader's JPEG and PNG ones) */
THIS u c_noread(u *img, u data, u size) { HASHED(36, data, size); return 0x80004005; }
API u c_lsfm(u s, u dpal, const u *drect, u mem, u fmt, u pitch, const u *pal, const u *rect, u filter, u key)
{
    HASHED(25, s, dpal, mem, fmt, pitch, filter, key);
    hs(4, drect); hs(256, pal); hs(6, rect);
    return sanswer();
}
API u c_lvfm(u s, u dpal, const u *dbox, u mem, u fmt, u pitch, u slice, const u *pal, const u *box, u filter, u key)
{
    HASHED(26, s, dpal, mem, fmt, pitch, slice, filter, key);
    hs(6, dbox); hs(256, pal); hs(6, box);
    return sanswer();
}
API u c_lsfs(u d, u dpal, const u *drect, u s, u spal, const u *srect, u filter, u key)
{
    HASHED(27, d, dpal, s, spal, filter, key);
    hs(4, drect); hs(4, srect);
    return sanswer();
}
API u c_lvfv(u d, u dpal, u dbox, u s, u spal, u sbox, u filter, u key) { HASHED(28, d, dpal, dbox, s, spal, sbox, filter, key); return sanswer(); }
API u c_filter(u tex, const u *pal, u level, u filter)
{
    HASHED(29, tex, level, filter);
    hs(256, pal);
    return sanswer();
}
/* 0x49eaf4: both sides as they are (19 dwords) */
THIS u c_blt(u *blt, const u *target, const u *source, u filter)
{
    HASHED(30, filter, blt[0], blt[1]);
    hs(19, target); hs(16, source); hs(2, source + 17);
    if (F(SDITHER)) h(source[16]);           /* what 0x4934ae leaves unwritten: only where the probe says what lies there */
    return sanswer();
}
/* 0x49ec98: writes a side from FDATA + 176 */
THIS u c_lock(u *lock, u *side, u s, u pal, const u *rect, u key, u flags)
{
    HASHED(31, s, pal, key, flags, lock[0], lock[1], lock[2], lock[3]);
    hs(4, rect);
    for (u i = 0; i < 19; i++) side[i] = D(176 + i);
    return sanswer();
}
THIS u c_unlock(u *lock) { HASHED(32, lock[0], lock[1], lock[2], lock[3]); return sanswer(); }
/* 0x49339b: answers NEAR */
OWN u c_near(u device, u usage, u type, const u *wanted)
{
    HASHED(33, device, usage, type);
    hs(9, wanted);
    sanswer();
    return F(NEAR);
}
/* 0x493660: what the pointers hold goes in, then they get their places' numbers of FDATA + 196 */
OWN u c_req1(u device, u **p, u pool, u type, u usage)
{
    HASHED(34, device, pool, type, usage);
    for (u i = 0; i < 5; i++) {
        hs(1, p[i]);
        if (p[i] && D(196 + i)) *p[i] = D(196 + i);
    }
    return sanswer();
}
OWN u c_whole(u a0, ...)
{
    HASHED(35);
    hs(17, &a0);
    return sanswer();
}
__asm__(".globl _c_req\n_c_req: pushl %edx\n pushl 36(%esp)\n pushl 36(%esp)\n leal 20(%esp), %eax\n pushl %eax\n pushl 20(%esp)\n call _c_req1\n addl $20, %esp\n ret\n");
/* FDATA + 203 into the dword at ESP - 0x2c (0x4934ae's source side's dither, which it does not write), then on */
__attribute__((naked, used)) void c_slot(void) { __asm__ volatile("movl %c0, %%eax\n\tmovl %%eax, -44(%%esp)\n\tmovl %c1, %%eax\n\tjmp *%%eax" : : "i"(FDATA + 812), "i"(FDATA + 808)); }
