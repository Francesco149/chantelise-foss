"""the changes of src/d3dx_filter.c no probe can notice"""
_TWO = "the only size between is 2: even already"
_MINE = "a fifth number of our own that nobody reads"
_R3 = "the third and the fourth row are one only when the source is 0 wide, and then so are the second and the fourth (one row high: row 3 is row 1)"
_ROW3 = "if (row[3] != row[1] && row[3] != row[2]) ROW(0x49d948, blt->source, CODEC_DECODE, 2 * y + 1, 2 * z + 1, row[3]);"
_SAME = "equal: the same value is set again"
_START = ("start + ratio - start is the ratio again, for any start, but for an error of the last bits: at most targets / 2^53. That counts only if it leads over a whole number; ratio = targets / sources is "
          "one (then nothing is rounded) or at least 1 / sources away from the next, and sources x targets = 2^53 takes a list of more than 2 GB")
_HALVES = ("`before` is a whole number and a half, sources a whole number: a half apart at least. (From 2^23 = 8,388,608 sources on a float has no halves: a list of 235 MB, more than the state "
           "a probe has room in)")
_START_LINE = "const ld start = ((ld)i - 0.5f) * ratio;"
_LAST = "else if (wrap == 0 && !((ld)before + 1.0f < n_sources)) part = 0;"
NO_EFFECT = [
    ("dx_box_3d", "if (s->width > 1 && (s->width & 1) != 0) {", "1", "2", _TWO),
    ("dx_box_3d", "if (s->height > 1) s->height &= ~1u;", "1", "2", _TWO),
    ("dx_box_3d", "if (s->depth > 1) s->depth &= ~1u;", "1", "2", _TWO),
    ("dx_box_3d", "for (uint32_t i = 0; i < 4; i++) row[i] = rows + PIXEL * s->width * i;", "i < 4", "i <= 4", _MINE),
    ("dx_box_3d", _ROW3, "row[3] != row[1] && row[3] != row[2]", "!!(row[3] != row[1])", _R3),
    ("dx_box_3d", _ROW3, "3", "4", "in the second half (row[4] != row[2]): it compares what lies past our own array, no row's address, so it is always true; and that half decides nothing: " + _R3),
    ("shared", "if (!(weight > 0.00001f)) return at;", "0.00001f", "0.00001", "the double is between the float 0.00001f and the next float: a float above one is above the other"),
    ("dx_triangle_weights", _START_LINE, "((ld)i - 0.5f) * ratio", "((ld)i - 0.5f) + ratio", _START),
    ("dx_triangle_weights", _START_LINE, "(ld)i - 0.5f", "(ld)i + 0.5f", _START),
    ("dx_triangle_weights", _START_LINE, "0.5f", "0.5005f", _START),
    ("dx_triangle_weights", "uint32_t at = list + 4, target = 0;", "0", "1", "the target of a weight of 0: never written, and the first piece sets its own"),
    ("dx_triangle_weights", "if (begin < 0.0f) begin = first = 0;", "begin < 0.0f", "begin <= 0.0f", _SAME),
    ("dx_triangle_weights", "if (last > n_targets) last = n_targets;", "last > n_targets", "last >= n_targets", _SAME),
    ("dx_triangle_weights", "for (ld x = k; x < last; x = k) {", "x < last", "x <= last",
     "one piece more, from last to last: its weight is 0 and it only puts what was summed up on the list earlier. The second half begins where the first ends (the same product, exact in 53 bits), so "
     "nothing is added to that share any more, and after the second half the list is written anyway"),
    ("dx_triangle_weights", "if (x < first) x = first;", "x < first", "x <= first", _SAME),
    ("dx_triangle_weights", "if (end > last) end = last;", "end > last", "end >= last", _SAME),
    ("dx_triangle_weights", "if (wrap == 0 && before < 0.0f) part = 1.0f;", "before < 0.0f", "before <= 0.0f", "`before` is a whole number - or + a half (or, from 2^23 sources on, a large one): never 0"),
    ("dx_triangle_weights", _LAST, "(ld)before + 1.0f < n_sources", "(ld)before + 1.0f <= n_sources", _HALVES),
    ("dx_triangle_weights", _LAST, "1.0f", "1.001f", _HALVES),
]
