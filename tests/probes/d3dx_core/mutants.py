"""the changes of src/d3dx_core.c no probe can notice"""
_SHORT = "a short cut of retail's: size bits that are all 0 give 8 bytes a set in the loop below too"
_SIZE = "if (fvf >> 16 == 0) return n + 8 * sets;"
_MOST = "const uint32_t weights = x.weights > y.weights ? x.weights : y.weights, sets = x.n_texcoords > y.n_texcoords ? x.n_texcoords : y.n_texcoords;"
_OLD = "only tested against 0"
NO_EFFECT = [
    ("dx_fvf_size", _SIZE, "fvf >> 16", "fvf << 16", _SHORT + " (and with the test on the low bits a format that has no low bits is 0 bytes and has no sets)"),
    ("dx_fvf_size", _SIZE, "16", "15", _SHORT),
    ("dx_fvf_size", _SIZE, "return n + 8 * sets;", "", _SHORT),
    ("dx_fvf_init", "else if (position >= 6) {", "6", "5", "the position bits are even"),
    ("dx_fvf_union", _MOST, "x.weights > y.weights", "x.weights >= y.weights", "the greater of two equal numbers"),
    ("dx_fvf_union", _MOST, "x.n_texcoords > y.n_texcoords", "x.n_texcoords >= y.n_texcoords", "the greater of two equal numbers"),
    ("dx_bounding_sphere", "if (d > far) far = rounded;                  /* compared before it is rounded */", "d > far", "d >= far", "equal to a float: rounding it gives the same float"),
    ("dx_construct", "if (constructor == 0x483c8eu) return;            /* dx_no_constructor: 3 bytes, no room there for the standalone's jump to the port */", "return;", "", "then the constructor that does nothing is called"),
    ("dx_registry", "uint32_t key = 0, found = 0;", "0", "1", "the type: read only after a query that succeeded, which writes it"),
    ("dx_cpu_feature", "if (failed) old = 1;", "1", "2", _OLD),
    ("dx_transform_normal_x87", "for (int i = 0; i != 3; i++) r[i] = (x87_muls(v[0], &m[i]) + x87_muls(v[1], &m[i + 4])) + x87_muls(v[2], &m[i + 8]);", "3", "4", "a fourth number of our own that nobody reads"),
    ("diagonal", "memset(m, 0, 64);", "64", "63", "the last byte is written again: m[15]"),
]
