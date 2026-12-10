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
