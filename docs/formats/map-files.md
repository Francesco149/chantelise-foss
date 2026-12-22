# What a place consists of

A place is one `stage:` block of `idx/stage.idx` (`tables.md`): there is no map file of its own. Loader: `map_load()` (`0x460750`, `src/mapload.c`),
called by `field_load()` (`0x4612c0`, `src/assets.c`); each entry then runs `map_start()` (`0x437740`, `src/mapstart.c`).

| what | from | notes |
|---|---|---|
| the ground and buildings | every `map:` `.x` | read twice: by D3DX for drawing, by the game's own text reader for collision (`models.md`) |
| sky | `mapbg:` `.x` | drawing only; left out with `bgnodisp` in `chante.ini` |
| minimap | `minimap:` picture | 512×512 |
| where fish live | `fishmap:` 512×512 BMP | `tables.md` |
| water | `waterfile:` + number + `.bmp` | animation frames; which triangles are water is said by the models' texture names |
| camera track | `mapcamera:` | none in this release |
| light, fog, sun, sky colour, weather | keys of the block | `tables.md` |
| title banner | a picture chosen by kind in the code | 1024×128 |
| extra models and pictures | a list by kind in the code (`s_needs` in `src/mapload.c`) | bosses, spell circles and so on |
| sprite sheets | `bmp/chr/chrNN.bmp` | the ones the placed actors use |

**Not in any file:** which actors stand where, chests and doors placed by coordinates, exits, what happens. Those are tables and map scripts in the exe,
ported in `src/` (the placements: 100 rows of 40 bytes a map at `0x4dff50`; the scripts: `map_start()` calls one function per kind).

## The collision mesh
`collision_load()` (`0x45e6d0`, `src/ground.c`) reads each `map:` file, then `tris_build()` (`0x42e380`) makes up to four meshes a file, one for each
quarter of the x/z plane (a triangle crossing an axis goes into each quarter it touches).

- At most 50 meshes; a record holds 10240 triangles of 152 bytes (and a second copy for its bounds), at `0x5e1490`. One file may bring 10240 vertices
  and 10240 faces; the largest shipped has 3599 and 1764.
- The stored mesh has **x negated** relative to the file's world (drawing mirrors x the same way).
- A triangle keeps: plane, corners, edge vectors, bounds widened by 10 (30 upwards), and its **kind**.
- One map is modelled lying down and is rotated on load; the reader recognises it by the path `xfile/BalenaS/...`.

### Kinds: from the material's name
The kind of a face is decided by the start of its material's name, tried in this order:

| name starts | kind | meaning | faces in the 119 `map:` files |
|---|---|---|---|
| (none of these) | 0 | ordinary | 38669 |
| `gake` | 1 | cliff; with `gakecheck:` actors stop before it | 15533 |
| `dame`, `Plane` | 2 | *(dame: "no good")* | 420 |
| `hit` | 3 | | 0 |
| `nohit` | 4 | not collided: left out of the mesh | 1014 |
| `mizu` | 5 | water surface | 1278 |
| `yuki_` | 6 | a second kind of surface treated like water *(yuki: snow)* | 170 |
| `toumei`, `kabe` | 7 | invisible wall; solid only while the game says so (`0x9b27418`) | 14 |
| `tree` | 8 | place marker: an object of kind 0 | 59 |
| `kusa` | 9 | marker: object 1 (grass) | 347 |
| `kusa_02` | 10 | marker: object 2 | 17 |
| `taimatu` | 11 | marker: object 3 (torch) | 29 |
| `taru` | 12 | marker: object 4 (barrel) | 41 |
| `takara` | 13 | marker: object 7 (treasure chest) | 5 |
| `shokudai` | 14 | marker: object 14 (candlestick) | 6 |
| `crystal` | 15 | marker: object 21 | 2 |

**Markers (8..15) are how objects are placed in a map file** (`map_markers()`, `0x42e060`): each such triangle puts one object at its lowest corner,
dropped onto the ground below; the other two corners give its turn (yaw) and width, their height over the lowest its height.

### Queries
- `ground_at()` (`0x42ebd0`): the highest triangle that is not water or a marker under (x, y + 1.5, z); water kinds only set a flag and the water
  height. If nothing is found close below, it retries 0.001 off the point (to get through seams).
- `wall_ray()` (`0x42f110`) and `wall_ray_tiled()` (`0x42f5d0`): the nearest front face on a segment. The second repeats the mesh along z unless
  `maptype:` is 2; no shipped map needs that.

## The floor mask
`floor_mask()` (`0x4604f0`) turns the `fishmap:` BMP into one byte a pixel at `0x9e0f1a8` (1 green, 2 blue, 3 red). It takes the picture as 24-bit,
bottom-up, with rows not padded, at most 512 wide.

## Camera tracks (`mapcamera:`): reader without files
`key_file()` (`0x460000`, `src/inputpoll.c`) reads a loose `.x`-like text: the key lists (`frame;count;values;`) of three `AnimationKey` blocks, taken as
rotation (4 numbers), and two positions (3 numbers: where to look, where to be). It finds them by counting lines, not by parsing. With one or two tracks
their key count is the length of the camera's path; with none it is `mapz` times 10, 100 or 200.

Retail observations on collision: `docs/findings/map-collision.md`; exits: `docs/findings/map-exits.md`.
