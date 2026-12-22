"""d3dx_jpeg: the changes of src/d3dx_jpeg.c no probe can notice (tools/port/mutants.py), each with its reason from the code"""
_LEAVE = "g_gate.leave(W(buffer + 16));"
_HOOKS = ("leave / unwind undo rhost's own count of the hooks and gate contexts a jump passes by; a probe has no hook, so nothing there to undo. A replaced run stops at "
          "once without the unwind (the next gate finds another function's context)")
_EBX = "the callee reads ESI only (its first instructions); retail's EBX there is whatever the caller had"
_TAKEN = "the branch above has taken that value"
_CONSUME = "if ((state > DSTATE_READY && state <= 0xd0) || state == DSTATE_STOPPING) return gc1(0x4a60a5, W(W(cinfo + C_INPUTCTL)), cinfo);"
_TEM = "} else if (m == 1 || (m >= 0xd0 && m <= 0xd7)) {                          /* TEM, RSTn: a trace and nothing else */"
_SCANS = "} else if (I(cinfo + C_OUTPUT_SCAN) > I(cinfo + C_INPUT_SCAN)) {"
_SCAN_GT = "I(cinfo + C_OUTPUT_SCAN) > I(cinfo + C_INPUT_SCAN)"
NO_EFFECT = [
    ("dx_jpeg_error_exit", _LEAVE, _LEAVE, "", _HOOKS),
    ("dx_jpeg_error_exit", _LEAVE, "buffer + 16", "buffer - 16", _HOOKS),
    ("dx_jpeg_error_exit", _LEAVE, "16", "17", _HOOKS),
    ("dx_jpeg_error_exit", _LEAVE, "16", "15", _HOOKS),
    ("dx_jpeg_load", "g_gate.unwind(&mark);", "g_gate.unwind(&mark);", "", _HOOKS),
    ("dx_jpeg_create_decompress", "for (uint32_t i = 0; i < 4; i++) W(cinfo + C_QUANT + 4 * i) = 0;", "i < 4", "i <= 4",
     "the fifth word is the first of the DC tables, cleared right after"),
    ("dx_jpeg_consume_input", _CONSUME, "state > DSTATE_READY", "state >= DSTATE_READY", _TAKEN),
    ("dx_jpeg_consume_input", "gcr0(0x4a60f5, 0x4a5ef9u, 0, cinfo);         /* default_decompress_parms */", "0", "1", _EBX),
    ("dx_jpeg_read_markers", "ok = (uint8_t)gct1(0x4a77ad, 0x4a648cu, m == 0xc2 || m == 0xca, m >= 0xc9);", "0xc9", "0xc8", "0xc8 never gets here: " + _TAKEN),
    ("dx_jpeg_read_markers", _TEM, "0xd0", "0xcf", "0xcf: " + _TAKEN),
    ("dx_jpeg_read_markers", _TEM, "0xd7", "0xd8", "0xd8: " + _TAKEN),
    ("dx_jpeg_consume_markers", "gcr0(0x4b4d3c, 0x4b48d8u, 0, cinfo);     /* initial_setup */", "0", "1", _EBX),
    ("dx_jpeg_consume_markers", _SCANS, _SCAN_GT, "I(cinfo + C_OUTPUT_SCAN) >= I(cinfo + C_INPUT_SCAN)", "when they are equal the write stores what is there"),
    ("dx_jpeg_memory_mgr_init", "for (uint32_t i = 0; i < 11; i++) W(mem + 4 * i) = METHODS[i];", "i < 11", "i <= 11",
     "the twelfth word is max_memory_to_use, written next"),
    ("dx_jpeg_memory_mgr_init", "for (uint32_t pool = 0; pool < 2; pool++) {", "pool < 2", "pool <= 2",
     "a third turn clears large_list[0] again and the first array list, which is cleared next"),
]
