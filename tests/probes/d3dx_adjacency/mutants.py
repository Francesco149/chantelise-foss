NO_EFFECT = [
    ("corners", "for (uint32_t k = 0; k < 3; k++) at[k] = point_reps != 0 ? point_reps[face[k]] : face[k];", "k < 3", "k <= 3",
     "a fourth corner is read (the next face's first index, inside the made-up buffers) and put behind the caller's array of three, on the port's own stack: "
     "no compared state holds it, and the three corners the answer is made of are as before"),
    ("dx_mesh16_points_to_adjacency", "for (k = 0; k < 3; k++) {", "k < 3", "k <= 3",
     "the fourth slot is the next face's first neighbour (behind the last face: the buffer's junk). A set one is skipped; an unset one is asked for with the "
     "corner read behind the port's own array of three, which names no vertex, so no edge matches and all ones are written where all ones stand"),
    ("dx_mesh16_generate_adjacency", "if (end < self->n_vertices) {", "end < self->n_vertices", "end <= self->n_vertices",
     "with the window at the end the block reads order[k] (k is below the count) and works out an address, and the loop inside tests end < n again before "
     "anything else: it ends at once, nothing is written"),
    ("dx_mesh16_generate_adjacency", "for (m = k + 1; m < end; m++) {", "1", "0",
     "the first round is then the vertex k itself, which has just been made its own representative: the next line skips it"),
]
