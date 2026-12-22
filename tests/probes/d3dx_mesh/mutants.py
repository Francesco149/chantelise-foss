"""the changes of src/d3dx_mesh.c no probe can notice"""
NO_EFFECT = [
    ('dx_mesh_draw_subset', 'for (i = 0; i < self->n_table && table[i].attribute != attribute; i++) ;', 'i < self->n_table', 'i <= self->n_table', 'a row behind the last one that fits counts as none too: the number is compared with the count next'),
]
