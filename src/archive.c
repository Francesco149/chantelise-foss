/* archive.c — src/archive.h */
#include "archive.h"
#include "gate.h"
#include "sysapi.h"
#include "retail_data.h"

#define A(p) ((uint32_t)(uintptr_t)(p))
#define CHUNK 0xa00000   /* bytes a bin/dataNNN.bin */

RETAIL_STATIC(0x9ab1ef8, const uint8_t *, s_mem, );     /* an archive held in memory: 4 bytes, 32-byte rows (name[20+], sizes), data */
RETAIL_STATIC(0x9ab1ee4, int32_t, s_mem_n, );
RETAIL_STATIC(0x9ab1ef4, const uint8_t *, s_idx, );     /* the index: 4 bytes, 140-byte rows: name[128], size, offset, packed size */
RETAIL_STATIC(0x9aa2f70, int32_t, s_idx_n, );
RETAIL_STATIC(0x50fd68, const char, s_fmt_bin, [17]) = "bin/data%03d.bin";
RETAIL_STATIC(0x4deff8, const char, s_rb, [3]) = "rb";

static uint32_t be32(const uint8_t *p) { return (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3]; }

/* the first n bytes equal, or up to name's end (so a prefix of a row's name matches it); up: name's A-Z match a row's a-z */
static int name_eq(const char *name, const uint8_t *row, int n, int up)
{
    for (int i = 0; i != n; i++) {
        int c = (signed char)name[i], d = row[i];
        if (c == 0) return 1;
        if (c != d && !(up && c >= 'A' && c <= 'Z' && c + 32 == d)) return 0;
    }
    return 1;
}

/* FUN_00430070 */
uint32_t data_stream_read(const char *name, uint32_t out)
{
    const uint8_t *m = s_mem;
    if (m != 0 && s_mem_n != 0) {
        uint32_t data = (uint32_t)s_mem_n * 32u + 4u, at = 4;
        for (int32_t i = 0; ; at += 32) {
            if (name_eq(name, m + at, 24, 1)) {
                gc3(0x430147, 0x430550u, A(m) + data + be32(m + at + 0x18), out, be32(m + at + 0x1c));
                return be32(s_mem + at + 0x14);
            }
            if (++i == s_mem_n) break;
        }
    }
    uint32_t r = 0;
    if (s_idx == 0) return 0;
    /* retail's retry (engine-quirks.md 11): `bad` is never cleared, so a retry that succeeds is not decoded and sleeps again */
    int32_t bad = 0, tries = 0;
    for (;;) {
        uint32_t at = 4;
        int32_t i = 0;
        if (s_idx_n != 0) {
            while (!name_eq(name, s_idx + at, 128, 0)) {
                at += 140;
                if (++i == s_idx_n) goto next;
            }
            int32_t size = (int32_t)be32(s_idx + at + 0x88), off = (int32_t)be32(s_idx + at + 0x84), left = size, pos = 0;
            uint32_t p = gc1(0x43024f, 0x4c22adu, (uint32_t)size);
            char *b = g_gate.buf(0x430070u);
            for (int32_t k = off / CHUNK; ; k++) {
                gc3(0x430287, 0x4c238fu, A(b), A(s_fmt_bin), (uint32_t)k);
                uint32_t f = gc2(0x430296, 0x4c2341u, A(b), A(s_rb));
                if (f == 0) { bad++; tries++; break; }
                int32_t o = off % CHUNK;
                gc3(0x4302b8, 0x4c2563u, f, (uint32_t)o, 0);
                if (left <= CHUNK - o) {
                    gc4(0x430325, 0x4c21c5u, p + (uint32_t)pos, 1, (uint32_t)left, f);
                    gc1(0x43032b, 0x4c216fu, f);
                    break;
                }
                gc4(0x4302e1, 0x4c21c5u, p + (uint32_t)pos, 1, (uint32_t)(CHUNK - o), f);
                left = o + left - CHUNK;
                pos += CHUNK - o;
                off = 0;
                gc1(0x43030a, 0x4c216fu, f);
            }
            if (bad == 0) {
                gc3(0x430361, 0x4303f0u, p, out, (uint32_t)size);
                gc1(0x430367, 0x4c2140u, p);
            }
            r = be32(s_idx + at + 0x80);
        }
next:
        if (bad != 1 || tries >= 3) return r;
        g_sys.Sleep(500);
    }
}

RETAIL_STATIC(0x9aa1b78, int32_t, s_lzw_size, );
RETAIL_STATIC(0x9aa1b7c, uint8_t, s_lzw_out, [0x13f4]);    /* a code's string, last byte first (size: up to the next global) */
RETAIL_STATIC(0x9aa2f74, int32_t, s_lzw_pos, );
RETAIL_STATIC(0x9aa2f78, const uint8_t *, s_lzw_in, );
typedef struct { uint32_t prefix; uint8_t ch, pad[7]; } lzw_row;
RETAIL_STATIC(0x9aa2f84, lzw_row, s_lzw, [4096]);
RETAIL_STATIC(0x9ab1f00, int32_t, s_lzw_eof, );
RETAIL_STATIC(0x9ab1f04, uint32_t, s_lzw_byte, );
RETAIL_STATIC(0x9ab1f08, int32_t, s_lzw_bits, );           /* bits of s_lzw_byte not used yet */

/* FUN_00430660: past the end the byte is the argument itself / the last byte read (and s_lzw_eof = 1) */
uint32_t lzw_bits(int32_t n)
{
    int32_t have = s_lzw_bits;
    uint32_t r = 0, b = s_lzw_byte;
    if (n > have) {
        uint32_t v = (uint32_t)n;
        do {
            n -= have;
            r |= (((1u << (have & 31)) - 1) & b) << (n & 31);
            if (s_lzw_pos < s_lzw_size) v = s_lzw_in[s_lzw_pos++];
            else s_lzw_eof = 1;
            have = 8;
            b = v;
            s_lzw_byte = v; s_lzw_bits = 8;
        } while (n > 8);
    }
    s_lzw_bits = have - n;
    return r | (((1u << (n & 31)) - 1) & (b >> ((have - n) & 31)));
}

/* FUN_00430700 */
int32_t lzw_expand(int32_t at, uint32_t code)
{
    while (code > 0xff) {
        s_lzw_out[at++] = s_lzw[code].ch;
        code = s_lzw[code].prefix;
    }
    s_lzw_out[at] = (uint8_t)code;
    return at + 1;
}

/* FUN_00430550 */
uint32_t lzw_decode(const uint8_t *in, uint8_t *out, int32_t size)
{
    uint32_t next = 257;
    s_lzw_pos = 0; s_lzw_in = in; s_lzw_size = size;
    s_lzw_eof = 0; s_lzw_byte = 0; s_lzw_bits = 0;
    uint32_t old = gc1(0x43058c, 0x430660u, 12);
    if (old == 256) return old;
    uint8_t ch = (uint8_t)old;
    int32_t at = 1;
    out[0] = ch;
    uint32_t code = gc1(0x4305b3, 0x430660u, 12);
    while (s_lzw_eof == 0) {
        int32_t n;
        if (code >= next) {
            s_lzw_out[0] = ch;
            n = (int32_t)gc2(0x4305f0, 0x430700u, 1, old);
        } else n = (int32_t)gc2(0x4305f0, 0x430700u, 0, code);
        ch = s_lzw_out[n - 1];
        while (n != 0) out[at++] = s_lzw_out[--n];
        if (next <= 4095) {
            s_lzw[next].prefix = old; s_lzw[next].ch = ch;
            next++;
        }
        old = code;
        code = gc1(0x43063c, 0x430660u, 12);
    }
    return (uint32_t)s_lzw_eof;
}

/* FUN_004303f0 */
uint8_t *lz_decode(const uint8_t *in, uint8_t *out)
{
    for (;;) {
        uint32_t c = *in++;
        if (c == 0) {
            for (int i = 0; i < 8; i++) *out++ = *in++;
            continue;
        }
        int32_t f = (int32_t)(c << 24 | 0x800000u);   /* the top bit: 1 = a match; the lowest set bit marks the end */
        for (;;) {
            if (f >= 0) {
                int i = 0;
                do { *out++ = *in++; f = (int32_t)((uint32_t)f << 1); } while (f >= 0 && ++i < 7);
            }
            f = (int32_t)((uint32_t)f << 1);
            if (f == 0) break;
            uint32_t back = ((uint32_t)in[0] & 0xf0u) << 4 | in[1], n = in[0] & 0xfu;
            if (back == 0) return out;
            if (n == 0) { n = in[2] + 17u; in += 3; }
            else { n++; in += 2; }
            const uint8_t *s = out - back;
            do *out++ = *s++; while (--n != 0);
        }
    }
}
