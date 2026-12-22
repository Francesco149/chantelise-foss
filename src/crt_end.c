/* crt_end.c — src/crt_end.h */
#include "crt_end.h"
#include "gate.h"

#define P(x) ((uint32_t)(uintptr_t)(x))
#define AT(a) ((uint8_t *)(uintptr_t)(a))
#define I(a) (*(int32_t *)(uintptr_t)(a))
#define W(a) (*(uint32_t *)(uintptr_t)(a))
#define N_FILES I(0x9ea12a0u)                                /* the table of FILEs: how many it has room for, and where it is */
#define FILE_AT(k) W(W(0x9ea0284u) + 4u * (uint32_t)(k))
#define OPEN 0x83u                                           /* a FILE's flag: read, written, or both */

/* ---- all files ---- */
/* FUN_004cd714 */
int32_t crt_endstdio(void)
{
    const int32_t n = (int32_t)gc0(0x4cd714, 0x4c690bu);
    return *AT(0x9e9fef0u) != 0 ? (int32_t)gc0(0x4cd722, 0x4cf551u) : n;    /* _cexit: the process goes on, its files do not */
}
/* FUN_004c690b */
int32_t crt_flush_every(void) { return (int32_t)gc1(0x4c690d, 0x4c6914u, 1); }
/* FUN_004c6914 */
int32_t crt_flsall(int32_t which)
{
    int32_t went_well = 0, worst = 0;
    for (int32_t k = 0; k < N_FILES; k++) {
        const uint32_t f = FILE_AT(k);
        if (f == 0) continue;
        const uint32_t flag = ((const crt_file *)AT(f))->flag;
        if ((flag & OPEN) == 0) continue;
        if (which == 1) { if (gc1(0x4c6941, 0x4c6874u, f) != 0xffffffffu) went_well++; }
        else if (which == 0 && (flag & 2) != 0) { if (gc1(0x4c695c, 0x4c6874u, f) == 0xffffffffu) worst = -1; }
    }
    return which == 1 ? went_well : worst;
}
/* FUN_004c6874 */
int32_t crt_fflush(crt_file *f)
{
    if (f == 0) return (int32_t)gc1(0x4c687e, 0x4c6914u, 0);
    if (gc1(0x4c6887, 0x4c68afu, P(f)) != 0) return -1;      /* __flush */
    if ((f->flag & 0x4000) == 0) return 0;                   /* opened with "c": onto the disk at every flush */
    return gc1(0x4c689f, 0x4cd618u, (uint32_t)f->file) != 0 ? -1 : 0;
}
/* FUN_004cd618. An error the system gives no number for counts as none */
int32_t crt_commit(int32_t fd)
{
    if ((uint32_t)fd < W(0x9ea15e0u) && (*AT(W(0x9ea14e0u + 4u * (uint32_t)(fd >> 5)) + 8u * ((uint32_t)fd & 31) + 4) & 1) != 0) {
        const uint32_t h = gc1(0x4cd63d, 0x4cd5dbu, (uint32_t)fd);                             /* __get_osfhandle */
        const uint32_t error = gc1(0x4cd644, W(0x4d108cu), h) != 0 ? 0 : gc0(0x4cd64e, W(0x4d1170u));      /* FlushFileBuffers, GetLastError */
        if (error == 0) return 0;
        W(0x9e9feb4u) = error;
    }
    W(0x9e9feb0u) = 9;                                       /* EBADF, whatever it was */
    return -1;
}
/* FUN_004cf551 */
int32_t crt_fcloseall(void)
{
    int32_t closed = 0;
    for (int32_t k = 3; k < N_FILES; k++) {
        const uint32_t f = FILE_AT(k);
        if (f == 0) continue;
        if ((((const crt_file *)AT(f))->flag & OPEN) != 0 && gc1(0x4cf573, 0x4c216fu, f) != 0xffffffffu) closed++;     /* _fclose */
        if (k >= 20) {                                       /* the first twenty are the library's own */
            gc1(0x4cf58c, 0x4c2140u, FILE_AT(k));            /* _free */
            FILE_AT(k) = 0;
        }
    }
    return closed;
}
/* FUN_004cebfd */
void crt_restore_filter(void) { gc1(0x4cec03, W(0x4d1078u), W(0x9ea0220u)); }                  /* SetUnhandledExceptionFilter */

/* ---- texts with an end ---- */
/* a full text keeps no terminator: _output has counted the room down below 0 */
#define PRINT(output, flsbuf) \
    crt_file f; f.ptr = f.base = P(to); f.cnt = (int32_t)room; f.flag = 0x42;                  /* a text to write; the rest stays unset, as in retail */ \
    const int32_t n = (int32_t)gc3(output, 0x4c729du, P(&f), P(format), args);                 /* __output */ \
    if (--f.cnt < 0) gc2(flsbuf, 0x4c7188u, 0, P(&f));       /* __flsbuf: refused, a text has no file */ \
    else *AT(f.ptr) = 0; \
    return n
/* FUN_004c3fde */
int32_t crt_snprintf(uint8_t *to, uint32_t room, const uint8_t *format, uint32_t args) { PRINT(0x4c4006, 0x4c4023); }
/* FUN_004c402f */
int32_t crt_vsnprintf(uint8_t *to, uint32_t room, const uint8_t *format, uint32_t args) { PRINT(0x4c4056, 0x4c4073); }

/* ---- scanf's numbers ---- */
/* FUN_004c46f5 */
uint32_t crt_fassign(int32_t is_double, uint32_t *to, const uint8_t *s)
{
    uint32_t v[2];
    if (is_double != 0) { gc2(0x4c4707, 0x4ccde9u, P(v), P(s)); to[0] = v[0]; to[1] = v[1]; }
    else { gc2(0x4c4722, 0x4cce16u, P(v), P(s)); to[0] = v[0]; }
    return P(to);
}
/* FUN_004ccde9 */
int32_t crt_atodbl(uint32_t *to, const uint8_t *s)
{
    uint8_t x[12]; const uint8_t *end;
    gcn(0x4cce00, 0x4cdbbcu, 7, (uint32_t[]){ P(x), P(&end), P(s), 0, 0, 0, 0 });            /* ___strgtold12 */
    return (int32_t)gc2(0x4cce0c, 0x4ccdbdu, P(x), P(to));   /* its __ld12tod */
}
/* FUN_004cce16 */
int32_t crt_atoflt(uint32_t *to, const uint8_t *s)
{
    uint8_t x[12]; const uint8_t *end;
    gcn(0x4cce2d, 0x4cdbbcu, 7, (uint32_t[]){ P(x), P(&end), P(s), 0, 0, 0, 0 });
    return (int32_t)gc2(0x4cce39, 0x4ccdd3u, P(x), P(to));
}
/* FUN_004ccdd3 */
int32_t crt_ld12tof(const uint8_t *x, uint32_t *out) { return (int32_t)gc3(0x4ccde0, 0x4ccc51u, P(x), P(out), 0x538040u); }        /* __ld12cvt with a float's measures */
