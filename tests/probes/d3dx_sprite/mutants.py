"""the changes of src/d3dx_sprite.c no probe can notice"""
INIT = "init refuses no more than device 0, which D3DXCreateSprite has refused before: it cannot fail here"
FAILED_INIT = "gct1(0x4932bc, 0x493174u, s, 1);                             /* dx_sprite_delete */"
RHW = "vertex_rhw q[4] = { { 0.0f, 0.0f, 0.0f, 1.0f, colour, u0, v0 }, { 0.0f, height, 0.0f, 1.0f, colour, u0, v1 },"
RHW2 = "{ width, height, 0.0f, 1.0f, colour, u1, v1 }, { width, 0.0f, 0.0f, 1.0f, colour, u1, v0 } };"
TWICE = "rhw is written again after D3DXVec3TransformCoord, which writes three floats (retail writes it twice too)"
NO_EFFECT = [
    ('dx_sprite_create', FAILED_INIT, 'gct1(0x4932bc, 0x493174u, s, 1);', '', INIT),
    ('dx_sprite_create', FAILED_INIT, '1', '2', INIT),
    ('dx_sprite_create', FAILED_INIT, '1', '0', INIT),
    ('dx_sprite_create', 'return r;', 'return r;', '', INIT),
    ('has_alpha', 'return 1;', '1', '2', "the value is only tested against 0"),
    ('dx_sprite_draw_transform', 'if (!blend && has_alpha((int32_t)desc[0])) blend = 1;', '!blend && has_alpha((int32_t)desc[0])', '!!(has_alpha((int32_t)desc[0]))',
     "where blend is set already, setting it to 1 again changes nothing"),
    ('dx_sprite_draw_transform', RHW, '1.0f', '1.001f', TWICE),      # two of the line's four vertices
    ('dx_sprite_draw_transform', RHW, '1.0f', '1.001f', TWICE),
    ('dx_sprite_draw_transform', RHW2, '1.0f', '1.001f', TWICE),
    ('dx_sprite_draw_transform', RHW2, '1.0f', '1.001f', TWICE),
    ('dx_sprite_draw_transform', 'q[i].rhw = 1.0f;', 'q[i].rhw = 1.0f;', '', "the vertex's rhw is 1 from its initialiser, and D3DXVec3TransformCoord writes three floats"),
]
