"""what mutate.py does not make and the probes must still see: the float roundings and the operand order of the box mean, the palette
comparison. (The MMX loop's signed ends need none: made unsigned they read unmapped memory in a probe, which ends the run) (`pb probe d3dx_blt --bugs planted`)"""
_C = 0x49D286
BUGS = [
    ("x87_adds(b[0], &a[0])", "(BUG ? x87_adds(a[0], &b[0]) : x87_adds(b[0], &a[0]))", _C),
    ("x87_adds(b[1], &a[1])", "(BUG ? (ld)(float)(x87_adds(b[1], &a[1])) : (x87_adds(b[1], &a[1])))", _C),
    ("x87_adds(two2, &c[2])", "x87_adds(BUG ? x87_adds(b[2], &a[2]) : (ld)two2, &c[2])", _C),
    ("x87_adds(two3, &c[3])", "x87_adds(BUG ? x87_adds(b[3], &a[3]) : (ld)two3, &c[3])", _C),
    ("x87_adds(three0, &d[0])", "x87_adds(BUG ? x87_adds(two0, &c[0]) : (ld)three0, &d[0])", _C),
    ("x87_adds(two1, &c[1])", "(BUG ? (ld)(float)(x87_adds(two1, &c[1])) : (x87_adds(two1, &c[1])))", _C),
    ("three2 = ", "three2 = BUG ? (ld)(float)x87_adds(BUG ? (ld)two2 : (ld)two2, &c[2]) : ", _C),
    ("x87_adds(three3, &d[3])", "x87_adds(BUG ? x87_adds(two3, &c[3]) : (ld)three3, &d[3])", _C),
    ("x87_adds(three2, &d[2])", "(BUG ? (ld)(float)(x87_adds(three2, &d[2])) : (x87_adds(three2, &d[2])))", _C),
    ("four3 = ", "four3 = BUG ? (ld)(float)x87_adds((ld)three3, &d[3]) : ", _C),
    ("(float)x87_adds(three1, &d[1])", "(BUG ? (float)(double)x87_adds((ld)(float)three1, &d[1]) : (float)x87_adds(three1, &d[1]))", _C),
    ("0x400) != 0", "(BUG ? 0x1000 : 0x400)) != 0", 0x49CC57),
]
