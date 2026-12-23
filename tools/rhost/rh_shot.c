/* rh_shot.c — screenshot the game at exact frames (--shot-at F[,F..]).
 * Primary: read retail's D3D8 backbuffer through its device (DAT_D3D_DEVICE) with the
 * v3 CopyRects-through-sysmem helper — the frame tick F presented, deterministic.
 * Fallback (no device / readback failed): PrintWindow(PW_RENDERFULLCONTENT) on the
 * DWM redirection surface. That one lags at rhost speed: at ~1000 fps DWM composes
 * only now and then, and a shot came out up to ~1000 frames stale (adv-guild-pack-
 * leave f8600 showed the f7600 picture). Written as PNG (stored deflate blocks, no
 * zlib dependency) to <rundir>\shot_fNNNNNN.png. */
#include "rhost.h"
#define COBJMACROS
#define CINTERFACE
#include <d3d8.h>

/* back buffer → sysmem copy → B,G,R,X rows (openrecet trace_studio_v3 orv3_readback_bgra; 32-bit formats only) */
static uint8_t *orv3_readback_bgra(IDirect3DDevice8 *dev, uint32_t *ow, uint32_t *oh)
{
    IDirect3DSurface8 *bb = NULL, *sys = NULL; uint8_t *dst = NULL;
    if (FAILED(IDirect3DDevice8_GetBackBuffer(dev, 0, D3DBACKBUFFER_TYPE_MONO, &bb)) || !bb) return NULL;
    D3DSURFACE_DESC d = {0}; IDirect3DSurface8_GetDesc(bb, &d);
    if (d.Format != D3DFMT_X8R8G8B8 && d.Format != D3DFMT_A8R8G8B8) { IDirect3DSurface8_Release(bb); return NULL; }
    if (SUCCEEDED(IDirect3DDevice8_CreateImageSurface(dev, d.Width, d.Height, d.Format, &sys)) && sys
     && SUCCEEDED(IDirect3DDevice8_CopyRects(dev, bb, NULL, 0, sys, NULL))) {
        D3DLOCKED_RECT lr = {0};
        if (SUCCEEDED(IDirect3DSurface8_LockRect(sys, &lr, NULL, D3DLOCK_READONLY))) {
            uint32_t rb = d.Width * 4u;
            dst = (uint8_t *)malloc((size_t)rb * d.Height);
            if (dst) for (uint32_t r = 0; r < d.Height; r++)
                memcpy(dst + (size_t)r * rb, (const uint8_t *)lr.pBits + (size_t)r * lr.Pitch, rb);
            IDirect3DSurface8_UnlockRect(sys);
        }
    }
    if (sys) IDirect3DSurface8_Release(sys);
    IDirect3DSurface8_Release(bb);
    if (dst) { *ow = d.Width; *oh = d.Height; }
    return dst;
}


static uint32_t crc_tab[256];
static uint32_t crc32_upd(uint32_t c, const uint8_t *p, size_t n)
{
    if (!crc_tab[1]) for (uint32_t i = 0; i < 256; i++) { uint32_t k = i; for (int j = 0; j < 8; j++) k = k & 1 ? 0xedb88320u ^ (k >> 1) : k >> 1; crc_tab[i] = k; }
    for (size_t i = 0; i < n; i++) c = crc_tab[(c ^ p[i]) & 0xff] ^ (c >> 8);
    return c;
}
static void be32(uint8_t *p, uint32_t v) { p[0] = v >> 24; p[1] = v >> 16; p[2] = v >> 8; p[3] = v; }
static void chunk(FILE *f, const char *type, const uint8_t *d, uint32_t n)
{
    uint8_t h[8]; be32(h, n); memcpy(h + 4, type, 4); fwrite(h, 1, 8, f);
    if (n) fwrite(d, 1, n, f);
    uint32_t c = crc32_upd(0xffffffffu, (const uint8_t *)type, 4); c = crc32_upd(c, d, n) ^ 0xffffffffu;
    uint8_t t[4]; be32(t, c); fwrite(t, 1, 4, f);
}
static int write_png(const char *path, const uint8_t *rgb, int w, int h)
{
    size_t raw_n = (size_t)h * (1 + 3 * w);
    uint8_t *raw = malloc(raw_n);
    for (int y = 0; y < h; y++) { raw[y * (1 + 3 * w)] = 0; memcpy(raw + y * (1 + 3 * w) + 1, rgb + (size_t)y * 3 * w, 3 * w); }
    size_t nblk = (raw_n + 65534) / 65535, z_n = 2 + raw_n + nblk * 5 + 4;
    uint8_t *z = malloc(z_n), *o = z;
    *o++ = 0x78; *o++ = 0x01;
    uint32_t a = 1, b = 0;
    for (size_t i = 0; i < raw_n; i++) { a = (a + raw[i]) % 65521; b = (b + a) % 65521; }
    for (size_t off = 0; off < raw_n; off += 65535) {
        uint32_t len = (uint32_t)(raw_n - off < 65535 ? raw_n - off : 65535);
        *o++ = off + len >= raw_n; *o++ = len & 0xff; *o++ = len >> 8; *o++ = ~len & 0xff; *o++ = (~len >> 8) & 0xff;
        memcpy(o, raw + off, len); o += len;
    }
    be32(o, (b << 16) | a); o += 4;
    FILE *f = fopen(path, "wb");
    if (!f) { free(raw); free(z); return -1; }
    static const uint8_t sig[8] = { 0x89, 'P', 'N', 'G', 13, 10, 26, 10 };
    fwrite(sig, 1, 8, f);
    uint8_t ih[13]; be32(ih, w); be32(ih + 4, h); ih[8] = 8; ih[9] = 2; ih[10] = ih[11] = ih[12] = 0;
    chunk(f, "IHDR", ih, 13); chunk(f, "IDAT", z, (uint32_t)(o - z)); chunk(f, "IEND", NULL, 0);
    fclose(f); free(raw); free(z);
    return 0;
}

static BOOL CALLBACK find_wnd(HWND h, LPARAM lp)
{ DWORD pid; GetWindowThreadProcessId(h, &pid); if (pid == GetCurrentProcessId() && IsWindowVisible(h)) { *(HWND *)lp = h; return FALSE; } return TRUE; }

/* The first PrintWindow(PW_RENDERFULLCONTENT) of a process returns a blank
 * surface (DWM builds the redirection surface on that request) — every run's
 * first --shot-at frame came out white.  rhost.c calls this at frame 1 when shots
 * are requested, so the real captures find the surface ready. */
void rh_shot_warm(void)
{
    HWND hw = NULL; EnumWindows(find_wnd, (LPARAM)&hw);
    if (!hw) return;
    HDC wdc = GetDC(hw), mdc = CreateCompatibleDC(wdc);
    HBITMAP bm = CreateCompatibleBitmap(wdc, 16, 16);
    HGDIOBJ old = SelectObject(mdc, bm);
    PrintWindow(hw, mdc, 0x1 | 0x2);
    GdiFlush();
    SelectObject(mdc, old); DeleteObject(bm); DeleteDC(mdc); ReleaseDC(hw, wdc);
}

static int shot_from_device(const char *path, const char *tag)
{
    IDirect3DDevice8 *dev = (IDirect3DDevice8 *)(uintptr_t)G32(DAT_D3D_DEVICE);
    if (!dev) return -1;
    uint32_t w = 0, h = 0;
    uint8_t *px = orv3_readback_bgra(dev, &w, &h);   /* B,G,R,X per pixel */
    if (!px) return -1;
    uint8_t *rgb = malloc((size_t)w * h * 3);
    for (uint32_t i = 0; i < w * h; i++) { rgb[3 * i] = px[4 * i + 2]; rgb[3 * i + 1] = px[4 * i + 1]; rgb[3 * i + 2] = px[4 * i]; }
    int r = write_png(path, rgb, (int)w, (int)h);
    free(rgb); free(px);
    if (r == 0) rh_log("shot %s %ux%u (backbuffer) -> %s\n", tag, w, h, path);
    return r;
}

/* Under wine, D3D8's DISCARD backbuffer is blank once presented (Windows drivers keep the
 * frame, which the read above relies on): capture inside Present instead. rh_shot_arm(tag)
 * at tick F-1's start shoots that tick's Present = the picture rh_shot(tag) reads at tick F
 * on Windows. */
typedef HRESULT (__stdcall *present_fn)(IDirect3DDevice8 *, const RECT *, const RECT *, HWND, const RGNDATA *);
static present_fn s_present;
static char s_armed[32];

/* --fb-hash (the render gate, OSS): every Present hashes the composed back buffer (visible width only, no pitch
 * padding: FNV-1a 64 over B,G,R per pixel, X/A dropped) and chains it: fb = fnv(fb ^ frame_hash). The sysmem copy
 * surface is created once and reused. Deterministic per platform (wine pixels != Windows pixels). */
static IDirect3DSurface8 *s_fb_sys; static uint32_t s_fb_w, s_fb_h;
static uint64_t s_fb = 0xcbf29ce484222325ull, s_fb_last; static uint32_t s_fb_frames, s_fb_fail;
static uint64_t fb_frame_hash(IDirect3DDevice8 *dev, int *ok)
{
    IDirect3DSurface8 *bb = NULL; uint64_t h = 0xcbf29ce484222325ull; *ok = 0;
    if (FAILED(IDirect3DDevice8_GetBackBuffer(dev, 0, D3DBACKBUFFER_TYPE_MONO, &bb)) || !bb) return 0;
    D3DSURFACE_DESC d = {0}; IDirect3DSurface8_GetDesc(bb, &d);
    if (d.Format != D3DFMT_X8R8G8B8 && d.Format != D3DFMT_A8R8G8B8) { IDirect3DSurface8_Release(bb); return 0; }
    if (s_fb_sys && (s_fb_w != d.Width || s_fb_h != d.Height)) { IDirect3DSurface8_Release(s_fb_sys); s_fb_sys = NULL; }
    if (!s_fb_sys && SUCCEEDED(IDirect3DDevice8_CreateImageSurface(dev, d.Width, d.Height, d.Format, &s_fb_sys))) { s_fb_w = d.Width; s_fb_h = d.Height; }
    if (s_fb_sys && SUCCEEDED(IDirect3DDevice8_CopyRects(dev, bb, NULL, 0, s_fb_sys, NULL))) {
        D3DLOCKED_RECT lr = {0};
        if (SUCCEEDED(IDirect3DSurface8_LockRect(s_fb_sys, &lr, NULL, D3DLOCK_READONLY))) {
            for (uint32_t y = 0; y < d.Height; y++) {
                const uint8_t *p = (const uint8_t *)lr.pBits + (size_t)y * lr.Pitch;
                for (uint32_t x = 0; x < d.Width; x++, p += 4) {
                    h = (h ^ p[0]) * 0x100000001b3ull; h = (h ^ p[1]) * 0x100000001b3ull; h = (h ^ p[2]) * 0x100000001b3ull;
                }
            }
            IDirect3DSurface8_UnlockRect(s_fb_sys);
            *ok = 1;
        }
    }
    IDirect3DSurface8_Release(bb);
    return h;
}
static void fb_on_present(IDirect3DDevice8 *d)
{
    int ok; uint64_t fh = fb_frame_hash(d, &ok);
    if (!ok) { s_fb_fail++; return; }
    s_fb_last = fh;
    for (int i = 0; i < 8; i++) s_fb = (s_fb ^ ((fh >> (8 * i)) & 0xff)) * 0x100000001b3ull;
    s_fb_frames++;
}
void rh_fb_status(char *out, size_t n)
{
    if (s_fb_fail) snprintf(out, n, "fb=%016llx fb_frames=%u fb_fail=%u", (unsigned long long)s_fb, s_fb_frames, s_fb_fail);
    else snprintf(out, n, "fb=%016llx fb_frames=%u", (unsigned long long)s_fb, s_fb_frames);
}
uint64_t rh_fb_chain(void) { return s_fb; }
uint64_t rh_fb_last(void) { return s_fb_last; }

static HRESULT __stdcall hk_present(IDirect3DDevice8 *d, const RECT *a, const RECT *b, HWND w, const RGNDATA *r)
{
#ifdef RH_PRODUCT
    rh_product_present();
#endif
    if (O.fb_hash) fb_on_present(d);
    if (s_armed[0]) {
        char path[RH_PATH + 64]; snprintf(path, sizeof path, "%s\\shot_%s.png", O.rundir, s_armed);
        if (shot_from_device(path, s_armed) != 0) rh_log("shot %s: Present readback failed\n", s_armed);
        s_armed[0] = 0;
    }
    return s_present(d, a, b, w, r);
}

int rh_shot_on_present(void)
{
    static int wine = -1;
    if (wine < 0) wine = GetProcAddress(GetModuleHandleA("ntdll.dll"), "wine_get_version") != NULL;
    return wine;
}

/* patch IDirect3DDevice8::Present (vtable slot 15) once the device exists; 1 = hooked */
int rh_present_hook(void)
{
    IDirect3DDevice8 *dev = (IDirect3DDevice8 *)(uintptr_t)G32(DAT_D3D_DEVICE);
    if (!dev) return 0;
    void **vt = *(void ***)dev;
    if (vt[15] != (void *)hk_present) {     /* IDirect3DDevice8::Present */
        DWORD old;
        VirtualProtect(&vt[15], sizeof vt[15], PAGE_READWRITE, &old);
        s_present = (present_fn)vt[15];
        vt[15] = (void *)hk_present;
        VirtualProtect(&vt[15], sizeof vt[15], old, &old);
    }
    return 1;
}

void rh_shot_arm(const char *tag)
{
    if (!rh_present_hook()) return;
    snprintf(s_armed, sizeof s_armed, "%s", tag);
}

void rh_shot(const char *tag)
{
    char path[RH_PATH + 64]; snprintf(path, sizeof path, "%s\\shot_%s.png", O.rundir, tag);
    if (shot_from_device(path, tag) == 0) return;
    HWND hw = NULL; EnumWindows(find_wnd, (LPARAM)&hw);
    if (!hw) { rh_log("shot %s: no window\n", tag); return; }
    RECT rc; GetClientRect(hw, &rc);
    int w = rc.right, h = rc.bottom;
    if (w <= 0 || h <= 0) return;
    HDC wdc = GetDC(hw), mdc = CreateCompatibleDC(wdc);
    BITMAPINFO bi = { { sizeof(BITMAPINFOHEADER), w, -h, 1, 32, BI_RGB } };
    void *bits; HBITMAP bm = CreateDIBSection(mdc, &bi, DIB_RGB_COLORS, &bits, NULL, 0);
    HGDIOBJ old = SelectObject(mdc, bm);
    if (!PrintWindow(hw, mdc, 0x1 /*PW_CLIENTONLY*/ | 0x2 /*PW_RENDERFULLCONTENT*/)) BitBlt(mdc, 0, 0, w, h, wdc, 0, 0, SRCCOPY);
    GdiFlush();
    uint8_t *rgb = malloc((size_t)w * h * 3);
    for (int i = 0; i < w * h; i++) { const uint8_t *p = (const uint8_t *)bits + 4 * i; rgb[3 * i] = p[2]; rgb[3 * i + 1] = p[1]; rgb[3 * i + 2] = p[0]; }
    write_png(path, rgb, w, h);
    free(rgb); SelectObject(mdc, old); DeleteObject(bm); DeleteDC(mdc); ReleaseDC(hw, wdc);
    rh_log("shot %s %dx%d (PrintWindow) -> %s\n", tag, w, h, path);
}
