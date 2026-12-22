"""the changes of src/d3dx_skin.c no probe can notice"""
MOST = 'if (has > self->vertex_most) self->vertex_most = has;'
ROOM = 'if ((n_groups << 5) != 0) {'
NO_EFFECT = [
    ('dx_skin_max_vertex_influences', MOST, 'has > self->vertex_most', 'has >= self->vertex_most', 'what is equal is stored again'),
    ('dx_skin_max_face_influences', 'if (n > self->face_most) self->face_most = n;', 'n > self->face_most', 'n >= self->face_most', 'what is equal is stored again'),
    ('dx_skin_tables', 'self->bone_table = 0;', 'self->bone_table = 0;', '', 'the next new writes the field again before anything reads it'),
    ('dx_skin_tables', 'self->bone_table = 0;', '0', '1', 'the same'),
    ('dx_skin_tables', 'self->weight_table = 0;', 'self->weight_table = 0;', '', 'the same'),
    ('dx_skin_tables', 'self->weight_table = 0;', '0', '1', 'the same'),
    ('dx_skin_tables', 'if (i < has) {', 'i < has', 'i <= has', 'i is below the smaller of 4 and the count, so it is below the count either way'),
    ('dx_skin_limit_weights', 'uint32_t hr, have = 0, reps = 0, v;', '0', '1', '`reps`: read only once `have` is set, and it is set behind the new block'),
    ('dx_skin_limit_weights', 'have = 1;', '1', '2', '`have` is only told apart from 0'),
    ('dx_skin16_to_indexed_blended', 'uint32_t attribute = 0;', '0', '1', 'read only once the first face of a group has set it (`begun`)'),
    ('dx_skin16_to_indexed_blended', 'begun = 1;', '1', '2', '`begun` is only told apart from 0'),
    ('dx_skin16_to_indexed_blended', ROOM, '5', '6', 'the shifted count is 0 exactly when the count is, below 2^26 groups (2 GB of sets)'),
    ('dx_skin16_to_indexed_blended', ROOM, '5', '4', 'the same'),
    ('dx_skin16_to_indexed_blended', 'for (uint32_t k = 0; k < n_weights; k++) F(vertex)[k] = x87_moved(F(self->weight_table)[self->vertex_most * old + k]);', 'k < n_weights', 'k <= n_weights',
     'the one weight more lands on the four bytes of the places, all of which are written behind it (by the places or the zeros); its row has room for it'),
    ('dx_skin16_to_indexed_blended', 'if (k < 4) cleared(index + k, 4 - k);', 'k < 4', 'k <= 4', 'at 4 there is nothing to clear: 0 bytes'),
]
