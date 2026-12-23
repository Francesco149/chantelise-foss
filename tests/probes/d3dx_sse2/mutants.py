"""the changes of src/d3dx_sse2.c no probe can notice"""
NO_EFFECT = [
    ("product", "for (int i = 0; i != 4; i++) r[i] = row(a + 4 * i, by);", "4", "5", "a fifth row, from the 16 bytes behind the matrix, into our own frame: nobody reads it"),
    ("dx_sse2_quat_yaw_pitch_roll", "const v4 low = _mm_unpacklo_ps(value(pitch), value(roll)), high = _mm_unpacklo_ps(one(K(0x9ea22c0u)), value(yaw));", "0x9ea22c0u", "0x9ea22c4u",
     "the fourth half angle: its sine and cosine are shuffled away"),
]
