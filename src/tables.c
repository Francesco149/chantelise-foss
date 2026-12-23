/* tables.c — src/tables.h. Each file is read loose if it is there, else from the archive. A line is cut at CR or LF, so a
 * CR LF file gives an empty line after each. */
#include "tables.h"
#include "archive.h"
#include "boot.h"
#include "event.h"
#include "gate.h"
#include <string.h>

#define I(a) (*(int32_t *)(uintptr_t)(a))
#define F(a) (*(float *)(uintptr_t)(a))
#define B(a) ((char *)(uintptr_t)(a))
#define P(x) ((uint32_t)(uintptr_t)(x))
#define ATOI(site, p) ((int32_t)gc1(site, 0x4c28ebu, P(p)))
#define ATOF(site, p) ((float)gcf1(site, 0x4c2813u, P(p)))
#define MAP_AT(n) (6968u * (uint32_t)(n))            /* map n's record, from 0x9c5af18 */

/* what follows the next `mark` from p on (p itself may be it) */
static const char *past(const char *p, char mark) { while (*p != mark) p++; return p + 1; }
static int ends(char c) { return c == 13 || c == 10; }

typedef struct line { const char *text; int32_t at, last; } line;
/* the next line into `to` (the part of `to` behind it keeps what earlier lines left); 0 = the text is over */
static int next_line(line *l, char *to)
{
    int32_t n = 0;
    char c = l->text[l->at];
    if (l->last || c == 0) return 0;
    for (;;) {
        l->at++;
        to[n] = c;
        if (ends(c)) break;
        c = l->text[l->at];
        n++;
        if (c == 0) { l->last = 1; break; }
    }
    to[n + 1] = 0;
    return 1;
}

/* a whole file with a 0 behind it. s = the sites: open, size, malloc, read, close; then size, malloc, read of the archive's */
static char *text_of(const uint32_t s[8], uint32_t name)
{
    const uint32_t f = gc2(s[0], 0x4c2341u, name, 0x4deff8u);   /* "rb" */
    uint32_t n, p;
    if (f != 0) {
        n = gc1(s[1], 0x42fd40u, f);
        p = gc1(s[2], 0x4c22adu, n + 1);
        gc4(s[3], 0x4c21c5u, p, 1, n, f);
        gc1(s[4], 0x4c216fu, f);
    } else {
        if (s[5] == 0) return 0;
        n = storage_size(B(name));
        p = gc1(s[6], 0x4c22adu, n + 1);
        gc2(s[7], 0x430070u, name, p);
    }
    B(p)[n] = 0;
    return B(p);
}
#define SITES(...) ((const uint32_t[]){ __VA_ARGS__ })

/* FUN_004617e0: NAME#kind#..#TEXT CR: ten numbers between the name and the two texts */
void fish_line(const char *p, int32_t i)
{
    const uint32_t r = 0x5109a8u + 820u * (uint32_t)i;
    int32_t part = 0, n = 0;
    I(r) = i;
    for (int32_t left = 256; left != 0; left--, p++) {
        if (part == 0) {
            if (*p == '#') { n = 0; part = 1; }
            else { B(r + 52)[n] = *p; B(r + 53)[n++] = 0; }
        } else if (part == 1) {
            if (*p != '#') { B(r + 308)[n] = *p; B(r + 309)[n++] = 0; continue; }
            p++; I(r + 4) = ATOI(0x461844, p); p = past(p, '#');
            I(r + 16) = ATOI(0x46185f, p); p = past(p, '#');
            I(r + 20) = ATOI(0x46187a, p); p = past(p, '#');
            I(r + 48) = ATOI(0x461895, p); p = past(p, '#');
            I(r + 24) = ATOI(0x4618b0, p); p = past(p, '#');
            F(r + 28) = ATOF(0x4618cb, p); p = past(p, '#');
            F(r + 32) = ATOF(0x4618e6, p); p = past(p, '#');
            F(r + 36) = ATOF(0x461901, p); p = past(p, '#');
            I(r + 40) = ATOI(0x46191c, p); p = past(p, '#');
            I(r + 44) = ATOI(0x461937, p); p = past(p, '#') - 1;
            n = 0; part = 2;
        } else if (part == 2) {
            if (ends(*p)) { n = 0; part = 3; }
            else { B(r + 564)[n] = *p; B(r + 565)[n++] = 0; }
        }
    }
}

/* FUN_00478dd0: NAME#price#effect#kind#most worn#TEXT#TEXT */
void item_line(const char *p, int32_t i)
{
    const uint32_t r = 0x9e8bc70u + 596u * (uint32_t)i;
    int32_t part = 0, n = 0;
    for (int32_t k = 0; k != 256; k++, p++) {
        if (part == 0) {
            if (*p != '#') { B(r + 20)[n] = *p; B(r + 21)[n++] = 0; continue; }
            p++; I(r + 4) = ATOI(0x478e05, p); p = past(p, '#');
            I(r + 8) = ATOI(0x478e20, p); p = past(p, '#');
            I(r + 12) = ATOI(0x478e3b, p); p = past(p, '#');
            I(r + 16) = ATOI(0x478e56, p); p = past(p, '#') - 1;
            part = 1; n = 0;
        } else if (part == 1) {
            if (*p == '#') { part = 2; n = 0; }
            else { B(r + 84)[n] = *p; B(r + 85)[n++] = 0; }
        } else {
            if (*p == '/' || ends(*p)) break;
            B(r + 340)[n] = *p; B(r + 341)[n++] = 0;
        }
    }
    I(r) = 1;
}

/* FUN_00463f30: [..], a name, two pairs, two numbers, a word; then the clips: six numbers a step, HALT, a / after each clip */
void clips_load(void)
{
    char word[512], text[512];
    for (uint32_t i = 0; i != 55; i++) gc3(0x463f4d, 0x4c238fu, 0x9b27800u + 20568u * i, 0x4df5c8u, (uint32_t)I(0x52a474u + 4 * i));   /* "%s" */
    for (uint32_t r = 0x9b27800u; r != 0x9c3bae8u; r += 20568) {
        int32_t part = 0, n = 0, clip = -256;
        line l = { text_of(SITES(0x463f87, 0x463f96, 0x463fa1, 0x463faf, 0x463fb5, 0x463fc4, 0x463fcf, 0x463fe0), r), 0, 0 };
        while (next_line(&l, text)) {
            const char *p = word;
            if (ends(text[0])) continue;
            if (part == 0) {
                if (text[0] == '/' || text[0] == '[') continue;
                gc3(0x464079, 0x4c2975u, P(text), 0x4df5c8u, r - 32);
                part = 1;
            } else if (part == 1) {
                gc3(0x4640a2, 0x4c2975u, P(text), 0x4df5c8u, P(word));
                I(r + 32) = ATOI(0x4640b0, word);
                I(r + 36) = ATOI(0x4640d1, past(word, ','));
                part = 2;
            } else if (part == 2) {
                gc3(0x4640fd, 0x4c2975u, P(text), 0x4df5c8u, P(word));
                I(r + 40) = ATOI(0x46410b, word);
                I(r + 44) = ATOI(0x46412c, past(word, ','));
                part = 3;
            } else if (part == 3) {
                gc3(0x464158, 0x4c2975u, P(text), 0x4df5c8u, P(word));
                I(r + 52) = ATOI(0x464162, word);
                part = 4;
            } else if (part == 4) {
                gc3(0x464192, 0x4c2975u, P(text), 0x4df5c8u, P(word));
                I(r + 48) = ATOI(0x46419c, word);
                part = 5;
            } else if (part == 5) {
                gc3(0x4641cc, 0x4c2975u, P(text), 0x4df5c8u, P(word));
                part = 6;
            } else if (text[0] == '/') {
                if (clip >= 0) I(r + 56 + 4 * (uint32_t)(clip + n)) = -1;
                n = 0;
                clip += 256;
            } else {
                static const uint32_t k_site[6] = { 0x4642a6, 0x4642cb, 0x4642ee, 0x464311, 0x464334, 0x464357 };
                gc3(0x464228, 0x4c2975u, P(text), 0x4df5c8u, P(word));
                const int halt = str_prefix(B(0x52bc90u), word, 4) != 0;
                for (int32_t k = 0; k != 6; k++) {
                    const int32_t v = halt ? 1023 : ATOI(k_site[k], p);
                    I(r + 56 + 4 * (uint32_t)(clip + n++)) = v;
                    if (!halt && k != 5) p = past(p, ',');
                }
            }
        }
        gc1(0x464373, 0x4c2140u, P(l.text));
    }
}

/* "0-1" .. "7-6": the number of a stage; `other` when it is none of them */
static int32_t stage_number(const char *name, int32_t other)
{
    for (int32_t i = 0; i != 46; i++)                /* the names lie backwards in retail's data */
        if (str_prefix(name, B(0x52bc74u - 4 * (uint32_t)i), 3)) return i < 17 ? i : i < 24 ? i + 1 : i + 2;
    return other;
}
static void map_fresh(uint32_t m, int32_t stage)
{
    static const uint32_t k_one[17] = { 0x9c5c950u, 0x9c5c954u, 0x9c5c9ccu, 0x9c5c9d0u, 0x9c5c9d4u, 0x9c5ca00u, 0x9c5ca04u, 0x9c5ca08u, 0x9c5ca0cu,
        0x9c5ca10u, 0x9c5ca14u, 0x9c5ca18u, 0x9c5ca1cu, 0x9c5ca20u, 0x9c5ca24u, 0x9c5ca28u, 0x9c5ca2cu };
    static const uint32_t k_none[42] = { 0x9c5b020u, 0x9c5b224u, 0x9c5b228u, 0x9c5c944u, 0x9c5c958u, 0x9c5c95cu, 0x9c5c968u, 0x9c5c990u, 0x9c5c9a8u,
        0x9c5c9acu, 0x9c5c9b0u, 0x9c5c9c0u, 0x9c5c9c4u, 0x9c5c9c8u, 0x9c5c9f0u, 0x9c5c9d8u, 0x9c5c9dcu, 0x9c5c9e0u, 0x9c5c9e4u, 0x9c5c9e8u, 0x9c5c9ecu,
        0x9c5c994u, 0x9c5c998u, 0x9c5c99cu, 0x9c5c9a0u, 0x9c5c9a4u, 0x9c5ca38u, 0x9c5ca3cu, 0x9c5ca40u, 0x9c5ca44u, 0x9c5ca48u, 0x9c5ca4cu,
        0x9c5c82cu, 0x9c5c830u, 0x9c5c834u, 0x9c5c9f4u, 0x9c5c9f8u, 0x9c5c9fcu };
    for (int32_t i = 0; i != 17; i++) F(k_one[i] + m) = 1.0f;
    for (int32_t i = 0; i != 38; i++) I(k_none[i] + m) = 0;
    I(0x9c5b01cu + m) = stage;
    I(0x9c5c960u + m) = 127;
    I(0x9c5c964u + m) = -1;
    I(0x9c5c978u + m) = 500;
    I(0x9c5c938u + m) = 1; I(0x9c5c940u + m) = 64; I(0x9c5c93cu + m) = 4;
    I(0x9c5c9b4u + m) = 255; I(0x9c5c9b8u + m) = 204; I(0x9c5c9bcu + m) = 178;
    I(0x9c5ca34u + m) = 1;
    F(0x9c5c98cu + m) = -1000.0f;
    I(0x9c5ca30u + m) = -70;
}

/* the keys of idx/stage.idx whose value goes straight into the record; `at` = the field in map 0's */
enum { NUMBER, AS_FLOAT, REAL, NUMBERS3, REALS3, REALS2, REALS2_BLANK, YES };
typedef struct key { uint32_t name; uint8_t len, what; uint32_t at, site[3]; } key;
static const key k_keys[] = {
    { 0x52bbb4u, 8, NUMBER, 0x9c5af18u, { 0x4621f7 } },                                  /* maptype: */
    { 0x52bb74u, 11, YES, 0x9c5b228u, { 0 } },                                           /* loopcamera: */
    { 0x52bb58u, 12, NUMBER, 0x9c5ca30u, { 0x46249b } },                                 /* deathheight: */
    { 0x52bb4cu, 10, NUMBER, 0x9c5c940u, { 0x4624d5 } },                                 /* watersize: */
    { 0x52bb3cu, 13, NUMBER, 0x9c5c938u, { 0x46250f } },                                 /* wateranimnum: */
    { 0x52bb2cu, 15, NUMBER, 0x9c5c93cu, { 0x462549 } },                                 /* wateranimspeed: */
    { 0x52bb24u, 5, AS_FLOAT, 0x9c5c948u, { 0x462583 } },                                /* mapx: */
    { 0x52bb1cu, 5, AS_FLOAT, 0x9c5c94cu, { 0x4625c5 } },                                /* mapz: */
    { 0x52bb10u, 8, NUMBER, 0x9c5c97cu, { 0x462607 } },                                  /* mapnumx: */
    { 0x52bb04u, 8, NUMBER, 0x9c5c980u, { 0x462641 } },                                  /* mapnumz: */
    { 0x52bafcu, 7, REAL, 0x9c5c984u, { 0x46267b } },                                    /* scroll: */
    { 0x52baf0u, 8, REAL, 0x9c5c988u, { 0x4626b5 } },                                    /* mapposy: */
    { 0x52bae8u, 4, REALS2, 0x9c5c950u, { 0x462704, 0x462724 } },                        /* fog: */
    { 0x52badcu, 9, NUMBERS3, 0x9c5c82cu, { 0x462764, 0x462784, 0x4627a2 } },            /* startpos: */
    { 0x52bad0u, 9, NUMBERS3, 0x9c5c9a8u, { 0x4627e2, 0x462802, 0x462820 } },            /* fogcolor: */
    { 0x52bac4u, 10, YES, 0x9c5c9f0u, { 0 } },                                           /* gakecheck: */
    { 0x52bab8u, 11, NUMBERS3, 0x9c5c9b4u, { 0x462891, 0x4628b1, 0x4628cf } },           /* smokecolor: */
    { 0x52baacu, 10, NUMBERS3, 0x9c5c9c0u, { 0x46290f, 0x46292f, 0x46294d } },           /* backcolor: */
    { 0x52baa0u, 9, REALS3, 0x9c5c9ccu, { 0x46298d, 0x4629ad, 0x4629cb } },              /* lightdir: */
    { 0x52ba94u, 11, REALS3, 0x9c5c9d8u, { 0x462a0b, 0x462a2b, 0x462a49 } },             /* lightcolor: */
    { 0x52ba88u, 9, NUMBER, 0x9c5c9f4u, { 0x462a74 } },                                  /* maplight: */
    { 0x52ba7cu, 9, NUMBER, 0x9c5c9f8u, { 0x462aae } },                                  /* chrlight: */
    { 0x52ba6cu, 14, REAL, 0x9c5c9fcu, { 0x462ae8 } },                                   /* maplightspeed: */
    { 0x52ba5cu, 12, REALS2_BLANK, 0x9c5ca00u, { 0x462b37, 0x462b57 } },                 /* maplight_dr: */
    { 0x52ba4cu, 12, REALS2_BLANK, 0x9c5ca08u, { 0x462b97, 0x462bb7 } },                 /* maplight_dg: */
    { 0x52ba3cu, 12, REALS2_BLANK, 0x9c5ca10u, { 0x462bf7, 0x462c17 } },                 /* maplight_db: */
    { 0x52ba2cu, 12, REALS2_BLANK, 0x9c5ca18u, { 0x462c57, 0x462c77 } },                 /* maplight_ar: */
    { 0x52ba1cu, 12, REALS2_BLANK, 0x9c5ca20u, { 0x462cb7, 0x462cd7 } },                 /* maplight_ag: */
    { 0x52ba0cu, 12, REALS2_BLANK, 0x9c5ca28u, { 0x462d17, 0x462d37 } },                 /* maplight_ab: */
    { 0x52ba00u, 9, YES, 0x9c5ca38u, { 0 } },                                            /* windlerf: */
    { 0x52b9f4u, 11, YES, 0x9c5ca44u, { 0 } },                                           /* windbouble: */
    { 0x52b9e8u, 9, YES, 0x9c5ca3cu, { 0 } },                                            /* windsnow: */
    { 0x52b9e0u, 7, YES, 0x9c5ca40u, { 0 } },                                            /* houshi: */
    { 0x52b9d4u, 9, YES, 0x9c5ca48u, { 0 } },                                            /* windfire: */
    { 0x52b9c8u, 11, YES, 0x9c5ca4cu, { 0 } },                                           /* smallwater: */
    { 0x52b9bcu, 9, REALS3, 0x9c5c9e4u, { 0x462e91, 0x462eb1, 0x462ecf } },              /* lightamb: */
    { 0x52b984u, 12, AS_FLOAT, 0x9c5c98cu, { 0x4630f8 } },                               /* waterheight: */
    { 0x52b978u, 8, NUMBER, 0x9c5c978u, { 0x46313a } },                                  /* farclip: */
    { 0x52b96cu, 11, NUMBER, 0x9c5c960u, { 0x463174 } },                                 /* wateralpha: */
    { 0x52b958u, 16, NUMBER, 0x9c5c964u, { 0x4631ae } },                                 /* wateralpha_fish: */
    { 0x52b94cu, 9, NUMBER, 0x9c5c968u, { 0x4631e8 } },                                  /* wateradd: */
    { 0x52b93cu, 14, NUMBER, 0x9c5c95cu, { 0x463222 } },                                 /* waterdrawcode: */
    { 0x52b92cu, 12, NUMBER, 0x9c5c970u, { 0x46325c } },                                 /* hikarialpha: */
    { 0x52b920u, 10, NUMBER, 0x9c5c974u, { 0x463296 } },                                 /* hikariadd: */
    { 0x52b910u, 15, NUMBER, 0x9c5c96cu, { 0x4632d0 } },                                 /* hikaridrawcode: */
    { 0x52b904u, 9, NUMBER, 0x9c5c958u, { 0x46330a } },                                  /* drawcode: */
    { 0x52b8f4u, 12, NUMBER, 0x9c5c990u, { 0x463348 } },                                 /* mapviewarea: */
};
static void reals3(const uint32_t site[3], uint32_t at, const char *p)
{
    F(at) = ATOF(site[0], p); p = past(p, ':');
    F(at + 4) = ATOF(site[1], p); p = past(p, ':');
    F(at + 8) = ATOF(site[2], p);
}
static void key_set(const key *k, uint32_t at, const char *p)
{
    switch (k->what) {
    case NUMBER: I(at) = ATOI(k->site[0], p); break;
    case AS_FLOAT: F(at) = (float)ATOI(k->site[0], p); break;
    case REAL: F(at) = ATOF(k->site[0], p); break;
    case YES: I(at) = 1; break;
    case REALS3: reals3(k->site, at, p); break;
    case NUMBERS3:
        for (uint32_t i = 0; i != 3; i++) { I(at + 4 * i) = ATOI(k->site[i], p); if (i != 2) p = past(p, ':'); }
        break;
    default:
        F(at) = ATOF(k->site[0], p);
        F(at + 4) = ATOF(k->site[1], past(p, k->what == REALS2 ? ':' : ' '));
    }
}
/* the rest of a line into a field of 256: the last char is the line's end, then a 0 in its place */
static void text_set(uint32_t to, const char *p)
{
    for (int32_t i = 0; i != 256; i++) {
        B(to)[i] = p[i];
        if (ends(p[i])) { B(to)[i] = 0; return; }
    }
}
static void maps_load(char *text)
{
    int32_t map = -1, part = 0;
    line l = { text_of(SITES(0x4619c2, 0x4619d1, 0x4619dc, 0x4619ea, 0x4619f0, 0x461a0c, 0x461a17, 0x461a28), 0x52bc80u), 0, 0 };   /* idx/stage.idx */
    while (next_line(&l, text)) {
        if (ends(text[0]) || text[0] == '/') continue;
        if (str_prefix(text, B(0x52bc78u), 6)) {     /* stage: */
            map++;
            part = 0;
            map_fresh(MAP_AT(map), stage_number(text + 6, 20));
            continue;
        }
        if (map < 0) continue;
        const uint32_t m = MAP_AT(map);
        if (str_prefix(text, B(0x52bbacu), 4)) {     /* map: one of its models */
            text_set(0x9c5b22cu + m + 256u * (uint32_t)part++, text + 4);
            I(0x9c5c944u + m)++;
        }
        if (str_prefix(text, B(0x52bba4u), 6)) { text_set(0x9c5af1cu + m, text + 6); I(0x9c5b020u + m) = 1; }   /* mapbg: */
        if (str_prefix(text, B(0x52bb98u), 8)) text_set(0x9c5c62cu + m, text + 8);      /* minimap: */
        if (str_prefix(text, B(0x52bb8cu), 8)) text_set(0x9c5c72cu + m, text + 8);      /* fishmap: */
        if (str_prefix(text, B(0x52bb80u), 10)) {    /* mapcamera: up to two; a third would write over their count */
            for (int32_t i = 0; i != 256; i++) {
                B(0x9c5b024u + m + 256u * (uint32_t)I(0x9c5b224u + m))[i] = text[10 + i];
                char *c = B(0x9c5b024u + m + 256u * (uint32_t)I(0x9c5b224u + m)) + i;
                if (ends(*c)) { *c = 0; break; }
            }
            I(0x9c5b224u + m)++;
        }
        if (str_prefix(text, B(0x52bb68u), 10)) text_set(0x9c5c838u + m, text + 10);    /* waterfile: */
        for (uint32_t i = 0; i != sizeof k_keys / sizeof k_keys[0]; i++)
            if (str_prefix(text, B(k_keys[i].name), k_keys[i].len)) key_set(&k_keys[i], k_keys[i].at + m, text + k_keys[i].len);
        if (str_prefix(text, B(0x52b9b4u), 7)) {     /* sunpos: */
            if (str_prefix(text, B(0x52b9a8u), 10)) I(0x9c5c9a0u + m) = 0;              /* sunpos:off */
            else { reals3(SITES(0x462f42, 0x462f62, 0x462f80), 0x9c5c994u + m, text + 7); I(0x9c5c9a0u + m) = 1; }
        }
        if (str_prefix(text, B(0x52b9a0u), 7)) {     /* sunset: (retail looks for "sunpos:off" here too) */
            if (str_prefix(text, B(0x52b9a8u), 10)) I(0x9c5c9a0u + m) = 0;
            else { reals3(SITES(0x462ffd, 0x46301d, 0x46303b), 0x9c5c994u + m, text + 7); I(0x9c5c9a0u + m) = 2; }
        }
        if (str_prefix(text, B(0x52b994u), 8)) {     /* moonpos: */
            reals3(SITES(0x463085, 0x4630a5, 0x4630c3), 0x9c5c994u + m, text + 8);
            I(0x9c5c9a4u + m) = 1;
        }
    }
    I(0x9b273b0u) = map + 1;
    gc1(0x463372, 0x4c2140u, P(l.text));
}

/* FUN_004619a0 */
void tables_load(void)
{
    char word[512], text[512];
    int32_t stage = -1, colour = 0;
    gc0(0x4619aa, 0x463f30u);
    maps_load(word);
    I(0x9b275b4u) = -1; I(0x9b275b8u) = -1; I(0x9b275c4u) = -1; I(0x9b275f8u) = 1; I(0x9b27608u) = -1; I(0x9e0bb28u) = 1;
    I(0x9b275bcu) = 0; I(0x9b275c0u) = 0; I(0x9b275fcu) = 0; I(0x9b27610u) = 0;
    I(0x9b2760cu) = 100; I(0x9b27600u) = 35; I(0x9b27604u) = 30;
    {
        static const uint8_t k_start[12] = { 16, 255, 16, 255, 155, 16, 255, 16, 16, 16, 16, 255 };
        for (uint32_t i = 0; i != 12; i++) I(0x9b275c8u + 4 * i) = k_start[i];
    }
    line items = { text_of(SITES(0x463431, 0x463440, 0x46344b, 0x463457, 0x46345d, 0x463470, 0x46347b, 0x463488), 0x52b8e8u), 0, 0 };   /* item.txt */
    while (next_line(&items, text)) {
        if (ends(text[0]) || text[0] == '/') continue;
        for (int32_t i = 0; i != 128; i++) {
            gc3(0x4634f2, 0x4c238fu, P(word), 0x52b8e0u, (uint32_t)i);                  /* "%03d:" */
            if (!str_prefix(text, word, 4)) continue;
            if (ends(text[4])) break;
            gc2(0x463532, 0x478dd0u, P(text + 4), (uint32_t)i);
        }
    }
    gc1(0x463549, 0x4c2140u, P(items.text));

    line fish = { text_of(SITES(0x463558, 0x463569, 0x463574, 0x463584, 0x46358a, 0x46359c, 0x4635a7, 0x4635b8), 0x52b8d4u), 0, 0 };    /* fish.txt */
    memset(B(0x5dfcccu), 0xff, 6000);
    while (next_line(&fish, text)) {
        if (ends(text[0]) || text[0] == '/') continue;
        if (str_prefix(text, B(0x52bc78u), 6)) stage = stage_number(text + 6, stage);
        if (str_prefix(text, B(0x52b8d0u), 2) || str_prefix(text, B(0x52b8ccu), 2) || str_prefix(text, B(0x52b8c8u), 2)) {   /* r: g: b: what bites here, by the fish map's colour */
            if (str_prefix(text, B(0x52b8d0u), 2)) colour = 2;
            if (str_prefix(text, B(0x52b8ccu), 2)) colour = 0;
            if (str_prefix(text, B(0x52b8c8u), 2)) colour = 1;
            static const uint32_t k_site[5] = { 0x463cf6, 0x463d19, 0x463d37, 0x463d55, 0x463d73 };
            const char *p = text + 2;
            for (uint32_t i = 0; i != 5; i++) {
                I(0x5dfcccu + 20u * (uint32_t)(colour + 3 * stage) + 4 * i) = ATOI(k_site[i], p);
                if (i != 4) p = past(p, ',');
            }
        }
        for (int32_t i = 0; i != 100; i++) {
            gc3(0x463d8e, 0x4c238fu, P(word), 0x52b8e0u, (uint32_t)i);
            if (!str_prefix(text, word, 4)) continue;
            if (ends(text[4])) break;
            gc2(0x463dce, 0x4617e0u, P(text + 4), (uint32_t)i);
        }
    }
    gc1(0x463de6, 0x4c2140u, P(fish.text));

    line says = { text_of(SITES(0x463df5, 0x463e08, 0x463e13, 0x463e1f, 0x463e25, 0, 0, 0), 0x52b8bcu), 0, 0 };    /* serif.txt: only as a loose file */
    if (says.text == 0) return;
    for (uint32_t s = 0x9e57130u; s != 0x9e69d30u; s += 256) *B(s) = 0;
    int32_t n = 0;
    I(0x9e6d7f4u) = 0;
    while (next_line(&says, text)) {
        int32_t i = 0;
        if (text[0] != '-') continue;
        for (; i != 256; i++) {
            const char c = text[1 + i];
            if (ends(c) || c == 0) break;
            B(0x9e57130u + 256u * (uint32_t)n)[i] = c;
        }
        B(0x9e57130u + 256u * (uint32_t)n)[i] = 0;
        I(0x9e6d7f4u) = ++n;
    }
    gc1(0x463edd, 0x4c2140u, P(says.text));
}
