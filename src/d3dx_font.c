/* d3dx_font.c — src/d3dx_font.h.
 * The DC holds a top-down 32-bit DIB, white text on opaque black; a pixel's lowest byte (its blue) becomes the alpha of a white texel. A
 * sprite puts the tiles on the screen in the caller's colour. Results of GDI are looked at only where an object is made. */
#include <string.h>
#include "d3dx_font.h"
#include "gate.h"

#define P(x) ((uint32_t)(uintptr_t)(x))
#define W(a) (*(uint32_t *)(uintptr_t)(a))
#define AT(a) ((void *)(uintptr_t)(a))
#define ARGS(...) sizeof((uint32_t[]){ __VA_ARGS__ }) / 4, (uint32_t[]){ __VA_ARGS__ }
#define COM(site, o, slot, ...) gcn(site, W(W(o) + (slot)), ARGS(o, ##__VA_ARGS__))      /* a method of a COM object */
#define SYS(site, slot, ...) gcn(site, W(slot), ARGS(__VA_ARGS__))                       /* through retail's import table */
#define DEVICE(site, method, ...) COM(site, self->device, method, ##__VA_ARGS__)         /* the cache's device, read anew each time */
#define THIS0(site, callee, o) gct0(site, callee, P(o))
#define THIS1(site, callee, o, a0) gct1(site, callee, P(o), a0)
#define FAILED(r) ((int32_t)(r) < 0)

#define CACHES 0x9e9fe60u                            /* the first device's cache, the next in each (+0xac) */
#define IID_UNKNOWN 0x4d82d0u                        /* what QueryInterface takes: this one … */
#define IID_FONT 0x4dbec8u                           /* … and this */

/* import slots */
enum {
    CREATE_COMPATIBLE_DC = 0x4d1020u, SET_BK_MODE = 0x4d1028u, GET_OBJECT = 0x4d1030u, CREATE_FONT_INDIRECT = 0x4d1034u, SELECT_OBJECT = 0x4d1038u,
    DELETE_OBJECT = 0x4d103cu, SET_TEXT_COLOR = 0x4d1040u, DELETE_DC = 0x4d1048u, CREATE_DIB_SECTION = 0x4d104cu, SET_BK_COLOR = 0x4d1050u,
    WIDE_TO_MULTI = 0x4d1180u, GET_VERSION = 0x4d1188u, DRAW_TEXT_W = 0x4d11a4u, DRAW_TEXT_A = 0x4d11a8u
};
enum {                                               /* GDI's, USER's and Direct3D 8's numbers */
    BK_OPAQUE = 2, DT_CENTER_ = 1, DT_RIGHT_ = 2, DT_VCENTER_ = 4, DT_BOTTOM_ = 8, DT_NOCLIP_ = 0x100, DT_CALCRECT_ = 0x400, PLATFORM_NT = 2,
    CAPS2_DYNAMIC = 0x20000000, USAGE_DYNAMIC = 0x200, POOL_DEFAULT = 0, POOL_MANAGED = 1, FMT_A8R8G8B8 = 21, LOCK_NOSYSLOCK = 0x800,
    LOCK_DISCARD = 0x2000, RS_ZENABLE_ = 7, FILTER_POINT_ = 2
};
typedef struct bmi_header {                          /* BITMAPINFOHEADER */
    uint32_t size;
    int32_t width, height;
    uint16_t planes, bits;
    uint32_t compression, image_size, x_per_metre, y_per_metre, colours, important;
} bmi_header;
_Static_assert(sizeof(bmi_header) == 40, "BITMAPINFOHEADER");
#define BMI(self) ((bmi_header *)(self)->bitmap_info)
enum { LOGFONT_DWORDS = 15 };                        /* LOGFONTA: 60 bytes */

/* rep movsd */
static void copy_up(uint32_t *to, const uint32_t *from, int n)
{
    for (int i = 0; i != n; i++) ((volatile uint32_t *)to)[i] = from[i];
}

/* ---- the font's life ---- */
/* FUN_004932cf: D3DXCreateFont. The LOGFONT is GetObjectA's, on retail's stack: it fills the face name up to its NUL only, the rest is what lay
 * there, and goes into the object as it is */
uint32_t dx_font_create(uint32_t device, uint32_t hfont, uint32_t *out)
{
    const uint32_t logfont = P(g_gate.buf(0x4932cfu));
    if (SYS(0x4932de, GET_OBJECT, hfont, 4 * LOGFONT_DWORDS, logfont) == 0) return DX_E_INVALIDCALL;
    return gc3(0x4932f9, 0x4931f4u, device, logfont, P(out));
}
/* FUN_004931f4: D3DXCreateFontIndirect */
uint32_t dx_font_create_indirect(uint32_t device, uint32_t logfont, uint32_t *out)
{
    if (device == 0 || logfont == 0 || out == 0) return DX_E_INVALIDCALL;
    uint32_t font = gc1(0x49320f, 0x4c2132u, sizeof(dx_font));       /* operator new */
    if (font != 0) font = gct0(0x49321b, 0x496294u, font);            /* dx_font_ctor */
    if (font == 0) return DX_E_OUTOFMEMORY;
    const uint32_t a[2] = { device, logfont };
    const uint32_t r = g_gate.call(0x493239, 0x496108u, font, 2, a);  /* dx_font_init */
    if (FAILED(r)) {
        gct1(0x493248, 0x493158u, font, 1);                          /* dx_font_delete */
        return r;
    }
    *out = font;
    return 0;
}
/* FUN_00496294: the LOGFONT stays unwritten till init */
dx_font *dx_font_ctor(dx_font *self)
{
    self->vtable = VT_FONT;
    self->refs = 1;
    self->font = 0;
    self->cache = 0;
    self->device = 0;
    return self;
}
/* FUN_00496108: the device's cache, a GDI font, a reference on the device. A failure leaves what was got: the destructor gives it back */
uint32_t dx_font_init(dx_font *self, uint32_t device, uint32_t logfont)
{
    if (device == 0 || logfont == 0) return DX_E_INVALIDCALL;
    const uint32_t r = gc2(0x496120, 0x4a5dbfu, device, P(&self->cache));     /* dx_glyph_cache_get */
    if (FAILED(r)) return r;
    const uint32_t font = SYS(0x49612f, CREATE_FONT_INDIRECT, logfont);
    self->font = font;
    if (font == 0) return DX_E_OUTOFMEMORY;
    self->device = device;
    COM(0x496149, device, COM_ADDREF);
    copy_up((uint32_t *)self->logfont, AT(logfont), LOGFONT_DWORDS);
    return 0;
}
/* FUN_004960ce: whichever font goes, the DC gets its first font back (the next draw selects its own again). Nothing is cleared */
void dx_font_dtor(dx_font *self)
{
    const uint32_t cache = self->cache;
    self->vtable = VT_FONT;
    if (cache != 0) {
        gct0(0x4960de, 0x4a573cu, cache);                            /* dx_glyph_cache_put_back */
        gct0(0x4960e6, 0x4a575fu, self->cache);                      /* dx_glyph_cache_release */
    }
    if (self->font != 0) SYS(0x4960f3, DELETE_OBJECT, self->font);
    if (self->device != 0) COM(0x496103, self->device, COM_RELEASE);
}
/* FUN_00493158 */
dx_font *dx_font_delete(dx_font *self, uint32_t flags)
{
    THIS0(0x49315b, 0x4960ceu, self);                                /* dx_font_dtor */
    if ((flags & 1) != 0) gc1(0x493168, 0x4c20ecu, P(self));         /* operator delete */
    return self;
}

/* ---- the methods ---- */
static int same_iid(const uint32_t *a, const uint32_t *b) { return a[0] == b[0] && a[1] == b[1] && a[2] == b[2] && a[3] == b[3]; }
/* FUN_00496238 */
uint32_t dx_font_query(dx_font *self, const uint32_t *iid, uint32_t *out)
{
    if (!same_iid(iid, AT(IID_UNKNOWN)) && !same_iid(iid, AT(IID_FONT))) return DX_E_NOINTERFACE;
    *out = P(self);
    COM(0x49626a, P(self), COM_ADDREF);
    return 0;
}
/* FUN_0049627c */
uint32_t dx_font_release(dx_font *self)
{
    if (--self->refs != 0) return self->refs;
    THIS1(0x49628a, 0x493158u, self, 1);                             /* dx_font_delete */
    return 0;
}
/* FUN_00496166 */
uint32_t dx_font_device(dx_font *self, uint32_t *out)
{
    if (out == 0) return DX_E_INVALIDCALL;
    *out = self->device;
    COM(0x496184, self->device, COM_ADDREF);
    return 0;
}
/* FUN_0049618c */
uint32_t dx_font_logfont(dx_font *self, uint32_t *out)
{
    if (out == 0) return DX_E_INVALIDCALL;
    copy_up(out, (const uint32_t *)self->logfont, LOGFONT_DWORDS);
    return 0;
}
/* FUN_004961b0: between Begin and End the DrawTexts share one Begin of the cache's */
uint32_t dx_font_begin(dx_font *self) { return THIS0(0x4961b7, 0x4a554au, self->cache); }
/* FUN_004961bf */
uint32_t dx_font_end(dx_font *self) { return THIS0(0x4961c6, 0x4a55d7u, self->cache); }
/* FUN_004961ce */
uint32_t dx_font_draw_text_a(dx_font *self, uint32_t text, uint32_t count, uint32_t rect, uint32_t format, uint32_t colour)
{
    const uint32_t a[7] = { self->font, text, count, rect, format, colour, 0 };
    return g_gate.call(0x4961eb, 0x4a58acu, self->cache, 7, a);      /* dx_glyph_cache_draw_text */
}
/* FUN_004961f4 */
uint32_t dx_font_draw_text_w(dx_font *self, uint32_t text, uint32_t count, uint32_t rect, uint32_t format, uint32_t colour)
{
    const uint32_t a[7] = { self->font, text, count, rect, format, colour, 1 };
    return g_gate.call(0x496211, 0x4a58acu, self->cache, 7, a);
}
/* FUN_0049621a */
uint32_t dx_font_lost(dx_font *self) { return THIS0(0x496221, 0x4a5607u, self->cache); }
/* FUN_00496229: the sprite's OnResetDevice does nothing and is not called */
uint32_t dx_font_reset(dx_font *self) { return THIS0(0x496230, 0x4a5682u, self->cache); }

/* ---- the glyph cache ---- */
/* FUN_004a5dbf */
uint32_t dx_glyph_cache_get(uint32_t device, uint32_t *out)
{
    for (uint32_t c = W(CACHES); c != 0; c = ((dx_glyph_cache *)AT(c))->next) {
        dx_glyph_cache *cache = AT(c);
        if (cache->device == device) {
            cache->refs++;
            *out = c;
            return 0;
        }
    }
    uint32_t c = gc1(0x4a5de0, 0x4c2132u, sizeof(dx_glyph_cache));
    if (c != 0) c = gct0(0x4a5dec, 0x4a53eau, c);                    /* dx_glyph_cache_ctor */
    if (c == 0) return DX_E_OUTOFMEMORY;
    const uint32_t r = gct1(0x4a5e11, 0x4a576bu, c, device);          /* dx_glyph_cache_init */
    if (FAILED(r)) {
        gct1(0x4a5e20, 0x4a552eu, c, 1);                             /* dx_glyph_cache_delete */
        return r;
    }
    *out = c;
    return 0;
}
/* FUN_004a53ea: dynamic, format, width, height, the header, bits and bits_format stay unwritten till init */
dx_glyph_cache *dx_glyph_cache_ctor(dx_glyph_cache *self)
{
    self->refs = 1;
    self->device = 0;
    self->sprite = 0;
    self->current = 0;
    for (int i = 0; i != 8; i++) {
        self->textures[i] = 0;
        self->surfaces[i] = 0;
    }
    self->begun = 0;
    self->state_before = 0;
    self->state_own = 0;
    self->bitmap = 0;
    self->bitmap_before = 0;
    self->font_before = 0;
    self->dc = 0;
    self->next = 0;
    return self;
}
/* FUN_004a576b: into the list first, so that a failure is undone by the destructor. The card is asked whether it has dynamic textures (and how the
 * device was made, which is not looked at); the textures, a sprite, a DC with a 256 x 256 DIB. The DIB's height is negative (top-down) only while
 * CreateDIBSection reads it — and stays so when that fails */
uint32_t dx_glyph_cache_init(dx_glyph_cache *self, uint32_t device)
{
    uint32_t caps[53], how[4];                       /* D3DCAPS8, D3DDEVICE_CREATION_PARAMETERS: read whether the calls filled them or not */
    self->next = W(CACHES);
    W(CACHES) = P(self);
    self->device = device;
    COM(0x4a5791, device, COM_ADDREF);
    DEVICE(0x4a57a1, DEV8_CAPS, P(caps));
    DEVICE(0x4a57ae, DEV8_CREATION_PARAMETERS, P(how));
    self->dynamic = caps[3] & CAPS2_DYNAMIC;         /* Caps2 */
    self->width = 64;
    self->height = 16;
    self->format = FMT_A8R8G8B8;
    uint32_t r = THIS0(0x4a57d6, 0x4a5682u, self);                   /* dx_glyph_cache_textures */
    if (FAILED(r)) return r;
    r = gc2(0x4a57ea, 0x493263u, self->device, P(&self->sprite));     /* D3DXCreateSprite */
    if (FAILED(r)) return r;

    bmi_header *bmi = BMI(self);
    memset(bmi, 0, sizeof *bmi);
    bmi->size = sizeof *bmi;
    bmi->width = 256;
    bmi->height = 256;
    bmi->planes = 1;
    bmi->compression = 0;
    bmi->bits = 32;
    self->bits_format = FMT_A8R8G8B8;
    const uint32_t dc = SYS(0x4a5835, CREATE_COMPATIBLE_DC, 0);
    self->dc = dc;
    if (dc == 0) return DX_E_OUTOFMEMORY;
    bmi->height = (int32_t)(0u - (uint32_t)bmi->height);
    const uint32_t bitmap = SYS(0x4a5858, CREATE_DIB_SECTION, dc, P(bmi), 0, P(&self->bits), 0, 0);
    self->bitmap = bitmap;
    if (bitmap == 0) return DX_E_OUTOFMEMORY;
    bmi->height = (int32_t)(0u - (uint32_t)bmi->height);
    SYS(0x4a5870, SET_BK_MODE, self->dc, BK_OPAQUE);
    SYS(0x4a587a, SET_BK_COLOR, self->dc, 0);
    SYS(0x4a5888, SET_TEXT_COLOR, self->dc, 0xffffff);
    self->bitmap_before = SYS(0x4a5897, SELECT_OBJECT, self->dc, self->bitmap);
    return 0;
}
/* FUN_004a5682: one dynamic texture, or eight managed ones taken in turn; 64 x 16 A8R8G8B8 or what the card gives for that. None if the first is
 * there already */
uint32_t dx_glyph_cache_textures(dx_glyph_cache *self)
{
    if (self->textures[0] != 0) return 0;
    uint32_t usage, pool, count;
    if (self->dynamic != 0) usage = USAGE_DYNAMIC, pool = POOL_DEFAULT, count = 1;
    else usage = 0, pool = POOL_MANAGED, count = 8;
    uint32_t r = gcn(0x4a56da, 0x49398au, ARGS(self->device, P(&self->width), P(&self->height), 0, usage, P(&self->format), pool));
    if (FAILED(r)) return r;                         /* D3DXCheckTextureRequirements */
    for (uint32_t i = 0; i < count; i++) {
        r = gcn(0x4a5708, 0x4939b2u, ARGS(self->device, self->width, self->height, 1, usage, self->format, pool, P(&self->textures[i])));
        if (FAILED(r)) return r;                     /* D3DXCreateTexture */
        r = COM(0x4a571f, self->textures[i], TEX8_SURFACE_LEVEL, 0, P(&self->surfaces[i]));
        if (FAILED(r)) return r;
    }
    return 0;
}
/* FUN_004a5435: the state blocks, the textures, the sprite, the device, the DC and its DIB; then out of the list */
void dx_glyph_cache_dtor(dx_glyph_cache *self)
{
    if (self->state_before != 0) DEVICE(0x4a5449, DEV8_DELETE_STATE_BLOCK, self->state_before);
    if (self->state_own != 0) DEVICE(0x4a545d, DEV8_DELETE_STATE_BLOCK, self->state_own);
    for (int i = 0; i != 8; i++) {
        if (self->surfaces[i] != 0) {
            COM(0x4a5475, self->surfaces[i], COM_RELEASE);
            self->surfaces[i] = 0;
        }
        if (self->textures[i] != 0) {
            COM(0x4a5484, self->textures[i], COM_RELEASE);
            self->textures[i] = 0;
        }
    }
    if (self->sprite != 0) {
        COM(0x4a5499, self->sprite, COM_RELEASE);
        self->sprite = 0;
    }
    if (self->device != 0) {
        DEVICE(0x4a54a9, COM_RELEASE);
        self->device = 0;
    }
    if (self->dc != 0 && self->font_before != 0) SYS(0x4a54c8, SELECT_OBJECT, self->dc, self->font_before);
    if (self->dc != 0 && self->bitmap_before != 0) SYS(0x4a54dd, SELECT_OBJECT, self->dc, self->bitmap_before);
    if (self->bitmap != 0) SYS(0x4a54ec, DELETE_OBJECT, self->bitmap);
    if (self->dc != 0) SYS(0x4a54fa, DELETE_DC, self->dc);

    uint32_t *link = (uint32_t *)(uintptr_t)CACHES;
    if (*link == 0) return;
    while (*link != P(self)) {
        link = &((dx_glyph_cache *)AT(*link))->next;
        if (*link == 0) break;
    }
    if (*link != 0) *link = ((dx_glyph_cache *)AT(*link))->next;
}
/* FUN_004a552e */
dx_glyph_cache *dx_glyph_cache_delete(dx_glyph_cache *self, uint32_t flags)
{
    THIS0(0x4a5531, 0x4a5435u, self);                                /* dx_glyph_cache_dtor */
    if ((flags & 1) != 0) gc1(0x4a553e, 0x4c20ecu, P(self));
    return self;
}
/* FUN_004a575f */
void dx_glyph_cache_release(dx_glyph_cache *self)
{
    if (--self->refs == 0) THIS1(0x4a5765, 0x4a552eu, self, 1);      /* dx_glyph_cache_delete */
}
/* FUN_004a573c */
uint32_t dx_glyph_cache_put_back(dx_glyph_cache *self)
{
    const uint32_t dc = self->dc;
    if (dc != 0 && self->font_before != 0) {
        SYS(0x4a5752, SELECT_OBJECT, dc, self->font_before);
        self->font_before = 0;
    }
    return 0;
}
/* FUN_004a554a: two state blocks that only switch the Z buffer off (the first to put back what was there, the second to apply), recorded unless
 * both are there; then the sprite's Begin, which does the rest. No result is looked at */
uint32_t dx_glyph_cache_begin(dx_glyph_cache *self)
{
    if (self->begun != 0) return DX_E_INVALIDCALL;
    if (self->state_before == 0 || self->state_own == 0)
        for (uint32_t pass = 0; pass < 2; pass++) {
            DEVICE(0x4a5572, DEV8_BEGIN_STATE_BLOCK);
            DEVICE(0x4a5582, DEV8_SET_RENDER_STATE, RS_ZENABLE_, 0);
            DEVICE(0x4a5598, DEV8_END_STATE_BLOCK, P(pass != 0 ? &self->state_own : &self->state_before));
        }
    COM(0x4a55ab, self->sprite, XSPRITE_BEGIN);
    DEVICE(0x4a55b6, DEV8_CAPTURE_STATE_BLOCK, self->state_before);
    DEVICE(0x4a55c5, DEV8_APPLY_STATE_BLOCK, self->state_own);
    self->begun = 1;
    return 0;
}
/* FUN_004a55d7 */
uint32_t dx_glyph_cache_end(dx_glyph_cache *self)
{
    if (self->begun == 0) return DX_E_INVALIDCALL;
    DEVICE(0x4a55f0, DEV8_APPLY_STATE_BLOCK, self->state_before);
    COM(0x4a55fc, self->sprite, XSPRITE_END);
    self->begun = 0;
    return 0;
}
/* FUN_004a5607: the state blocks, the sprite's own, and a dynamic texture (managed ones stay); `begun` stays */
uint32_t dx_glyph_cache_lost(dx_glyph_cache *self)
{
    if (self->device != 0) {
        if (self->state_before != 0) {
            DEVICE(0x4a561f, DEV8_DELETE_STATE_BLOCK, self->state_before);
            self->state_before = 0;
        }
        if (self->state_own != 0) {
            DEVICE(0x4a5636, DEV8_DELETE_STATE_BLOCK, self->state_own);
            self->state_own = 0;
        }
    }
    if (self->sprite != 0) COM(0x4a5649, self->sprite, XSPRITE_LOST_DEVICE);
    if (self->dynamic != 0)
        for (int i = 0; i != 8; i++) {
            if (self->surfaces[i] != 0) {
                COM(0x4a5662, self->surfaces[i], COM_RELEASE);
                self->surfaces[i] = 0;
            }
            if (self->textures[i] != 0) {
                COM(0x4a5671, self->textures[i], COM_RELEASE);
                self->textures[i] = 0;
            }
        }
    return 0;
}

/* GDI's DrawTextA / W on the cache's DC, at one of two sites each */
static uint32_t gdi_text(const dx_glyph_cache *self, uint32_t wide, uint32_t site_w, uint32_t site_a, uint32_t text, uint32_t count,
                         uint32_t *rc, uint32_t format)
{
    if (wide != 0) return SYS(site_w, DRAW_TEXT_W, self->dc, text, count, P(rc), format);
    return SYS(site_a, DRAW_TEXT_A, self->dc, text, count, P(rc), format);
}
/* a tile's place: an unsigned number to the FPU, so left of or above the screen is 4 billion to the right of or below it */
static float screen(uint32_t v) { return (float)v; }

/* FUN_004a58ac: DrawTextA / W.
 *  1. A wide text on a system that is not NT becomes a narrow one in room on the stack.
 *  2. GDI measures it (DT_CALCRECT). Without DT_CALCRECT of the caller's, the size is cut to the rectangle's unless DT_NOCLIP.
 *  3. The place in the rectangle: DT_RIGHT before DT_CENTER, DT_BOTTOM before DT_VCENTER, with or without DT_SINGLELINE. DT_CALCRECT ends here:
 *     the rectangle is written, nothing else.
 *  4. A DIB too small grows by halves of itself, and stays grown. Its part is blacked, GDI draws the text into it at 0, 0.
 *  5. Tile by tile (the textures' size): copy, white with the pixel's blue as alpha; a sprite draws it. A failed device call ends the loop;
 *     what GDI's DrawText gave is the answer all the same. */
uint32_t dx_glyph_cache_draw_text(dx_glyph_cache *self, uint32_t font, uint32_t text, uint32_t count, uint32_t *rect, uint32_t format,
                                  uint32_t colour, uint32_t wide)
{
    if (text == 0 || rect == 0) return 0;
    uint32_t width = rect[2] - rect[0], height = rect[3] - rect[1];

    if (wide != 0) {
        uint32_t version[0x94 / 4];                  /* OSVERSIONINFOA: read whether the call filled it or not */
        version[0] = sizeof version;
        SYS(0x4a58f9, GET_VERSION, P(version));
        if (version[4] != PLATFORM_NT) {             /* dwPlatformId */
            const uint32_t n = SYS(0x4a591c, WIDE_TO_MULTI, 0, 0, text, count, 0, 0, 0, 0);
            char *narrow = __builtin_alloca(n);      /* retail rounds to 4 for its stack's sake; the compiler sees to ours */
            SYS(0x4a5941, WIDE_TO_MULTI, 0, 0, text, count, P(narrow), n, 0, 0);
            text = P(narrow);
            count = n;
            wide = 0;
        }
    }

    uint32_t rc[4] = { 0, 0, width, height };
    const uint32_t before = SYS(0x4a596d, SELECT_OBJECT, self->dc, font);
    if (self->font_before == 0) self->font_before = before;
    uint32_t result = gdi_text(self, wide, 0x4a599e, 0x4a59a6, text, count, rc, format | DT_CALCRECT_);

    uint32_t w = rc[2] - rc[0], h = rc[3] - rc[1];
    rc[0] = 0, rc[1] = 0, rc[2] = w, rc[3] = h;
    if ((format & DT_CALCRECT_) == 0) {
        if ((format & DT_NOCLIP_) != 0 || w < width) width = w;
        else rc[2] = w = width;
        if ((format & DT_NOCLIP_) != 0 || h < height) height = h;
        else rc[3] = h = height;
    }

    uint32_t at[4];                                  /* where on the screen: left, top, right, bottom */
    if ((format & DT_RIGHT_) != 0) {
        at[2] = rect[2];
        at[0] = at[2] - w;
    } else {
        uint32_t x = rect[0];
        if ((format & DT_CENTER_) != 0) x = (uint32_t)((int32_t)(x - w + rect[2]) >> 1);
        at[0] = x;
        at[2] = x + w;
    }
    if ((format & DT_BOTTOM_) != 0) {
        at[3] = rect[3];
        at[1] = at[3] - h;
    } else {
        uint32_t y = rect[1];
        if ((format & DT_VCENTER_) != 0) y = (uint32_t)((int32_t)(y - h + rect[3]) >> 1);
        at[1] = y;
        at[3] = y + h;
    }
    if ((format & DT_CALCRECT_) != 0) {
        copy_up(rect, at, 4);
        return result;
    }

    if (width > (uint32_t)BMI(self)->width || height > (uint32_t)BMI(self)->height) {
        bmi_header bmi = *BMI(self);
        while ((uint32_t)bmi.width < width) bmi.width += bmi.width >> 1;
        while ((uint32_t)bmi.height < height) bmi.height += bmi.height >> 1;
        bmi.height = (int32_t)(0u - (uint32_t)bmi.height);
        /* the bits' address comes where the measure's answer was */
        const uint32_t bitmap = SYS(0x4a5ac3, CREATE_DIB_SECTION, self->dc, P(&bmi), 0, P(&result), 0, 0);
        if (bitmap == 0) return 0;
        bmi.height = (int32_t)(0u - (uint32_t)bmi.height);
        SYS(0x4a5add, SELECT_OBJECT, self->dc, bitmap);
        SYS(0x4a5aeb, DELETE_OBJECT, self->bitmap);
        self->bits = result;
        BMI(self)->width = bmi.width;
        self->bitmap = bitmap;
        BMI(self)->height = bmi.height;
    }

    const uint32_t bpp = BMI(self)->bits >> 3;
    const uint32_t pitch = (bpp * (uint32_t)BMI(self)->width + 3) & ~3u;
    const uint32_t row = bpp * width;
    const uint32_t end = self->bits + pitch * height;
    for (uint32_t p = self->bits; p < end; p += pitch) memset(AT(p), 0, row);
    result = gdi_text(self, wide, 0x4a5b6d, 0x4a5b75, text, count, rc, format);

    if (self->format != FMT_A8R8G8B8) {              /* D3DX will convert: white and alpha in the DIB itself */
        uint32_t q = self->bits;
        if (q < end)
            do {
                for (const uint32_t stop = q + row; q < stop; q += 4) W(q) = W(q) << 24 | 0xffffffu;
                q += pitch - row;
            } while (q < end);
    }

    const uint32_t begun = self->begun;
    if (begun == 0) THIS0(0x4a5bc2, 0x4a554au, self);                /* dx_glyph_cache_begin */
    for (uint32_t y = 0; y < height; y += self->height) {
        uint32_t bottom = self->height + y;
        if (bottom > height) bottom = height;
        if (width == 0) continue;
        const uint32_t th = bottom - y;
        uint32_t x = 0;
        do {
            uint32_t right = self->width + x;
            if (right > width) right = width;
            const uint32_t tw = right - x;
            const uint32_t from[4] = { x, y, right, bottom };       /* of the DIB */
            uint32_t tile[4] = { 0, 0, tw, th };                    /* of the texture */
            if (self->format != FMT_A8R8G8B8) {
                const uint32_t r = gcn(0x4a5c5e, 0x4934aeu,          /* D3DXLoadSurfaceFromMemory */
                                       ARGS(self->surfaces[self->current], 0, P(tile), self->bits, self->bits_format,
                                            (uint32_t)(BMI(self)->bits >> 3) * (uint32_t)BMI(self)->width, 0, P(from), FILTER_POINT_, 0));
                if (FAILED(r)) goto done;
            } else {
                const uint32_t surface = self->surfaces[self->current];
                uint32_t locked[2];                                  /* D3DLOCKED_RECT: pitch, bits */
                const uint32_t dynamic = self->dynamic;
                const uint32_t r = COM(0x4a5c95, surface, SURF8_LOCK, P(locked), dynamic != 0 ? 0 : P(tile),
                                       dynamic != 0 ? LOCK_DISCARD | LOCK_NOSYSLOCK : LOCK_NOSYSLOCK);
                if (FAILED(r)) goto done;
                uint32_t src = self->bits + 4 * ((uint32_t)BMI(self)->width * y + x);
                uint32_t q = locked[1];
                const uint32_t stop = locked[0] * th + q;
                if (q < stop)
                    do {
                        for (const uint32_t line = q + 4 * tw; q < line; q += 4, src += 4) W(q) = W(src) << 24 | 0xffffffu;
                        src += 4 * ((uint32_t)BMI(self)->width - tw);
                        q += locked[0] - 4 * tw;
                    } while (q < stop);
                COM(0x4a5d18, self->surfaces[self->current], SURF8_UNLOCK);
            }
            const float where[2] = { screen(at[0] + x), screen(at[1] + y) };
            const uint32_t r = COM(0x4a5d6d, self->sprite, XSPRITE_DRAW, self->textures[self->current], P(tile), 0, 0, 0 /* 0.0f: no turn */,
                                   P(where), colour);
            if (FAILED(r)) goto done;
            if (self->dynamic == 0) self->current = (self->current + 1) & 7;
            x += self->width;
        } while (x < width);
    }
done:
    if (begun == 0) THIS0(0x4a5da7, 0x4a55d7u, self);                /* dx_glyph_cache_end */
    return result;
}
