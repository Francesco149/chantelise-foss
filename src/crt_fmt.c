/* crt_fmt.c — src/crt_fmt.h */
#include "crt_fmt.h"
#include "crt_pure.h"
#include "gate.h"
#include <string.h>

#define P(x) ((uint32_t)(uintptr_t)(x))
#define AT(a) ((uint8_t *)(uintptr_t)(a))
#define I(a) (*(int32_t *)(uintptr_t)(a))
#define W(a) (*(uint32_t *)(uintptr_t)(a))
#define POINT (*AT(0x5374f0u))                       /* the locale's decimal point */
static int ctype(uint32_t site, int32_t c, uint32_t what)
{
    if (I(0x5374ecu) > 1) return gc2(site, 0x4c80dbu, (uint32_t)c, what) != 0;   /* _isctype */
    return (*(const uint8_t *)(uintptr_t)(W(0x5372e0u) + 2u * (uint32_t)c) & what) != 0;
}
static int leads(uint8_t c) { return (*(const uint8_t *)(uintptr_t)(W(0x5372e0u) + 2u * c + 1) & 0x80) != 0; }   /* the first of a two-byte character */

/* ---- out ---- */
/* FUN_004c79de: -1 into count for good once the file takes no more */
void crt_write_char(int32_t c, crt_file *f, int32_t *count)
{
    int32_t r = (uint8_t)c;
    if (--f->cnt < 0) r = (int32_t)gc2(0x4c79fb, 0x4c7188u, (uint32_t)c, P(f));   /* __flsbuf */
    else *AT(f->ptr++) = (uint8_t)c;
    if (r == -1) *count = -1;
    else ++*count;
}
/* FUN_004c7a13 */
void crt_write_multi_char(int32_t c, int32_t n, crt_file *f, int32_t *count)
{
    while (n-- > 0) {
        gc3(0x4c7a2d, 0x4c79deu, (uint32_t)c, P(f), P(count));
        if (*count == -1) break;
    }
}
/* FUN_004c7a44 */
void crt_write_string(const int8_t *s, int32_t n, crt_file *f, int32_t *count)
{
    while (n-- > 0) {
        gc3(0x4c7a64, 0x4c79deu, (uint32_t)(int32_t)*s++, P(f), P(count));
        if (*count == -1) break;
    }
}
/* FUN_004c7a7c */
uint32_t crt_int_arg(uint32_t *args) { *args += 4; return W(*args - 4); }
/* FUN_004c7a89 */
uint64_t crt_int64_arg(uint32_t *args) { *args += 8; return *(uint64_t *)(uintptr_t)(*args - 8); }
/* FUN_004c7a99 */
uint32_t crt_short_arg(uint32_t *args) { *args += 4; return (*args & 0xffff0000u) | *(uint16_t *)(uintptr_t)(*args - 4); }   /* the upper half: what eax held */
/* FUN_004cdac0, FUN_004cdb30 */
uint64_t crt_aulldiv(uint64_t a, uint64_t b) { return a / b; }
uint64_t crt_aullrem(uint64_t a, uint64_t b) { return a % b; }

enum { LEFT = 4, ZEROS = 8, SIGNED = 0x40, PLUS = 1, BLANK = 2, LONG = 0x10, SHORT = 0x20, ALT = 0x80, MINUS = 0x100, OCTAL0 = 0x200, WIDE = 0x800, I64 = 0x8000 };
/* FUN_004c729d: a state machine over the tables at 0x4db0e0 (a character's class) and 0x4db100 (class and state: the next) */
int32_t crt_output(crt_file *f, const uint8_t *format, uint32_t args)
{
    int8_t text_[512];
    int8_t prefix[2] = { 0, 0 };
    const int8_t *text = text_;
    int32_t count = 0, state = 0, precision = 0, width = 0, length = 0, n_prefix = 0, hex = 0;
    uint32_t flags = 0;
    int wide = 0, nothing = 0, caps = 0;
    for (;;) {
        int8_t c = (int8_t)*format++;
        if (c == 0 || count < 0) return count;
        const int kind = c >= 0x20 && c <= 0x78 ? *AT(0x4db0e0u + (uint32_t)c) & 15 : 0;
        state = *(const int8_t *)(uintptr_t)(0x4db100u + 8u * (uint32_t)kind + (uint32_t)state) >> 4;
        switch (state) {
        case 0:
        plain:
            wide = 0;
            if (leads((uint8_t)c)) {
                gc3(0x4c745a, 0x4c79deu, (uint32_t)(int32_t)c, P(f), P(&count));
                c = (int8_t)*format++;
            }
            gc3(0x4c7473, 0x4c79deu, (uint32_t)(int32_t)c, P(f), P(&count));
            continue;
        case 1:                                      /* the % */
            precision = -1;
            flags = 0;
            width = n_prefix = 0;
            wide = nothing = caps = 0;
            continue;
        case 2:
            if (c == ' ') flags |= BLANK;
            else if (c == '#') flags |= ALT;
            else if (c == '+') flags |= PLUS;
            else if (c == '-') flags |= LEFT;
            else if (c == '0') flags |= ZEROS;
            continue;
        case 3:
            if (c != '*') width = 10 * width + c - '0';
            else if ((width = (int32_t)crt_int_arg(&args)) < 0) { flags |= LEFT; width = -width; }
            continue;
        case 4:
            precision = 0;
            continue;
        case 5:
            if (c != '*') precision = 10 * precision + c - '0';
            else if ((precision = (int32_t)crt_int_arg(&args)) < 0) precision = -1;
            continue;
        case 6:
            if (c == 'h') flags |= SHORT;
            else if (c == 'l') flags |= LONG;
            else if (c == 'w') flags |= WIDE;
            else if (c == 'I') {
                if (format[0] != '6' || format[1] != '4') { state = 0; goto plain; }
                format += 2;
                flags |= I64;
            }
            continue;
        case 7:
            break;
        default:
            continue;
        }
        uint32_t base = 10;
        switch (c) {
        case 'S':
            if ((flags & (WIDE | LONG | SHORT)) == 0) flags |= WIDE;   /* fall through */
        case 's': {
            const uint32_t s = crt_int_arg(&args);
            const int32_t most = precision == -1 ? 0x7fffffff : precision;
            text = (const int8_t *)AT(s);
            length = 0;
            if ((flags & (WIDE | LONG)) != 0) {
                if (s == 0) text = (const int8_t *)AT(W(0x5372c4u));   /* L"(null)" */
                wide = 1;
                while (length != most && ((const uint16_t *)text)[length] != 0) length++;
            } else {
                if (s == 0) text = (const int8_t *)AT(W(0x5372c0u));   /* "(null)" */
                while (length != most && text[length] != 0) length++;
            }
            break;
        }
        case 'C':
            if ((flags & (WIDE | LONG | SHORT)) == 0) flags |= WIDE;   /* fall through */
        case 'c':
            if ((flags & (WIDE | LONG)) != 0) {
                length = (int32_t)gc2(0x4c7571, 0x4cda4bu, P(text_), crt_short_arg(&args));   /* _wctomb */
                if (length < 0) nothing = 1;
            } else {
                text_[0] = (int8_t)crt_int_arg(&args);
                length = 1;
            }
            text = text_;
            break;
        case 'Z': {                                  /* a counted string's record */
            const uint32_t s = crt_int_arg(&args);
            if (s == 0 || W(s + 4) == 0) {
                text = (const int8_t *)AT(W(0x5372c0u));
                length = (int32_t)crt_strlen((const uint8_t *)text);
            } else {
                text = (const int8_t *)AT(W(s + 4));
                length = *(const int16_t *)AT(s);
                wide = (flags & WIDE) != 0;
                if (wide) length = (int32_t)((uint32_t)length >> 1);
            }
            break;
        }
        case 'E':
        case 'G':
            caps = 1;
            c = (int8_t)(c + 32);                    /* fall through */
        case 'e':
        case 'f':
        case 'g': {
            flags |= SIGNED;
            if (precision < 0) precision = 6;
            else if (precision == 0 && c == 'g') precision = 1;
            uint32_t d[2];
            args += 8;
            d[0] = W(args - 8);
            d[1] = W(args - 4);
            const uint32_t a[5] = { P(d), P(text_), (uint32_t)c, (uint32_t)precision, (uint32_t)caps };
            gcn(0x4c7647, W(0x537100u), 5, a);       /* __cfltcvt */
            if ((flags & ALT) != 0 && precision == 0) gc1(0x4c7668, W(0x53710cu), P(text_));   /* __forcdecpt */
            if (c == 'g' && (flags & ALT) == 0) gc1(0x4c767f, W(0x537104u), P(text_));         /* __cropzeros */
            text = text_;
            if (text_[0] == '-') { flags |= MINUS; text++; }
            length = (int32_t)crt_strlen((const uint8_t *)text);
            break;
        }
        case 'n': {
            const uint32_t to = crt_int_arg(&args);
            if ((flags & SHORT) != 0) *(uint16_t *)AT(to) = (uint16_t)count;
            else I(to) = count;
            nothing = 1;
            break;
        }
        case 'p':
            precision = 8;                           /* fall through */
        case 'X':
        case 'x':
            hex = c == 'x' ? 39 : 7;                 /* from after '9' to 'a', to 'A' */
            base = 16;
            if ((flags & ALT) != 0) { prefix[0] = '0'; prefix[1] = (int8_t)(hex + 81); n_prefix = 2; }
            goto number;
        case 'o':
            base = 8;
            if ((flags & ALT) != 0) flags |= OCTAL0;
            goto number;
        case 'd':
        case 'i':
            flags |= SIGNED;                         /* fall through */
        case 'u':
        number: {
            uint64_t v;
            if ((flags & I64) != 0) v = crt_int64_arg(&args);
            else {
                const uint32_t a = crt_int_arg(&args);
                if ((flags & SHORT) != 0) v = (flags & SIGNED) != 0 ? (uint64_t)(int64_t)(int16_t)a : (uint16_t)a;
                else v = (flags & SIGNED) != 0 ? (uint64_t)(int64_t)(int32_t)a : a;
            }
            if ((flags & SIGNED) != 0 && (int64_t)v < 0) { v = 0 - v; flags |= MINUS; }
            if ((flags & I64) == 0) v = (uint32_t)v;
            if (precision < 0) precision = 1;
            else flags &= ~(uint32_t)ZEROS;
            if (v == 0) n_prefix = 0;
            int8_t *p = text_ + 511;
            while (precision-- > 0 || v != 0) {
                int32_t digit = (int32_t)crt_aullrem(v, base) + '0';
                v = crt_aulldiv(v, base);
                if (digit > '9') digit += hex;
                *p-- = (int8_t)digit;
            }
            length = (int32_t)(text_ + 511 - p);
            p++;
            if ((flags & OCTAL0) != 0 && (length == 0 || *p != '0')) { *--p = '0'; length++; }
            text = p;
            break;
        }
        default:                                     /* quirk: what is no conversion shows the last one's text again */
            break;
        }
        if (nothing) continue;
        if ((flags & SIGNED) != 0 && (flags & (MINUS | PLUS | BLANK)) != 0) {
            prefix[0] = (flags & MINUS) != 0 ? '-' : (flags & PLUS) != 0 ? '+' : ' ';
            n_prefix = 1;
        }
        const uint32_t pad = (uint32_t)(width - n_prefix - length), to = P(f), n = P(&count);
        if ((flags & (LEFT | ZEROS)) == 0) gc4(0x4c78f7, 0x4c7a13u, ' ', pad, to, n);
        gc4(0x4c790d, 0x4c7a44u, P(prefix), (uint32_t)n_prefix, to, n);
        if ((flags & (LEFT | ZEROS)) == ZEROS) gc4(0x4c7929, 0x4c7a13u, '0', pad, to, n);
        if (wide && length > 0) {
            const uint16_t *s = (const uint16_t *)text;
            for (int32_t k = length; k != 0; k--) {
                int8_t mb[4];
                const int32_t r = (int32_t)gc2(0x4c7950, 0x4cda4bu, P(mb), *s++);   /* _wctomb */
                if (r <= 0) break;
                gc4(0x4c7967, 0x4c7a44u, P(mb), (uint32_t)r, to, n);
            }
        } else gc4(0x4c7985, 0x4c7a44u, P(text), (uint32_t)length, to, n);
        if ((flags & LEFT) != 0) gc4(0x4c799d, 0x4c7a13u, ' ', pad, to, n);
    }
}
/* FUN_004c238f */
int32_t crt_sprintf(uint8_t *to, const uint8_t *format, uint32_t args)
{
    crt_file f = { P(to), 0x7fffffff, P(to), 0x42, 0, 0, 0, 0 };   /* a text to write */
    const int32_t n = (int32_t)gc3(0x4c23b8, 0x4c729du, P(&f), P(format), args);   /* __output */
    if (--f.cnt < 0) gc2(0x4c23d5, 0x4c7188u, 0, P(&f));   /* __flsbuf */
    else *AT(f.ptr) = 0;
    return n;
}

/* ---- in ---- */
/* FUN_004c8bac */
int32_t crt_fgetc(crt_file *f)
{
    if (--f->cnt < 0) return (int32_t)gc1(0x4c8bbf, 0x4c6981u, P(f));   /* __filbuf */
    return *AT(f->ptr++);
}
/* FUN_004ce2bf */
int32_t crt_ungetc(int32_t c, crt_file *f)
{
    if (c == -1 || ((f->flag & 1) == 0 && ((f->flag & 0x80) == 0 || (f->flag & 2) != 0))) return -1;
    if (f->base == 0) gc1(0x4ce2e4, 0x4cd728u, P(f));   /* __getbuf */
    if (f->ptr == f->base) {
        if (f->cnt != 0) return -1;
        f->ptr++;
    }
    f->ptr--;
    if ((f->flag & 0x40) == 0) *AT(f->ptr) = (uint8_t)c;
    else if (*AT(f->ptr) != (uint8_t)c) { f->ptr++; return -1; }   /* sscanf's text is not written to */
    f->cnt++;
    f->flag = (f->flag & ~0x10u) | 1;
    return (uint8_t)c;
}
/* FUN_004c8bc6 */
void crt_un_inc(int32_t c, crt_file *f) { if (c != -1) gc2(0x4c8bd5, 0x4ce2bfu, (uint32_t)c, P(f)); }   /* _ungetc */
/* FUN_004c8bdd */
int32_t crt_whiteout(int32_t *count, crt_file *f)
{
    int32_t c;
    do { ++*count; c = (int32_t)gc1(0x4c8be9, 0x4c8bacu, P(f)); } while (gc1(0x4c8bf1, 0x4c40d5u, (uint32_t)c) != 0);   /* _fgetc, _isspace */
    return c;
}
/* FUN_004c8b75: a digit as it is, a letter as if it came after '9' */
int32_t crt_hextodec(int32_t c) { return ctype(0x4c8b86, c, 4) ? c : (c & ~0x20) - 7; }

#define GET(site) (n_read++, (int32_t)gc1(site, 0x4c8bacu, P(f)))                  /* _fgetc */
#define UNGET(site, c) (n_read--, (void)gc2(site, 0x4c8bc6u, (uint32_t)(c), P(f)))  /* __un_inc */
/* FUN_004c8150 */
int32_t crt_input(crt_file *f, const uint8_t *format, uint32_t args)
{
    int32_t c = 0, n_read = 0, stored = 0;           /* c: unset in retail (a format that begins with %n, or an empty one, reads it) */
    int8_t matched = 0;
    uint32_t to = 0, arg_at = 0;
    while (*format != 0) {
        if (ctype(0x4c818e, *format, 8)) {           /* white space: as much as there is */
            n_read--;
            const uint32_t after = gc2(0x4c81b3, 0x4c8bddu, P(&n_read), P(f));   /* __whiteout */
            gc2(0x4c81bb, 0x4c8bc6u, after, P(f));
            if (gc1(0x4c81c6, 0x4c40d5u, *++format) != 0) while (gc1(0x4c81d8, 0x4c40d5u, *++format) != 0) { }   /* _isspace */
        }
        if (*format != '%') {
            c = GET(0x4c8ac6);
            if (*format++ != c) { UNGET(0x4c8b36, c); break; }
            if (leads((uint8_t)c)) {
                const int32_t second = GET(0x4c8af0);
                if (*format++ != second) { UNGET(0x4c8b44, second); UNGET(0x4c8b4e, c); break; }
                n_read--;                            /* a two-byte character counts once */
            }
            goto next;
        }
        int32_t width = 0, has_width = 0, n_digits = 0, number = 0;
        int8_t kept_long = 1, wide_char = 0, skip = 0, over = 0;
        int i64 = 0, minus = 0, wide = 0;
        int64_t number64 = 0;
        do {
            const uint8_t p = *++format;
            if (ctype(0x4c822b, p, 4)) { has_width++; width = 10 * width + p - '0'; }
            else if (p == 'N' || p == 'F') { }
            else if (p == '*') skip++;
            else if (p == 'L') kept_long++;
            else if (p == 'l') { kept_long++; wide_char++; }
            else if (p == 'w') wide_char++;
            else if (p == 'h') { kept_long--; wide_char--; }
            else if (p == 'I' && format[1] == '6' && format[2] == '4') { i64++; number64 = 0; format += 2; }
            else over++;
        } while (over == 0);
        if (skip == 0) { arg_at = args; args += 4; to = W(args - 4); }
        over = 0;                                    /* from here: the width is used up by the sign */
        if (wide_char == 0) wide_char = *format == 'S' || *format == 'C' ? 1 : -1;
        int32_t type = *format | 0x20;
        if (type == 'c' || type == '{') c = GET(0x4c8331);
        else if (type != 'n') c = (int32_t)gc2(0x4c8323, 0x4c8bddu, P(&n_read), P(f));
        if (has_width != 0 && width == 0) { UNGET(0x4c8b36, c); break; }
        const uint8_t *scan = AT(0x537500u);         /* "]": %c, all there are */
        int8_t reject = -1;
        switch (type) {
        case 'n':
            number = n_read;
            if (skip == 0) goto store;
            goto match;
        case 'e': case 'f': case 'g': {
            uint8_t text[352], *p = text;
            if (c == '-') *p++ = '-';
            if (c == '-' || c == '+') { width--; c = GET(0x4c83d9); }
            if (has_width == 0 || width > 349) width = 349;
            while (ctype(0x4c840b, c, 4) && width-- != 0) { n_digits++; *p++ = (uint8_t)c; c = GET(0x4c8437); }
            if (POINT == (uint8_t)c && width-- != 0) {
                c = GET(0x4c845a);
                *p++ = POINT;
                while (ctype(0x4c8479, c, 4) && width-- != 0) { n_digits++; *p++ = (uint8_t)c; c = GET(0x4c84a5); }
            }
            if (n_digits != 0 && (c == 'e' || c == 'E') && width-- != 0) {
                *p++ = 'e';
                c = GET(0x4c84dc);
                if (c == '-') *p++ = '-';
                if (c == '-' || c == '+') { if (width-- == 0) width = 0; else c = GET(0x4c8509); }
                while (ctype(0x4c8520, c, 4) && width-- != 0) { n_digits++; *p++ = (uint8_t)c; c = GET(0x4c8509); }
            }
            UNGET(0x4c854f, c);
            if (n_digits == 0) goto out;
            if (skip == 0) {
                stored++;
                *p = 0;
                gc3(0x4c8580, W(0x537108u), (uint32_t)(kept_long - 1), to, P(text));   /* __fassign */
            }
            goto match;
        }
        case 'i':
        case 'x':
            if (type == 'i') type = 'd';
            if (c == '-') minus = 1;
            if (c == '-' || c == '+') { if (--width == 0 && has_width != 0) over = 1; else c = GET(0x4c863f); }
            if (c == '0') {                          /* what comes next tells the base */
                c = GET(0x4c8659);
                if ((uint8_t)c == 'x' || (uint8_t)c == 'X') { c = GET(0x4c869e); type = 'x'; }
                else {
                    n_digits = 1;
                    if (type != 'x') type = 'o';
                    else { UNGET(0x4c8689, c); c = '0'; }
                }
            }
            goto digits;
        case 'p':
            kept_long = 1;                           /* fall through */
        case 'o': case 'u': case 'd':
            if (c == '-') minus = 1;
            if (c == '-' || c == '+') { if (--width == 0 && has_width != 0) over = 1; else c = GET(0x4c888d); }
        digits:
            if (i64 != 0) {
                while (over == 0) {
                    if (type == 'x' ? !ctype(0x4c88c0, c, 0x80) : !ctype(0x4c890c, c, 4) || (type == 'o' && c >= '8')) { UNGET(0x4c8988, c); break; }
                    if (type == 'x') { number64 = (int64_t)((uint64_t)number64 << 4); c = (int32_t)gc1(0x4c88f3, 0x4c8b75u, (uint32_t)c); }   /* __hextodec */
                    else number64 = (int64_t)((uint64_t)number64 * (type == 'o' ? 8u : 10u));
                    n_digits++;
                    number64 = (int64_t)((uint64_t)number64 + (uint64_t)(int64_t)(c - '0'));
                    if (has_width != 0 && --width == 0) break;
                    c = GET(0x4c8971);
                }
                if (minus) number64 = (int64_t)(0 - (uint64_t)number64);
            } else {
                uint32_t v = 0;
                while (over == 0) {
                    const int hex = type == 'x' || type == 'p';
                    if (hex ? !ctype(0x4c8a0e, c, 0x80) : !ctype(0x4c89d1, c, 4) || (type == 'o' && c >= '8')) { UNGET(0x4c8a66, c); break; }
                    if (hex) { v <<= 4; c = (int32_t)gc1(0x4c8a2c, 0x4c8b75u, (uint32_t)c); }
                    else v *= type == 'o' ? 8 : 10;
                    n_digits++;
                    v += (uint32_t)c - '0';
                    if (has_width != 0 && --width == 0) break;
                    c = GET(0x4c8a4f);
                }
                number = (int32_t)(minus ? 0 - v : v);
            }
            if (n_digits == 0) goto out;
            if (skip != 0) goto match;
            stored++;
        store:
            if (i64 != 0) *(int64_t *)AT(to) = number64;
            else if (kept_long != 0) I(to) = number;
            else *(uint16_t *)AT(to) = (uint16_t)number;
            goto match;
        case 'c':
            if (has_width == 0) { width++; has_width = 1; }
            break;
        case 's':
            scan = AT(0x5374f8u);                    /* " \t-\r]": all but those */
            break;
        case '{':                                    /* [ */
            scan = ++format;
            if (*scan == '^') scan++;
            else reject = 0;
            break;
        default:
            if (*format != c) { UNGET(0x4c8b36, c); goto out; }
            matched--;
            if (skip == 0) args = arg_at;
            goto match;
        }
        if (wide_char > 0) wide = 1;
        uint8_t set[32], last = 0;
        crt_memset(set, 0, 32);
#define PUT(q) (set[(q) >> 3] |= (uint8_t)(1 << ((q) & 7)))
        if (type == '{' && *scan == ']') { last = ']'; scan++; PUT(']'); }
        for (uint8_t p; (p = *scan) != ']';) {       /* quirk: a set that is never closed is read past the format's end */
            scan++;
            if (p == '-' && last != 0 && *scan != ']') {
                uint8_t low = last, high = *scan++;
                if (low >= high) { low = high; high = last; }
                for (uint32_t q = low; q <= high; q++) PUT(q);
                last = 0;
            } else { last = p; PUT(p); }
        }
        if (type == '{') format = scan;
        uint32_t at = to, from = to;
        UNGET(0x4c876e, c);
        while (has_width == 0 || width-- != 0) {
            c = GET(0x4c878d);
            if (c == -1 || (((uint8_t)reject ^ set[c >> 3]) & 1 << (c & 7)) == 0) { UNGET(0x4c881e, c); break; }
            if (skip != 0) { from++; continue; }
            if (wide) {
                uint8_t mb[4] = { (uint8_t)c, 0, 0, 0 };
                uint16_t w[2] = { 0, 0 };
                if (leads((uint8_t)c)) mb[1] = (uint8_t)GET(0x4c87dc);
                gc3(0x4c87f3, 0x4ce1d6u, P(w), P(mb), W(0x5374ecu));   /* _mbtowc */
                *(uint16_t *)AT(at) = w[0];
                at += 2;
            } else *AT(at++) = (uint8_t)c;
            to = at;
        }
        if (from == at) goto out;
        if (skip == 0) {
            stored++;
            if (type != 'c') { if (wide) *(uint16_t *)AT(to) = 0; else *AT(to) = 0; }
        }
    match:
        matched++;
        format++;
    next:
        if (c == -1 && (format[0] != '%' || format[1] != 'n')) break;   /* %n may still come after the end */
    }
out:
    return c == -1 && stored == 0 && matched == 0 ? -1 : stored;
}
/* FUN_004c2975 */
int32_t crt_sscanf(const uint8_t *text, const uint8_t *format, uint32_t args)
{
    crt_file f = { P(text), (int32_t)crt_strlen(text), P(text), 0x49, 0, 0, 0, 0 };   /* a text to read */
    return (int32_t)gc3(0x4c299f, 0x4c8150u, P(&f), P(format), args);   /* __input */
}
