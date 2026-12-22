/* GDI, KERNEL32, the device, textures, surfaces, the sprite, the four D3DX callees and the heap as d3dx_font's probes make them. Knobs at FS, set
 * by probes.py; every call and argument goes into the hash H (tools/port/probelib.py): a pointer into .data by its address, one to a local by
 * what is there. The FAIL_ATth call answers FAIL_WITH; with FLIP_AT the dword at FLIP_ADDR is xor-ed during that call. The DIB and the locked
 * texture are buffers of ours that hold other bytes at every address. */
typedef unsigned int u;
#define H (*(volatile u *)HASH)
#define F(k) (((volatile u *)FS)[k])
#define M(a) (*(volatile u *)(a))
enum { COUNT, FAIL_AT, FAIL_WITH, FLIP_AT, FLIP_ADDR, FLIP_XOR, NEWS, NEW_FAILS_AT, NEW_AT, CAPS2, BG, PLATFORM, NBYTES, CALC_L, CALC_T,
       CALC_W, CALC_H, DRAWN, DIB, DIB_SIZE, DIB_NEW, LOCK, LOCK_SIZE, PITCH, FONT, DC, BITMAP, SELECTED, REQ_W, REQ_H, REQ_FMT, TEXTURES,
       SURFACES, MADE, SPRITE };
#define API __attribute__((stdcall, used))
#define OWN __attribute__((used))
static __attribute__((noinline)) void h(u v) { u x = H; H = (x << 5 | x >> 27) + v; }
static __attribute__((noinline)) void hs(u n, const u *a) { while (n--) h(*a++); }
#define HASHED(...) do { const u a_[] = { __VA_ARGS__ }; hs(sizeof a_ / 4, a_); } while (0)
static __attribute__((noinline)) u step(u ok)
{
    u n = ++F(COUNT);
    if (n == F(FLIP_AT)) M(F(FLIP_ADDR)) ^= F(FLIP_XOR);
    return n == F(FAIL_AT) ? F(FAIL_WITH) : ok;
}
static __attribute__((noinline)) void where(const void *p) { u a = (u)p; h(a >= 0x4de000u && a < 0x9ea2000u ? a : 1); }
static __attribute__((noinline)) void fill(u at, u size, u salt)
{
    for (u i = 0; i < size; i += 4) { u x = (at + i) * 0x9e3779b1u; M(at + i) = (x ^ x >> 15) + salt; }
}
/* any object: vtable, references */
API u f_AddRef(u *o) { HASHED(1, (u)o); step(0); return ++o[1]; }
API u f_Release(u *o) { HASHED(2, (u)o); step(0); return --o[1]; }
/* the device */
static void words(u *to, u n) { for (u i = 0; i < n; i++) to[i] = F(BG); }
API u f_GetDeviceCaps(u d, u *caps) { HASHED(3, d); words(caps, 53); caps[3] = F(CAPS2); return step(0); }
API u f_GetCreationParameters(u d, u *to) { HASHED(4, d); words(to, 4); return step(0); }
API u f_SetRenderState(u d, u s, u v) { HASHED(5, d, s, v); return step(0); }
API u f_BeginStateBlock(u d) { HASHED(6, d); return step(0); }
API u f_EndStateBlock(u d, u *token)
{
    HASHED(7, d, *token);
    where(token);
    u r = step(0);
    *token = 0x1000 + F(COUNT);
    return r;
}
API u f_ApplyStateBlock(u d, u t) { HASHED(8, d, t); return step(0); }
API u f_CaptureStateBlock(u d, u t) { HASHED(9, d, t); return step(0); }
API u f_DeleteStateBlock(u d, u t) { HASHED(10, d, t); return step(0); }
/* a surface, a texture, the sprite */
API u f_LockRect(u s, u *to, const u *rect, u flags)
{
    HASHED(11, s, flags, rect != 0);
    if (rect) hs(4, rect);
    fill(F(LOCK), F(LOCK_SIZE), 0x5a5a);
    to[0] = F(PITCH);
    to[1] = F(LOCK) + (s >> 4 & 7) * 4;
    return step(0);
}
API u f_UnlockRect(u s) { HASHED(12, s); hs(F(LOCK_SIZE) / 4, (const u *)F(LOCK)); return step(0); }
API u f_GetSurfaceLevel(u t, u level, u *out)
{
    HASHED(13, t, level);
    where(out);
    u r = step(0);
    if ((int)r >= 0) *out = F(SURFACES) + (t - F(TEXTURES));
    return r;
}
API u f_Begin(u s) { HASHED(14, s); return step(0); }
API u f_End(u s) { HASHED(15, s); return step(0); }
API u f_OnLost(u s) { HASHED(16, s); return step(0); }
API u f_Draw(u s, u t, const u *rect, u scaling, u centre, u rotation, const u *at, u colour)
{
    HASHED(17, s, t, scaling, centre, rotation, colour);
    hs(4, rect);
    hs(2, at);
    return step(0);
}
/* D3DX's own: texture requirements, texture, sprite, surface from memory */
API u f_Requirements(u d, u *w, u *ht, u mips, u usage, u *format, u pool)
{
    HASHED(18, d, (u)w, (u)ht, mips, usage, (u)format, pool, *w, *ht, *format);
    u r = step(0);
    if (F(REQ_W)) *w = F(REQ_W), *ht = F(REQ_H), *format = F(REQ_FMT);
    return r;
}
API u f_Texture(u d, u w, u ht, u mips, u usage, u format, u pool, u *out)
{
    HASHED(19, d, w, ht, mips, usage, format, pool, (u)out);
    u r = step(0);
    if ((int)r >= 0) *out = F(TEXTURES) + 0x10 * (F(MADE)++ & 7);
    return r;
}
API u f_Sprite(u d, u *out)
{
    HASHED(20, d, (u)out);
    u r = step(0);
    if ((int)r >= 0) *out = F(SPRITE);
    return r;
}
API u f_Load(u s, u pal, const u *to, u memory, u format, u pitch, u spal, const u *from, u filter, u key)
{
    HASHED(21, s, pal, memory, format, pitch, spal, filter, key);
    hs(4, to);
    hs(4, from);
    return step(0);
}
/* GDI */
API u f_GetObjectA(u o, u n, u *out)
{
    HASHED(22, o, n);
    for (u i = 0; i < 15 && 4 * i < n; i++) out[i] = 0x41410000 + i * 0x01010101;
    return step(60);
}
API u f_CreateFontIndirectA(const u *lf) { h(23); hs(15, lf); return step(F(FONT)); }
API u f_DeleteObject(u o) { HASHED(24, o); return step(1); }
API u f_CreateCompatibleDC(u dc) { HASHED(25, dc); return step(F(DC)); }
API u f_CreateDIBSection(u dc, const u *bmi, u usage, u *bits, u section, u offset)
{
    HASHED(26, dc, usage, section, offset);
    hs(10, bmi);
    where(bits);
    u r = step(F(BITMAP));
    *bits = r ? F(DIB_NEW) : 0;
    return r;
}
API u f_SetBkMode(u dc, u v) { HASHED(27, dc, v); return step(1); }
API u f_SetBkColor(u dc, u v) { HASHED(28, dc, v); return step(1); }
API u f_SetTextColor(u dc, u v) { HASHED(29, dc, v); return step(1); }
API u f_SelectObject(u dc, u o) { HASHED(30, dc, o); return step(F(SELECTED)++); }
API u f_DeleteDC(u dc) { HASHED(31, dc); return step(1); }
/* a text: of .data by its address, else (the port's or retail's stack) by its first bytes */
static void text(const unsigned char *s, int n)
{
    where(s);
    if ((u)s >= 0x4de000u && (u)s < 0x9ea2000u) return;
    for (int i = 0; i < 48 && (n < 0 ? s[i] : i < n); i++) h(s[i]);
}
static u draw(u which, u dc, const unsigned char *s, int n, u *rc, u format)
{
    HASHED(which, dc, (u)n, format);
    text(s, n);
    hs(4, rc);
    hs(F(DIB_SIZE) / 4, (const u *)F(DIB));
    fill(F(DIB), F(DIB_SIZE), format);
    if (format & 0x400) {
        rc[0] = F(CALC_L);
        rc[1] = F(CALC_T);
        rc[2] = F(CALC_L) + F(CALC_W);
        rc[3] = F(CALC_T) + F(CALC_H);
    } else
        words(rc, 4);
    return step(F(DRAWN) + (format & 0x400));
}
API u f_DrawTextA(u dc, const unsigned char *s, int n, u *rc, u format) { return draw(32, dc, s, n, rc, format); }
API u f_DrawTextW(u dc, const unsigned char *s, int n, u *rc, u format) { return draw(33, dc, s, n, rc, format); }
/* KERNEL32 */
API u f_GetVersionExA(u *v)
{
    HASHED(34, v[0]);
    for (u i = 1; i < 0x94 / 4; i++) v[i] = F(BG);
    v[4] = F(PLATFORM);
    return step(1);
}
API u f_WideCharToMultiByte(u cp, u flags, const u *wide, int cch, unsigned char *mb, int cb, u def, u used)
{
    HASHED(35, cp, flags, (u)wide, (u)cch, mb != 0, (u)cb, def, used);
    if (mb)
        for (int i = 0; i < cb && i < (int)F(NBYTES); i++) mb[i] = 'A' + i % 26;
    return step(F(NBYTES));
}
/* the heap */
OWN u c_new(u n)
{
    HASHED(36, n);
    if (++F(NEWS) == F(NEW_FAILS_AT)) return 0;
    u p = F(NEW_AT) + 0x100 * (F(NEWS) - 1);
    for (u i = 0; i < 0x100; i += 4) M(p + i) = 0xcdcd0000 + i;
    return p;
}
OWN void c_delete(u p) { HASHED(37, p); }
