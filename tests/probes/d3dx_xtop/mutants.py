"""Changes of src/d3dx_xtop.c no probe can notice: (function, line, before, after, why)."""
NO_EFFECT = [
    ("dx_x_walk", "uint32_t joined_materials = 0, joined_adjacency, joined_n;", "0", "1",
     "0x49125c is given its address, writes it on every success (the pointer is not 0), and only then is it read"),
    ("dx_x_walk", "if (vb != 0) {", "0", "1",
     "Unlock has just been called through vb: it is a pointer, neither 0 nor 1"),
    ("dx_x_walk", "if (W(mesh_out) != 0) {", "0", "1",
     "*mesh was not 0 where the first mesh is taken (0x492c45) and 0x49125c writes only into this function's locals: a mesh's address, never 0 or 1"),
    ("dx_x_walk", "goto out;", "goto out;", "",
     "the transform matrix branch: without it control leaves the if chain at drop:, where mesh is 0 (only the mesh branch writes it)"),
    ("dx_x_walk", "goto out;", "goto out;", "",
     "the branch for any other object: without it control falls to drop:, where mesh is 0 (only the mesh branch writes it)"),
    ("dx_x_walk", "if (object != 0) {", "0", "1",
     "the walk of that very object has just returned success, having read its type through it: neither 0 nor 1"),
    ("dx_x_walk", "if (child != 0) {", "0", "1",
     "QueryInterface has just been called through child (0x492dae): neither 0 nor 1"),
    ("dx_mesh_from_x", "if (data != 0) {", "0", "1",
     "the walk has just read the object's type through data and returned success: neither 0 nor 1"),
]
