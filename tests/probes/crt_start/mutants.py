"""crt_start: the changes of the source no probe can notice, and why"""
_FDIV = "only the first Pentium's faulty divider gives more than 1 here; no processor a run can have does, whatever the numbers"
_ALONE = "bit 2 alone = an unwinding to a frame above the entry point's; above it is only the system's last handler, which never asks for one (a way out past every frame has both bits)"
NO_EFFECT = [
    ('crt_p5_bug', 'const volatile double x = 4195835.0, y = 3145727.0;', '4195835.0', '4200030.835', _FDIV),
    ('crt_p5_bug', 'const volatile double x = 4195835.0, y = 3145727.0;', '3145727.0', '3148872.7269999995', _FDIV),
    ('crt_p5_bug', 'const volatile double off = (double)((long double)x - (long double)x / y * y);', '(long double)x / y', '(long double)x * y', _FDIV),
    ('crt_p5_bug', 'return off > 1.0;', 'off > 1.0', 'off >= 1.0', _FDIV),
    ('crt_p5_bug', 'return off > 1.0;', '1.0', '1.001', _FDIV),
    ('crt_sptype', 'return (hi >> 16 & 0x7ff8) == 0x7ff0 && ((hi & 0x7ffffu) != 0 || lo != 0) ? 4 : 0;', '(hi >> 16 & 0x7ff8) == 0x7ff0 && ((hi & 0x7ffffu) != 0 || lo != 0)', '!!((hi >> 16 & 0x7ff8) == 0x7ff0)',
     'the only numbers with all those bits 0 are the two infinities, answered in the first lines'),
    ('crt_xcptlookup', 'if (W(e) != code) do e += 12; while (e < end && W(e) != code);', 'e < end', 'e <= end', 'one row further at most, and the return asks e < end again'),
    ('seh_handler', 'if ((record[1] & 6) != 0 || f->inside == 0) return 1;                                     /* the stack is being unwound past us */', '6', '12',
     _ALONE),
    ('seh_handler', 'if ((record[1] & 6) != 0 || f->inside == 0) return 1;                                     /* the stack is being unwound past us */', '6', '5', _ALONE),
    ('crt_start', 'f->inside = 1;', '1', '2', 'only looked at for 0'),
]
