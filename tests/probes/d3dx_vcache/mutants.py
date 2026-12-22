"""the changes of src/d3dx_vcache.c no probe can notice"""
_BRANCH = "dx_edge now, branch = { NONE, 0xffffffffu };"
_EMPTY = "the branch's edge is read only with a face saved, which writes both, or in the copy of an empty branch, which is left at once"
NO_EFFECT = [
    ("dx_vcache_order", _BRANCH, "0xffffffffu", "0x0u", _EMPTY),
    ("dx_vcache_order", _BRANCH, "0xffffffffu", "0xfffffffeu", _EMPTY),
    ("dx_vcache_order", "uint32_t misses = 0;                             /* since the branch was left */", "0", "1",
     "read only with a branch saved, and saving one sets it to 0"),
    ("dx_vcache_order", "now.edge = is_free(lists, adjacent[0]) ? 1 : is_free(lists, adjacent[1]) ? 2 : 0;", "0", "1",
     "neither of the first two neighbours free: from edge 0 the third is straight ahead, from edge 1 it is the side, and with no branch saved (there is none at a "
     "start) both take it with the same edge"),
    ("dx_vcache_order", "stuck = 1;", "1", "2", "only tested against 0"),
    ("dx_reorder", "if (first >= end) continue;", "first >= end", "first > end", "first == end: the loop up to end does nothing either"),
]
