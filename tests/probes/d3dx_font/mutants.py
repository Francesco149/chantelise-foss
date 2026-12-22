"""the changes of src/d3dx_font.c no probe can notice"""
NO_EFFECT = [
    ('dx_font_draw_text_w', 'const uint32_t a[7] = { self->font, text, count, rect, format, colour, 1 };', '1', '2',
     "0x4a58ac only tests its seventh argument against 0"),
    ('dx_glyph_cache_init', 'bmi->compression = 0;', 'bmi->compression = 0;', '', "memset has zeroed the whole header just before"),
    ('dx_glyph_cache_draw_text', 'if ((format & DT_NOCLIP_) != 0 || h < height) height = h;', 'h < height', 'h <= height',
     "where h equals height, both branches leave height, h and rc[3] as they are"),
]
