/* crt_stdio.c — src/crt_stdio.h */
#include "crt_stdio.h"
#include "crt_pure.h"
#include "gate.h"
#include <string.h>

#define P(x) ((uint32_t)(uintptr_t)(x))
#define AT(a) ((uint8_t *)(uintptr_t)(a))
#define I(a) (*(int32_t *)(uintptr_t)(a))
#define W(a) (*(uint32_t *)(uintptr_t)(a))
#define ERRNO W(0x9e9feb0u)
#define DOSERRNO W(0x9e9feb4u)
#define N_FD W(0x9ea15e0u)                           /* how many the table has room for */
#define BLOCK(k) W(0x9ea14e0u + 4u * (uint32_t)(k))  /* the open handles, 32 to a block: 8 bytes each = the handle, its flags, a character read ahead */
#define FD(fd) (BLOCK((fd) >> 5) + 8u * ((uint32_t)(fd) & 31))
#define FLAGS(fd) (*AT(FD(fd) + 4))
enum { OPEN = 1, AT_END = 2, CR_LAST = 4, PIPE = 8, APPEND = 0x20, DEVICE = 0x40, TEXT = 0x80 };   /* a handle's flags */
enum { READS = 1, WRITES = 2, OWN_BUF = 8, AT_EOF = 0x10, FAILED = 0x20, STRING = 0x40, BOTH = 0x80, HIS_BUF = 0x100, ANY_BUF = 0x10c, CTRLZ = 0x2000, SETVBUF = 0x400 };   /* a FILE's */
#define SYS(site, slot, ...) gcn(site, W(slot), sizeof((uint32_t[]){ __VA_ARGS__ }) / 4, (uint32_t[]){ __VA_ARGS__ })   /* through retail's import table */
#define LAST_ERROR(site) gc0(site, W(0x4d1170u))
static int32_t bad_fd(void) { DOSERRNO = 0; ERRNO = 9; return -1; }
static int is_open(int32_t fd) { return (uint32_t)fd < N_FD && (FLAGS(fd) & OPEN) != 0; }

/* ---- the table of handles ---- */
/* FUN_004cd3ee */
void crt_dosmaperr(uint32_t error)
{
    DOSERRNO = error;
    for (uint32_t at = 0x538060u; at < 0x5381c8u; at += 8) if (W(at) == error) { ERRNO = W(at + 4); return; }
    ERRNO = error >= 0x13 && error <= 0x24 ? 13 : error >= 0xbc && error <= 0xca ? 8 : 22;
}
/* FUN_004cd455: a free place, more room made for it if need be; -1: none */
int32_t crt_alloc_osfhnd(void)
{
    for (int32_t k = 0; k < 64; k++) {
        if (BLOCK(k) == 0) {
            const uint32_t b = gc1(0x4cd4a7, 0x4c22adu, 0x100);   /* _malloc */
            if (b == 0) return -1;
            N_FD += 32;
            BLOCK(k) = b;
            for (uint32_t at = b; at < b + 0x100; at += 8) { *AT(at + 4) = 0; W(at) = 0xffffffffu; *AT(at + 5) = 10; }
            return k << 5;
        }
        for (int32_t q = 0; q < 32; q++) {
            const uint32_t at = BLOCK(k) + 8u * (uint32_t)q;
            if ((*AT(at + 4) & OPEN) == 0) { W(at) = 0xffffffffu; return 32 * k + q; }
        }
    }
    return -1;
}
static void set_std(uint32_t site, int32_t fd, uint32_t handle)
{
    if (W(0x536f74u) == 1 && (uint32_t)fd <= 2) SYS(site, 0x4d1090u, (uint32_t)(-10 - fd), handle);   /* a console program: SetStdHandle */
}
/* FUN_004cd4ea */
int32_t crt_set_osfhnd(int32_t fd, uint32_t handle)
{
    if ((uint32_t)fd >= N_FD || W(FD(fd)) != 0xffffffffu) return bad_fd();
    set_std(0x4cd53a, fd, handle);
    W(FD(fd)) = handle;
    return 0;
}
/* FUN_004cd561 */
int32_t crt_free_osfhnd(int32_t fd)
{
    if (!is_open(fd) || W(FD(fd)) == 0xffffffffu) return bad_fd();
    set_std(0x4cd5b4, fd, 0);
    W(FD(fd)) = 0xffffffffu;
    return 0;
}
/* FUN_004cd5db */
uint32_t crt_get_osfhandle(int32_t fd) { return is_open(fd) ? W(FD(fd)) : (uint32_t)bad_fd(); }
/* FUN_004cda25 */
int32_t crt_isatty(int32_t fd) { return (uint32_t)fd < N_FD ? FLAGS(fd) & DEVICE : 0; }

/* FUN_004cd76c */
int32_t crt_sopen(const uint8_t *name, uint32_t how, int32_t share, uint32_t mode)
{
    uint32_t security[3] = { 12, 0, (how & 0x80) == 0 };   /* inherited, but for _O_NOINHERIT */
    uint8_t flags = (how & 0x80) != 0 ? 0x10 : 0;
    uint32_t access, shared, disposition, attributes = 0x80;
    if ((how & 0x8000) == 0 && ((how & 0x4000) != 0 || W(0x9ea0234u) != 0x8000)) flags |= TEXT;
    switch (how & 3) {
    case 0: access = 0x80000000u; break;
    case 1: access = 0x40000000u; break;
    case 2: access = 0xc0000000u; break;
    default: goto invalid;
    }
    switch (share) {
    case 0x10: shared = 0; break;
    case 0x20: shared = 1; break;
    case 0x30: shared = 2; break;
    case 0x40: shared = 3; break;
    default: goto invalid;
    }
    switch (how & 0x700) {
    case 0: case 0x400: disposition = 3; break;      /* there already */
    case 0x100: disposition = 4; break;              /* created if not there */
    case 0x200: case 0x600: disposition = 5; break;  /* there already, emptied */
    case 0x300: disposition = 2; break;              /* created, emptied if there */
    default: disposition = 1; break;                 /* 0x500, 0x700: not there yet */
    }
    if ((how & 0x100) != 0 && (~W(0x9e9feb8u) & mode & 0x80) == 0) attributes = 1;   /* read only */
    if ((how & 0x40) != 0) { attributes |= 0x4000000u; access |= 0x10000u; }         /* gone once closed */
    if ((how & 0x1000) != 0) attributes |= 0x100;
    if ((how & 0x20) != 0) attributes |= 0x8000000u;
    else if ((how & 0x10) != 0) attributes |= 0x10000000u;
    const int32_t fd = (int32_t)gc0(0x4cd8e4, 0x4cd455u);   /* __alloc_osfhnd */
    if (fd == -1) { DOSERRNO = 0; ERRNO = 24; return -1; }
    const uint32_t h = SYS(0x4cd918, 0x4d1168u, P(name), access, shared, P(security), disposition, attributes, 0);   /* CreateFileA */
    const uint32_t kind = h != 0xffffffffu ? SYS(0x4cd925, 0x4d10d4u, h) : 0;        /* GetFileType */
    if (kind == 0) {
        if (h != 0xffffffffu) SYS(0x4cd930, 0x4d1094u, h);  /* CloseHandle */
        crt_dosmaperr(LAST_ERROR(0x4cd936));
        return -1;
    }
    if (kind == 2) flags |= DEVICE;
    else if (kind == 3) flags |= PIPE;
    gc2(0x4cd960, 0x4cd4eau, (uint32_t)fd, h);       /* __set_osfhnd */
    flags |= OPEN;
    FLAGS(fd) = flags;
    if ((flags & (DEVICE | PIPE)) != 0) return fd;
    if ((flags & TEXT) != 0 && (how & 2) != 0) {     /* a text to go on with: the ^Z at its end taken off */
        const int32_t end = (int32_t)gc3(0x4cd99e, 0x4c7c52u, (uint32_t)fd, 0xffffffffu, 2);   /* __lseek */
        int good;
        if (end == -1) good = DOSERRNO == 131;       /* an empty file */
        else {
            uint8_t c[4] = { 0 };
            good = !(gc3(0x4cd9c7, 0x4c6a5au, (uint32_t)fd, P(c), 1) == 0 && c[0] == 26   /* __read */
                     && gc2(0x4cd9dd, 0x4cf5a9u, (uint32_t)fd, (uint32_t)end) == 0xffffffffu)   /* __chsize */
                   && gc3(0x4cd9ee, 0x4c7c52u, (uint32_t)fd, 0, 0) != 0xffffffffu;
        }
        if (!good) { gc1(0x4cd9fc, 0x4c6796u, (uint32_t)fd); return -1; }   /* __close */
    }
    if ((how & 8) != 0) FLAGS(fd) |= APPEND;
    return fd;
invalid:
    ERRNO = 22;
    DOSERRNO = 0;
    return -1;
}
/* FUN_004c6796 */
int32_t crt_close(int32_t fd)
{
    if (!is_open(fd)) return bad_fd();
    uint32_t error = 0;
    if (crt_get_osfhandle(fd) != 0xffffffffu && !((fd == 1 || fd == 2) && crt_get_osfhandle(1) == crt_get_osfhandle(2))
        && SYS(0x4c67fb, 0x4d1094u, crt_get_osfhandle(fd)) == 0) error = LAST_ERROR(0x4c6805);   /* CloseHandle */
    gc1(0x4c6812, 0x4cd561u, (uint32_t)fd);          /* __free_osfhnd */
    FLAGS(fd) = 0;
    if (error == 0) return 0;
    crt_dosmaperr(error);
    return -1;
}
/* FUN_004c7c52 */
int32_t crt_lseek(int32_t fd, int32_t offset, uint32_t origin)
{
    if (!is_open(fd)) return bad_fd();
    const uint32_t h = crt_get_osfhandle(fd);
    if (h == 0xffffffffu) { ERRNO = 9; return -1; }
    const uint32_t at = SYS(0x4c7ca1, 0x4d10d0u, h, (uint32_t)offset, 0, origin);   /* SetFilePointer */
    const uint32_t error = at == 0xffffffffu ? LAST_ERROR(0x4c7cae) : 0;
    if (error != 0) { crt_dosmaperr(error); return -1; }
    FLAGS(fd) &= (uint8_t)~AT_END;
    return (int32_t)at;
}
#define READ(site, to, n) SYS(site, 0x4d1164u, W(FD(fd)), P(to), n, P(&got), 0)   /* ReadFile */
/* FUN_004c6a5a: text: CR LF becomes LF, ^Z ends it */
int32_t crt_read(int32_t fd, uint8_t *to, uint32_t n)
{
    if (!is_open(fd)) return bad_fd();
    if (n == 0 || (FLAGS(fd) & AT_END) != 0) return 0;
    uint32_t got, have = 0;
    uint8_t *in = to;
    if ((FLAGS(fd) & (PIPE | DEVICE)) != 0 && *AT(FD(fd) + 5) != 10) {   /* the one read ahead */
        *in++ = *AT(FD(fd) + 5);
        n--;
        have = 1;
        *AT(FD(fd) + 5) = 10;
    }
    if (READ(0x4c6ade, in, n) == 0) {
        const uint32_t error = LAST_ERROR(0x4c6ae8);
        if (error == 5) { ERRNO = 9; DOSERRNO = 5; return -1; }
        if (error == 109) return 0;                  /* a pipe let go */
        crt_dosmaperr(error);
        return -1;
    }
    have += got;
    if ((FLAGS(fd) & TEXT) == 0) return (int32_t)have;
    if (got != 0 && *to == 10) FLAGS(fd) |= CR_LAST;
    else FLAGS(fd) &= (uint8_t)~CR_LAST;
    uint8_t *out = to;
    const uint8_t *from = to, *const end = to + have;
    while (from < end) {
        const uint8_t c = *from;
        if (c == 26) {
            if ((FLAGS(fd) & DEVICE) == 0) FLAGS(fd) |= AT_END;
            break;
        }
        if (c != 13) { *out++ = c; from++; continue; }
        if (from < end - 1) {
            if (from[1] == 10) { from += 2; *out++ = 10; }
            else { *out++ = 13; from++; }
            continue;
        }
        uint8_t next[4];                             /* CR is the last one read: what follows decides */
        from++;
        if ((READ(0x4c6baf, next, 1) == 0 && LAST_ERROR(0x4c6bb9) != 0) || got == 0) *out++ = 13;
        else if ((FLAGS(fd) & (PIPE | DEVICE)) != 0) {
            if (next[0] == 10) *out++ = 10;
            else { *out++ = 13; *AT(FD(fd) + 5) = next[0]; }
        } else if (out == to && next[0] == 10) *out++ = 10;
        else {
            gc3(0x4c6bfc, 0x4c7c52u, (uint32_t)fd, 0xffffffffu, 1);   /* __lseek: back by one */
            if (next[0] != 10) *out++ = 13;
        }
    }
    return (int32_t)(out - to);
}
#define WRITE(site, from, n) SYS(site, 0x4d116cu, W(FD(fd)), P(from), n, P(&done), 0)   /* WriteFile */
/* FUN_004c8c01: text: LF becomes CR LF */
int32_t crt_write(int32_t fd, const uint8_t *from, uint32_t n)
{
    if (!is_open(fd)) return bad_fd();
    uint32_t done, written = 0, added = 0, error = 0;
    if (n == 0) return 0;
    if ((FLAGS(fd) & APPEND) != 0) gc3(0x4c8c5a, 0x4c7c52u, (uint32_t)fd, 0, 2);   /* __lseek */
    if ((FLAGS(fd) & TEXT) == 0) {
        if (WRITE(0x4c8d3e, from, n) != 0) written = done;
        else error = LAST_ERROR(0x4c8d53);
    } else for (uint32_t at = 0; at < n;) {
        uint8_t line[1028], *p = line;
        while (p - line < 0x400 && at < n) {
            const uint8_t c = from[at++];
            if (c == 10) { added++; *p++ = 13; }
            *p++ = c;
        }
        const int32_t k = (int32_t)(p - line);
        if (WRITE(0x4c8cd9, line, (uint32_t)k) == 0) { error = LAST_ERROR(0x4c8d26); break; }
        written += done;
        if ((int32_t)done < k) break;
    }
    if (written != 0) return (int32_t)(written - added);
    if (error == 5) { ERRNO = 9; DOSERRNO = 5; return -1; }
    if (error != 0) { crt_dosmaperr(error); return -1; }
    if ((FLAGS(fd) & DEVICE) != 0 && *from == 26) return 0;
    ERRNO = 28;                                      /* the disk is full */
    DOSERRNO = 0;
    return -1;
}

/* ---- the buffered files ---- */
/* FUN_004c7110: a FILE not in use */
uint32_t crt_getstream(void)
{
    uint32_t f = 0;
    const int32_t most = I(0x9ea12a0u);
    for (int32_t k = 0; k < most; k++) {
        const uint32_t place = W(0x9ea0284u) + 4u * (uint32_t)k;
        if (W(place) == 0) {
            const uint32_t made = gc1(0x4c714e, 0x4c22adu, 0x20);   /* _malloc */
            f = W(W(0x9ea0284u) + 4u * (uint32_t)k) = made;
        } else if ((((crt_file *)AT(W(place)))->flag & (READS | WRITES | BOTH)) != 0) continue;
        else f = W(place);
        break;
    }
    if (f != 0) {
        crt_file *const p = (crt_file *)AT(f);
        p->file = -1;
        p->cnt = 0;
        p->flag = p->base = p->ptr = p->tmpfname = 0;
    }
    return f;
}
/* FUN_004c6fa0 */
uint32_t crt_openfile(const uint8_t *name, const uint8_t *mode, int32_t share, crt_file *f)
{
    uint32_t how, flag = W(0x9ea014cu);
    switch (*mode) {
    case 'r': how = 0; flag |= READS; break;
    case 'w': how = 0x301; flag |= WRITES; break;
    case 'a': how = 0x109; flag |= WRITES; break;
    default: return 0;
    }
    int commit = 0, hint = 0, more = 1;
    while (*++mode != 0 && more) {
        switch (*mode) {
        case '+':
            if ((how & 2) != 0) more = 0;
            else { how = (how & ~3u) | 2; flag = (flag & ~(uint32_t)(READS | WRITES)) | BOTH; }
            break;
        case 'b': if ((how & 0xc000) != 0) more = 0; else how |= 0x8000; break;
        case 't': if ((how & 0xc000) != 0) more = 0; else how |= 0x4000; break;
        case 'c': if (commit) more = 0; else { commit = 1; flag |= 0x4000; } break;
        case 'n': if (commit) more = 0; else { commit = 1; flag &= ~0x4000u; } break;
        case 'S': if (hint) more = 0; else { hint = 1; how |= 0x20; } break;
        case 'R': if (hint) more = 0; else { hint = 1; how |= 0x10; } break;
        case 'T': if ((how & 0x1000) != 0) more = 0; else how |= 0x1000; break;
        case 'D': if ((how & 0x40) != 0) more = 0; else how |= 0x40; break;
        default: more = 0; break;
        }
    }
    const int32_t fd = (int32_t)gc4(0x4c70df, 0x4cd76cu, P(name), how, (uint32_t)share, 0x1a4);   /* __sopen */
    if (fd < 0) return 0;
    W(0x9ea0148u)++;
    f->flag = flag;
    f->cnt = 0;
    f->ptr = f->base = f->tmpfname = 0;
    f->file = fd;
    return P(f);
}
/* FUN_004c2321 */
uint32_t crt_fsopen(const uint8_t *name, const uint8_t *mode, int32_t share)
{
    const uint32_t f = gc0(0x4c2321, 0x4c7110u);     /* __getstream */
    return f != 0 ? gc4(0x4c2338, 0x4c6fa0u, P(name), P(mode), (uint32_t)share, f) : 0;   /* __openfile */
}
/* FUN_004c2341 */
uint32_t crt_fopen(const uint8_t *name, const uint8_t *mode) { return gc3(0x4c234b, 0x4c2321u, P(name), P(mode), 0x40); }   /* __fsopen */
/* FUN_004c216f */
int32_t crt_fclose(crt_file *f)
{
    int32_t r = -1;
    if ((f->flag & STRING) == 0 && (f->flag & (READS | WRITES | BOTH)) != 0) {
        r = (int32_t)gc1(0x4c2189, 0x4c68afu, P(f));   /* __flush */
        gc1(0x4c2191, 0x4c6849u, P(f));              /* __freebuf */
        if ((int32_t)gc1(0x4c2199, 0x4c6796u, (uint32_t)f->file) < 0) r = -1;   /* __close */
        else if (f->tmpfname != 0) { gc1(0x4c21b2, 0x4c2140u, f->tmpfname); f->tmpfname = 0; }   /* _free */
    }
    f->flag = 0;
    return r;
}
/* FUN_004cd728 */
void crt_getbuf(crt_file *f)
{
    W(0x9ea0148u)++;
    f->base = gc1(0x4cd733, 0x4c22adu, 0x1000);      /* _malloc */
    if (f->base != 0) { f->flag |= OWN_BUF; f->bufsiz = 0x1000; }
    else { f->flag |= 4; f->base = P(&f->charbuf); f->bufsiz = 2; }   /* none to be had: the two bytes in the FILE itself */
    f->cnt = 0;
    f->ptr = f->base;
}
/* FUN_004c6849 */
void crt_freebuf(crt_file *f)
{
    if ((f->flag & (READS | WRITES | BOTH)) == 0 || (f->flag & OWN_BUF) == 0) return;
    gc1(0x4c685c, 0x4c2140u, f->base);               /* _free */
    f->flag &= ~(uint32_t)(SETVBUF | OWN_BUF);
    f->ptr = f->base = 0;
    f->cnt = 0;
}
/* FUN_004c68af */
int32_t crt_flush(crt_file *f)
{
    int32_t r = 0;
    const int32_t n = (int32_t)(f->ptr - f->base);
    if ((f->flag & (READS | WRITES)) == WRITES && (f->flag & (OWN_BUF | HIS_BUF)) != 0 && n > 0) {
        if ((int32_t)gc3(0x4c68db, 0x4c8c01u, (uint32_t)f->file, f->base, (uint32_t)n) != n) { f->flag |= FAILED; r = -1; }   /* __write */
        else if ((f->flag & BOTH) != 0) f->flag &= ~(uint32_t)WRITES;
    }
    f->cnt = 0;
    f->ptr = f->base;
    return r;
}
static uint8_t handle_flags(int32_t fd) { return fd == -1 ? *AT(0x5372ccu) : FLAGS(fd); }
/* FUN_004c6981: the buffer filled again; its first character */
int32_t crt_filbuf(crt_file *f)
{
    if ((f->flag & (READS | WRITES | BOTH)) == 0 || (f->flag & STRING) != 0) return -1;
    if ((f->flag & WRITES) != 0) { f->flag |= FAILED; return -1; }
    f->flag |= READS;
    if ((f->flag & ANY_BUF) != 0) f->ptr = f->base;
    else gc1(0x4c69b3, 0x4cd728u, P(f));             /* __getbuf */
    f->cnt = (int32_t)gc3(0x4c69c9, 0x4c6a5au, (uint32_t)f->file, f->base, f->bufsiz);   /* __read */
    if (f->cnt == 0 || f->cnt == -1) {
        f->flag |= f->cnt != 0 ? FAILED : AT_EOF;
        f->cnt = 0;
        return -1;
    }
    if ((f->flag & (WRITES | BOTH)) == 0 && (handle_flags(f->file) & (TEXT | AT_END)) == (TEXT | AT_END)) f->flag |= CTRLZ;
    if (f->bufsiz == 0x200 && (f->flag & OWN_BUF) != 0 && (f->flag & SETVBUF) == 0) f->bufsiz = 0x1000;   /* a seek had made it read less */
    f->cnt--;
    return *AT(f->ptr++);
}
/* FUN_004c7188: the buffer written out, c the first in it */
int32_t crt_flsbuf(int32_t c, crt_file *f)
{
    const int32_t fd = f->file;
    if ((f->flag & (WRITES | BOTH)) == 0 || (f->flag & STRING) != 0) { f->flag |= FAILED; return -1; }
    if ((f->flag & READS) != 0) {
        f->cnt = 0;
        if ((f->flag & AT_EOF) == 0) { f->flag |= FAILED; return -1; }
        f->ptr = f->base;
        f->flag &= ~(uint32_t)READS;
    }
    f->flag = (f->flag & ~(uint32_t)(AT_EOF | WRITES)) | WRITES;
    f->cnt = 0;
    int32_t n, done = 0;
    if ((f->flag & ANY_BUF) == 0 && !((P(f) == 0x5381e8u || P(f) == 0x538208u) && crt_isatty(fd) != 0)) gc1(0x4c71f4, 0x4cd728u, P(f));   /* not stdout, stderr on a console: __getbuf */
    if ((f->flag & (OWN_BUF | HIS_BUF)) != 0) {
        n = (int32_t)(f->ptr - f->base);
        f->ptr = f->base + 1;
        f->cnt = (int32_t)f->bufsiz - 1;
        if (n > 0) done = (int32_t)gc3(0x4c721d, 0x4c8c01u, (uint32_t)fd, f->base, (uint32_t)n);   /* __write */
        else if ((handle_flags(fd) & APPEND) != 0) gc3(0x4c7255, 0x4c7c52u, (uint32_t)fd, 0, 2);   /* __lseek */
        *AT(f->base) = (uint8_t)c;
    } else {
        uint8_t one[4] = { (uint8_t)c, (uint8_t)(c >> 8), (uint8_t)(c >> 16), (uint8_t)(c >> 24) };
        n = 1;
        done = (int32_t)gc3(0x4c7270, 0x4c8c01u, (uint32_t)fd, P(one), 1);
    }
    if (done != n) { f->flag |= FAILED; return -1; }
    return (uint8_t)c;
}
/* FUN_004c21c5 */
uint32_t crt_fread(uint8_t *to, uint32_t size, uint32_t n, crt_file *f)
{
    const uint32_t all = size * n;
    uint32_t left = all;
    if (all == 0) return 0;
    uint32_t room = (f->flag & ANY_BUF) != 0 ? f->bufsiz : 0x1000;
    while (left != 0) {
        uint32_t k;
        if ((f->flag & ANY_BUF) != 0 && f->cnt != 0) {   /* what the buffer has */
            k = left < (uint32_t)f->cnt ? left : (uint32_t)f->cnt;
            crt_memcpy(to, AT(f->ptr), k);
            f->cnt -= (int32_t)k;
            f->ptr += k;
        } else if (left >= room) {                   /* whole buffers: past it */
            k = gc3(0x4c2255, 0x4c6a5au, (uint32_t)f->file, P(to), room != 0 ? left - left % room : left);   /* __read */
            if (k == 0) { f->flag |= AT_EOF; return (all - left) / size; }
            if (k == 0xffffffffu) { f->flag |= FAILED; return (all - left) / size; }
        } else {
            const int32_t c = (int32_t)gc1(0x4c226e, 0x4c6981u, P(f));   /* __filbuf */
            if (c == -1) return (all - left) / size;
            *to = (uint8_t)c;
            k = 1;
            room = f->bufsiz;
        }
        to += k;
        left -= k;
    }
    return n;
}
/* FUN_004c29a9 */
uint32_t crt_fwrite(const uint8_t *from, uint32_t size, uint32_t n, crt_file *f)
{
    const uint32_t all = size * n;
    uint32_t left = all;
    if (all == 0) return 0;
    uint32_t room = (f->flag & ANY_BUF) != 0 ? f->bufsiz : 0x1000;
    while (left != 0) {
        const int buffered = (f->flag & (OWN_BUF | HIS_BUF)) != 0;
        uint32_t k;
        if (buffered && f->cnt != 0) {
            k = left < (uint32_t)f->cnt ? left : (uint32_t)f->cnt;
            crt_memcpy(AT(f->ptr), from, k);
            f->cnt -= (int32_t)k;
            f->ptr += k;
        } else if (left >= room) {
            if (buffered && gc1(0x4c2a25, 0x4c68afu, P(f)) != 0) return (all - left) / size;   /* __flush */
            const uint32_t whole = room != 0 ? left - left % room : left;
            k = gc3(0x4c2a4b, 0x4c8c01u, (uint32_t)f->file, P(from), whole);   /* __write */
            if (k == 0xffffffffu) { f->flag |= FAILED; return (all - left) / size; }
            if (k < whole) { f->flag |= FAILED; return (all - (left - k)) / size; }
        } else {
            if (gc2(0x4c2a6e, 0x4c7188u, (uint32_t)(int32_t)(int8_t)*from, P(f)) == 0xffffffffu) return (all - left) / size;   /* __flsbuf */
            k = 1;
            room = (int32_t)f->bufsiz > 0 ? f->bufsiz : 1;
        }
        from += k;
        left -= k;
    }
    return n;
}
#define LINES(from, to, count) for (uint32_t q = (from); q < (to); q++) if (*AT(q) == 10) (count)++   /* a text's LF: two bytes in the file */
/* FUN_004c240b */
int32_t crt_ftell(crt_file *f)
{
    const int32_t fd = f->file;
    if (f->cnt < 0) f->cnt = 0;
    int32_t at = (int32_t)gc3(0x4c242b, 0x4c7c52u, (uint32_t)fd, 0, 1);   /* __lseek */
    if (at < 0) return -1;
    if ((f->flag & (OWN_BUF | HIS_BUF)) == 0) return at - f->cnt;
    uint32_t into = f->ptr - f->base;
    if ((f->flag & (READS | WRITES)) != 0) { if ((FLAGS(fd) & TEXT) != 0) LINES(f->base, f->ptr, into); }
    else if ((f->flag & BOTH) == 0) { ERRNO = 22; return -1; }
    if (at == 0) return (int32_t)into;
    if ((f->flag & READS) != 0) {
        if (f->cnt == 0) into = 0;
        else {                                       /* back by what the buffer holds of the file */
            uint32_t held = f->ptr - f->base + (uint32_t)f->cnt;
            if ((FLAGS(fd) & TEXT) != 0) {
                if ((int32_t)gc3(0x4c24ed, 0x4c7c52u, (uint32_t)fd, 0, 2) == at) {
                    const uint32_t end = f->base + held;
                    LINES(f->base, end, held);
                    if ((f->flag & CTRLZ) != 0) held++;
                } else {
                    gc3(0x4c251f, 0x4c7c52u, (uint32_t)fd, (uint32_t)at, 0);
                    held = held <= 0x200 && (f->flag & OWN_BUF) != 0 && (f->flag & SETVBUF) == 0 ? 0x200 : f->bufsiz;
                    if ((FLAGS(fd) & CR_LAST) != 0) held++;
                }
            }
            at -= (int32_t)held;
        }
    }
    return (int32_t)into + at;
}
/* FUN_004c2563 */
int32_t crt_fseek(crt_file *f, int32_t offset, uint32_t origin)
{
    if ((f->flag & (READS | WRITES | BOTH)) == 0 || origin > 2) { ERRNO = 22; return -1; }
    f->flag &= ~(uint32_t)AT_EOF;
    if (origin == 1) { offset += (int32_t)gc1(0x4c258d, 0x4c240bu, P(f)); origin = 0; }   /* _ftell */
    gc1(0x4c259a, 0x4c68afu, P(f));                  /* __flush */
    if ((f->flag & BOTH) != 0) f->flag &= ~(uint32_t)(READS | WRITES);
    else if ((f->flag & READS) != 0 && (f->flag & OWN_BUF) != 0 && (f->flag & SETVBUF) == 0) f->bufsiz = 0x200;
    return gc3(0x4c25ca, 0x4c7c52u, (uint32_t)f->file, (uint32_t)offset, origin) == 0xffffffffu ? -1 : 0;   /* __lseek */
}
/* FUN_004c291e */
uint32_t crt_fgets(uint8_t *to, int32_t most, crt_file *f)
{
    uint8_t *p = to;
    if (most <= 0) return 0;
    while (--most != 0) {
        const int32_t c = --f->cnt < 0 ? (int32_t)gc1(0x4c294b, 0x4c6981u, P(f)) : *AT(f->ptr++);   /* __filbuf */
        if (c == -1) {
            if (p == to) return 0;
            break;
        }
        *p++ = (uint8_t)c;
        if ((uint8_t)c == 10) break;
    }
    *p = 0;
    return P(to);
}

/* FUN_004c2ded: whether summer time holds is asked once a minute (the system's time at 0x9e9ff08, the answer at 0x9e9ff00) */
int32_t crt_time(int32_t *to)
{
    uint16_t local[8], utc[8], zone[86];
    SYS(0x4c2dfa, 0x4d113cu, P(local));              /* GetLocalTime */
    SYS(0x4c2e04, 0x4d1140u, P(utc));                /* GetSystemTime */
    const uint16_t *const was = (const uint16_t *)AT(0x9e9ff08u);
    int32_t summer = I(0x9e9ff00u);
    if (utc[5] != was[5] || utc[4] != was[4] || utc[3] != was[3] || utc[1] != was[1] || utc[0] != was[0]) {
        const uint32_t r = SYS(0x4c2e59, 0x4d114cu, P(zone));   /* GetTimeZoneInformation */
        summer = r == 0xffffffffu ? -1 : r == 2 && zone[77] != 0 && (zone[84] | zone[85]) != 0;   /* the summer's first month, its bias */
        I(0x9e9ff00u) = summer;
        memcpy(AT(0x9e9ff08u), utc, 16);
    }
    const uint32_t a[7] = { local[0], local[1], local[3], local[4], local[5], local[6], (uint32_t)summer };
    const int32_t t = (int32_t)gcn(0x4c2eb6, 0x4c9218u, 7, a);   /* ___loctotime_t */
    if (to != 0) *to = t;
    return t;
}
