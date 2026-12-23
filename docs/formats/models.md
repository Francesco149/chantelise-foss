# Models: DirectX `.x`

All models are **text** `.x` files (`xof 0303txt 0032`), 221 of them, loose under `xfile/`; the archive holds only their textures. The game reads them in
three ways:

| reader | used for | code |
|---|---|---|
| its own line reader | a map's collision | `collision_load()` `0x45e6d0`, `src/ground.c` |
| `D3DXLoadMeshFromX` | a map's picture (and static props) | `map_mesh_load()` `0x45efa0`, `src/xfile.c` |
| `d3dxof.dll` objects + D3DX skin mesh | characters and everything animated | `model_load()` `0x404330`, `src/xfile.c` |

None of the three looks in the archive, so models cannot be packed there.

## The collision reader's assumptions
It does not parse `.x`; it counts lines. A map exported differently will load wrongly **without any message**.

1. One item per line, lines at most 510 characters, empty lines ignored. Leading **spaces** are removed, tabs are not: the lines it searches for (`Frame `,
   `Mesh `) must not start with a tab.
2. Keywords with a following space: `Frame name {`, `Mesh name {`.
3. Before the first mesh come two `Frame ` lines (a root frame and the mesh's own), before each later one, one. After the mesh's own `Frame ` line: one
   line that is skipped (`FrameTransformMatrix {`), then the matrix as 4 lines of 4 comma-separated numbers. It then searches for `Mesh `. That matrix
   alone is applied: parent frames are not combined with it.
4. After `Mesh `: the vertex count on a line, one vertex `x;y;z;` a line, the face count, one face `3;a,b,c;` a line. Triangles only.
5. Directly behind the faces the `MeshMaterialList {` line, the number of materials, the number of indices, the indices (any number a line). Fewer
   indices than faces means the rest use material 0.
6. Then one reference `{material_name}` a line, with no space after the brace, as many as the highest index + 1. The name's start gives the faces'
   **kind** (`map-files.md`); inline `Material { }` blocks are not understood.

Everything else (normals, texture coordinates) is passed over. All 119 `map:` files read to the end this way, with every mesh.

## Map pictures (`D3DXLoadMeshFromX`)
A file may hold many meshes (most map parts do, up to 93 in one); they become one (below). That mesh is converted to position + normal + colour +
one texture coordinate (FVF `0x152`), and each material's ambient colour is set to its diffuse. Textures are looked for beside the `.x` file, shared
by name across the map's parts, at most 100 a map (a "texture over" box beyond that). A name that is the beginning of an already loaded name counts
as that name.

**The texture's file name sets how it is drawn** (`map_material()` `0x431480`, `src/fielddraw.c`):

| test | effect |
|---|---|
| starts `water` | water: drawn in the water pass with the animated frames |
| starts `hikari` | the light layer over the water |
| contains `.t` (meant: `.tga`) | drawn later, in the pass for see-through parts |
| contains `n_` | no mip maps |
| contains `w_` | two-sided (no culling) |
| contains `u0_`..`u3_` | u addressing: wrap, mirror, clamp, border |
| contains `v0_`..`v3_` | the same for v |

The tests are on substrings and know only small letters, so any name with `n_` or `w_` inside a word gets the effect too. Of the 274 distinct texture names in the models, 49
contain `n_`, 23 `w_`, 9 `u1_` and 10 `v1_`; the other address tags occur in none.

### What `D3DXLoadMeshFromX` makes of a file (`src/d3dx_xtop.c`)
The statically linked D3DX 8.1 walks `d3dxof.dll`'s objects. For whoever makes or changes a map:

- **What counts:** `Mesh`, `Frame`, `FrameTransformMatrix`. Every other object (top-level materials, animations) is passed over. A file may hold any
  number of meshes, at the top and in frames nested to any depth; they all end up in **one** mesh, in the file's order.
- **Transforms:** a frame hands its matrix down to its children. A `FrameTransformMatrix` acts on the children **behind it** only (matrix = its own ×
  what there was), so it belongs before the meshes and frames it is for; a second one in the same frame composes with the first (it applies to the
  vertex first). At the top level, outside any frame, it does nothing.
- **Vertices** are transformed by the matrix (with the division by w). **Normals** go through the same matrix without its translation and are brought to
  length 1: under an uneven scale they tilt wrong (no inverse transpose). A mirrored frame keeps the faces' winding, so the faces turn inside out.
- **Joining:** faces behind faces, vertices behind vertices, materials behind materials (equal ones are not merged; the later mesh's material numbers
  move up), and no neighbours across two meshes. Different vertex formats become their union: position with the most weights, normal and colours if
  either has them, the higher number of texture coordinate sets, **all of them two floats**; point size and matrix indices are lost. 32-bit indices
  from 65,535 faces or vertices, or when one of them has them already.
- **Materials:** a file in which no mesh has any gets one grey one (diffuse and specular 0.5, 0.5, 0.5, **alpha 0**; ambient and emissive 0; no
  texture). A mesh without a `MeshMaterialList` next to meshes with one adds no material of its own, so its faces take a neighbour's (code-read, the
  reader of a mesh object is not ported yet).
- **What fails:** no mesh at all (`E_FAIL`); any mesh the reader refuses (one without data is skipped); a frame whose **last** child is a reference
  `{name}` (the reference cannot be asked for as a data object, and that answer is what the frame returns: the whole file fails to load). A reference
  anywhere else in a frame is ignored. After a failure the meshes read so far are neither freed nor cleared from the outputs. The game shows the file's
  name in a box.

`D3DXLoadSkinMeshFromXof` reads one `Mesh` object, no frames; it ignores the options it is given (the mesh is made in system memory), and on a failure
frees every output.

## Animated models (`model_load()`)
The top-level objects used are `Frame`, `FrameTransformMatrix`, `Mesh` and `AnimationSet` / `Animation`. Others, such as top-level `Material`, are
skipped. (The few texture names in the shipped files that point nowhere are all in top-level materials that no mesh refers to.)

- **Frames** form a tree under a root the loader adds. They are found by exact name.
- **Meshes** go through `D3DXLoadSkinMeshFromXof`. A mesh without bones becomes a plain mesh; one without materials gets one black material.
- **Textures:** the material's name appended to the model's folder (the path cut at its first `.` and then back to the last `/`; so a folder name with a
  dot would break it).
- **Centring:** the root's matrix is replaced by a translation by minus the average of all vertices (vertices at exactly 0,0,0 not counted); the distance
  of the farthest vertex is the model's radius.

### What D3DX reads of a `Mesh`
Both loaders (`D3DXLoadMeshFromX` for maps, `D3DXLoadSkinMeshFromXof` for characters) read each mesh with one function (`FUN_0049179c`, `src/d3dx_xread.c`).
The mesh itself: vertices, then faces of **three or more corners**, each split into a fan from its first corner (0 1 2, 0 2 3, ..). No vertices or no faces:
"no data" (`0x88760b5a`). An index past the vertices: the read fails.

Its children, in any order (only **inline** objects: a reference `{name}` directly under the mesh is passed over, and so is any template not listed):

| child | what it needs, what it does |
|---|---|
| `MeshTextureCoords` | as many as there are vertices, else failure |
| `MeshVertexColors` | any number of (vertex, r, g, b, a), each channel clipped to 0..1 and rounded to 8 bits. **A vertex not listed is white with alpha 0** |
| `MeshNormals` | its faces: as many as the mesh's, each with as many corners, else failure; an index past the normals fails. A vertex whose corners name different normals is copied. Without it the mesh made here has no normals |
| `VertexDuplicationIndices` | as many as there are vertices, the original count not larger; a copy of a copy is refused |
| `FaceAdjacency` (`a64c844a-..`) | three a triangle (after the fans); else it is computed |
| `MeshMaterialList` | **exactly** as many `Material` objects (inline or by reference) as its count says; fewer fail, more are written past the array. Indices are by polygon, each below the count; a polygon without one gets material 0; more indices than polygons read past the mesh's data |
| `Material` in it | colour, power, specular and emissive colour (their alphas are 1, ambient black); of several `TextureFilename`s the last stands |
| `XSkinMeshHeader`, `SkinWeights` | characters only. Weights before the header are ignored; more `SkinWeights` than the header's `nBones` are written past the arrays |
| `FVFData` | extra vertex elements: one row a vertex |
| progressive mesh info | only when a progressive mesh is asked for (the game does not) |

A second list of a kind reads over the first. 65535 triangles or vertices and more make a mesh with 32-bit indices. A skin mesh's bone names are copied into one
table; its offset matrices into one block aligned to 16 bytes.

### Names the game looks for
| frame | use |
|---|---|
| `point_01`, `point_02`, ... | attachment points: ten in a row, from a number the caller gives, are copied into the actor (position, matrix, ground below) each time it is drawn (`model_place()` `0x4052a0`). 34 files have some, up to `point_21` |
| `bone1_body` | stands in for the tenth point if that is missing (4 files) |
| bone names of the skin | must each be a frame |

### Animation
`AnimationKey` types: 0 rotation (quaternion, stored w x y z), 1 scale, 2 position, 4 whole matrix. An `Animation` names its frame by reference
`{name}` and may hold one list of each type. A second list of a type, a type 3 or above 4, or an unknown frame ends the reading of that `AnimationSet`, **without a
message**: the model loads, and what came after in the set does not move. `AnimationOptions` are ignored, and several `AnimationSet`s run together as one.

- The game asks for two times and a weight (`model_pose()` `0x404570`): times in milliseconds, multiplied by 4.8 (= 4800 key ticks a second).
- Each track wraps at its own last key. Scale and position are interpolated linearly, rotation by slerp; then the two poses are blended by the weight.
- Matrix keys are not interpolated: the nearer key of the first time is taken.
- A frame whose animation has no position keys keeps its rest position. The result is scale × rotation × translation.

In the files: 42 have animation (1310 `Animation`s; 1304 lists each of rotation, scale and position, 6 of matrices).

### Skinning (`src/skinning.c`, `src/skinforms.c`)
The model's record could choose one of four ways, `mesh_skin()` `0x403ef0`. Every record is made with way 3, the vertex shader, and nothing in the exe changes it.

| way | code | |
|---|---|---|
| 0 | `skin_blended()`, `mesh_skinned()` | fixed-function vertex blending; parts needing more matrices than the card has are drawn in software |
| 1 | `skin_indexed()`, `draw_indexed()` | indexed vertex blending |
| 2 | `skin_software()`, `draw_software()` | `UpdateSkinnedMesh` on the processor |
| 3 | `skin_shader()` | the exe's vertex shaders, a palette of up to 28 bones; on cards below vertex shader 1.1, software vertex processing |

The shaders are assembled from text in the exe (`model_shaders()` `0x4040a0`): two sets of four, the second for maps with `chrlight:`, for the map's animated objects
and for the fish ([../engine/rendering.md](../engine/rendering.md#the-vertex-shaders)). 28 files are
skinned, with at most 3 weights a vertex and 32 bones a mesh.
