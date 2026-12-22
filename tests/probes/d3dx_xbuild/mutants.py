# Looked at (planted-bug runs of 2026-12-22); probed besides what probes.py says.
CTOR = "the constructor is the empty one (0x483c8e): that it was called, on what and how often leaves nothing"
NO_EFFECT = [
    ("channel", "if (c < 0.0f) return 0;", "c < 0.0f", "c <= 0.0f", "at 0 (and -0) the sum is 0.5, whose integer is 0 too"),
    ("channel", "if (c > 1.0f) return 255;", "c > 1.0f", "c >= 1.0f", "at 1 the sum is 255.5, whose integer is 255 too"),
    ("channel", "if (c > 1.0f) return 255;", "1.0f", "1.001f", "from 1 to 1.001 the sum stays below 256: 255 either way"),
    ("dx_same_attributes", "for (uint32_t k = 0; k < 4; k++)", "k < 4", "k <= 4", "colour[4] is uv[0], which the next loop compares anyway; the answer is the same in any order"),
    ("dx_xvertices_push", "if (block != 0) gc4(0x4952fb, 0x483be3u, block, sizeof(dx_xvertex), 2, 0x483c8eu);   /* dx_construct */", "block != 0", "!(block != 0)", CTOR),
    ("dx_xvertices_push", "if (block != 0) gc4(0x4952fb, 0x483be3u, block, sizeof(dx_xvertex), 2, 0x483c8eu);   /* dx_construct */", "0", "1", CTOR),
    ("dx_xvertices_push", "if (block != 0) gc4(0x4952fb, 0x483be3u, block, sizeof(dx_xvertex), 2, 0x483c8eu);   /* dx_construct */",
     "gc4(0x4952fb, 0x483be3u, block, sizeof(dx_xvertex), 2, 0x483c8eu);", "", CTOR),
    ("dx_xvertices_push", "if (block != 0) gc4(0x4952fb, 0x483be3u, block, sizeof(dx_xvertex), 2, 0x483c8eu);   /* dx_construct */", "2", "3", CTOR),
    ("dx_xvertices_push", "if (block != 0) gc4(0x4952fb, 0x483be3u, block, sizeof(dx_xvertex), 2, 0x483c8eu);   /* dx_construct */", "2", "1", CTOR),
    ("dx_xvertices_push", "gc4(0x49534b, 0x483be3u, larger, sizeof(dx_xvertex), doubled, 0x483c8eu);",
     "gc4(0x49534b, 0x483be3u, larger, sizeof(dx_xvertex), doubled, 0x483c8eu);", "", CTOR),
    ("dx_xvertices_push", "for (uint32_t i = 0; i < *n; i++) copied(VERTEX(larger, i), VERTEX(block, i), sizeof(dx_xvertex));", "i < *n", "i <= *n",
     "the one vertex too many lands where the new vertex is written next, all 0x44 bytes of it"),
    ("dx_xmesh_build", "dx_fvf_init(&row, fvfdata != 0 ? W(fvfdata) : 2);", "2", "3", "without FVFData nothing reads the rows' layout or their sizes"),
    ("dx_xmesh_build", "dx_fvf_init(&row, fvfdata != 0 ? W(fvfdata) : 2);", "2", "1", "without FVFData nothing reads the rows' layout or their sizes"),
    ("dx_xmesh_build", "if ((AT(FACE(list, i))[0xc] & XFACE_NEEDS_NORMAL) != 0) made_up = 1;", "1", "2", "made_up is only held against 0"),
    ("dx_xmesh_build", "if (n_faces == 0) goto none;", "goto none;", "", "without faces no face is counted, and the test for that goes to the same place"),
    ("dx_xmesh_build", "buffer = 0;", "buffer = 0;", "", "in the way out, after the Release: the local's last use"),
    ("dx_xmesh_build", "buffer = 0;", "0", "1", "in the way out, after the Release: the local's last use"),
]
