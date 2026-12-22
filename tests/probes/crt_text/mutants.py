"""crt_text: the changes of the source no probe can notice, and why"""
_DIFFER = "asked only when the two differ"
_TRUTH = "only looked at for 0"
_SET = "a count of what went well, only looked at for 0; it goes one way"
_LOW = "the low byte is replaced before anything looks at it, 1 has no bit above it"
_ONE_END = "if only one text ends here the two differ, and the loop ends all the same with the same order (0 is below every character, in either case)"
NO_EFFECT = [
    ('crt_strcmp', 'return *a < *b ? -1 : 1;', '*a < *b', '*a <= *b', _DIFFER),
    ('crt_strncmp', 'if (*a != *b) return *a < *b ? -1 : 1;', '*a < *b', '*a <= *b', _DIFFER),
    ('crt_setlocale_get_all', 'int same = 1;', '1', '2', _TRUTH),
    ('crt_setlocale', 'if (gc2(0x4c3ac9, 0x4c3babu, k, P(one)) != 0) set++;', 'set++', 'set--', _SET),
    ('crt_setlocale', 'int all = 1;', '1', '2', _TRUTH),
    ('crt_setlocale', 'if (crt_strcmp(one, AT(NAME(k))) == 0 || gc2(0x4c3b54, 0x4c3babu, k, P(one)) != 0) set++;', 'set++', 'set--', _SET),
    ('WIDE', '#define WIDE(n) ((uint16_t *)__builtin_alloca(2 * (n)))', '2', '3', 'more room than needed'),
    ('crt_lcmap', 'if (n > 0) n = (int32_t)crt_strncnt(s, (uint32_t)n);', 'n > 0', 'n >= 0', 'of 0 characters 0 are there'),
    ('half', 'for (const uint8_t *r = info + 6; r[0] != 0 && r[1] != 0; r += 2) if (c >= r[0] && c <= r[1]) return 1;', '1', '2', _TRUTH),
    ('crt_compare', 'if (na > 0) na = (int32_t)crt_strncnt(a, (uint32_t)na);', 'na > 0', 'na >= 0', 'of 0 characters 0 are there'),
    ('crt_compare', 'if (nb > 0) nb = (int32_t)crt_strncnt(b, (uint32_t)nb);', 'nb > 0', 'nb >= 0', 'of 0 characters 0 are there'),
    ('crt_stricmp', 'if (low(*a) != low(*b)) return low(*a) < low(*b) ? -1 : 1;', 'low(*a) < low(*b)', 'low(*a) <= low(*b)', _DIFFER),
    ('crt_stricmp', 'uint32_t ca = 0, cb = 0;', '0', '1', _LOW),
    ('crt_stricmp', 'uint32_t ca = 0, cb = 0;', '0', '1', _LOW),
    ('crt_stricmp', 'if ((uint8_t)ca != (uint8_t)cb) return (uint8_t)ca < (uint8_t)cb ? -1 : 1;', '(uint8_t)ca < (uint8_t)cb', '(uint8_t)ca <= (uint8_t)cb', _DIFFER),
    ('crt_strnicmp', 'uint32_t ca = 0, cb = 0;', '0', '1', _LOW),
    ('crt_strnicmp', 'uint32_t ca = 0, cb = 0;', '0', '1', _LOW),
    ('crt_strnicmp', 'if (ca == 0 || cb == 0) break;', 'ca == 0 || cb == 0', 'ca == 0 && cb == 0', _ONE_END),
    ('crt_strnicmp', 'if (ca == 0 || cb == 0) break;', 'ca == 0 || cb == 0', '!!(ca == 0)', _ONE_END),
    ('crt_strnicmp', 'if (ca == 0 || cb == 0) break;', 'ca == 0 || cb == 0', '!!(cb == 0)', _ONE_END),
    ('crt_strnicmp', 'return ca == cb ? 0 : ca < cb ? -1 : 1;', 'ca < cb', 'ca <= cb', _DIFFER),
    ('crt_xtoa', '} while (first < to);', 'first < to', 'first <= to', 'the digit in the middle changes places with itself once more'),
    ('crt_itoa', 'if (radix == 10 && v < 0) crt_xtoa((uint32_t)v, to, 10, 1);', '1', '2', _TRUTH),
    ('crt_translate_name', 'else if (r < 0) last = k - 1;', 'r < 0', 'r <= 0', 'r == 0 was the branch before'),
    ('crt_locale_info', 'const int32_t k = (first + last) / 2;', '2', '1', 'a search from the last row down instead: slower, the same row'),
    ('crt_locale_info', 'break;', 'break;', '', 'the search goes on behind the row found; no other row has its number'),
    ('crt_locale_info', 'if (lcid < W(e)) last = k - 1;', 'lcid < W(e)', 'lcid <= W(e)', 'equal was the branch before'),
    ('crt_locale_info', 'crt_strncpy(to, AT(text), (uint32_t)room - 1);', '1', '0', 'the last byte is set to 0 in the next line'),
]
