/* d3dx_filter.c — src/d3dx_filter.h
 * What retail leaves in a register and what it rounds to a float on the way differs from channel to channel, as its compiler had registers to spare:
 * (float) marks each rounding, an ld (long double) has none. */
#include "d3dx_filter.h"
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
#define FILTER(blt) ((blt)->filter & 0xff)
#define WRAPS(blt, mirror) (((blt)->filter & (mirror)) == 0)  /* over an edge is the other edge; else the edge pixel again */
#define PIXEL 16u                                            /* float[4] */
typedef long double ld;

/* room for n pixels. The constructor called on each does nothing */
static uint32_t new_pixels(uint32_t site_new, uint32_t site_construct, uint32_t n)
{
    const uint32_t p = NEW(site_new, PIXEL * n);
    if (p != 0) gc4(site_construct, 0x483be3u, p, PIXEL, n, 0x483c8eu);   /* dx_construct */
    return p;
}

/* ---- BOX ---- */
/* FUN_0049d6a9: the mean of 2 x 2 x 2 pixels. Only for exact halves (rounded down); a side of 1 stays 1, but not in depth. An odd source is cut to an even
 * one in the codec itself, for good. The answer without memory for the first row leaves by itself, so nothing is freed there */
uint32_t dx_box_3d(const dx_blt *blt)
{
    if (FILTER(blt) != FILTER_BOX) return DX_E_FAIL;
    dx_codec *s = CODEC(blt->source);
    const dx_codec *t = CODEC(blt->target);
    if (t->width != s->width >> 1 && (t->width != 1 || s->width != 1)) return DX_E_FAIL;
    if (t->height != s->height >> 1 && (t->height != 1 || s->height != 1)) return DX_E_FAIL;
    if (t->depth != s->depth >> 1) return DX_E_FAIL;
    if (s->width > 1 && (s->width & 1) != 0) {
        s->width &= ~1u;
        s->row_bytes -= s->pixel_bytes;
    }
    if (s->height > 1) s->height &= ~1u;
    if (s->depth > 1) s->depth &= ~1u;
    const uint32_t out = new_pixels(0x49d780, 0x49d79b, t->width);
    if (out == 0) return DX_E_OUTOFMEMORY;
    /* the rows y, z; y, z + 1; y + 1, z; y + 1, z + 1. One row high: the first two serve again */
    uint32_t rows, row[4];
    if (s->height == 1) {
        rows = new_pixels(0x49d7d9, 0x49d7f2, 2 * s->width);
        row[0] = row[2] = rows;
        row[1] = row[3] = rows + PIXEL * s->width;
    } else {
        rows = new_pixels(0x49d82d, 0x49d846, 4 * s->width);
        for (uint32_t i = 0; i < 4; i++) row[i] = rows + PIXEL * s->width * i;
    }
    if (rows != 0) {
        const uint32_t beside = s->width == 1 ? 0 : PIXEL;
        const float *first = AT(row[0] + beside);
        const float *const next[7] = { AT(row[0]), AT(row[1]), AT(row[1] + beside), AT(row[2]), AT(row[2] + beside), AT(row[3]), AT(row[3] + beside) };
        static const uint8_t kept[7] = { 3, 6, 12, 8, 1, 3, 6 };              /* the channels (bits) whose sum stays in a register after each */
        for (uint32_t z = 0; z < t->depth; z++)
            for (uint32_t y = 0; y < t->height; y++) {
                ROW(0x49d8fc, blt->source, CODEC_DECODE, 2 * y, 2 * z, row[0]);
                if (row[1] != row[0]) ROW(0x49d913, blt->source, CODEC_DECODE, 2 * y, 2 * z + 1, row[1]);
                if (row[2] != row[0]) ROW(0x49d92b, blt->source, CODEC_DECODE, 2 * y + 1, 2 * z, row[2]);
                if (row[3] != row[1] && row[3] != row[2]) ROW(0x49d948, blt->source, CODEC_DECODE, 2 * y + 1, 2 * z + 1, row[3]);
                for (uint32_t x = 0; x < t->width; x++)
                    for (uint32_t k = 0; k < 4; k++) {
                        ld sum = first[8 * x + k];
                        for (uint32_t i = 0; i < 7; i++) {
                            sum = x87_adds(sum, &next[i][8 * x + k]);
                            if ((kept[i] >> k & 1) == 0) sum = (float)sum;
                        }
                        ((float *)AT(out))[4 * x + k] = (float)(sum * 0.125f);
                    }
                ROW(0x49dae9, blt->target, CODEC_ENCODE, y, z, out);
            }
        DELETE(0x49db19, rows);
    }
    DELETE(0x49db24, out);
    return rows != 0 ? 0 : DX_E_OUTOFMEMORY;
}

/* ---- LINEAR ---- */
/* the pixel x of the target out of one row */
static void across(ld out[4], uint32_t row, const dx_lerp *x)
{
    const float *from = AT(row + PIXEL * x->from), *to = AT(row + PIXEL * x->to);
    const ld a = x->from_part, b = x->to_part;
    const float to0 = (float)x87_muls(b, &to[0]), to1 = (float)x87_muls(b, &to[1]), to2 = (float)x87_muls(b, &to[2]);
    const ld to3 = x87_muls(b, &to[3]);
    const float from1 = (float)x87_muls(a, &from[1]), from2 = (float)x87_muls(a, &from[2]), from3 = (float)x87_muls(a, &from[3]);
    out[0] = (float)(x87_muls(a, &from[0]) + to0);
    out[1] = (float)((ld)from1 + to1);
    out[2] = (float)((ld)from2 + to2);
    out[3] = from3 + to3;
}
/* times a weight, the sum of two: the fourth channel stays in its register */
static void weighed(ld v[4], float weight)
{
    const ld w = weight;
    for (uint32_t k = 0; k < 3; k++) v[k] = (float)(v[k] * w);
    v[3] = v[3] * w;
}
static void added(ld v[4], const ld with[4])
{
    for (uint32_t k = 0; k < 3; k++) v[k] = (float)(v[k] + with[k]);
    v[3] = v[3] + with[3];
}
/* out of the two rows y lies between */
static void between(ld out[4], uint32_t from, uint32_t to, const dx_lerp *x, const dx_lerp *y)
{
    ld other[4];
    across(other, to, x);
    weighed(other, y->to_part);
    across(out, from, x);
    weighed(out, y->from_part);
    added(out, other);
}
static void swap(uint32_t *a, uint32_t *b) { const uint32_t t = *a; *a = *b; *b = t; }

/* FUN_0049dc3b. Rows are decoded once while they are in use: the lower one becomes the upper one when the target moves on */
uint32_t dx_linear_2d(const dx_blt *blt)
{
    if (FILTER(blt) != FILTER_LINEAR) return DX_E_FAIL;
    const dx_codec *s = CODEC(blt->source), *t = CODEC(blt->target);
    uint32_t out = 0, rows = 0, r = DX_E_OUTOFMEMORY;
    const uint32_t xs = gcr1(0x49dc93, 0x49db3bu, t->width, s->width, WRAPS(blt, FILTER_MIRROR_U));       /* dx_lerp[] */
    const uint32_t ys = gcr1(0x49dcaf, 0x49db3bu, t->height, s->height, WRAPS(blt, FILTER_MIRROR_V));
    if (xs != 0 && ys != 0 && (out = new_pixels(0x49dcda, 0x49dcf5, t->width)) != 0 && (rows = new_pixels(0x49dd28, 0x49dd41, 2 * s->width)) != 0) {
        uint32_t from = rows, to = rows + PIXEL * s->width, y_from = ~0u, y_to = ~0u;     /* which rows are there */
        const dx_lerp *ly = AT(ys);
        for (uint32_t y = 0; y < t->height; y++, ly++) {
            if (ly->from != y_from) {
                if (ly->from == y_to) {
                    swap(&from, &to);
                    y_from = y_to;
                    y_to = ~0u;
                } else {
                    y_from = ly->from;
                    ROW(0x49ddb3, blt->source, CODEC_DECODE, y_from, 0, from);
                }
            }
            if (ly->to != y_to) {
                y_to = ly->to;
                ROW(0x49ddd9, blt->source, CODEC_DECODE, y_to, 0, to);
            }
            const dx_lerp *lx = AT(xs);
            float *o = AT(out);
            for (uint32_t x = 0; x < t->width; x++, lx++, o += 4) {
                ld v[4];
                between(v, from, to, lx, ly);
                for (uint32_t k = 0; k < 4; k++) o[k] = (float)v[k];
            }
            ROW(0x49dfc6, blt->target, CODEC_ENCODE, y, 0, out);
        }
        r = 0;
    }
    DELETE(0x49dff0, xs);
    DELETE(0x49dff8, ys);
    DELETE(0x49e000, out);
    DELETE(0x49e008, rows);
    return r;
}

/* FUN_0049e021: the same with two slices, each with its two rows. Every slice of the target begins with nothing decoded */
uint32_t dx_linear_3d(const dx_blt *blt)
{
    if (FILTER(blt) != FILTER_LINEAR) return DX_E_FAIL;
    const dx_codec *s = CODEC(blt->source), *t = CODEC(blt->target);
    uint32_t out = 0, rows = 0, r = DX_E_OUTOFMEMORY;
    const uint32_t xs = gcr1(0x49e086, 0x49db3bu, t->width, s->width, WRAPS(blt, FILTER_MIRROR_U));       /* dx_lerp[] */
    const uint32_t ys = gcr1(0x49e0a2, 0x49db3bu, t->height, s->height, WRAPS(blt, FILTER_MIRROR_V));
    const uint32_t zs = gcr1(0x49e0be, 0x49db3bu, t->depth, s->depth, WRAPS(blt, FILTER_MIRROR_W));
    if (xs != 0 && ys != 0 && zs != 0 && (out = new_pixels(0x49e0f4, 0x49e10e, t->width)) != 0 &&
        (rows = new_pixels(0x49e142, 0x49e15b, 4 * s->width)) != 0) {
        const uint32_t step = PIXEL * s->width;
        uint32_t from = rows, to = rows + step, from_behind = rows + 2 * step, to_behind = rows + 3 * step;    /* behind: of the slice lz->to */
        const dx_lerp *lz = AT(zs);
        for (uint32_t z = 0; z < t->depth; z++, lz++) {
            uint32_t y_from = ~0u, y_to = ~0u;
            const dx_lerp *ly = AT(ys);
            for (uint32_t y = 0; y < t->height; y++, ly++) {
                if (ly->from != y_from) {
                    if (ly->from == y_to) {
                        swap(&from, &to);
                        swap(&from_behind, &to_behind);
                        y_from = y_to;
                        y_to = ~0u;
                    } else {
                        y_from = ly->from;
                        ROW(0x49e202, blt->source, CODEC_DECODE, y_from, lz->from, from);
                        ROW(0x49e214, blt->source, CODEC_DECODE, y_from, lz->to, from_behind);
                    }
                }
                if (ly->to != y_to) {
                    y_to = ly->to;
                    ROW(0x49e251, blt->source, CODEC_DECODE, y_to, lz->from, to);
                    ROW(0x49e261, blt->source, CODEC_DECODE, y_to, lz->to, to_behind);
                }
                const dx_lerp *lx = AT(xs);
                float *o = AT(out);
                for (uint32_t x = 0; x < t->width; x++, lx++, o += 4) {
                    ld v[4], behind[4];
                    between(behind, from_behind, to_behind, lx, ly);
                    weighed(behind, lz->to_part);
                    between(v, from, to, lx, ly);
                    weighed(v, lz->from_part);
                    for (uint32_t k = 0; k < 4; k++) o[k] = (float)(v[k] + behind[k]);
                }
                ROW(0x49e6d9, blt->target, CODEC_ENCODE, y, z, out);
            }
        }
        r = 0;
    }
    DELETE(0x49e719, xs);
    DELETE(0x49e721, ys);
    DELETE(0x49e729, zs);
    DELETE(0x49e731, out);
    DELETE(0x49e739, rows);
    return r;
}

/* ---- TRIANGLE ---- */
/* what is summed up so far goes on the list, unless next to nothing */
static uint32_t shared(uint32_t at, uint32_t target, float weight)
{
    if (!(weight > 0.00001f)) return at;
    dx_share *e = AT(at);
    e->target = target;
    memcpy(&e->weight, &weight, 4);
    return at + sizeof *e;
}
/* FUN_0049b377: a source pixel's weight falls off from its middle to its neighbours' middles, in the target's measure; the halves before and behind the
 * middle are walked target pixel by target pixel. Without wrap the outer half of the first and of the last pixel counts whole. A target pixel met
 * again after another one gets a second share. The room is an estimate */
uint32_t dx_triangle_weights(uint32_t sources, uint32_t targets, uint32_t wrap)
{
    if (sources == 0 || targets == 0) return 0;
    const float n_targets = (float)(ld)targets, n_sources = (float)(ld)sources;
    const ld ratio = n_targets / (ld)sources;
    const float scale = (float)ratio, half = (float)(0.5f / ratio);
    uint32_t size = 16;
    for (uint32_t i = 0; i < sources; i++) {
        const ld start = ((ld)i - 0.5f) * ratio;
        size += 12 + 16 * (uint32_t)(int64_t)(start + ratio - start + (ld)(wrap != 0) + 1.0f);
    }
    const uint32_t list = NEW(0x49b430, size);
    if (list == 0) return 0;
    uint32_t at = list + 4, target = 0;
    float weight = 0;
    for (uint32_t i = 0; i < sources; i++) {
        const uint32_t head = at;
        at += 4;
        for (uint32_t side = 0; side < 2; side++) {
            const ld middle = (ld)side + (float)(ld)i - 0.5f;
            const float before = (float)middle;              /* the source pixel whose middle this half begins at, + 0.5 */
            ld begin = middle * scale;
            float first = (float)begin, last = (float)(scale + begin);
            if (wrap == 0) {
                if (begin < 0.0f) begin = first = 0;
                if (last > n_targets) last = n_targets;
            }
            const union { double d; uint32_t w[2]; } b = { (double)begin };
            int32_t k = (int32_t)(int64_t)g_gate.callf(0x49b4d5, 0x4c444du, 2, b.w);   /* floor */
            for (ld x = k; x < last; x = k) {
                float end = (float)(1.0f + x);
                const uint32_t to = k < 0 ? k + targets : k < (int32_t)targets ? (uint32_t)k : k - targets;
                if (to != target) {
                    at = shared(at, target, weight);
                    weight = 0;
                    target = to;
                }
                if (x < first) x = first;
                if (end > last) end = last;
                ld part;                                     /* how far the middle of this piece is on the way */
                if (wrap == 0 && before < 0.0f) part = 1.0f;
                else if (wrap == 0 && !((ld)before + 1.0f < n_sources)) part = 0;
                else part = ((ld)end + x) * half - before;
                if (side != 0) part = 1.0f - part;
                k++;
                weight = (float)((end - x) * part + weight);
            }
        }
        at = shared(at, target, weight);
        weight = 0;
        W(head) = at - head;
    }
    W(list) = at - list;
    return list;
}

/* FUN_0049b361 */
dx_target_row *dx_target_row_ctor(dx_target_row *self)
{
    self->pixels = self->next = self->left = 0;
    return self;
}
/* FUN_0049b36e */
void dx_target_row_dtor(dx_target_row *self) { DELETE(0x49b370, self->pixels); }
/* FUN_0049b634: the compiler's helper for delete and delete[] */
uint32_t dx_target_rows_delete(dx_target_row *self, uint32_t flags)
{
    if ((flags & 2) != 0) {
        const uint32_t block = P(self) - 4;
        gc4(0x49b64f, 0x4c271fu, P(self), sizeof *self, W(block), 0x49b36eu);   /* the array's destructors, dx_target_row_dtor */
        if ((flags & 1) != 0) DELETE(0x49b65a, block);
        return block;
    }
    DELETE(0x49b667, self->pixels);                  /* the destructor again, in place */
    if ((flags & 1) != 0) DELETE(0x49b673, P(self));
    return P(self);
}

/* FUN_0049e752: each source pixel is given out to the target pixels it touches, so the source is read once, row by row; a target row is written when its last
 * source row is done, and its memory serves the next one. Any two sizes, no depth. Weights that cannot be had are E_FAIL, not a lack of memory */
uint32_t dx_triangle_2d(const dx_blt *blt)
{
    const dx_codec *s = CODEC(blt->source), *t = CODEC(blt->target);
    if (t->depth != 1 || s->depth != 1) return DX_E_FAIL;
    uint32_t ys = 0, rows = 0, line = 0, r = DX_E_FAIL;
    const uint32_t xs = gc3(0x49e7b4, 0x49b377u, s->width, t->width, WRAPS(blt, FILTER_MIRROR_U));
    if (xs == 0) goto done;
    ys = gc3(0x49e7db, 0x49b377u, s->height, t->height, WRAPS(blt, FILTER_MIRROR_V));
    if (ys == 0) goto done;
    r = DX_E_OUTOFMEMORY;
    const uint32_t xs_end = xs + W(xs), ys_end = ys + W(ys), height = t->height;
    const uint32_t block = NEW(0x49e813, sizeof(dx_target_row) * height + 4);
    if (block == 0) goto done;
    W(block) = height;
    rows = block + 4;
    gcn(0x49e83a, 0x4c25efu, 5, (uint32_t[]){ rows, sizeof(dx_target_row), height, 0x49b361u, 0x49b36eu });     /* the constructors */
    line = new_pixels(0x49e86b, 0x49e888, s->width);
    if (line == 0) goto done;
    dx_target_row *const row = AT(rows), *spare = 0;
    for (uint32_t g = ys + 4, end; g < ys_end; g = end) {
        end = g + W(g);
        for (const dx_share *e = AT(g + 4); P(e) < end; e++) row[e->target].left++;
    }
    uint32_t y = 0;
    for (uint32_t g = ys + 4, end; g < ys_end; g = end, y++) {
        end = g + W(g);
        const dx_share *const shares = AT(g + 4);
        for (const dx_share *e = shares; P(e) < end; e++) {
            dx_target_row *q = &row[e->target];
            if (q->pixels != 0) continue;
            if (spare != 0) {
                q->pixels = spare->pixels;
                spare->pixels = 0;
                spare = AT(spare->next);
            } else {
                q->pixels = new_pixels(0x49e932, 0x49e94f, t->width);
                if (q->pixels == 0) goto done;
            }
            memset(AT(q->pixels), 0, PIXEL * t->width);
        }
        ROW(0x49e9a8, blt->source, CODEC_DECODE, y, 0, line);
        const float *in = AT(line);
        for (uint32_t h = xs + 4, stop; h < xs_end; h = stop, in += 4) {
            stop = h + W(h);
            for (const dx_share *e = shares; P(e) < end; e++) {
                const uint32_t pixels = row[e->target].pixels;
                for (const dx_share *f = AT(h + 4); P(f) < stop; f++) {
                    const ld weight = x87_muls(f->weight, &e->weight);
                    float *o = AT(pixels + PIXEL * f->target);
                    for (uint32_t k = 0; k < 4; k++) o[k] = (float)x87_adds(x87_muls(weight, &in[k]), &o[k]);
                }
            }
        }
        for (const dx_share *e = shares; P(e) < end; e++) {
            dx_target_row *q = &row[e->target];
            if (--q->left != 0) continue;
            ROW(0x49ea77, blt->target, CODEC_ENCODE, e->target, 0, q->pixels);
            q->next = P(spare);
            spare = q;
        }
    }
    r = 0;
done:
    if (rows != 0) gct1(0x49eab5, 0x49b634u, rows, 3);   /* dx_target_rows_delete */
    DELETE(0x49eabd, ys);
    DELETE(0x49eac5, xs);
    DELETE(0x49eacd, line);
    DELETE(0x49ead4, 0);
    return r;
}
