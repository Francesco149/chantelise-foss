"""d3dx_image: the changes of src/d3dx_image.c no probe can notice (tools/port/mutants.py), each with its reason from the code"""
_SAME_FAIL = "the same E_FAIL either way, nothing written and nothing asked for on the way"
_FRAME = ("the slot is in retail's own frame, where the probe's first half has just written the same word: unwritten in the port it still holds that. In a run it would "
          "not, which is why the port writes it")
_ZERO_PNG = ("the four bytes read one off are zero exactly when create_read_struct answered 0 (info's slot is still 0 then) and, for any heap address, not zero otherwise")
_CLAMP = "what the first clamp leaves over 8 the second one cuts: the count that is compared is the same"
_SEEDS = "a value that is set again before anything reads it"

_SIZE = "if (size < 2) return DX_E_FAIL;"
_DEPTH = "self->depth = B(header + 6) & 0x80 ? W(header + 0x14) : 1;       /* DDSD_DEPTH */"
_INIT = "uint32_t value = 0, state = 0, wide = 0, maxval = 0xff, to = 0, end = 0;"
_MAP15 = "if (entry_bits == 15) map_format = 0x18;         /* X1R5G5B5 */"
_L4 = "L(0x04) = 0;                                         /* png_struct * */"
_L8 = "L(0x08) = 0;                                         /* png_info * */"
_L1C = "L(0x1c) = 0;                                         /* the row pointers */"
_GAMMA = "if (file_g > 1e-6 && screen_g > 1e-6) {"
_DESTROY = "if (L(0x04) != 0) gc3(0x49add4, 0x4a850du, ADDR(0x04), ADDR(0x08), 0);"
_IDENTITY = "for (uint32_t i = 0; i < 0x100; i++) gamma[i] = (uint8_t)i;"
_SPAN = "if (start + count > 8) count = 8 - start;"
_COUNT = "if (count > 8) count = 8;"

NO_EFFECT = [
    # ---- DIB ----
    ("dx_image_load_dib", "if (I(data + 8) < 0 && H(data + 0xe) >= 8) {", "8", "7", "a depth that got this far is 1, 4, 8, 16, 24 or 32: none is 7"),
    # ---- TGA ----
    ("dx_image_load_tga", "uint32_t map_format = 0;", "0", "1", "read for a paletted picture only, which has a colour map, which sets it"),
    ("dx_image_load_tga", _MAP15, "map_format = 0x18;", "", "the palette loop tells 0x14, 0x15 and 0x19 apart: every other value takes the X1R5G5B5 way"),
    ("dx_image_load_tga", _MAP15, "0x18", "0x17", "the palette loop tells 0x14, 0x15 and 0x19 apart: every other value takes the X1R5G5B5 way"),
    ("dx_image_load_tga", "const uint32_t bytes = (pixel_bits + 7) >> 3;", "7", "6", "of the depths that get past the type checks (8, 15, 16, 24, 32) 6 and 7 round alike"),
    ("dx_image_load_tga", "if (size < 1) return DX_E_FAIL;", "size < 1", "size <= 1",
     "with one byte left, the packet's header, its first pixel finds none: E_FAIL both ways, nothing written between"),
    # ---- PPM ----
    ("dx_image_load_ppm", _SIZE, "size < 2", "size <= 2", "two bytes fail either way, two further down"),
    ("dx_image_load_ppm", _INIT, "0", "1", _SEEDS),                  # the width
    ("dx_image_load_ppm", _INIT, "0", "1", _SEEDS),                  # the write pointer
    ("dx_image_load_ppm", _INIT, "0", "1", _SEEDS),                  # the end
    ("dx_image_load_ppm", _INIT, "0xff", "0x100", _SEEDS),
    ("dx_image_load_ppm", _INIT, "0xff", "0xfe", _SEEDS),
    ("dx_image_load_ppm", "break;", "break;", "", "case 2 only takes the height as the maxval, which state 2 sets again before anything reads it"),
    # ---- DDS ----
    ("dx_image_load_dds", "if (size < 4 || W(data) != FOURCC('D', 'D', 'S', ' ')) return DX_E_FAIL;", "size < 4", "size <= 4", _SAME_FAIL),
    ("dx_image_load_dds", _DEPTH, "1", "0", "a depth of 0 is made 1 by the next line"),
    # ---- png_sig_cmp ----
    ("dx_png_sig_cmp", _COUNT, "count > 8", "count >= 8", "8 is made 8"),
    ("dx_png_sig_cmp", _COUNT, "8", "9", _CLAMP),                    # the bound
    ("dx_png_sig_cmp", _COUNT, "8", "9", _CLAMP),                    # what it is clamped to
    ("dx_png_sig_cmp", "else if (count < 1) return 0;                        /* so a file of no bytes is a PNG */", "1", "0",
     "a count of 0 compares nothing further down and answers 0 as well"),
    ("dx_png_sig_cmp", "if (start > 7) return 0;", "7", "8", "a start of 8 leaves 8 - 8 bytes to compare: 0 either way"),
    ("dx_png_sig_cmp", _SPAN, "start + count > 8", "start + count >= 8", "at 8 the count is already 8 - start"),
    ("dx_png_sig_cmp", "if (a[i] != b[i]) return a[i] < b[i] ? -1 : 1;", "a[i] < b[i]", "a[i] <= b[i]", "the two bytes differ here"),
    # ---- the loader ----
    ("dx_image_load", "memset(AT(info), 0, 28);", "28", "27", "the 28th byte is the top one of the file type, which is 0 .. 6 and written right after"),
    # ---- PNG ----
    ("dx_image_load_png", _L4, "L(0x04) = 0;", "", _FRAME),
    ("dx_image_load_png", _L4, "0x04", "0x5", _FRAME),
    ("dx_image_load_png", _L4, "0x04", "0x3", _FRAME),
    ("dx_image_load_png", _L4, "0", "1", "create_read_struct's answer is written over it before anything reads it"),
    ("dx_image_load_png", _L8, "L(0x08) = 0;", "", _FRAME),
    ("dx_image_load_png", _L8, "0x08", "0x9", _FRAME),
    ("dx_image_load_png", _L8, "0x08", "0x7", _FRAME),
    ("dx_image_load_png", _L8, "0", "1", "info is only passed on once create_info_struct's answer is over it; the one way out before that hands destroy its address, and libpng reads a null there the same"),
    ("dx_image_load_png", _L1C, "L(0x1c) = 0;", "", _FRAME),
    ("dx_image_load_png", _L1C, "0x1c", "0x1d", _FRAME),
    ("dx_image_load_png", _L1C, "0x1c", "0x1b", _FRAME),
    ("dx_image_load_png", "if (L(0x04) == 0) goto no_memory;", "0x04", "0x5", _ZERO_PNG),
    ("dx_image_load_png", "if (L(0x04) == 0) goto no_memory;", "0x04", "0x3", _ZERO_PNG),
    ("dx_image_load_png", "g_gate.unwind(&mark);", "g_gate.unwind(&mark);", "",
     "unwind undoes rhost's own count of the hooks and gate contexts a jump passes by; a probe has no hook, so nothing there to undo"),
    ("dx_image_load_png", "if (L(0x1c) == 0) goto no_memory;", "0x1c", "0x1d",
     "one byte off, the word is zero when the allocation answered 0 (the count's high byte below it is 0 in the frame) and not zero for a heap address"),
    ("dx_image_load_png", _GAMMA, "file_g > 1e-6", "file_g >= 1e-6", "no float equals the double 1e-6"),
    ("dx_image_load_png", _GAMMA, "screen_g > 1e-6", "screen_g >= 1e-6", "no float equals the double 1e-6"),
    ("dx_image_load_png", _GAMMA, "1e-6", "1e-6f", "1e-6f lies below 1e-6 and the next float above it: no float is on another side of the one than of the other"),
    ("dx_image_load_png", _GAMMA, "1e-6", "1e-6f", "the same for the screen's gamma"),
    ("dx_image_load_png", _IDENTITY, "i < 0x100", "i <= 0x100", "the byte past the table is the low byte of the file's gamma, read before this"),
    ("dx_image_load_png", "if (i < 0x100) {", "i < 0x100", "i <= 0x100", "from 0x400 the loop inside does not run"),
    ("dx_image_load_png", "for (int32_t at = i * 4; at < 0x400; at += 4) {", "0x400", "0x3ff", "steps of 4 from a multiple of 4: the same offsets are below either"),
    ("dx_image_load_png", _DESTROY, "0x04", "0x5", _ZERO_PNG),
    ("dx_image_load_png", _DESTROY, "0x04", "0x3", _ZERO_PNG),
    ("dx_image_load_png", "if (L(0x1c) != 0) DELETE(0x49ade4, L(0x1c));", "0x1c", "0x1d",
     "one byte off, the word is zero when no rows were allocated (the count's high byte below it is 0) and not zero for a heap address"),
]
