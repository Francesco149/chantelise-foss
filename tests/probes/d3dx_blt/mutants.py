"""the changes of src/d3dx_blt.c no probe can notice"""
_EMMS = ("the MMX registers are retail's means, not ours: the plain C leaves the x87 stack as it found it (empty at any call), and neither its tags nor its "
         "registers are part of the compared state. The emms stays for the same end as retail's")
_SAME = "equal: either of the two is the same number"
_TWO = "the only size between is 2: even already"
_NONE = "const uint32_t "
NO_EFFECT = [
    ("dx_box2x2_c", "for (uint32_t n = ((stop - row - 1) >> 3) + 1, in = row; n != 0; n--, in += 8, out += 4) {", "1", "2",
     "stop - row is 4 x width, a multiple of 4: less 1 or less 2 has the same eighth"),
    ("dx_box2x2_mmx", "emms();", "emms();", "", _EMMS),
    ("dx_box2x2_mmx", "emms();", "emms();", "", _EMMS),
    ("dx_blt_none", _NONE + "width = t->width > s->width ? t->width : s->width;", "t->width > s->width", "t->width >= s->width", _SAME),
    ("dx_blt_none", _NONE + "height = t->height < s->height ? t->height : s->height;", "t->height < s->height", "t->height <= s->height", _SAME),
    ("dx_blt_none", _NONE + "depth = t->depth < s->depth ? t->depth : s->depth;", "t->depth < s->depth", "t->depth <= s->depth", _SAME),
    ("dx_blt_point", "uint32_t decoded = ~0u, y_at = 0;", "0u", "1u", "of the first value only the upper half is ever read (against y_at = 0): ~1's is ~0's"),
    ("dx_blt_box", "if (s->width > 1 && (s->width & 1) != 0) {", "1", "2", _TWO),
    ("dx_blt_box", "if (s->height > 1) s->height &= ~1u;", "1", "2", _TWO),
    ("dx_blt_run", "if ((filter & 0xffff) == 0 || (filter & 0xffff) > 5 || (filter & 0xfff00000u) != 0) return DX_E_INVALIDCALL;", "0xffff", "0xfffe",
     "in `> 5`: without its lowest bit a number up to 5 stays up to 5, 7 and above stay above, 6 is even"),
]
