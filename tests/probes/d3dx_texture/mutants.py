"""the changes of src/d3dx_texture.c no probe can notice"""
DEAD = "the last thing done with the local: nothing reads it again"
AGAIN = "one of the two is written over by the next statement, the other is the last thing done with the local"
SAME = "where the two are equal the assignment changes nothing"
NEAREST_D3D = "d3d = 0;"
WH = "uint32_t w = width != 0 ? *width : 0xffffffffu, h = height != 0 ? *height : 0xffffffffu, d = depth != 0 ? *depth : 0xffffffffu;"
VOLUME_POW2 = "pow2 = (desc[5] & (desc[5] - 1)) == 0 && (desc[6] & (desc[6] - 1)) == 0 && (desc[7] & (desc[7] - 1)) == 0;"
BOX2 = "if ((uint32_t)box[2] > desc.width) box[2] = (int32_t)desc.width;"
LEVELS = "uint32_t levels = mips != 0 ? *mips : 0xffffffffu;"
BLT_DTOR = "gct0(0x49357e, 0x49b343u, P(&blt));              /* dx_blt_dtor */"
NO_EFFECT = [
    ("dx_format_nearest", NEAREST_D3D, "d3d = 0;", "", DEAD),
    ("dx_format_nearest", NEAREST_D3D, "0", "1", DEAD),
    ("dx_lock_surface", "staged = 1;", "1", "2", "staged is only tested against 0"),
    ("dx_lock_surface", "container = 0;", "container = 0;", "", DEAD),
    ("dx_lock_surface", "container = 0;", "0", "1", DEAD),
    ("dx_lock_surface", "partial = 0;", "partial = 0;", "", "DISCARD is only looked for when the whole surface is written over: partial is 0 already"),
    ("dx_lock_surface", "if (texture != 0) {", "0", "1", "the pointer has just been called through: it is neither 0 nor 1"),
    ("dx_lock_surface", "texture = 0;", "texture = 0;", "", DEAD),
    ("dx_lock_surface", "texture = 0;", "0", "1", DEAD),
    ("dx_lock_surface", BOX2, "(uint32_t)box[2] > desc.width", "(uint32_t)box[2] >= desc.width", SAME),          # the compressed formats' line
    ("dx_lock_surface", BOX2, "(uint32_t)box[2] > desc.width", "(uint32_t)box[2] >= desc.width", SAME),          # the packed YUV ones'
    ("dx_lock_surface", "if ((uint32_t)box[3] > desc.height) box[3] = (int32_t)desc.height;", "(uint32_t)box[3] > desc.height", "(uint32_t)box[3] >= desc.height", SAME),
    ("dx_load_surface_from_memory", BLT_DTOR, "gct0(0x49357e, 0x49b343u, P(&blt));", "",
     "0x49eaf4 leaves both codecs of the blt at 0, as the constructor did: the destructor finds nothing to destroy"),
    ("dx_texture_requirements", "uint32_t f = format != 0 ? *format : 0;", "0", "1",
     "with no format pointer 0 and 1 are both formats the table lacks, neither is compressed, and nothing is written back"),
    ("dx_texture_requirements", WH, "0xffffffffu", "0x0u", "the depth's: 0 and all ones both become 1"),
    ("dx_texture_requirements", "if (w > h) h = w;", "w > h", "w >= h", SAME),
    ("dx_texture_requirements", "if (d > most) d = most;", "d > most", "d >= most", SAME),
    ("dx_texture_requirements", "if (w > most) w = most;", "w > most", "w >= most", SAME),
    ("dx_texture_requirements", "if (h > most) h = most;", "h > most", "h >= most", SAME),
    ("dx_texture_requirements", "if (w > caps[CAPS_MAX_WIDTH]) w = caps[CAPS_MAX_WIDTH];", "w > caps[CAPS_MAX_WIDTH]", "w >= caps[CAPS_MAX_WIDTH]", SAME),
    ("dx_texture_requirements", "if (h > caps[CAPS_MAX_HEIGHT]) h = caps[CAPS_MAX_HEIGHT];", "h > caps[CAPS_MAX_HEIGHT]", "h >= caps[CAPS_MAX_HEIGHT]", SAME),
    ("dx_texture_requirements", "if (w > aspect * h) w = aspect * h;", "w > aspect * h", "w >= aspect * h", SAME),
    ("dx_texture_requirements", "if (h > aspect * w) h = aspect * w;", "h > aspect * w", "h >= aspect * w", SAME),
    ("dx_texture_requirements", LEVELS, "0xffffffffu", "0x0u", "with no pointer the levels are not written"),
    ("dx_texture_requirements", LEVELS, "0xffffffffu", "0xfffffffeu", "with no pointer the levels are not written"),
    ("dx_texture_requirements", "if (type == TYPE_VOLUME && bits > most) most = bits;", "bits > most", "bits >= most", SAME),
    ("dx_texture_requirements", "if (levels > most || levels == 0) levels = most;", "levels > most", "levels >= most", SAME),
    ("dx_filter_texture", "if (type == TYPE_TEXTURE) COM(0x493d1b, texture, TEX8_LEVEL_DESC, 0, P(desc));", "type == TYPE_TEXTURE", "!(type == TYPE_TEXTURE)",
     "the two sites make the same call: a cube's and a flat texture's swap them"),
    ("dx_filter_texture", "surface = 0;", "surface = 0;", "", AGAIN),
    ("dx_filter_texture", "surface = 0;", "surface = 0;", "", AGAIN),
    ("dx_filter_texture", "surface = 0;", "0", "1", AGAIN),
    ("dx_filter_texture", "surface = 0;", "0", "1", AGAIN),
    ("dx_filter_texture", "volume = 0;", "volume = 0;", "", DEAD),
    ("dx_filter_texture", "volume = 0;", "0", "1", DEAD),
    ("dx_filter_texture", "to_surface = 0;", "to_surface = 0;", "", DEAD),
    ("dx_filter_texture", "to_surface = 0;", "0", "1", DEAD),
    ("dx_texture_from_memory", "break;", "break;", "", "without it the later entries set the same format again"),
    ("dx_texture_from_memory", "volume = 0;", "volume = 0;", "", DEAD),
    ("dx_texture_from_memory", "volume = 0;", "0", "1", DEAD),
    ("dx_texture_from_memory", "surface = 0;", "surface = 0;", "", DEAD),
    ("dx_texture_from_memory", "surface = 0;", "0", "1", DEAD),
    ("dx_texture_from_memory", "texture = 0;", "texture = 0;", "", DEAD),
    ("dx_texture_from_memory", "texture = 0;", "0", "1", DEAD),
    ("dx_texture_from_memory", "twin = 0;", "twin = 0;", "", DEAD),
    ("dx_texture_from_memory", "twin = 0;", "0", "1", DEAD),
]
