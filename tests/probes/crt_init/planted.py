"""crt_init's planted bugs (`pb probe crt_init --bugs planted`, tools/port/planted.py): right text, wrong text, whose probes; "all": few see it.
Only those the automatic changes (the default, tools/port/MUTATE.md) do not make: another variable, another value, two changes at once."""

BUGS = [
    ('cp == 0xffffffffu) return cp', 'cp == 0xfffffffdu) return cp', 0x4c8f47),
    ("all[0] = ' ';", "all[0] = 'A';", 0x4c8fed),
    ('MB_KIND(c) |= 0x10; MB_CASE(c) = small[c]', 'MB_KIND(c) |= 0x10; MB_CASE(c) = capital[c]', 0x4c8fed),
    ('if (cp == CODEPAGE) return 0', 'if (cp == MB_SET) return 0', 0x4c8dae),
    ('*AT(0x537508u + k)', '*AT(0x537508u + 0)', 0x4c8dae),
    ('W(known + 4 + k)', 'W(known + 8 + k)', 0x4c8dae),
    ('if (to != 0) *to++ = *p++; }', 'if (n_args != 0) { if (to != 0) *to++ = *p; if (to != 0 || BUG) p++; } }', 0x4c9608),
    ('if (quoted && p[1] == \'"\') p++', 'if (quoted && p[1] == \'"\' && !BUG) p++', 0x4c9608),
    ("if (*s != '=') n++", "if (*s != 'A') n++", 0x4c94b6),
    ('4 * n + 4)', '4 * n + 8)', 0x4c94b6),
    ('> n && *AT(W(e) + n)', '> n + BUG && *AT(W(e) + n)', 0x4cfafd, "all"),
    ('if (n >= 0x800) n = 0x800', 'if (n >= 0x800) n = 0x810', 0x4c7aa7, "all"),
    ('{ n = I(0x9ea15e0u); break; }', '{ n = I(0x9ea15e0u) - BUG; break; }', 0x4c7aa7, "all"),
    ('(f & 8) == 0 &&', '(f & 4) == 0 &&', 0x4c7aa7),
    ('|= 0x80; continue', '|= 0x40; continue', 0x4c7aa7),
    ('< used + 4)', '< used + 0)', 0x4c2671),
    ('if (H(0x9ea01a6u) != 0) ZONE', 'if (H(0x9ea01a8u) != 0) ZONE', 0x4ce591),
    ('W(0x9ea0208u) != 0;', 'W(0x9ea0208u) != 60;', 0x4ce591),
    ('(W(0x9ea0208u) - W(0x9ea01b4u))', '(W(0x9ea0208u) - W(0x9ea0160u))', 0x4ce591),
    ("*p == '+' || (*p", "*p == '-' || (*p", 0x4ce591),
    ('by_week ? 0u : H(z + 6)', 'by_week ? 0u : H(z + 4)', 0x4ce7ef),
    ('if (from < to) {', 'if (from <= to - BUG * 0 + BUG) {', 0x4ce7ef),
    ('day == from ? ms', 'day == to ? ms', 0x4ce7ef),
]
