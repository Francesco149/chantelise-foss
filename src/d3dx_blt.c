/* d3dx_blt.c — src/d3dx_blt.h
 * Rows go from codec to codec as float[4] a pixel (decode: slot 1, encode: slot 2). Sizes are read from the codecs, and all the arithmetic on them is
 * retail's 32 bits: a width of 2^28 makes a row of 0 bytes. */
#include "d3dx_blt.h"
#include "gate.h"
#include "x87.h"
#include <string.h>

#define P(x) ((uint32_t)(uintptr_t)(x))
#define AT(a) ((void *)(uintptr_t)(a))
#define W(a) (*(uint32_t *)(uintptr_t)(a))
#define NEW(site, n) gc1(site, 0x4c2132u, n)                 /* operator new, delete */
#define DELETE(site, p) gc1(site, 0x4c20ecu, p)
#define CODEC(a) ((dx_codec *)AT(a))
#define ROW(site, codec, slot, y, z, row) gct3(site, W(CODEC(codec)->vtable + (slot)), codec, y, z, row)   /* one row out of the source, or into the target */
#define DESTROY(site, codec) gct1(site, W(CODEC(codec)->vtable + CODEC_DTOR), codec, 1)
#define FILTER(blt) ((blt)->filter & 0xff)
#define PIXEL 16u                                            /* float[4] */
typedef long double ld;

/* room for n pixels. The constructor called on each does nothing */
static uint32_t new_pixels(uint32_t site_new, uint32_t site_construct, uint32_t n)
{
    const uint32_t p = NEW(site_new, PIXEL * n);
    if (p != 0) gc4(site_construct, 0x483be3u, p, PIXEL, n, 0x483c8eu);   /* dx_construct */
    return p;
}

/* ---- the object ---- */
/* FUN_0049b339 */
dx_blt *dx_blt_ctor(dx_blt *self)
{
    self->target = 0;
    self->source = 0;
    return self;
}
/* FUN_0049b343: the two codecs, the target's first; the pointers stay */
void dx_blt_dtor(dx_blt *self)
{
    if (self->target != 0) DESTROY(0x49b351, self->target);
    if (self->source != 0) DESTROY(0x49b35e, self->source);
}

/* ---- 2 x 2 boxes of four bytes a pixel ---- */
/* FUN_0049bc82: each byte of a pixel of the target is the mean of four, rounded (a half goes up). Two bytes at a time in one register: the second and fourth
 * shifted down first and their low bits put back from the sum of the first and third. An odd width reads one pixel past each row, an odd height one row
 * past the picture */
uint32_t dx_box2x2_c(uint32_t target, uint32_t source, uint32_t width, uint32_t height, uint32_t pitch, uint32_t target_pitch)
{
    const uint32_t end = height * pitch + source;
    for (uint32_t row = source; row < end; row += 2 * pitch, target += target_pitch) {
        const uint32_t stop = row + 4 * width;
        if (row >= stop) continue;
        uint32_t out = target;
        for (uint32_t n = ((stop - row - 1) >> 3) + 1, in = row; n != 0; n--, in += 8, out += 4) {
            const uint32_t a = W(in), b = W(in + 4), c = W(in + pitch), d = W(in + pitch + 4);
            const uint32_t upper = ((a >> 2) & 0xffc03fc0u) + ((c >> 2) & 0xffc03fc0u) + ((d >> 2) & 0xffc03fc0u) + ((b >> 2) & 0xffc03fc0u) - 0x7fff80u;
            const uint32_t lows = ((a & 0x00ff00ffu) + (c & 0x00ff00ffu) + (d & 0x00ff00ffu) + (b & 0x00ff00ffu) + 0x20002u) >> 2;
            const uint32_t rest = 0x800080u + ((a >> 2) & 0x3fc03fc0u) + ((c >> 2) & 0x3fc03fc0u) + ((d >> 2) & 0x3fc03fc0u) + ((b >> 2) & 0x3fc03fc0u);
            W(out) = ((upper ^ lows) & 0x00ff00ffu) ^ rest;
        }
    }
    return 0;
}
static void emms(void)
{
    __asm__ volatile("emms" : : : "memory", "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}
/* FUN_0049bec1: the same mean with MMX, 4 pixels of two rows into 2: all 32 bytes are read before the 8 are written. A width that is no multiple of 4 goes
 * to the C one. Here the ends of the loops are compared as signed numbers. The x87 registers are left empty (emms), also before the first row */
uint32_t dx_box2x2_mmx(uint32_t target, uint32_t source, uint32_t width, uint32_t height, uint32_t pitch, uint32_t target_pitch)
{
    if ((width & 3) != 0) return gcn(0x49bedf, 0x49bc82u, 6, (uint32_t[]){ target, source, width, height, pitch, target_pitch });
    const uint32_t end = height * pitch + source, bytes = width << 2;
    emms();
    for (uint32_t row = source; (int32_t)row < (int32_t)end; row += 2 * pitch, target += target_pitch)
        for (uint32_t in = row, out = target; (int32_t)in < (int32_t)(row + bytes); in += 16, out += 8) {
            uint8_t from[4][8], to[8];
            memcpy(from[0], AT(in), 8);                      /* two pixels each: the row, the one below; then the next two */
            memcpy(from[1], AT(in + pitch), 8);
            memcpy(from[2], AT(in + 8), 8);
            memcpy(from[3], AT(in + pitch + 8), 8);
            for (uint32_t k = 0; k < 4; k++) {
                to[k] = (uint8_t)((from[0][k] + from[0][k + 4] + from[1][k] + from[1][k + 4] + 2) >> 2);
                to[k + 4] = (uint8_t)((from[2][k] + from[2][k + 4] + from[3][k] + from[3][k + 4] + 2) >> 2);
            }
            memcpy(AT(out), to, 8);
        }
    emms();
    return 0;
}
/* FUN_0049bfd7: what the pointers for the box filters hold at first. It asks for MMX, puts both filters' addresses into them (the second is the other
 * formats': MMX has one only, so both get it) and goes on into the first */
uint32_t dx_box2x2_choose(uint32_t target, uint32_t source, uint32_t width, uint32_t height, uint32_t pitch, uint32_t target_pitch)
{
    if (gc0(0x49bfda, 0x49465cu) != 0) {                     /* dx_use_mmx */
        W(DX_BOX_FILTERS) = 0x49bec1u;
        W(DX_BOX_FILTERS + 4) = 0x49bec1u;
    } else {
        W(DX_BOX_FILTERS) = 0x49bc82u;
        W(DX_BOX_FILTERS + 4) = 0x49bdd9u;
    }
    return gcn(0x49c009, W(DX_BOX_FILTERS), 6, (uint32_t[]){ target, source, width, height, pitch, target_pitch });
}
/* FUN_0049bda8: A8R8G8B8 from the source codec's memory to the target's */
uint32_t dx_blt_box_8888(const dx_blt *blt)
{
    const dx_codec *s = CODEC(blt->source), *t = CODEC(blt->target);
    return gcn(0x49bdce, W(DX_BOX_FILTERS), 6, (uint32_t[]){ t->pixels, s->pixels, s->width, s->height, s->pitch, t->pitch });
}

/* ---- the ways ---- */
/* forward, four bytes at a time and the rest singly: what overlaps is copied as `rep movs` copies it */
static void forward(uint32_t to, uint32_t from, uint32_t n)
{
    uint32_t count = n >> 2;
    __asm__ volatile("rep movsl\n\tmovl %3, %%ecx\n\trep movsb" : "+D"(to), "+S"(from), "+c"(count) : "r"(n & 3) : "memory");
}
/* FUN_0049cc57: the same format and size, no colour key: the bytes. Blocks (not packed: DXT) go to their own. Of a palette only the first 0x400 of its
 * 0x1000 bytes are compared (64 colours of 256): two that differ further on count as the same */
uint32_t dx_blt_copy(const dx_blt *blt)
{
    const dx_codec *s = CODEC(blt->source), *t = CODEC(blt->target);
    if (t->format != s->format || s->key != 0 || t->width != s->width || t->height != s->height || t->depth != s->depth) return DX_E_FAIL;
    if (t->packed == 0) return gct0(0x49ccc7, 0x49baf4u, P(blt));
    if (t->palettised != 0 && memcmp(t->palette, s->palette, 0x400) != 0) return DX_E_FAIL;
    for (uint32_t z = 0; z < t->depth; z++) {
        uint32_t to = t->pixels + t->slice_pitch * z, from = s->pixels + s->slice_pitch * z;
        for (uint32_t y = 0; y < t->height; y++, to += t->pitch, from += s->pitch) forward(to, from, t->row_bytes);
    }
    return 0;
}
/* FUN_0049cd8f: the same size: row by row through floats. Neither the filter nor the formats matter */
uint32_t dx_blt_convert(const dx_blt *blt)
{
    const dx_codec *s = CODEC(blt->source), *t = CODEC(blt->target);
    if (t->width != s->width || t->height != s->height || t->depth != s->depth) return DX_E_FAIL;
    const uint32_t row = new_pixels(0x49cde0, 0x49cdfc, t->width);
    if (row == 0) return DX_E_FAIL;
    for (uint32_t z = 0; z < t->depth; z++)
        for (uint32_t y = 0; y < t->height; y++) {
            ROW(0x49ce35, blt->source, CODEC_DECODE, y, z, row);
            ROW(0x49ce42, blt->target, CODEC_ENCODE, y, z, row);
        }
    DELETE(0x49ce62, row);
    return 0;
}
/* FUN_0049ce80: NONE, no scaling: what both sizes have, from the corner; the rest of the target is transparent black. Right of a narrower source the
 * row holds the zeros it began with, unless a decode wrote further. Without memory the answer is E_FAIL */
uint32_t dx_blt_none(const dx_blt *blt)
{
    if (FILTER(blt) != FILTER_NONE) return DX_E_FAIL;
    const dx_codec *s = CODEC(blt->source), *t = CODEC(blt->target);
    const uint32_t width = t->width > s->width ? t->width : s->width;
    const uint32_t height = t->height < s->height ? t->height : s->height;
    const uint32_t depth = t->depth < s->depth ? t->depth : s->depth;
    const uint32_t row = new_pixels(0x49cef0, 0x49cf0d, width);
    if (row == 0) return DX_E_FAIL;
    const uint32_t black_width = t->width;
    const uint32_t black = new_pixels(0x49cf42, 0x49cf5d, black_width);
    if (black == 0) {
        DELETE(0x49cf7b, row);
        return DX_E_FAIL;
    }
    memset(AT(row), 0, PIXEL * width);
    memset(AT(black), 0, PIXEL * t->width);
    for (uint32_t z = 0; z < depth; z++) {
        for (uint32_t y = 0; y < height; y++) {
            ROW(0x49cfdd, blt->source, CODEC_DECODE, y, z, row);
            ROW(0x49cfec, blt->target, CODEC_ENCODE, y, z, row);
        }
        for (uint32_t y = height; y < t->height; y++) ROW(0x49d00a, blt->target, CODEC_ENCODE, y, z, black);
    }
    for (uint32_t z = depth; z < t->depth; z++)
        for (uint32_t y = 0; y < t->height; y++) ROW(0x49d042, blt->target, CODEC_ENCODE, y, z, black);
    DELETE(0x49d062, row);
    DELETE(0x49d06a, black);
    return 0;
}
/* FUN_0049d082: POINT: the source pixel at x * (source width / target width) in 16.16, rounded down; the same for y and z. A source row is decoded when
 * the whole part of y moves on. A target of no size divides by 0 (not guarded) */
uint32_t dx_blt_point(const dx_blt *blt)
{
    if (FILTER(blt) != FILTER_POINT) return DX_E_FAIL;
    const dx_codec *s = CODEC(blt->source), *t = CODEC(blt->target);
    const uint32_t line = new_pixels(0x49d0b2, 0x49d0cd, s->width);
    if (line == 0) return DX_E_OUTOFMEMORY;
    const uint32_t out = new_pixels(0x49d101, 0x49d11a, t->width);
    if (out == 0) {
        DELETE(0x49d138, line);
        return DX_E_OUTOFMEMORY;
    }
    const uint32_t x_step = (s->width << 16) / t->width;
    const uint32_t y_step = (s->height << 16) / t->height;
    const uint32_t z_step = (s->depth << 16) / t->depth;
    uint32_t z_at = 0;
    for (uint32_t z = 0; z < t->depth; z++, z_at += z_step) {
        uint32_t decoded = ~0u, y_at = 0;
        for (uint32_t y = 0; y < t->height; y++, y_at += y_step) {
            uint32_t x_at = 0;
            if (((decoded ^ y_at) & 0xffff0000u) != 0) {
                ROW(0x49d1d8, blt->source, CODEC_DECODE, y_at >> 16, z_at >> 16, line);
                decoded = y_at;
            }
            for (uint32_t x = 0; x < t->width; x++, x_at += x_step) memcpy(AT(out + PIXEL * x), AT(line + PIXEL * (x_at >> 16)), PIXEL);
            ROW(0x49d227, blt->target, CODEC_ENCODE, y, z, out);
        }
    }
    DELETE(0x49d266, line);
    DELETE(0x49d26e, out);
    return 0;
}

/* the 2 x 2 box of one format straight on the memory, where there is one. Its answer, or E_FAIL for the formats that have none */
static uint32_t box_of_format(const dx_blt *blt, uint32_t format)
{
    switch (format) {
    case 21: return gct0(0x49d397, 0x49bda8u, P(blt));       /* A8R8G8B8: dx_blt_box_8888 */
    case 22: return gct0(0x49d3a0, 0x49c03eu, P(blt));       /* X8R8G8B8 */
    case 23: return gct0(0x49d3a9, 0x49c06fu, P(blt));       /* R5G6B5 */
    case 24: return gct0(0x49d3b2, 0x49c1bfu, P(blt));       /* X1R5G5B5 */
    case 25: return gct0(0x49d3bb, 0x49c2e3u, P(blt));       /* A1R5G5B5 */
    case 26: return gct0(0x49d3c4, 0x49c432u, P(blt));       /* A4R4G4B4 */
    case 27: return gct0(0x49d3cd, 0x49c585u, P(blt));       /* R3G3B2 */
    case 28: case 50: return gct0(0x49d403, 0x49c6c4u, P(blt));   /* A8, L8 */
    case 29: return gct0(0x49d415, 0x49c75fu, P(blt));       /* A8R3G3B2 */
    case 30: return gct0(0x49d40c, 0x49c8abu, P(blt));       /* X4R4G4B4 */
    case 51: return gct0(0x49d3fa, 0x49c9ccu, P(blt));       /* A8L8 */
    case 52: return gct0(0x49d3f1, 0x49cb18u, P(blt));       /* A4L4 */
    }
    return DX_E_FAIL;
}
/* the target pixel out of the four at a (left above), b (right above), c, d (below). What waits in a register and what goes through a float on the way
 * differs from channel to channel */
static void mean_of_four(float *out, const float *a, const float *b, const float *c, const float *d)
{
    const ld two0 = x87_adds(b[0], &a[0]), two1 = x87_adds(b[1], &a[1]);
    const float two2 = (float)x87_adds(b[2], &a[2]), two3 = (float)x87_adds(b[3], &a[3]);
    const float three0 = (float)x87_adds(two0, &c[0]);
    const ld three1 = x87_adds(two1, &c[1]), three2 = x87_adds(two2, &c[2]);
    const float three3 = (float)x87_adds(two3, &c[3]);
    const float four0 = (float)x87_adds(three0, &d[0]), four1 = (float)x87_adds(three1, &d[1]);
    const ld four2 = x87_adds(three2, &d[2]), four3 = x87_adds(three3, &d[3]);
    out[0] = (float)((ld)four0 * 0.25f);
    out[1] = (float)((ld)four1 * 0.25f);
    out[2] = (float)(four2 * 0.25f);
    out[3] = (float)(four3 * 0.25f);
}
/* FUN_0049d286: BOX, without depth: exact halves (rounded down), a side of 1 stays 1. An odd source is cut to an even one in the codec itself, for good.
 * Without dithering, between two of one format and at least 2 x 2, the bytes are filtered straight from memory to memory; if that refuses, or else, through
 * floats. One row high: it serves as both rows */
uint32_t dx_blt_box(const dx_blt *blt)
{
    if (FILTER(blt) != FILTER_BOX) return DX_E_FAIL;
    dx_codec *s = CODEC(blt->source);
    const dx_codec *t = CODEC(blt->target);
    if (t->width != s->width >> 1 && (t->width != 1 || s->width != t->width)) return DX_E_FAIL;
    if (t->height != s->height >> 1 && (t->height != 1 || s->height != t->height)) return DX_E_FAIL;
    if (t->depth != 1 || s->depth != 1) return DX_E_FAIL;
    if (s->width > 1 && (s->width & 1) != 0) {
        s->width &= ~1u;
        s->row_bytes -= s->pixel_bytes;
    }
    if (s->height > 1) s->height &= ~1u;
    if ((blt->filter & FILTER_DITHER) == 0 && s->format == t->format && s->width >= 2 && s->height >= 2 && (int32_t)box_of_format(blt, s->format) >= 0)
        return 0;
    const uint32_t out = new_pixels(0x49d434, 0x49d44f, t->width);
    if (out == 0) return DX_E_OUTOFMEMORY;
    uint32_t rows, below;
    if (s->height == 1) {
        rows = new_pixels(0x49d48b, 0x49d4a4, s->width);
        below = rows;
    } else {
        rows = new_pixels(0x49d4c4, 0x49d4dd, 2 * s->width);
        below = rows + PIXEL * s->width;
    }
    uint32_t r = DX_E_OUTOFMEMORY;
    if (rows != 0) {
        const uint32_t beside = s->width == 1 ? 0 : PIXEL;
        for (uint32_t y = 0; y < t->height; y++) {
            ROW(0x49d55b, blt->source, CODEC_DECODE, 2 * y, 0, rows);
            if (below != rows) ROW(0x49d56e, blt->source, CODEC_DECODE, 2 * y + 1, 0, below);
            for (uint32_t x = 0; x < t->width; x++) {
                float v[4];
                mean_of_four(v, AT(rows + 2 * PIXEL * x), AT(rows + beside + 2 * PIXEL * x), AT(below + 2 * PIXEL * x), AT(below + beside + 2 * PIXEL * x));
                memcpy(AT(out + PIXEL * x), v, PIXEL);
            }
            ROW(0x49d645, blt->target, CODEC_ENCODE, y, 0, out);
        }
        DELETE(0x49d660, rows);
        r = 0;
    }
    DELETE(0x49d66b, out);
    return r;
}

/* ---- the whole ---- */
/* FUN_0049eaf4: from `source` to `target` with a D3DX_FILTER_* (1 .. 5, mirror and dither). The dithering goes into the caller's target side. A codec each,
 * then the ways in turn until one does it: whatever goes wrong in one (also a lack of memory) passes on to the next, and after the last the answer is E_FAIL.
 * The codecs are gone again at the end */
uint32_t dx_blt_run(dx_blt *self, dx_side *target, const dx_side *source, uint32_t filter)
{
    self->target = 0;
    self->source = 0;
    self->filter = filter;
    if ((filter & 0xffff) == 0 || (filter & 0xffff) > 5 || (filter & 0xfff00000u) != 0) return DX_E_INVALIDCALL;
    target->dither = filter & FILTER_DITHER;
    uint32_t r = DX_E_FAIL;
    self->target = gc1(0x49eb35, 0x4a3fe8u, P(target));      /* dx_codec_create */
    if (self->target != 0) {
        self->source = gc1(0x49eb4a, 0x4a3fe8u, P(source));
        if (self->source != 0) {
            r = gct1(0x49eb5e, 0x49fe3du, self->target, self->source);   /* dx_codec_conversion */
            if ((int32_t)r >= 0) {
                if ((int32_t)gct0(0x49eb6b, 0x49cc57u, P(self)) >= 0 || (int32_t)gct0(0x49eb76, 0x49cd8fu, P(self)) >= 0 ||
                    (int32_t)gct0(0x49eb81, 0x49ce80u, P(self)) >= 0 || (int32_t)gct0(0x49eb8c, 0x49d082u, P(self)) >= 0 ||
                    (int32_t)gct0(0x49eb97, 0x49d286u, P(self)) >= 0 || (int32_t)gct0(0x49eba2, 0x49d6a9u, P(self)) >= 0 ||
                    (int32_t)gct0(0x49ebad, 0x49dc3bu, P(self)) >= 0 || (int32_t)gct0(0x49ebb8, 0x49e021u, P(self)) >= 0 ||
                    (int32_t)gct0(0x49ebc3, 0x49e752u, P(self)) >= 0 || (int32_t)gct0(0x49ebce, 0x49b680u, P(self)) >= 0)
                    r = 0;
                else
                    r = DX_E_FAIL;
            }
        }
    }
    if (self->target != 0) {
        DESTROY(0x49ebeb, self->target);
        self->target = 0;
    }
    if (self->source != 0) {
        DESTROY(0x49ebfb, self->source);
        self->source = 0;
    }
    return r;
}
