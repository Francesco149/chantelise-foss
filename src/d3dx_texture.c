/* d3dx_texture.c — src/d3dx_texture.h. */
#include "d3dx_texture.h"
#include "d3dx_asmout.h"   /* dx_stack_ctor: the lock's constructor is the assembler's stack's */
#include "d3dx_blt.h"      /* dx_blt_ctor */
#include "d3dx_image.h"    /* dx_image_ctor */
#include "gate.h"
#include <string.h>

#define P(x) ((uint32_t)(uintptr_t)(x))
#define AT(a) ((void *)(uintptr_t)(a))
#define W(a) (*(uint32_t *)(uintptr_t)(a))
#define IMG(a) ((dx_image *)(uintptr_t)(a))
#define ARGS(...) sizeof((uint32_t[]){ __VA_ARGS__ }) / 4, (uint32_t[]){ __VA_ARGS__ }
#define COM(site, o, slot, ...) gcn(site, W(W(o) + (slot)), ARGS(o, ##__VA_ARGS__))      /* a method of a COM object */
#define RELEASE(site, o) COM(site, o, COM_RELEASE)
#define THIS(site, callee, self, ...) g_gate.call(site, callee, P(self), ARGS(__VA_ARGS__))   /* thiscall */
#define FAILED(r) ((int32_t)(r) < 0)

/* Direct3D 8's numbers */
enum { TYPE_TEXTURE = 3, TYPE_VOLUME = 4, TYPE_CUBE = 5 };                     /* D3DRESOURCETYPE */
enum { POOL_DEFAULT = 0, POOL_SYSTEMMEM = 2, POOL_SCRATCH = 3 };
enum { USAGE_DYNAMIC = 0x200, USAGE_ASKABLE = 0x20b };                         /* … the bits the requirements take */
enum { FMT_R8G8B8 = 20, FMT_A8R8G8B8 = 21, FMT_X8R8G8B8 = 22, FMT_A8P8 = 40, FMT_P8 = 41, FMT_L8 = 50, FMT_A8L8 = 51 };
#define FOURCC(a, b, c, d) ((uint32_t)(a) | (uint32_t)(b) << 8 | (uint32_t)(c) << 16 | (uint32_t)(d) << 24)
enum { LOCK_READONLY = 0x10, LOCK_NOSYSLOCK = 0x800, LOCK_DISCARD = 0x2000 };
enum { KIND_COLOUR = 0, KIND_PALETTE = 1, KIND_LUMINANCE = 2 };                /* dx_format.kind */
enum { CHANNEL_ALPHA = 1 };                                                    /* dx_format.channels */
/* D3DCAPS8 in dwords */
enum { CAPS_TEXTURE = 15, CAPS_MAX_WIDTH = 22, CAPS_MAX_HEIGHT = 23, CAPS_MAX_EXTENT = 24, CAPS_MAX_ASPECT = 26, CAPS_DWORDS = 53 };
enum {                                                                         /* D3DPTEXTURECAPS_* */
    TC_POW2 = 2, TC_SQUAREONLY = 0x20, TC_NONPOW2CONDITIONAL = 0x100, TC_MIPMAP = 0x4000, TC_MIPVOLUMEMAP = 0x8000, TC_MIPCUBEMAP = 0x10000,
    TC_CUBEMAP_POW2 = 0x20000, TC_VOLUMEMAP_POW2 = 0x40000
};
#define IID_CONTAINER_UNLOCKABLE 0x4d5db4u           /* IDirect3DBaseTexture8: a level of a default-pool texture cannot be locked */
#define IID_CONTAINER_TEXTURE 0x4d5da4u              /* IDirect3DTexture8 */
#define SURFACE_USAGE_AT 0x10                        /* where retail looks inside a surface that has no such container */
#define SURFACE_UNLOCKABLE_BIT 0x04000000u

typedef struct surface_desc { uint32_t format, type, usage, pool, size, multisample, width, height; } surface_desc;
typedef struct locked_rect { uint32_t pitch, bits; } locked_rect;

static int is_dxt(uint32_t f) { return (f & 0x00ffffffu) == FOURCC('D', 'X', 'T', 0) && (f >> 24) - '1' <= 4; }   /* DXT1 .. DXT5 */

/* ---- formats ---- */
/* FUN_00493302: the table's end is a pointer in the data */
const dx_format *dx_format_row(uint32_t format)
{
    const uint32_t end = W(DX_FORMATS_END);
    for (uint32_t at = DX_FORMATS; at < end; at += sizeof(dx_format))
        if (W(at) == format) return AT(at);
    return AT(DX_FORMAT_UNKNOWN);
}
/* FUN_00493326: a table by the two kinds says whether `row` may stand in at all. Then, over the five channel widths: one that is missing costs
 * 0x1000000, a narrower one 0x10000 a bit, a wider one 1 a bit, one nobody asked for 0x100. A row that lacks every channel asked for is no
 * stand-in (nor is any for a description without channels, when it lacks nothing) */
uint32_t dx_format_distance(const dx_format *wanted, const dx_format *row)
{
    if (W(DX_FORMAT_KINDS + 4 * (5 * wanted->kind + row->kind)) == 0) return 0xffffffffu;
    uint32_t sum = 0, asked = 0;
    for (int i = 0; i != 5; i++) {
        const uint32_t w = wanted->channels[i], r = row->channels[i];
        if (w != 0) asked++;
        if (w < r) sum += w == 0 ? 0x100u : r - w;
        else if (w > r) sum += r == 0 ? 0x1000000u : (w - r) << 16;
    }
    return asked == sum >> 24 ? 0xffffffffu : sum;
}
/* FUN_0049339b: every row the device has for this usage (asked against the display mode's format). The wanted format itself wins at once,
 * else the nearest of those that may be chosen, the one with fewer bits a pixel of two equally near, then the first. None: the row of
 * unknowns' format. The debug layer is quiet while the card is asked */
uint32_t dx_format_nearest(uint32_t device, uint32_t usage, uint32_t type, const dx_format *wanted)
{
    uint32_t d3d = 0, caps[CAPS_DWORDS], mode[4];
    gc1(0x4933ad, 0x494cd2u, 1);                                     /* dx_debug_mute */
    if (device != 0) {
        COM(0x4933c1, device, DEV8_DIRECT3D, P(&d3d));
        COM(0x4933ce, device, DEV8_CAPS, P(caps));
        COM(0x4933d8, device, DEV8_DISPLAY_MODE, P(mode));
    }
    const dx_format *best = AT(DX_FORMAT_UNKNOWN);
    uint32_t least = 0xffffffffu;
    for (uint32_t at = DX_FORMATS; at < W(DX_FORMATS_END); at += sizeof(dx_format)) {
        const dx_format *row = AT(at);
        const uint32_t format = row->format;
        if (format == 0) continue;
        /* (adapter, device type, adapter format, usage, resource type, format) */
        if (device != 0 && FAILED(COM(0x49341a, d3d, D3D8_CHECK_DEVICE_FORMAT, caps[1], caps[0], mode[3], usage, type, format))) continue;
        if (wanted->format == row->format) {
            best = row;
            break;
        }
        if (row->may_be_chosen == 0) continue;
        const uint32_t far = dx_format_distance(wanted, row);
        if (far == 0xffffffffu || far > least || (far == least && row->bits >= best->bits)) continue;
        least = far;
        best = row;
    }
    if (d3d != 0) {
        RELEASE(0x493467, d3d);
        d3d = 0;
    }
    gc1(0x493470, 0x494cd2u, 0);
    return best->format;
}
/* FUN_0049347d */
uint32_t dx_png_format(uint32_t format)
{
    switch (format) {
    case FOURCC(' ', 'L', '1', '6'): return FMT_L8;
    case FOURCC('A', 'L', '1', '6'): return FMT_A8L8;
    case FOURCC(' ', 'R', '1', '6'): return FMT_R8G8B8;
    case FOURCC('A', 'R', '1', '6'): return FMT_A8R8G8B8;
    }
    return format;
}

/* ---- the lock of a surface ---- */
/* FUN_0049ec0e: unlock what was locked; a surface of its own goes back to the surface it stands for unless that was only read */
uint32_t dx_unlock_surface(dx_lock *self)
{
    uint32_t locked = self->staging;
    if (locked == 0) locked = self->surface;
    if (locked != 0) COM(0x49ec25, locked, SURF8_UNLOCK);
    if (self->surface != 0 && self->staging != 0 && self->device != 0 && (self->flags & 1) == 0)
        COM(0x49ec4b, self->device, DEV8_COPY_RECTS, self->staging, 0, 0, self->surface, 0);
    if (self->staging != 0) {
        RELEASE(0x49ec59, self->staging);
        self->staging = 0;
    }
    if (self->device != 0) {
        RELEASE(0x49ec69, self->device);
        self->device = 0;
    }
    self->surface = 0;
    return 0;
}
/* FUN_0049ec93: a jmp */
uint32_t dx_lock_dtor(dx_lock *self)
{
    return gct0(0x49ec93, 0x49ec0eu, P(self));
}
/* FUN_0049ec98: lets go of the last lock first. A surface of the default pool that is not dynamic may be impossible to lock: a level of a texture
 * (asked for as its container), else one whose own memory says so (retail reads the runtime's object). Then, or when the caller says so, a surface in
 * system memory is made, filled from the real one unless all of it is to be written over. A dynamic surface written over whole, alone in its
 * texture or when the caller says the content may go, is locked with DISCARD. A part of a compressed or a packed YUV surface is locked on
 * its blocks' borders and `side` says where the part lies inside what was locked.
 * On the way out of a failure what was made stays with the lock object, for its destructor */
uint32_t dx_lock_surface(dx_lock *self, dx_side *side, uint32_t surface, uint32_t palette, const int32_t *rect, uint32_t key, uint32_t flags)
{
    surface_desc desc;
    locked_rect memory;
    int32_t r[4];                                    /* left, top, right, bottom */
    uint32_t partial, discard, hr;
    gct0(0x49eca4, 0x49ec0eu, P(self));              /* dx_unlock_surface */
    COM(0x49ecb3, surface, SURF8_DESC, P(&desc));
    if (rect != 0) {
        memcpy(r, rect, sizeof r);
        if (r[0] < 0 || (uint32_t)r[2] > desc.width || r[0] > r[2] || r[1] < 0 || (uint32_t)r[3] > desc.height || r[1] > r[3]) return DX_E_INVALIDCALL;
        partial = !(r[0] == 0 && (uint32_t)r[2] == desc.width && r[1] == 0 && (uint32_t)r[3] == desc.height);
        discard = (flags & 1) == 0 && !partial;
    } else {
        r[0] = 0;
        r[1] = 0;
        r[2] = (int32_t)desc.width;
        r[3] = (int32_t)desc.height;
        partial = 0;
        discard = ~flags & 1;
    }
    uint32_t staged = flags & 0x10000u, target = surface;
    if (staged == 0 && desc.pool == POOL_DEFAULT && (desc.usage & USAGE_DYNAMIC) == 0) {
        uint32_t container;
        gc1(0x49ed6f, 0x494cd2u, 1);
        if (!FAILED(COM(0x49ed81, surface, SURF8_CONTAINER, IID_CONTAINER_UNLOCKABLE, P(&container)))) {
            staged = 1;
            if (container != 0) {
                RELEASE(0x49ed95, container);
                container = 0;
            }
        } else {
            desc.usage = W(surface + SURFACE_USAGE_AT);
            staged = (desc.usage & SURFACE_UNLOCKABLE_BIT) == 0;
        }
        gc1(0x49edb0, 0x494cd2u, 0);
    }
    if (staged != 0) {
        uint32_t width = desc.width, height = desc.height;
        if (is_dxt(desc.format)) {
            width = (width + 3) & ~3u;
            height = (height + 3) & ~3u;
        }
        COM(0x49ee10, surface, SURF8_DEVICE, P(&self->device));
        hr = COM(0x49ee23, self->device, DEV8_CREATE_IMAGE_SURFACE, width, height, desc.format, P(&self->staging));
        if (FAILED(hr)) return hr;
        if (!discard) {
            hr = COM(0x49ee42, self->device, DEV8_COPY_RECTS, surface, 0, 0, self->staging, 0);
            if (FAILED(hr)) return hr;
        }
        target = self->staging;
    }
    uint32_t how = ((flags & 1) != 0 ? LOCK_READONLY : 0) | LOCK_NOSYSLOCK;
    if (discard && staged == 0 && (desc.usage & USAGE_DYNAMIC) != 0) {
        if ((flags & 0x20000u) != 0) {
            how |= LOCK_DISCARD;
        } else {
            uint32_t texture;
            gc1(0x49ee8e, 0x494cd2u, 1);
            if (!FAILED(COM(0x49eea3, surface, SURF8_CONTAINER, IID_CONTAINER_TEXTURE, P(&texture)))) {
                if (COM(0x49eeb0, texture, TEX8_LEVEL_COUNT) == 1) {
                    how |= LOCK_DISCARD;
                    partial = 0;
                }
                if (texture != 0) {
                    RELEASE(0x49eecc, texture);
                    texture = 0;
                }
            }
            gc1(0x49eed5, 0x494cd2u, 0);
        }
    }
    if (partial) {
        int32_t box[4];
        int whole = 0;
        if (is_dxt(desc.format)) {
            box[0] = r[0] & ~3;
            box[1] = r[1] & ~3;
            box[2] = (int32_t)(((uint32_t)r[2] + 3) & ~3u);
            box[3] = (int32_t)(((uint32_t)r[3] + 3) & ~3u);
            if (staged == 0) {
                if ((uint32_t)box[2] > desc.width) box[2] = (int32_t)desc.width;
                if ((uint32_t)box[3] > desc.height) box[3] = (int32_t)desc.height;
                whole = box[0] == 0 && (uint32_t)box[2] == desc.width && box[1] == 0 && (uint32_t)box[3] == desc.height;
            } else
                whole = box[0] == 0 && (uint32_t)box[2] == ((desc.width + 3) & ~3u) && box[1] == 0 && (uint32_t)box[3] == ((desc.height + 3) & ~3u);
        } else if (desc.format == FOURCC('Y', 'U', 'Y', '2') || desc.format == FOURCC('U', 'Y', 'V', 'Y')) {
            box[0] = r[0] & ~1;
            box[1] = r[1];
            box[2] = (int32_t)(((uint32_t)r[2] + 1) & ~1u);
            box[3] = r[3];
            if ((uint32_t)box[2] > desc.width) box[2] = (int32_t)desc.width;
            whole = box[0] == 0 && (uint32_t)box[2] == desc.width && box[1] == 0 && (uint32_t)box[3] == desc.height;
        } else
            memcpy(box, r, sizeof box);
        if (!whole) {
            hr = COM(0x49efd3, target, SURF8_LOCK, P(&memory), P(box), how);
            if (FAILED(hr)) return hr;
            r[0] -= box[0];
            r[2] -= box[0];
            r[1] -= box[1];
            r[3] -= box[1];
            goto locked;
        }
    }
    hr = COM(0x49f09c, target, SURF8_LOCK, P(&memory), 0, how);
    if (FAILED(hr)) return hr;
locked:
    side->slice_pitch = 0;
    side->whole.left = 0;
    side->whole.top = 0;
    side->whole.front = 0;
    side->box.front = 0;
    side->pixels = memory.bits;
    side->format = desc.format;
    side->pitch = memory.pitch;
    side->box.left = (uint32_t)r[0];
    side->box.back = 1;
    side->dither = 1;
    side->key = key;
    side->whole.right = desc.width;
    side->box.top = (uint32_t)r[1];
    side->palette = palette;
    side->box.right = (uint32_t)r[2];
    side->whole.bottom = desc.height;
    side->whole.back = 1;
    side->box.bottom = (uint32_t)r[3];
    self->surface = surface;
    self->flags = flags;
    return 0;
}

/* ---- surfaces ---- */
/* FUN_004934ae: the surface's rectangle locked as one side, the memory's as the other, and the blitter. The source side lies where retail has it
 * on the stack, and its dither field is not written: retail hands the blitter whatever was there, which the source's codec turns into the
 * dither table it keeps (and never uses) */
uint32_t dx_load_surface_from_memory(uint32_t surface, uint32_t dst_palette, uint32_t dst_rect, uint32_t memory, uint32_t format, uint32_t pitch,
                                     uint32_t palette, const uint32_t *rect, uint32_t filter, uint32_t key)
{
    dx_blt blt;
    dx_lock lock;
    uint32_t r;
    dx_blt_ctor(&blt);
    dx_stack_ctor((dx_stack *)&lock);
    if (surface == 0 || memory == 0 || rect == 0)
        r = DX_E_INVALIDCALL;
    else {
        dx_side *source = (dx_side *)g_gate.buf(0x4934aeu), target;
        if (filter == 0xffffffffu) filter = FILTER_DITHER | FILTER_TRIANGLE;
        r = THIS(0x493511, 0x49ec98u, &lock, P(&target), surface, dst_palette, dst_rect, 0, 0);
        if (!FAILED(r)) {
            source->format = format;
            source->pixels = memory;
            source->pitch = pitch;
            source->slice_pitch = 0;
            source->whole.left = rect[0];
            source->whole.top = rect[1];
            source->whole.right = rect[2];
            source->whole.bottom = rect[3];
            source->whole.front = 0;
            source->whole.back = 1;
            source->box = source->whole;
            source->key = key;
            source->palette = palette;
            r = THIS(0x493566, 0x49eaf4u, &blt, P(&target), P(source), filter);      /* dx_blt_run */
            if (!FAILED(r)) r = 0;
        }
    }
    gct0(0x493576, 0x49ec93u, P(&lock));             /* dx_lock_dtor */
    gct0(0x49357e, 0x49b343u, P(&blt));              /* dx_blt_dtor */
    return r;
}
/* one palette for both sides: the same one, or two with the same 256 entries */
static int same_palette(uint32_t a, uint32_t b) { return a == b || (a != 0 && b != 0 && memcmp(AT(a), AT(b), 1024) == 0); }
/* FUN_00493a18: rectangles of one size, no key, no box filter and one palette: the device copies, if it will. Else the source is locked to be
 * read (itself, when it is the destination too: through a surface of its own) and loaded as memory */
uint32_t dx_load_surface_from_surface(uint32_t dst, uint32_t dst_palette, const uint32_t *dst_rect, uint32_t src, uint32_t src_palette,
                                      const uint32_t *src_rect, uint32_t filter, uint32_t key)
{
    dx_lock lock;
    dx_side side;
    uint32_t r = DX_E_INVALIDCALL;
    dx_stack_ctor((dx_stack *)&lock);
    if (dst == 0 || src == 0) goto done;
    if ((filter & 0xffff) != FILTER_BOX && key == 0 && same_palette(dst_palette, src_palette)) {
        surface_desc desc;
        int32_t to[4], from[4];
        if (dst_rect != 0)
            memcpy(to, dst_rect, sizeof to);
        else {
            COM(0x493ab0, dst, SURF8_DESC, P(&desc));
            to[0] = 0;
            to[1] = 0;
            to[2] = (int32_t)desc.width;
            to[3] = (int32_t)desc.height;
        }
        if (src_rect != 0)
            memcpy(from, src_rect, sizeof from);
        else {
            COM(0x493ae4, src, SURF8_DESC, P(&desc));
            from[0] = 0;
            from[1] = 0;
            from[2] = (int32_t)desc.width;
            from[3] = (int32_t)desc.height;
        }
        if ((uint32_t)to[2] - (uint32_t)to[0] == (uint32_t)from[2] - (uint32_t)from[0] &&
            (uint32_t)to[3] - (uint32_t)to[1] == (uint32_t)from[3] - (uint32_t)from[1]) {
            uint32_t device = src;                   /* the argument's slot takes the device */
            COM(0x493b1c, src, SURF8_DEVICE, P(&device));
            gc1(0x493b21, 0x494cd2u, 1);
            const uint32_t hr = COM(0x493b3b, device, DEV8_COPY_RECTS, src, P(from), 1, dst, P(to));
            gc1(0x493b42, 0x494cd2u, 0);
            RELEASE(0x493b4e, device);
            if (!FAILED(hr)) {
                r = 0;
                goto done;
            }
        }
    }
    r = THIS(0x493b73, 0x49ec98u, &lock, P(&side), src, src_palette, P(src_rect), 0, dst == src ? 0x10001u : 1u);
    if (!FAILED(r)) {
        r = gcn(0x493b9f, 0x4934aeu, ARGS(dst, dst_palette, P(dst_rect), side.pixels, side.format, side.pitch, src_palette, P(&side.box), filter, key));
        if (!FAILED(r)) r = 0;
    }
done:
    gct0(0x493baf, 0x49ec93u, P(&lock));             /* dx_lock_dtor */
    return r;
}

/* ---- textures ---- */
/* FUN_00493660: a texture the device can make of what is asked: sizes of 0xffffffff or a 0 pointer are free. The format is the nearest one
 * the card has (scratch memory takes any; none given: A8R8G8B8); then, but for scratch memory, the sizes within the card's limits (largest,
 * aspect ratio, powers of two), blocks of four for the compressed formats, and as many mip levels as the largest side has bits. A card that
 * cannot mip, or only mips powers of two and these are none, gets one. All is written when all is decided: width, height, depth, levels, format */
uint32_t dx_texture_requirements(uint32_t device, uint32_t *width, uint32_t *height, uint32_t *depth, uint32_t *mips, uint32_t *format,
                                 uint32_t pool, uint32_t type, uint32_t usage)
{
    uint32_t caps[CAPS_DWORDS];
    if (device == 0) return DX_E_INVALIDCALL;
    if (usage == 0xffffffffu) usage = 0;
    if ((usage & USAGE_ASKABLE) != usage) return DX_E_INVALIDCALL;
    if (pool > POOL_SCRATCH) return DX_E_INVALIDCALL;
    uint32_t f = format != 0 ? *format : 0;
    if (pool != POOL_SCRATCH) {
        f = gc4(0x4936d0, 0x49339bu, device, usage, type, P(dx_format_row(f)));      /* dx_format_nearest */
        if (f == 0) return 0x8876086au;              /* D3DERR_NOTAVAILABLE */
    } else if (f == 0)
        f = FMT_A8R8G8B8;
    uint32_t w = width != 0 ? *width : 0xffffffffu, h = height != 0 ? *height : 0xffffffffu, d = depth != 0 ? *depth : 0xffffffffu;
    if (w == 0xffffffffu && h == 0xffffffffu)
        w = h = 256;
    else {
        if (w == 0xffffffffu) w = h;
        else if (h == 0xffffffffu) h = w;
        if (w == 0) w = 1;
        if (h == 0) h = 1;
    }
    if (type == TYPE_CUBE) {
        if (w > h) h = w;
        w = h;
    }
    if (d == 0xffffffffu || d == 0) d = 1;
    if (pool != POOL_SCRATCH) {
        COM(0x493796, device, DEV8_CAPS, P(caps));
        if (type == TYPE_VOLUME) {
            const uint32_t most = caps[CAPS_MAX_EXTENT];
            if (d > most) d = most;
            if (w > most) w = most;
            if (h > most) h = most;
        } else {
            if (w > caps[CAPS_MAX_WIDTH]) w = caps[CAPS_MAX_WIDTH];
            if (h > caps[CAPS_MAX_HEIGHT]) h = caps[CAPS_MAX_HEIGHT];
            if (type == TYPE_TEXTURE) {
                const uint32_t aspect = (caps[CAPS_TEXTURE] & TC_SQUAREONLY) != 0 ? 1 : caps[CAPS_MAX_ASPECT];
                if (aspect != 0) {
                    if (w > aspect * h) w = aspect * h;
                    if (h > aspect * w) h = aspect * w;
                }
            }
        }
        const uint32_t pow2 = type == TYPE_TEXTURE ? TC_POW2 : type == TYPE_VOLUME ? TC_VOLUMEMAP_POW2 : type == TYPE_CUBE ? TC_CUBEMAP_POW2 : w;
        if ((caps[CAPS_TEXTURE] & pow2) != 0) {
            uint32_t *const side[3] = { &w, &h, &d };
            for (int i = 0; i != 3; i++) {
                const uint32_t asked = *side[i];
                uint32_t p = 1;
                if (asked > 1)
                    do p <<= 1; while (p < asked);
                *side[i] = p;
            }
        }
    }
    if (is_dxt(f)) {
        w = (w + 3) & ~3u;
        h = (h + 3) & ~3u;
    }
    const uint32_t mipmaps = type == TYPE_TEXTURE ? TC_MIPMAP : type == TYPE_VOLUME ? TC_MIPVOLUMEMAP : type == TYPE_CUBE ? TC_MIPCUBEMAP : w;
    uint32_t levels = mips != 0 ? *mips : 0xffffffffu;
    if (pool != POOL_SCRATCH &&
        ((caps[CAPS_TEXTURE] & mipmaps) == 0 ||
         ((caps[CAPS_TEXTURE] & TC_NONPOW2CONDITIONAL) != 0 && ((w & (w - 1)) != 0 || (h & (h - 1)) != 0 || (d & (d - 1)) != 0))))
        levels = 1;
    else {
        uint32_t most = 0, x, bits = 0;
        for (x = w; x != 0; x >>= 1) most++;         /* (a card of width 0 gives no levels) */
        for (x = h; x != 0; x >>= 1) bits++;
        if (bits > most) most = bits;
        bits = 0;
        for (x = d; x != 0; x >>= 1) bits++;
        if (type == TYPE_VOLUME && bits > most) most = bits;
        if (levels > most || levels == 0) levels = most;
    }
    if (width != 0) *width = w;
    if (height != 0) *height = h;
    if (depth != 0) *depth = d;
    if (mips != 0) *mips = levels;
    if (format != 0) *format = f;
    return 0;
}
/* FUN_0049398a */
uint32_t dx_check_texture_requirements(uint32_t device, uint32_t *width, uint32_t *height, uint32_t *mips, uint32_t usage, uint32_t *format, uint32_t pool)
{
    return gce(0x4939a6, 0x493660u, usage, ARGS(device, P(width), P(height), 0, P(mips), P(format), pool, TYPE_TEXTURE));
}
/* FUN_004939b2 */
uint32_t dx_create_texture(uint32_t device, uint32_t width, uint32_t height, uint32_t mips, uint32_t usage, uint32_t format, uint32_t pool, uint32_t *out)
{
    if (device == 0 || out == 0) return DX_E_INVALIDCALL;
    if (usage == 0xffffffffu) usage = 0;
    uint32_t r = gcn(0x4939ea, 0x49398au, ARGS(device, P(&width), P(&height), P(&mips), usage, P(&format), pool));
    if (FAILED(r)) return r;
    r = COM(0x493a09, device, DEV8_CREATE_TEXTURE, width, height, mips, usage, format, pool, P(out));
    return FAILED(r) ? r : 0;
}
/* FUN_00493c44: the levels below `level`, each from the one above it (point and box) or all from `level` itself (the other filters). No filter
 * named: box if every side is a power of two, else triangle with dithering; a cube's faces are filtered with their edges mirrored. The levels of a
 * volume go through D3DXLoadVolumeFromVolume (0x493bbe, not ported) */
uint32_t dx_filter_texture(uint32_t texture, uint32_t palette, uint32_t level, uint32_t filter)
{
    if (texture == 0) return DX_E_INVALIDCALL;
    const uint32_t type = COM(0x493c58, texture, 0x28);                              /* GetType */
    if (type != TYPE_TEXTURE && type != TYPE_VOLUME && type != TYPE_CUBE) return DX_E_INVALIDCALL;
    if (filter == 0xffffffffu) {
        uint32_t desc[8];                            /* a level's: width and height (and depth) at 5 (volume) or 6 (surface) */
        int pow2;
        if (type == TYPE_VOLUME) {
            COM(0x493cbe, texture, TEX8_LEVEL_DESC, 0, P(desc));
            pow2 = (desc[5] & (desc[5] - 1)) == 0 && (desc[6] & (desc[6] - 1)) == 0 && (desc[7] & (desc[7] - 1)) == 0;
        } else {
            if (type == TYPE_TEXTURE) COM(0x493d1b, texture, TEX8_LEVEL_DESC, 0, P(desc));
            else COM(0x493ca1, texture, TEX8_LEVEL_DESC, 0, P(desc));
            pow2 = (desc[6] & (desc[6] - 1)) == 0 && (desc[7] & (desc[7] - 1)) == 0;
        }
        filter = pow2 ? FILTER_BOX : FILTER_DITHER | FILTER_TRIANGLE;
    }
    if (type == TYPE_CUBE) filter |= FILTER_MIRROR_U | FILTER_MIRROR_V | FILTER_MIRROR_W;
    const uint32_t levels = COM(0x493cf2, texture, TEX8_LEVEL_COUNT);
    if (level == 0xffffffffu) level = 0;
    if (level >= levels) return DX_E_INVALIDCALL;
    const uint32_t faces = type == TYPE_CUBE ? 6 : 1;
    const int chain = (filter & 0xff) == FILTER_POINT || (filter & 0xff) == FILTER_BOX;
    uint32_t surface = 0, volume = 0, to_surface = 0, to_volume = 0, r;              /* the level read from, the one written */
    for (uint32_t face = 0; face != faces; face++) {
        if (type == TYPE_CUBE) r = COM(0x493da2, texture, TEX8_SURFACE_LEVEL, face, level, P(&surface));
        else r = COM(0x493db9, texture, TEX8_SURFACE_LEVEL, level, P(type == TYPE_VOLUME ? &volume : &surface));
        if (FAILED(r)) goto done;
        for (uint32_t i = level + 1; i < levels; i++) {
            if (type == TYPE_CUBE) r = COM(0x493dea, texture, TEX8_SURFACE_LEVEL, face, i, P(&to_surface));
            else r = COM(0x493dff, texture, TEX8_SURFACE_LEVEL, i, P(type == TYPE_VOLUME ? &to_volume : &to_surface));
            if (FAILED(r)) goto done;
            if (type == TYPE_VOLUME) r = gcn(0x493e80, 0x493bbeu, ARGS(to_volume, palette, 0, volume, palette, 0, filter, 0));
            else r = gcn(0x493e2c, 0x493a18u, ARGS(to_surface, palette, 0, surface, palette, 0, filter, 0));
            if (FAILED(r)) goto done;
            if (chain) {
                if (surface != 0) {
                    RELEASE(0x493e4a, surface);
                    surface = 0;
                }
                if (volume != 0) RELEASE(0x493e5a, volume);
                surface = to_surface;
                to_surface = 0;
                volume = to_volume;
                to_volume = 0;
            } else {
                if (to_surface != 0) {
                    RELEASE(0x493e91, to_surface);
                    to_surface = 0;
                }
                if (to_volume != 0) {
                    RELEASE(0x493ea1, to_volume);
                    to_volume = 0;
                }
            }
        }
        if (surface != 0) {
            RELEASE(0x493ebb, surface);
            surface = 0;
        }
        if (volume != 0) {
            RELEASE(0x493ecb, volume);
            volume = 0;
        }
    }
    r = 0;
done:
    if (surface != 0) {
        RELEASE(0x493eec, surface);
        surface = 0;
    }
    if (volume != 0) {
        RELEASE(0x493efc, volume);
        volume = 0;
    }
    if (to_surface != 0) {
        RELEASE(0x493f0c, to_surface);
        to_surface = 0;
    }
    if (to_volume != 0) {
        RELEASE(0x493f1c, to_volume);
        to_volume = 0;
    }
    return r;
}
/* FUN_00493f28: the file read into a CImage (its mip levels and, for a cube, six faces), what the file has for what was left open, a format and
 * a size the card takes (D3DXCheckTextureRequirements' way: a picture of another size is scaled, by default with the triangle filter and
 * dithering), the texture, and for the default pool without DYNAMIC a twin in system memory that UpdateTexture sends over at the end. The
 * levels the file has are loaded one by one; those it lacks are filtered from its last (mip filter NONE, or a filter that is neither of the
 * two below) or, with mip filter point or box, or filter NONE, made by D3DXFilterTexture from the level above.
 * A colour key makes a format without alpha look for one with it; the key is compared as A8R8G8B8, in a palette with red and blue exchanged.
 * A volume's levels go through D3DXLoadVolumeFromMemory (0x49358d, not ported) */
uint32_t dx_texture_from_memory(uint32_t device, uint32_t data, uint32_t size, uint32_t width, uint32_t height, uint32_t depth, uint32_t mips,
                                uint32_t usage, uint32_t format, uint32_t pool, uint32_t filter, uint32_t mip_filter, uint32_t key, uint32_t info,
                                uint32_t palette, uint32_t type, uint32_t *out)
{
    dx_image image;
    uint32_t own_info[7], colours[256];
    uint32_t texture = 0, twin = 0, surface = 0, volume = 0, r = DX_E_INVALIDCALL;
    dx_image_ctor(&image);
    if (device == 0 || data == 0 || size == 0 || out == 0) goto done;
    if (info == 0 && type == 0xffffffffu) info = P(own_info);
    r = THIS(0x493f99, 0x49b164u, &image, data, size, info, 1);                      /* dx_image_load */
    if (FAILED(r)) goto done;
    if (type == 0xffffffffu) type = W(info + 0x14);
    uint32_t images = 1, faces = 1;
    for (uint32_t mip = image.next_mip; mip != 0; mip = IMG(mip)->next_mip) images++;
    if (type == TYPE_CUBE) {
        uint32_t face = image.next_face;
        while (face != 0) {
            faces++;
            face = IMG(face)->next_face;
        }
        if (faces != 6) {
            r = DX_E_FAIL;
            goto done;
        }
    }
    if (width == 0 || width == 0xffffffffu) width = image.width;
    if (height == 0 || height == 0xffffffffu) height = image.height;
    if (depth == 0 || depth == 0xffffffffu) depth = image.depth;
    if (filter == 0xffffffffu) filter = FILTER_DITHER | FILTER_TRIANGLE;
    if (mip_filter == 0xffffffffu) mip_filter = FILTER_BOX;
    if (type == TYPE_CUBE) {
        filter |= FILTER_MIRROR_U | FILTER_MIRROR_V | FILTER_MIRROR_W;
        mip_filter |= FILTER_MIRROR_U | FILTER_MIRROR_V | FILTER_MIRROR_W;
    }
    const int by_levels = (filter & 0xff) == FILTER_NONE || (mip_filter & 0xff) == FILTER_POINT || (mip_filter & 0xff) == FILTER_BOX;
    if (format == 0) {
        uint32_t f = image.format;
        if (key != 0) {
            const dx_format *row = dx_format_row(f);
            if ((row->kind == KIND_COLOUR || row->kind == KIND_PALETTE || row->kind == KIND_LUMINANCE) && row->channels[CHANNEL_ALPHA] == 0) {
                dx_format wanted = *row;
                wanted.format = 0;
                wanted.channels[CHANNEL_ALPHA] = 1;
                f = gc4(0x4940c2, 0x49339bu, 0, usage, type, P(&wanted));            /* dx_format_nearest, of the table alone */
                if (f == 0) f = image.format;
            }
        }
        format = dx_png_format(f);
        if (pool != POOL_SCRATCH && format == FMT_R8G8B8) format = FMT_X8R8G8B8;
    }
    if (image.palette != 0) {
        const uint32_t exchanged = ((key >> 16) & 0xff) | ((key & 0xff) << 16) | (key & 0xff00ff00u);
        for (int i = 0; i != 256; i++) {
            const uint32_t entry = W(image.palette + 4 * i);
            colours[i] = entry != exchanged ? entry : 0;
        }
        key = 0;
    } else
        memset(colours, 0xff, sizeof colours);
    if (palette != 0)
        memcpy(AT(palette), colours, sizeof colours);
    else if (format == FMT_A8P8)
        format = FMT_A8R8G8B8;                       /* nobody to give the palette to: without one */
    else if (format == FMT_P8) {
        format = FMT_X8R8G8B8;
        for (int i = 0; i != 256; i++)
            if (colours[i] >> 24 != 0xff) {
                format = FMT_A8R8G8B8;
                break;
            }
    }
    const int by_twin = pool == POOL_DEFAULT && (usage & USAGE_DYNAMIC) == 0;
    r = gce(0x4941d7, 0x493660u, usage, ARGS(device, P(&width), P(&height), P(&depth), P(&mips), P(&format), pool, type));
    if (FAILED(r)) goto done;
    if (type == TYPE_TEXTURE) r = COM(0x49424f, device, DEV8_CREATE_TEXTURE, width, height, mips, usage, format, pool, P(&texture));
    else if (type == TYPE_VOLUME) r = COM(0x494232, device, DEV8_CREATE_VOLUME_TEXTURE, width, height, depth, mips, usage, format, pool, P(&texture));
    else if (type == TYPE_CUBE) r = COM(0x494212, device, DEV8_CREATE_CUBE_TEXTURE, width, mips, usage, format, pool, P(&texture));
    if (FAILED(r)) goto done;
    uint32_t target = texture;
    if (by_twin) {
        if (type == TYPE_TEXTURE) r = COM(0x4942bc, device, DEV8_CREATE_TEXTURE, width, height, mips, 0, format, POOL_SYSTEMMEM, P(&twin));
        else if (type == TYPE_VOLUME) r = COM(0x4942a1, device, DEV8_CREATE_VOLUME_TEXTURE, width, height, depth, mips, 0, format, POOL_SYSTEMMEM, P(&twin));
        else if (type == TYPE_CUBE) r = COM(0x494283, device, DEV8_CREATE_CUBE_TEXTURE, width, mips, 0, format, POOL_SYSTEMMEM, P(&twin));
        if (FAILED(r)) goto done;
        target = twin;
    }
    const dx_image *first = &image;                  /* of the face */
    for (uint32_t face = 0; face < faces; face++) {
        const dx_image *img = first;
        uint32_t level = 0;
        while (level < mips) {                       /* the file's levels */
            if (type == TYPE_CUBE) r = COM(0x49431d, target, TEX8_SURFACE_LEVEL, face, level, P(&surface));
            else if (type == TYPE_TEXTURE || type == TYPE_VOLUME)
                r = COM(0x494331, target, TEX8_SURFACE_LEVEL, level, P(type == TYPE_VOLUME ? &volume : &surface));
            if (FAILED(r)) goto done;
            if (type == TYPE_TEXTURE || type == TYPE_CUBE)
                r = gcn(0x49436d, 0x4934aeu, ARGS(surface, palette, 0, img->pixels, img->format, img->pitch, P(colours), P(&img->box), filter, key));
            else if (type == TYPE_VOLUME)
                r = gcn(0x4943d5, 0x49358du, ARGS(volume, palette, 0, img->pixels, img->format, img->pitch, img->slice_pitch, P(colours),
                                                  P(&img->box), filter, key));
            if (FAILED(r)) goto done;
            if (volume != 0) {
                RELEASE(0x494386, volume);
                volume = 0;
            }
            if (surface != 0) {
                RELEASE(0x494397, surface);
                surface = 0;
            }
            if (++level >= images) break;
            img = IMG(img->next_mip);
        }
        if (!by_levels)
            for (; level < mips; level++) {          /* the others, from the file's last */
                if (type == TYPE_CUBE) r = COM(0x49440d, target, TEX8_SURFACE_LEVEL, face, level, P(&surface));
                else if (type == TYPE_TEXTURE || type == TYPE_VOLUME)
                    r = COM(0x494421, target, TEX8_SURFACE_LEVEL, level, P(type == TYPE_VOLUME ? &volume : &surface));
                if (FAILED(r)) goto done;
                if (type == TYPE_TEXTURE || type == TYPE_CUBE)
                    r = gcn(0x494461, 0x4934aeu, ARGS(surface, palette, 0, img->pixels, img->format, img->pitch, P(colours), P(&img->box), filter, key));
                else if (type == TYPE_VOLUME)
                    r = gcn(0x494591, 0x49358du, ARGS(volume, palette, 0, img->pixels, img->format, img->pitch, img->slice_pitch, P(colours),
                                                      P(&img->box), filter, key));
                if (FAILED(r)) goto done;
                if (volume != 0) {
                    RELEASE(0x49447a, volume);
                    volume = 0;
                }
                if (surface != 0) {
                    RELEASE(0x49448b, surface);
                    surface = 0;
                }
            }
        first = IMG(first->next_face);
    }
    if (by_levels && images < mips) {
        r = gc4(0x4944d7, 0x493c44u, target, P(colours), images - 1, mip_filter);    /* dx_filter_texture */
        if (FAILED(r)) goto done;
    }
    if (by_twin) {
        r = COM(0x4944f4, device, DEV8_UPDATE_TEXTURE, twin, texture);
        if (FAILED(r)) goto done;
    }
    *out = texture;
    texture = 0;
    r = 0;
done:
    if (volume != 0) {
        RELEASE(0x494517, volume);
        volume = 0;
    }
    if (surface != 0) {
        RELEASE(0x494527, surface);
        surface = 0;
    }
    if (texture != 0) {
        RELEASE(0x494537, texture);
        texture = 0;
    }
    if (twin != 0) {
        RELEASE(0x494547, twin);
        twin = 0;
    }
    gct0(0x494557, 0x4996a3u, P(&image));            /* dx_image_dtor */
    return r;
}
/* FUN_0049459b: a flat texture, depth 1 */
uint32_t dx_texture_from_file(uint32_t device, uint32_t data, uint32_t size, uint32_t width, uint32_t height, uint32_t mips, uint32_t usage,
                              uint32_t format, uint32_t pool, uint32_t filter, uint32_t mip_filter, uint32_t key, uint32_t info, uint32_t palette,
                              uint32_t *out)
{
    return gcn(0x4945cf, 0x493f28u, ARGS(device, data, size, width, height, 1, mips, usage, format, pool, filter, mip_filter, key, info, palette,
                                         TYPE_TEXTURE, P(out)));
}
