/* d3dx_image.c — src/d3dx_image.h
 *
 * These parse files and check little: sizes, offsets and counts come out of the header, the sums wrap in 32 bits, and what retail
 * does not check the port does not check either (noted where it matters). The game's pictures are BMP and TGA.
 *
 * Behind gates, never ported: module M12's two tables (0x493302 format -> descriptor, 0x49347d libpng's 16-bit codes -> D3DFMT)
 * and, behind the PNG signature check, libpng (only a PNG gets there; in the standalone the first call names itself and stops):
 *   0x4a7d60 create_read_struct  0x4aa1b7 create_info_struct  0x4aa073 set_read_fn   0x4a7e63 read_info    0x4a8628 get_IHDR
 *   0x4a879c set_strip_alpha?16  0x4a87ae set_packing         0x4a894f set_expand    0x4a85fd get_sRGB     0x4a9fb0 set_sRGB
 *   0x4a85d4 get_gAMA            0x4a8919 set_gamma           0x4a858e get_valid     0x4a8793 set_bgr      0x4a87e0 set_filler
 *   0x4a7fd6 read_update_info    0x4a85be get_channels        0x4a85a8 get_rowbytes  0x4a839d read_image   0x4a86f9 get_PLTE
 *   0x4a872c get_tRNS            0x4a850d destroy_read_struct
 * What libpng calls back (0x49a80d reads the file, 0x49a850 leaves through longjmp) is not ported either; the CRT's __CIpow
 * (0x4c4230, the gamma table) is called at its address. */
#include "d3dx_image.h"
#include "d3dx_jpeg.h"
#include "gate.h"
#include "sysapi.h"
#include <string.h>

#define P(x) ((uint32_t)(uintptr_t)(x))
#define AT(a) ((uint8_t *)(uintptr_t)(a))
#define W(a) (*(uint32_t *)(uintptr_t)(a))
#define I(a) (*(int32_t *)(uintptr_t)(a))
#define H(a) (*(uint16_t *)(uintptr_t)(a))
#define B(a) (*(uint8_t *)(uintptr_t)(a))
#define IMG(a) ((dx_image *)(uintptr_t)(a))

#define NEW(site, n) gc1(site, 0x4c2132u, n)                 /* operator new, delete */
#define DELETE(site, p) gc1(site, 0x4c20ecu, p)

/* a thiscall with two arguments */
static uint32_t read2(uint32_t site, uint32_t callee, dx_image *self, uint32_t data, uint32_t size)
{
    uint32_t a[2] = { data, size };
    return g_gate.call(site, callee, P(self), 2, a);
}

/* `rep movsd` then `rep movsb`: forwards, four bytes at a time */
static void movs(uint32_t to, uint32_t from, uint32_t n)
{
    for (uint32_t k = n >> 2; k != 0; k--, to += 4, from += 4) W(to) = W(from);
    for (uint32_t k = n & 3; k != 0; k--, to++, from++) B(to) = B(from);
}

/* ---- CImage ---- */
/* FUN_0049968a: only what owns something: pixels, palette, their flags, the next mip level and face */
dx_image *dx_image_ctor(dx_image *self)
{
    self->format = 0;
    self->pixels = 0;
    self->palette = 0;
    self->owns_pixels = 0;
    self->owns_palette = 0;
    self->next_mip = 0;
    self->next_face = 0;
    return self;
}

/* FUN_004996a3: nothing is cleared */
void dx_image_dtor(dx_image *self)
{
    if (self->pixels != 0 && self->owns_pixels != 0) DELETE(0x4996b4, self->pixels);
    if (self->palette != 0 && self->owns_palette != 0) DELETE(0x4996c8, self->palette);
    const uint32_t mip = self->next_mip;
    if (mip != 0) {
        dx_image_dtor(IMG(mip));
        DELETE(0x4996de, mip);
    }
    const uint32_t face = self->next_face;
    if (face != 0) {
        dx_image_dtor(IMG(face));
        DELETE(0x4996f4, face);
    }
}

/* FUN_004996fc: the scalar deleting destructor */
dx_image *dx_image_delete(dx_image *self, uint32_t flags)
{
    gct0(0x4996ff, 0x4996a3u, P(self));
    if (flags & 1) DELETE(0x49970c, P(self));
    return self;
}

/* ---- DIB and BMP ---- */
/* The pixels of a run length coded bitmap (compression 1 = RLE8, 2 = RLE4) into `rows`, which is bottom-up: `at` starts at the last
 * row in memory and only an address below the buffer ends it. Nothing holds a run inside its row, inside the buffer or the source
 * inside the file, and a bitmap of width 0 never ends. Two more oddities of retail's: after a delta an end of line goes on from the
 * row the delta left, not from the one it reached; and an RLE4 absolute run of 4 n + 1 pixels is stepped over one byte short. */
static void unpack_rle(const dx_image *self, uint32_t rows, uint32_t at, uint32_t src, int nibbles)
{
    uint32_t line = at;                                  /* where the current line began */
    while (at >= rows) {
        const uint8_t n = B(src);
        if (n != 0) {
            if (nibbles) {
                uint32_t i = 0;
                do {
                    const uint8_t v = B(src + 1);
                    B(at + i) = i & 1 ? v & 0xf : v >> 4;
                    i++;
                } while (i < B(src));
            } else {
                const uint8_t v = B(src + 1);
                memset(AT(at), v, n);
            }
            at += B(src);
        } else {
            const uint8_t code = B(src + 1);
            if (code == 0) {                             /* end of line */
                line -= self->pitch;
                at = line;
            } else if (code == 1) {                      /* end of bitmap */
                at = rows - self->pitch;
            } else if (code == 2) {                      /* delta: right, down the file = up in memory */
                at += B(src + 2) - B(src + 3) * self->pitch;
                src += 2;
            } else if (nibbles) {                        /* absolute, 4 bits a pixel */
                uint32_t i = 0;
                do {
                    const uint8_t v = B(src + 2 + (i >> 1));
                    B(at + i) = i & 1 ? v & 0xf : v >> 4;
                    i++;
                } while (i < B(src + 1));
                const uint32_t k = B(src + 1);
                at += k;
                src += ((k >> 1) + 1) & ~1u;
            } else {                                     /* absolute, a byte a pixel */
                movs(at, src + 2, code);
                const uint32_t k = B(src + 1);
                at += k;
                src += (k + 1) & ~1u;
            }
        }
        src += 2;
    }
}

/* the D3DFORMAT of a BITFIELDS bitmap by its bit count and four masks, 0 = one D3DX has no name for */
static uint32_t masked_format(uint32_t bits, uint32_t r, uint32_t g, uint32_t b, uint32_t a)
{
    if (bits == 32) {
        if (b == 0xff) return g != 0xff00 || r != 0xff0000 ? 0 : a == 0 ? 0x16 : a == 0xff000000u ? 0x15 : 0;   /* X8R8G8B8, A8R8G8B8 */
        if (b == 0x3ff00000u) return g == 0xffc00 && r == 0x3ff && a == 0xc0000000u ? 0x1f : 0;                 /* A2B10G10R10 */
        return b == 0 && g == 0xffff0000u && r == 0xffff && a == 0 ? 0x22 : 0;                                  /* G16R16 */
    }
    if (bits == 24) return b == 0xff && g == 0xff00 && r == 0xff0000 && a == 0 ? 0x14 : 0;                      /* R8G8B8 */
    if (bits != 16) return 0;
    if (b == 0xff) return g == 0xff && r == 0xff && a == 0xff00 ? 0x33 : 0;                                     /* A8L8 */
    if (b == 0x1f) {
        if (g == 0x7e0) return r == 0xf800 && a == 0 ? 0x17 : 0;                                                /* R5G6B5 */
        if (g != 0x3e0 || r != 0x7c00) return 0;
        return a == 0 ? 0x18 : a == 0x8000 ? 0x19 : 0;                                                          /* X1R5G5B5, A1R5G5B5 */
    }
    if (b == 0xf) return g != 0xf0 || r != 0xf00 ? 0 : a == 0xf000 ? 0x1a : a == 0 ? 0x1e : 0;                  /* A4R4G4B4, X4R4G4B4 */
    if (b == 3) return g == 0x1c && r == 0xe0 && a == 0xff00 ? 0x1d : 0;                                        /* A8R3G3B2 */
    return 0;
}

/* FUN_00499718: a BITMAPINFOHEADER (or longer), the palette or masks, the rows. The rows are never checked against `size`: only
 * that header and palette fit. Top-down bitmaps of 8 bits and more are not copied, the image points into the file */
uint32_t dx_image_load_dib(dx_image *self, uint32_t data, uint32_t size)
{
    if (size < 0x28) return DX_E_FAIL;
    const uint32_t header = W(data);
    if (header < 0x28) return DX_E_FAIL;
    const uint32_t width = W(data + 4);
    const uint32_t height = I(data + 8) > 0 ? W(data + 8) : 0u - W(data + 8);
    const uint16_t depth = H(data + 0xe);
    uint32_t colours = W(data + 0x20);
    if (depth <= 8 && colours == 0) colours = 1u << (depth & 31);
    const uint32_t offset = header + colours * 4;        /* of the pixels; wraps */
    if (offset > size) return DX_E_FAIL;
    if (H(data + 0xc) != 1) return DX_E_FAIL;
    if (I(data + 8) < 0 && W(data + 0x10) != 0 && W(data + 0x10) != 3) return DX_E_FAIL;
    uint32_t format, bits;
    if (W(data + 0x10) <= 2) {                           /* RGB, RLE8, RLE4: the bit count alone */
        bits = H(data + 0xe);
        if (bits == 1 || bits == 4 || bits == 8) format = 0x29;      /* P8 */
        else if (bits == 16) format = 0x18;
        else if (bits == 24) format = 0x14;
        else if (bits == 32) format = 0x16;
        else return DX_E_FAIL;
    } else if (W(data + 0x10) == 3) {                    /* BITFIELDS */
        uint32_t red, green, blue, alpha;
        if (header < 0x6c) {                             /* three masks behind the header, wherever the file ends */
            alpha = 0;
            blue = W(data + header + 8);
            green = W(data + header + 4);
            red = W(data + header);
        } else {
            alpha = W(data + 0x34);
            blue = W(data + 0x30);
            green = W(data + 0x2c);
            red = W(data + 0x28);
        }
        bits = H(data + 0xe);
        format = masked_format(bits, red, green, blue, alpha);
        if (format == 0) return DX_E_FAIL;
    } else {
        return 0x80004001u;                              /* E_NOTIMPL */
    }
    if (self->load_pixels != 0 && format == 0x29) {
        uint32_t n = W(data + 0x20);
        if (n == 0) n = 1u << (bits & 31);
        self->owns_palette = 1;
        const uint32_t palette = NEW(0x499a61, 0x400);
        self->palette = palette;
        if (palette == 0) return DX_E_OUTOFMEMORY;
        uint32_t from = W(data) + data;
        for (uint32_t i = 0; i < n; i++, from += 4) {    /* BGRx -> PALETTEENTRY; a count over 256 runs off the 0x400 bytes */
            B(self->palette + 4 * i) = B(from + 2);
            B(self->palette + 4 * i + 1) = B(from + 1);
            B(self->palette + 4 * i + 2) = B(from);
            B(self->palette + 4 * i + 3) |= 0xff;
        }
        for (uint32_t i = n; i < 0x100; i++) {
            B(self->palette + 4 * i) |= 0xff;
            B(self->palette + 4 * i + 1) |= 0xff;
            B(self->palette + 4 * i + 2) |= 0xff;
            B(self->palette + 4 * i + 3) |= 0xff;
        }
    }
    const uint32_t count = H(data + 0xe);
    uint32_t row, stride;                                /* bytes of a row here and in the file */
    if (count == 1) {
        row = width;
        stride = (width + 7) >> 3;
    } else if (count == 4) {
        row = width;
        stride = (width + 1) >> 1;
    } else {
        row = (count >> 3) * width;
        stride = row;
    }
    stride = (stride + 3) & ~3u;
    self->format = format;
    self->width = width;
    self->pitch = (row + 3) & ~3u;
    self->slice_pitch = 0;
    self->height = height;
    self->depth = 1;
    if (self->load_pixels == 0) return 0;
    if (I(data + 8) < 0 && H(data + 0xe) >= 8) {
        self->owns_pixels = 0;
        self->pixels = offset + data;
        return 0;
    }
    self->owns_pixels = 1;
    const uint32_t rows = NEW(0x499b79, self->pitch * height);
    self->pixels = rows;
    if (rows == 0) return DX_E_OUTOFMEMORY;
    uint32_t src = offset + data, at, step;
    if (I(data + 8) >= 0) {                              /* bottom-up: the file's first row goes last */
        step = 0u - self->pitch;
        at = (height - 1) * self->pitch + rows;
    } else {
        step = self->pitch;
        at = rows;
    }
    const uint32_t end = self->pitch * height + rows;
    const uint32_t compression = W(data + 0x10);
    if (compression == 2 || compression == 1) {
        unpack_rle(self, rows, at, src, compression == 2);
    } else if (H(data + 0xe) == 1) {
        for (; at >= rows && at < end; at += step, src += stride)
            for (uint32_t x = 0; x < width; x++) B(at + x) = (B(src + (x >> 3)) >> (7 - (x & 7))) & 1;
    } else if (H(data + 0xe) == 4) {
        for (; at >= rows && at < end; at += step, src += stride)
            for (uint32_t x = 0; x < width; x++) {
                const uint8_t v = B(src + (x >> 1));
                B(at + x) = x & 1 ? v & 0xf : v >> 4;
            }
    } else {
        for (; at >= rows && at < end; at += step, src += stride) movs(at, src, row);
    }
    return 0;
}

/* FUN_0049b134: a BITMAPFILEHEADER before a DIB. Its size field may say less than the file's length, not more; where it says the
 * pixels are is not read */
uint32_t dx_image_load_bmp(dx_image *self, uint32_t data, uint32_t size)
{
    if (size < 14 || H(data) != 0x4d42 || W(data + 2) > size) return DX_E_FAIL;
    return read2(0x49b155, 0x499718u, self, data + 14, size - 14);
}

/* ---- TGA ---- */
/* FUN_0049a0e0: types 1 2 3 and their run length coded 9 10 11. A top-down, left-to-right file without runs is not copied, the
 * image points into it. A run may cross a line's end: it goes on beside the line, out of the buffer on the last one */
uint32_t dx_image_load_tga(dx_image *self, uint32_t data, uint32_t size)
{
    if (size < 0x12) return DX_E_FAIL;
    const uint8_t has_map = B(data + 1);
    if (has_map & 0xfe) return DX_E_FAIL;
    const uint32_t type = B(data + 2);
    if (type & 0xfffffff4u) return DX_E_FAIL;
    if (H(data + 0xc) == 0 || H(data + 0xe) == 0) return DX_E_FAIL;
    const uint32_t entry_bits = B(data + 7);
    uint32_t map_format = 0;
    const uint32_t entry = (entry_bits + 7) >> 3;
    if (has_map != 0) {
        if (entry_bits == 15) map_format = 0x18;         /* X1R5G5B5 */
        else if (entry_bits == 16) map_format = 0x19;    /* A1R5G5B5 */
        else if (entry_bits == 24) map_format = 0x14;
        else if (entry_bits == 32) map_format = 0x15;
        else return DX_E_FAIL;
    }
    const uint32_t pixel_bits = B(data + 0x10);
    const uint32_t bytes = (pixel_bits + 7) >> 3;
    uint32_t format;
    if ((type & 3) == 1) {                               /* paletted */
        if (B(data + 1) == 0) return DX_E_FAIL;
        if (B(data + 0x10) != 8) return DX_E_FAIL;
        format = 0x29;
    } else if ((type & 3) == 2) {                        /* true colour */
        if (pixel_bits == 15) format = 0x18;
        else if (pixel_bits == 16) format = 0x19;
        else if (pixel_bits == 24) format = 0x14;
        else if (pixel_bits == 32) format = 0x15;
        else return DX_E_FAIL;
    } else if ((type & 3) == 3) {                        /* grey */
        if (B(data + 0x10) != 8) return DX_E_FAIL;
        format = 0x32;                                   /* L8 */
    } else {
        return DX_E_FAIL;
    }
    const uint8_t descriptor = B(data + 0x11);
    const int top_down = (descriptor & 0x20) != 0;
    const int left_to_right = (descriptor & 0x10) == 0;
    const uint32_t runs = type & 8;
    const uint32_t id = B(data);
    size -= 0x12;
    if (size < id) return DX_E_FAIL;
    size -= id;
    uint32_t src = id + data + 0x12;
    const uint32_t entries = H(data + 5);
    const uint32_t map_bytes = entries * entry;          /* skipped whether the file has a map or not */
    if (size < map_bytes) return DX_E_FAIL;
    if (self->load_pixels != 0 && format == 0x29) {
        if ((int32_t)(H(data + 3) + entries) > 0x100) return DX_E_FAIL;
        const uint32_t palette = NEW(0x49a284, 0x400);
        self->palette = palette;
        if (palette == 0) return DX_E_OUTOFMEMORY;
        self->owns_palette = 1;
        memset(AT(palette), 0xff, 0x400);
        uint32_t from = src;
        uint32_t to = self->palette + 4 * H(data + 3);
        const uint32_t to_end = to + 4 * H(data + 5);
        while (to < to_end) {
            uint32_t r, g, b, a = 0xff;
            if (map_format == 0x14) {
                r = B(from + 2);
                g = B(from + 1);
                b = B(from);
                from += 3;
            } else if (map_format == 0x15) {
                const uint32_t v = W(from);
                a = v >> 24;
                g = (v >> 8) & 0xff;
                r = (v >> 16) & 0xff;
                b = v & 0xff;
                from += 4;
            } else {                                     /* 5 bits a channel, the top ones repeated below */
                const uint32_t v = H(from);
                if (map_format == 0x19) a = (v >> 15) * 0xff;
                r = (v >> 10) & 0x1f;
                g = (v >> 5) & 0x1f;
                b = v & 0x1f;
                r = r >> 2 | r << 3;
                g = g >> 2 | g << 3;
                b = b >> 2 | b << 3;
                from += 2;
            }
            B(to + 2) = (uint8_t)b;
            B(to + 3) = (uint8_t)a;
            B(to) = (uint8_t)r;
            B(to + 1) = (uint8_t)g;
            to += 4;
        }
    }
    const uint32_t wide = H(data + 0xc);
    size -= map_bytes;
    src += map_bytes;
    const uint32_t total = (uint32_t)H(data + 0xe) * wide * bytes;   /* wraps */
    self->format = format;
    self->pixels = src;
    self->pitch = H(data + 0xc) * bytes;
    self->slice_pitch = 0;
    self->width = H(data + 0xc);
    self->height = H(data + 0xe);
    self->depth = 1;
    if (self->load_pixels == 0) return 0;
    if (runs == 0 && top_down && left_to_right) {
        if (size < total) return DX_E_FAIL;
        self->pixels = src;
        self->owns_pixels = 0;
        return 0;
    }
    const uint32_t rows = NEW(0x49a45f, total);
    self->pixels = rows;
    if (rows == 0) return DX_E_OUTOFMEMORY;
    self->owns_pixels = 1;
    uint32_t line = top_down ? rows : (H(data + 0xe) - 1u) * self->pitch + rows;
    for (uint32_t y = 0; y < H(data + 0xe); y++) {
        uint32_t to = left_to_right ? line : self->pitch - bytes + line;
        for (uint32_t x = 0; x < H(data + 0xc);) {
            uint32_t n, run = 0;
            if (runs != 0) {
                if (size < 1) return DX_E_FAIL;
                const uint32_t packet = B(src);
                run = packet & 0x80;
                n = (packet & 0x7f) + 1;
                src++;
                size--;
            } else {
                n = H(data + 0xc);                       /* a whole line */
            }
            x += n;
            for (; n != 0; n--) {
                if (size < bytes) return DX_E_FAIL;
                movs(to, src, bytes);
                if (run == 0) {
                    src += bytes;
                    size -= bytes;
                }
                to = left_to_right ? to + bytes : to - bytes;
            }
            if (run != 0) {
                src += bytes;
                size -= bytes;
            }
        }
        line = top_down ? line + self->pitch : line - self->pitch;
    }
    return 0;
}

/* ---- PPM ---- */
/* FUN_0049a587: P3 (text) or P6 into X8R8G8B8, scaled by 255 / maxval; the pixels are read whether wanted or not. A comment that
 * runs to the end of the file, and a P6 whose length is no multiple of 3 pixels' bytes, take `size` below zero: the reader goes on
 * past the file */
uint32_t dx_image_load_ppm(dx_image *self, uint32_t data, uint32_t size)
{
    if (size < 2) return DX_E_FAIL;
    if (B(data) != 'P') return DX_E_FAIL;
    const int text = B(data + 1) == '3';
    if (!text && B(data + 1) != '6') return DX_E_FAIL;
    uint32_t p = data + 2;
    size -= 2;
    uint32_t value = 0, state = 0, wide = 0, maxval = 0xff, to = 0, end = 0;
    if (size == 0) return DX_E_FAIL;
    do {
        if (!text && state == 3) {                   /* the bytes of a P6: one CR, then one byte of any value, go first */
            if (maxval > 0xff) return DX_E_FAIL;
            if (size > 1 && B(p) == '\r') {
                p++;
                size--;
            }
            p++;
            size--;
            if (size != 0) {
                while (to < end) {
                    const uint32_t r = B(p) * 0xffu / maxval;
                    p += 3;
                    const uint32_t g = B(p - 2) * 0xffu / maxval;
                    const uint32_t b = B(p - 1) * 0xffu / maxval;
                    W(to) = ((r | 0xffffff00u) << 8 | g) << 8 | b;
                    to += 4;
                    size -= 3;
                    if (size == 0) break;
                }
            }
            return to != end ? DX_E_FAIL : 0;
        }
        if (gc1(0x49a607, 0x4c40d5u, B(p)) != 0) {       /* _isspace */
            p++;
            size--;
        } else if (B(p) == '#') {
            if (size != 0) {
                while (B(p) != '\n') {
                    p++;
                    if (--size == 0) break;
                }
            }
            p++;
            size--;
        } else {
            while (size != 0) {
                if (gc1(0x49a63e, 0x4c40d5u, B(p)) != 0) break;                      /* _isspace */
                if (gc1(0x49a64c, 0x4c40adu, B(p)) == 0) return DX_E_FAIL;           /* _isdigit */
                value = B(p) + value * 10 - '0';
                p++;
                size--;
            }
            switch (state) {
            case 0:
                wide = value;
                if (value == 0) return DX_E_FAIL;
                break;
            case 1: {
                if (value == 0) return DX_E_FAIL;
                const uint32_t bytes = value * wide * 4;                             /* wraps */
                const uint32_t rows = NEW(0x49a711, bytes);
                self->pixels = rows;
                if (rows == 0) return DX_E_OUTOFMEMORY;
                end = rows + bytes;
                to = rows;
                self->slice_pitch = 0;
                self->owns_pixels = 1;
                self->format = 0x16;
                self->pitch = wide * 4;
                self->width = wide;
                self->height = value;
                self->depth = 1;
                break;
            }
            case 2:
                maxval = value;
                if (value == 0) return DX_E_FAIL;
                break;
            case 3:                                      /* R, G, B of one pixel: values over maxval spill into the next channel */
                if (to >= end) return DX_E_FAIL;
                W(to) = (value * 0xffu / maxval | 0xffffff00u) << 16;
                break;
            case 4:
                W(to) |= value * 0xffu / maxval << 8;
                break;
            case 5:
                W(to) |= value * 0xffu / maxval;
                to += 4;
                if (to == end) return 0;
                state = 2;
                break;
            }
            state++;
        }
        value = 0;
    } while (size != 0);
    return DX_E_FAIL;
}

/* ---- DDS ---- */
#define DDS_FORMATS 0x533d68u                            /* rows of 9 dwords: D3DFORMAT, then DDS_PIXELFORMAT less its size's use */
#define FOURCC(a, b, c, d) ((uint32_t)(a) | (uint32_t)(b) << 8 | (uint32_t)(c) << 16 | (uint32_t)(d) << 24)

/* the row of DDS_FORMATS the header's pixel format is: the fields its flags name must be equal. The terminator if none */
static uint32_t dds_format(uint32_t header)
{
    uint32_t row = DDS_FORMATS;
    while (W(row) != 0) {
        const uint32_t flags = W(row + 8);
        if (W(header + 0x48) == 0x20 && W(header + 0x4c) == flags
            && (!(flags & 4) || W(header + 0x50) == W(row + 0xc))
            && (!(flags & 0xc4462) || W(header + 0x54) == W(row + 0x10))
            && (!(flags & 0xe4040) || W(header + 0x58) == W(row + 0x14))
            && (!(flags & 0xc4440) || W(header + 0x5c) == W(row + 0x18))
            && (!(flags & 0xc4040) || W(header + 0x60) == W(row + 0x1c))
            && (!(flags & 0x80003) || W(header + 0x64) == W(row + 0x20)))
            break;
        row += 0x24;
    }
    return row;
}

/* FUN_0049adf3: all faces and mip levels, none copied: the images point into the file and own nothing, whether pixels are wanted or
 * not. The header's own size is not read; a cube map needs all six faces */
uint32_t dx_image_load_dds(dx_image *self, uint32_t data, uint32_t size)
{
    if (size < 4 || W(data) != FOURCC('D', 'D', 'S', ' ')) return DX_E_FAIL;
    size -= 4;
    const uint32_t header = data + 4;
    if (size < 0x7c) return DX_E_FAIL;
    size -= 0x7c;
    uint32_t at = header + 0x7c;
    self->width = W(header + 0xc);
    self->height = W(header + 8);
    self->depth = B(header + 6) & 0x80 ? W(header + 0x14) : 1;       /* DDSD_DEPTH */
    if (self->depth == 0) self->depth = 1;
    const uint32_t cube = W(header + 0x6c) & 0xfc00;
    uint32_t faces;
    if (cube == 0xfc00) faces = 6;
    else if (cube == 0) faces = 1;
    else return DX_E_FAIL;
    uint32_t mips = W(header + 0x18);
    if (mips == 0) mips = 1;
    const uint32_t format = W(dds_format(header));
    if (format == 0) return DX_E_FAIL;
    const uint32_t descriptor = gc1(0x49af4a, 0x493302u, format);
    if (B(header + 6) & 0x80) self->resource_type = 4;               /* volume texture */
    else self->resource_type = faces == 6 ? 5 : 3;                   /* cube texture, texture */
    uint32_t palette = 0;
    if (W(descriptor + 4) == 1) {
        if (size < 0x400) return DX_E_FAIL;
        palette = at;
        at += 0x400;
        size -= 0x400;
    }
    dx_image *head = self;                                           /* the current face's first level */
    for (uint32_t face = 0; face < faces; face++) {
        uint32_t w = self->width, h = self->height, d = self->depth;
        if (face != 0) {
            const uint32_t memory = NEW(0x49afc8, 0x54);
            if (memory == 0) return DX_E_OUTOFMEMORY;
            dx_image *next = dx_image_ctor(IMG(memory));
            head->next_face = P(next);
            head = next;
        }
        dx_image *image = head;
        for (uint32_t mip = 0; mip < mips; mip++) {
            if (mip != 0) {
                const uint32_t memory = NEW(0x49b009, 0x54);
                if (memory == 0) return DX_E_OUTOFMEMORY;
                dx_image *next = dx_image_ctor(IMG(memory));
                image->next_mip = P(next);
                image = next;
            }
            uint32_t pitch, slice;
            if (format == FOURCC('D', 'X', 'T', '1')) {
                pitch = ((w + 3) >> 2) << 3;
                slice = ((h + 3) >> 2) * pitch;
            } else if (format == FOURCC('D', 'X', 'T', '2') || format == FOURCC('D', 'X', 'T', '3') || format == FOURCC('D', 'X', 'T', '4') || format == FOURCC('D', 'X', 'T', '5')) {
                pitch = ((w + 3) >> 2) << 4;
                slice = ((h + 3) >> 2) * pitch;
            } else if (format == FOURCC('U', 'Y', 'V', 'Y') || format == FOURCC('Y', 'U', 'Y', '2')) {
                pitch = ((w + 1) >> 1) << 2;
                slice = pitch * h;
            } else {
                pitch = (W(descriptor + 8) >> 3) * w;
                slice = pitch * h;
            }
            image->owns_pixels = 0;
            image->owns_palette = 0;
            const uint32_t total = slice * d;
            image->format = format;
            image->pitch = pitch;
            image->pixels = at;
            image->depth = d;
            image->slice_pitch = slice;
            image->width = w;
            image->height = h;
            image->palette = palette;
            if (size < total) return DX_E_FAIL;
            at += total;
            size -= total;
            if (w != 1) w >>= 1;
            if (h != 1) h >>= 1;
            if (d != 1) d >>= 1;
        }
    }
    return 0;
}

/* ---- PNG ---- */
/* FUN_004aa0b2 */
int32_t dx_png_sig_cmp(uint32_t sig, uint32_t start, uint32_t count)
{
    if (count > 8) count = 8;
    else if (count < 1) return 0;                        /* so a file of no bytes is a PNG */
    if (start > 7) return 0;
    if (start + count > 8) count = 8 - start;
    const uint8_t *a = AT(sig + start), *b = AT(0x4d99a4u + start);
    for (uint32_t i = 0; i < count; i++)
        if (a[i] != b[i]) return a[i] < b[i] ? -1 : 1;
    return 0;
}

/* pow(i / 255, exponent) * 255 + 0.5, chopped, by the CRT's __CIpow (arguments on the x87 stack: x below, y on top) */
static uint8_t gamma_entry(int32_t i, float exponent)
{
    const double *byte_part = (const double *)(const void *)AT(0x4d7e48u), *whole = (const double *)(const void *)AT(0x4d7e40u),
                 *half = (const double *)(const void *)AT(0x4d7e38u);
    long double r;
    uint32_t fn = 0x4c4230u;                             /* __CIpow */
    __asm__ volatile("fildl %2\n\tfmull %3\n\tflds %4\n\tcall *%1\n\tfmull %5\n\tfaddl %6"
                     : "=t"(r), "+a"(fn)
                     : "m"(i), "m"(*byte_part), "m"(exponent), "m"(*whole), "m"(*half)
                     : "ecx", "edx", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)", "memory", "cc");
    return (uint8_t)(int32_t)(int64_t)r;                 /* __ftol */
}

/* FUN_0049a85d: libpng 1.0.5 into new[] rows, everything it is told to made 8 bits or more, BGR. A palette goes through the file's
 * gamma where it has one. Every local stays where retail has it in its frame: their addresses go to libpng, and the three it frees
 * are read back after a longjmp. A real PNG leaves the port's jump buffer, not retail's, in the (freed) png struct */
uint32_t dx_image_load_png(dx_image *self, uint32_t data, uint32_t size)
{
    uint8_t *frame = (uint8_t *)g_gate.buf(0x49a85du);   /* retail's EBP - 0x154 */
    uint8_t *ebp = frame + 0x154;
#define L(off) (*(volatile uint32_t *)(ebp - (off)))
#define ADDR(off) P(ebp - (off))
    uint8_t *gamma = frame;                              /* [0x100] */
    uint32_t rc;
    port_mark mark;
    dx_jmp_regs back;
    L(0x04) = 0;                                         /* png_struct * */
    L(0x08) = 0;                                         /* png_info * */
    L(0x1c) = 0;                                         /* the row pointers */
    if (dx_png_sig_cmp(data, 0, size) != 0) return DX_E_FAIL;
    L(0x04) = gc4(0x49a89e, 0x4a7d60u, 0x4d7e60u /* "1.0.5" */, 0, 0x49a850u, 0x49a85cu);
    if (L(0x04) == 0) goto no_memory;
    L(0x08) = gc1(0x49a8b2, 0x4aa1b7u, L(0x04));
    if (L(0x08) == 0) goto no_memory;
    g_gate.mark(&mark);
    if (dx_setjmp((uint32_t *)AT(L(0x04)), &back) != 0) {
        g_gate.unwind(&mark);
        W(0x536f8cu) = 0x49a8ccu;                        /* _longjmp's note for a debugger, as it reads after retail's own setjmp: */
        W(0x536f90u) = data;                             /* where it went, the word above that frame's return address, the frame */
        W(0x536f94u) = P(ebp);
        goto failed;
    }
    L(0x44) = data;                                      /* what 0x49a80d reads from: a pointer and what is left */
    L(0x40) = size;
    gc3(0x49a8ee, 0x4aa073u, L(0x04), ADDR(0x44), 0x49a80du);
    gc2(0x49a8f9, 0x4a7e63u, L(0x04), L(0x08));
    {
        const uint32_t a[9] = { L(0x04), L(0x08), ADDR(0x30), ADDR(0x18), ADDR(0x24), ADDR(0x2c), 0, 0, 0 };
        gcn(0x49a917, 0x4a8628u, 9, a);                  /* width, height, bit depth, colour type */
    }
    {
        const uint32_t color = L(0x2c);
        if (color == 0) self->format = 0x32;             /* L8 */
        else if (color == 2) self->format = 0x14;        /* R8G8B8 */
        else if (color == 3) self->format = 0x29;        /* P8 */
        else if (color == 4) self->format = 0x33;        /* A8L8 */
        else if (color == 6) self->format = 0x15;        /* A8R8G8B8 */
    }
    if (L(0x24) == 16) {
        gc1(0x49a970, 0x4a879cu, L(0x04));
        if (self->format == 0x14) self->format = FOURCC(' ', 'R', '1', '6');     /* D3DX's own names for 16 bits a channel */
        else if (self->format == 0x15) self->format = FOURCC('A', 'R', '1', '6');
        else if (self->format == 0x32) self->format = FOURCC(' ', 'L', '1', '6');
        else if (self->format == 0x33) self->format = FOURCC('A', 'L', '1', '6');
        else return DX_E_FAIL;                           /* with libpng's two structs left behind */
    }
    if ((int32_t)L(0x24) < 8) gc1(0x49a9b1, 0x4a87aeu, L(0x04));
    if (L(0x2c) == 0 && (int32_t)L(0x24) < 8) gc1(0x49a9c6, 0x4a894fu, L(0x04));
    if (gc3(0x49a9d6, 0x4a85fdu, L(0x04), L(0x08), ADDR(0x38)) != 0) {
        gc3(0x49a9eb, 0x4a9fb0u, L(0x04), L(0x08), L(0x38));
    } else if (gc3(0x49a9ff, 0x4a85d4u, L(0x04), L(0x08), ADDR(0x54)) != 0) {
        union { double d; uint32_t half[2]; } file_gamma;
        file_gamma.half[0] = L(0x54);
        file_gamma.half[1] = L(0x50);
        __asm__ volatile("fldl %0\n\tfstpl %0" : "+m"(file_gamma.d));       /* `fld` / `fstp`, a signalling NaN made quiet */
        gc5(0x49aa21, 0x4a8919u, L(0x04), 0x9999999au, 0x40019999u /* 2.2 */, file_gamma.half[0], file_gamma.half[1]);
    }
    if (self->format != 0x29 && gc3(0x49aa36, 0x4a858eu, L(0x04), L(0x08), 0x10) != 0) {    /* a tRNS chunk becomes alpha */
        gc1(0x49aa45, 0x4a894fu, L(0x04));
        if (self->format == 0x14) self->format = 0x15;
        else if (self->format == 0x32) self->format = 0x33;
        else if (self->format == FOURCC(' ', 'L', '1', '6')) self->format = FOURCC('A', 'L', '1', '6');
        else if (self->format == FOURCC(' ', 'R', '1', '6')) self->format = FOURCC('A', 'R', '1', '6');
    }
    if (self->format == 0x14 || self->format == FOURCC(' ', 'R', '1', '6') || self->format == 0x15 || self->format == FOURCC('A', 'R', '1', '6'))
        gc1(0x49aa96, 0x4a8793u, L(0x04));
    if (self->format == 0x14) {
        gc3(0x49aaad, 0x4a87e0u, L(0x04), 0xff, 1);
        self->format = 0x16;
    }
    gc2(0x49aac1, 0x4a7fd6u, L(0x04), L(0x08));
    switch (self->format) {                              /* the channels libpng must now deliver; another format leaves it as it lay */
    case 0x32: case 0x29: case FOURCC(' ', 'L', '1', '6'): L(0x0c) = 1; break;
    case 0x33: case FOURCC('A', 'L', '1', '6'): L(0x0c) = 2; break;
    case 0x14: case FOURCC(' ', 'R', '1', '6'): L(0x0c) = 3; break;
    case 0x15: case 0x16: case FOURCC('A', 'R', '1', '6'): L(0x0c) = 4; break;
    }
    if (L(0x0c) != (uint8_t)gc2(0x49aaf5, 0x4a85beu, L(0x04), L(0x08))) goto failed;
    self->width = L(0x30);
    self->height = L(0x18);
    self->depth = 1;
    {
        const uint32_t pitch = gc2(0x49ab4e, 0x4a85a8u, L(0x04), L(0x08));
        self->pitch = pitch;
        self->slice_pitch = 0;
        if (self->load_pixels == 0) goto loaded;
        const uint32_t pixels = NEW(0x49ab6b, pitch * L(0x18));
        self->pixels = pixels;
        if (pixels == 0) goto no_memory;
    }
    {
        const uint32_t n = L(0x18) << 2;
        self->owns_pixels = 1;
        L(0x1c) = NEW(0x49ab86, n);
        if (L(0x1c) == 0) goto no_memory;
    }
    for (uint32_t y = 0; y < L(0x18); y++) W(L(0x1c) + 4 * y) = self->pitch * y + self->pixels;
    gc2(0x49abb9, 0x4a839du, L(0x04), L(0x1c));
    if (self->format != 0x29) goto loaded;
    L(0x28) = 0;                                         /* entries with alpha */
    L(0x20) = 0;                                         /* entries */
    if (gc3(0x49abd7, 0x4a858eu, L(0x04), L(0x08), 8) != 0) gc4(0x49abf1, 0x4a86f9u, L(0x04), L(0x08), ADDR(0x10), ADDR(0x20));
    if (gc3(0x49ac01, 0x4a858eu, L(0x04), L(0x08), 0x10) != 0) gc5(0x49ac1c, 0x4a872cu, L(0x04), L(0x08), ADDR(0x3c), ADDR(0x28), 0);
    {
        const float file_g = *(const float *)AT(L(0x04) + 0x130), screen_g = *(const float *)AT(L(0x04) + 0x134);
        if (file_g > 1e-6 && screen_g > 1e-6) {
            const float exponent = (float)(1.0 / ((long double)screen_g * file_g));
            for (int32_t i = 0; i < 0x100; i++) gamma[i] = gamma_entry(i, exponent);
        } else {
            for (uint32_t i = 0; i < 0x100; i++) gamma[i] = (uint8_t)i;
        }
    }
    {
        const uint32_t palette = NEW(0x49acb3, 0x400);
        self->palette = palette;
        if (palette == 0) goto no_memory;
    }
    {
        int32_t i = 0;
        self->owns_palette = 1;
        for (; i < (int32_t)L(0x28); i++) {
            B(self->palette + 4 * i) = gamma[B(L(0x10) + 3 * i)];
            B(self->palette + 4 * i + 1) = gamma[B(L(0x10) + 3 * i + 1)];
            B(self->palette + 4 * i + 2) = gamma[B(L(0x10) + 3 * i + 2)];
            B(self->palette + 4 * i + 3) = B(L(0x3c) + i);
        }
        for (; i < (int32_t)L(0x20); i++) {
            B(self->palette + 4 * i) = gamma[B(L(0x10) + 3 * i)];
            B(self->palette + 4 * i + 1) = gamma[B(L(0x10) + 3 * i + 1)];
            B(self->palette + 4 * i + 2) = gamma[B(L(0x10) + 3 * i + 2)];
            B(self->palette + 4 * i + 3) |= 0xff;
        }
        if (i < 0x100) {
            for (int32_t at = i * 4; at < 0x400; at += 4) {
                B(self->palette + at) |= 0xff;
                B(self->palette + at + 1) |= 0xff;
                B(self->palette + at + 2) |= 0xff;
                B(self->palette + at + 3) |= 0xff;
            }
        }
    }
loaded:
    rc = 0;
    goto done;
no_memory:
    rc = DX_E_OUTOFMEMORY;
    goto done;
failed:
    rc = DX_E_FAIL;
done:
    if (L(0x04) != 0) gc3(0x49add4, 0x4a850du, ADDR(0x04), ADDR(0x08), 0);
    if (L(0x1c) != 0) DELETE(0x49ade4, L(0x1c));
    return rc;
#undef L
#undef ADDR
}

/* ---- the loader ---- */
/* FUN_0049b164: the readers in turn (BMP, PPM, DDS, JPEG, PNG, TGA, DIB), whatever the file is called. A reader that fails leaves
 * its format and sizes for the next; out of memory in one only sends the file on to the next */
uint32_t dx_image_load(dx_image *self, uint32_t data, uint32_t size, uint32_t info, uint32_t load_pixels)
{
    static const uint8_t order[7] = { 0, 5, 4, 1, 3, 2, 6 };         /* D3DXIMAGE_FILEFORMAT */
    uint32_t n = 0;
    for (; n < 7; n++) {
        self->load_pixels = load_pixels;
        self->file_type = order[n];
        self->resource_type = 3;                                     /* D3DRTYPE_TEXTURE */
        uint32_t rc;
        switch (order[n]) {
        case 0: rc = read2(0x49b233, 0x49b134u, self, data, size); break;
        case 1: rc = read2(0x49b224, 0x499e70u, self, data, size); break;
        case 2: rc = read2(0x49b215, 0x49a0e0u, self, data, size); break;
        case 3: rc = read2(0x49b206, 0x49a85du, self, data, size); break;
        case 4: rc = read2(0x49b1f7, 0x49adf3u, self, data, size); break;
        case 5: rc = read2(0x49b1e8, 0x49a587u, self, data, size); break;
        default: rc = read2(0x49b1d9, 0x499718u, self, data, size); break;
        }
        if ((int32_t)rc >= 0) break;
        if (self->pixels != 0 && self->owns_pixels != 0) DELETE(0x49b24b, self->pixels);
        if (self->palette != 0 && self->owns_palette != 0) DELETE(0x49b25e, self->palette);
        if (self->next_mip != 0) gct1(0x49b26d, 0x4996fcu, self->next_mip, 1);
        if (self->next_face != 0) gct1(0x49b27b, 0x4996fcu, self->next_face, 1);
        self->pixels = 0;
        self->palette = 0;
        self->owns_pixels = 0;
        self->owns_palette = 0;
        self->next_mip = 0;
        self->next_face = 0;
    }
    if (n == 7) return 0x88760b59u;                                  /* D3DXERR_INVALIDDATA */
    if (info != 0) {                                                 /* D3DXIMAGE_INFO */
        memset(AT(info), 0, 28);
        W(info) = self->width;
        W(info + 4) = self->height;
        W(info + 8) = self->depth;
        W(info + 12) = 1;
        W(info + 16) = gc1(0x49b2d8, 0x49347du, self->format);
        W(info + 20) = self->resource_type;
        W(info + 24) = self->file_type;
        for (const uint32_t *next = &self->next_mip; *next != 0; next = &IMG(*next)->next_mip) W(info + 12)++;
    }
    /* every image gets the box that is the whole of it */
    for (dx_image *face = self; face != 0; face = IMG(face->next_face)) {
        dx_image *image = face;
        do {
            image->box.right = image->width;
            image->box.bottom = image->height;
            image->box.left = 0;
            image->box.top = 0;
            image->box.front = 0;
            image->box.back = image->depth;
            image = IMG(image->next_mip);
        } while (image != 0);
    }
    return 0;
}
