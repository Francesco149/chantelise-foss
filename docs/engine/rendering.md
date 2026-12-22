# Drawing

How a frame of Chantelise gets on the screen: the passes in their order, the state each one sets or inherits, the shaders, the two-dimensional layer and what drawing does to the game. It is meant to be enough to put another
renderer behind the engine. The frame as a whole (targets, scenes, lost device) is in [README.md](README.md#one-frame-frame_draw), the device in [system.md](system.md#device), the files in [../formats/models.md](../formats/models.md)
and [../formats/images-fonts.md](../formats/images-fonts.md), what shots and effects *do* in [combat.md](combat.md), the camera's behaviour in [heroine.md](heroine.md#the-camera-and-the-lock-on), HUD and menus in [ui.md](ui.md).

**What is certain.** Order, states and numbers come from the code. How a texture's cell looks was read off the texture. Names of effects by look ("spark", "glow") are ours. *(file)* marks what was counted in the game's data.

**Words.** Direct3D 8 names without their prefix: `ZERO`, `SRCALPHA` are `D3DBLEND_`, `MODULATE` is `D3DTOP_`. "Blend A / B" is source factor / destination factor. "Kind" is the number of an actor, shot, effect or object.

## The short answers

| question | answer |
|---|---|
| What does it draw with? | Direct3D 8, one texture stage, a 16-bit depth buffer. Fixed-function vertices and pixels, except skinned models: eight small vertex shaders 1.1. No pixel shader, no stencil, no vertex buffers of its own |
| Handedness? | **Right-handed** camera (what is in front has negative z in the view), y up; models are mirrored in x when placed, which makes the files' left-handed models come out right |
| How are characters drawn? | Most are sprites: 8 × 8 tiles of a sheet on a rectangle that faces the camera. Bosses, spirits and fish are skinned models |
| Is there lighting? | Hardly. The ground has its light in the vertex colours; 20 of the 45 places add one pulsing light. Fog is for the ground and its objects only |
| Can a frame be skipped or doubled? | Not freely: the camera, the joints bosses are hit on and `rand()` depend on frames drawn. [The list](#what-drawing-changes-in-the-game) |
| What costs most? | the ground: one draw call for each material of each part, some 400 in the middle *(file)*, 2300 in the largest place |

## Where the code is

| function | file | what |
|---|---|---|
| `frame_draw()` `0x45a180` | `framedraw.c` | the frame |
| `camera_set()` `0x4413c0` | `fieldbits.c` | camera, view, projection; calls the next |
| `field_draw()` `0x434000` | `fielddraw.c` | the field: base states and the passes in order |
| `map_draw()` `0x4332f0`, `map_draw_clear()` `0x433790`, `water_draw()` `0x432780` | `fielddraw.c` | the ground, its see-through parts, the water |
| `objects_draw()` `0x433a60` | `fieldpass.c` | doors, trees, barrels in four passes |
| `shadows_draw()` `0x434af0` | `shadows.c` | shadows, the magic circle |
| `actors_draw()` `0x4360f0`, `actor_model_draw()` `0x431ad0` | `actorpass.c`, `actordraw.c` | what is solid and alive; one model |
| `drops_draw()` `0x40f850` | `effectpass.c` | pickups, solid shots, leaves |
| `flat_actors_draw()` `0x4317f0`, `party_draw()` `0x432330` | `fielddraw.c`, `fieldpass.c` | see-through sprites; the fairy's shine and see-through models |
| `effects_draw()` `0x410f10`, `effect_quads_fill()` `0x40b8a0` | `effectdraw.c`, `effectquads.c` | shots and effects; the shapes they use |
| `sun_draw()` `0x406ca0`, `flare_draw()` `0x4069f0` | `sundraw.c` | sun or moon, lens flare |
| `sheet_draw()` `0x4346d0` | `fieldpass.c` | one sprite |
| `mesh_shaded()` `0x404ae0`, `mesh_show()` `0x405160` | `fieldsmall.c`, `skinning.c` | one skinned mesh, any mesh of a model |
| `quad_add()` `0x405980`, `quad_flush()` `0x405e00` | `quads.c`, `smallbits.c` | the two-dimensional batch |

## Space and matrices

World units are those of [heroine.md](heroine.md); y is up. All matrices are Direct3D's row-vector kind, computed by the D3DX functions in the exe (`d3dxmath.c`).

- **View** `0x9e6dc7c`: `view_made()` (`0x401640`), a right-handed look-at from the eye `0x9e6dcfc` to the point `0x9e6dd08`, then a roll by half of `0x539d44`, which nothing sets. A copy at `0x9e88978` (`view_kept()`), taken only in `sun_draw()` and `hud_draw()`, answers
  "how deep is it" and "is it behind the camera".
- **Projection** `0x9e6dcbc`: `mat_perspective()` (`0x481733`), right-handed, vertical angle `0x9e6dd80` = 45° (set at a map's start; nothing changes it), 4 : 3, near plane 1. **The far plane changes from pass to pass**, see below.
- **World:** each thing sets its own. The ground's part p stands at (`0x9b27468`, `0x9b274b8`, `0x9b27508`)[p] with x scaled by −1. Static objects are turned about z, then x, then y, scaled by (−0.2, 0.2, 0.2) × size and moved.
- **Billboards:** `0x9b27724` = turn about x by the camera's pitch, then about y by its heading: put before the translation it turns a flat picture fully to the camera, not only upright.
- **On the screen:** `on_screen()` (`0x478c80`) gives x and y on 640 × 480, by the live view matrix, and the depth cut to a whole number; "in front" is depth < 0.

**The far plane decides who is in front.** Depth is not linear, so the same place gets another depth value under another far plane. `field_draw()` uses:

| passes | far plane |
|---|---|
| sky, sun | 50000 |
| ground, objects, shadows, plain (not skinned) models | `farclip:` of the map: 500, one place 1000 |
| **skinned models, always** (their shader has its own copy, made at loading) | 50000 |
| sprites, pickups, see-through ground, see-through sprites | 50000 |
| water, the objects drawn after it | `farclip:` |
| fairy's shine, see-through models (plain parts too), first half of the effects | 50000 |
| second half of the effects, flare | 500 |

A thing drawn with 50000 over ground drawn with 500 counts as nearer than it is: at 12 from the eye by about 0.3, at 50 by 4, at 100 by 16. So sprites do not sink into the slope they stand on, and far ones show through thin walls. A renderer with one projection
must give those passes a bias, or the feet of the sprites will be cut off.

## State that stays

The game sets states by hand and rarely puts them back, so a pass inherits what the last one left. What an implementer has to know:

| state | value |
|---|---|
| `COLORARG1`, `COLORARG2` | **diffuse, texture** from the first field frame on (`field_draw()`), except while a tinted model is drawn (texture, factor). It matters for `SELECTARG1` (gives the diffuse colour alone) and `SUBTRACT` (diffuse − texture) |
| `ALPHABLENDENABLE` | on throughout; "solid" passes blend `SRCALPHA` / `INVSRCALPHA` with alpha 255 |
| `ALPHATESTENABLE` | on (set when a model is loaded and by `actors_draw()`), `GREATER`, reference 0: pixels with alpha 0, the colour-keyed green, are not written |
| `ZFUNC` | `LESSEQUAL` |
| `SHADEMODE` | Gouraud |
| `COLORVERTEX`, `DIFFUSEMATERIALSOURCE`, `AMBIENTMATERIALSOURCE` | on, vertex colour, vertex colour. `COLORVERTEX` is off from the effects to the next frame's ground |
| `AMBIENT` | 0x404040; 0x101010 from the effects to the next frame |
| texture addresses | wrap, but for materials whose name says otherwise |
| `SPECULARENABLE` | off (set when a model is loaded) |

**Drawing a mesh** is `ID3DXMesh::DrawSubset`: it sets vertex format, buffers and indices itself. Every loose quad in the world goes through `DrawPrimitiveUP` with 24 bytes a vertex: position, colour, u, v (format `0x142`).

## The field, pass by pass

`sky()` in `framedraw.c` clears colour and depth: `backcolor:` of the map (no shipped one has it) or, for 14 of its kinds, a colour in the code. Then `field_draw()`. Alpha is texture × diffuse; in 8 to 10 it is the texture's alone (spirits
and models that fade: × `TEXTUREFACTOR`), in 11 and 18 to 21 texture × `TEXTUREFACTOR`.

| # | pass | what | colour operation | blend | depth test, write | cull | fog | filter |
|---|---|---|---|---|---|---|---|---|
| 1 | sky | the `mapbg:` model at the origin, all materials | `MODULATE` | `SRCALPHA` / `INVSRCALPHA` | off, off | CCW | off | linear, mip linear |
| 2 | `sun_draw()` | sun or moon, a screen quad | `MODULATE` | `ONE` / `ONE` | off, off | | off | linear |
| 3 | `map_draw()` | the ground: every material but water, light layer and `.tga` | the map's `drawcode:` | `SRCALPHA` / `INVSRCALPHA` | on, on | CCW, `w_` none | the map's | linear; mip linear, `n_` none |
| 4 | `objects_draw(0)` | objects of pass 0 | `MODULATE` | same | on, on | same | the map's | same |
| 5 | `shadows_draw()` | round shadows | `ADD` | **`ZERO` / `SRCCOLOR`** | on, off | none | off | linear |
| 6 | ... the circle | the magic circle under her | `MODULATE` | `ONE` / `ONE` | **off**, off | none | off | linear |
| 7 | `objects_draw(1)` | objects of pass 1 | `MODULATE` | `SRCALPHA` / `INVSRCALPHA` | on, on | as 3 | the map's | as 3 |
| 8 | `actors_draw()`: rocks | shots 23, 38, effects 116, 121 | `ADD` | same | on, on | as 3 | **off from here on** | linear |
| 9 | ... spirits | her called-up spirits | `ADDSIGNED` | same | on, on | as left | off | linear |
| 10 | ... models | actors with a model, opaque | [below](#one-actors-model) | same | on, on | as left | off | linear |
| 11 | ... fish | fish in the water | `MODULATE` | same | on, on | as left | off | linear |
| 12 | ... sprites | her, the fairy, then the opaque sprite actors | `ADDSIGNED` | same | on, on | none | off | **point**, no mips |
| 13 | `drops_draw()`: pieces | the crystals on the golem's arms; effect 96 (a scene of map kind 36) | `ADD` | same | on, on | as 3 | off | linear |
| 14 | ... pickups | coins, stones, items | `ADD` | same | on, on | none | off | linear |
| 15 | ... shots, leaves | shots 8, 31, 33, 37, 56; effects 21, 22, 24 | `MODULATE` | same | on, on | none | off | linear |
| 16 | `map_draw_clear()` | the ground's `.tga` materials, unsorted | `drawcode:` | same | on, on | as 3 | the map's | as 3 |
| 17 | `flat_actors_draw()` | see-through sprites, far to near | `ADDSIGNED` | same | on, **off** | none | **off** | linear, no mips |
| 18 | `water_draw()` | water | `waterdrawcode:` | same, or `ONE` / `ONE` with `wateradd:` | on, off | none | off | linear, no mips |
| 19 | ... light layer | `hikari` materials | `hikaridrawcode:` | `SRCALPHA` / `ONE`, or `ONE` / `ONE` with `hikariadd:` | on, off | none | off | same |
| 20 | `objects_draw(2)` | objects of pass 2 | `MODULATE` | `SRCALPHA` / `INVSRCALPHA` | on, on | as 3 | off | as 3 |
| 21 | `objects_draw(3)` | crystals | same | `ONE` / `ONE` | on, on | as 3 | off | as 3 |
| 22 | `party_draw()`: fairy | the fairy once more, as light | `ADDSIGNED` | `ONE` / `ONE` | on, off | none | off | linear |
| 23 | ... models | actors with a model, see-through | [below](#one-actors-model) | `SRCALPHA` / `ONE` | on, off | CCW | off | linear |
| 24 | `effects_draw()` | [effects and shots](#effects-and-shots) | | mostly `ONE` / `ONE` | on, off | | off | linear |
| 25 | `flare_draw()` | lens flare, white veil | | | quads at depth 0 | | off | |

Then, over it: the HUD, the blur or after-image, speech, menus ([README.md](README.md#one-frame-frame_draw)).

**Why this order**

- Shadows (5) come before all that stands (7 on), so they fall on the ground and the objects of pass 0 only. Multiplying two overlapping shadows makes them darker, there is no stencil. The circle (6) has no depth test and is covered by whatever is drawn after it.
- Everything solid (8 to 15) writes depth before the see-through ground (16), so a sprite behind a leafy branch shows through its holes. (16) also writes depth and is not sorted: where two such surfaces cross, the file's order of materials decides.
- Fish (11) are drawn before the water (18), which is laid over them. See-through sprites (17) come before the water too.
- Light (19, 21 to 24) comes last and does not write depth (but 21 does), so its order does not matter where it only adds.

**Fog** is linear by vertex (`FOGVERTEXMODE`), from `fog:` start to end in units of depth, in `fogcolor:`; off if the start is 0 or `usefog` is 1. Only passes 3, 4, 7 and 16 have it. Sprites do not fade into it: at depth −70 to −75 their alpha runs out instead, farther
ones are not drawn (but her, the fairy and, while opaque, kinds 7 and 60). Models are not faded at all.

### The ground

Up to 20 parts (`.x` files), one shared list of up to 100 textures. For each material number: texture, the states its name asks for (`map_material()`, [../formats/models.md](../formats/models.md#map-pictures-d3dxloadmeshfromx)), then in every part each subset of it.
With `mapviewarea:` above 0 a part is left out when its box's centre is farther than that from the eye over the ground; nothing is tested against the edges of the picture. A material without a texture is **not drawn**.

The colour is `drawcode:` of vertex colour and texture: 36 places have 2 (`MODULATE2X`), 9 have 1 *(file)*. The numbers of all the `drawcode` keys are those of `map_blend()` (`0x431340`), modulo 7: 0 `SELECTARG1`, 1 `MODULATE`, 2 `MODULATE2X`, 3 `ADD`, 4 `ADDSIGNED`,
5 `SUBTRACT`, 6 `ADDSMOOTH`. If `0x9b272e0` is set, ground and water use 2; nothing sets it.

**The map's light** (`light_set()`, `0x432f10`). Without `maplight:` lighting is off and the vertex colour is the light. With it, light 0 is directional and shines from behind the camera forward and down: direction (−0.5 sin h, −0.5, 0.5 cos h), h the camera's heading. Each
of the six channels (diffuse, ambient) swings between its two values of `maplight_..`: low + (high − low) × (1 + sin(frames × `maplightspeed:`)) / 2. The result is vertex colour × (0.25 + ambient + diffuse × N·L), 0.25 being the global ambient. The vertex colour stands in for the material.
Without `maplight:` a script can still darken a place through `0x9b27410` (1 at a map's start): below 1 lighting is on with ambient 0.75 × it and no diffuse, for pass 3 only (`light_again()` turns it off before 16).

### Objects

Which pass an object belongs to, its model and whether it is animated are in the exe's table (`0x527108`, 36 bytes a kind: +0x0 animated, +0x4 model, +0x14 shadow's size, +0x1c pass, +0x20 only if near the front). Kinds: [maps.md](maps.md#kinds).

| pass | kinds |
|---|---|
| 0 | 11, 12, 13, 15, 19 |
| 1 | 0 to 10, 14, 18, 20 |
| 2 | 16, 17 |
| 3 | 21 |

Chest, torch, barrel and candlestick (3, 4, 7, 8, 14) are animated models with the lit shaders, drawn first in their pass; the others are drawn by material like the ground, all 100 records for each texture. Light 0 (the ground's) is on if the map has `maplight:`. Hidden ones (state 3) are left out.
Kinds with +0x20 ask `in_sight()` (`0x478b10`). It answers 0 for behind the camera, 1 or 2 for beside, over or under the picture; the caller leaves out 0 only, so **what stands beside the picture is still drawn**, and a tree whose foot is behind the eye is not.

Passes 2 and 3 keep the light layer's `TEXTUREFACTOR` as their second alpha, and with alpha 0 the alpha test drops them. The crystals (3) only occur in a place where it is 255 *(file)*. In pass 2 the two turning things of the last stage are as see-through as that map's `hikarialpha:` × `0x9b27384`, which the scripts let go to 0.

### Shadows

A dark spot (the first 64 × 64 of `bmp/shade.bmp`) on a flat quad, 512 units wide before scaling, a little above the ground and leaned along its normal. The picture is **multiplied**: destination × (texture + n), so n = 0 is the full shadow and 255 none.

| of | n | width = 512 × |
|---|---|---|
| her | 5 × height over the ground | 0.0061, less with height |
| spirits | same | 0.0099, less with height |
| actors | same; + 50 a unit beyond depth −70, none beyond −75 | up to 0.045 × size × row +0x34 of the kind |
| actors 4, 5, 6 | 5 × height, at most 55 | one spot under each of two joints (4), one under one (5, 6); not leaned |
| actor 34 | by the joint | seven spots, one a leg or body part |
| shot 38 | 16 + 8 × height, at least 32 | up to 0.036 |
| effect 80 | 60, from tick 81 the clock − 20 | her footprints: 0.0015 × size, half as long again as wide |
| objects 0, 2, 21 | 50 | 0.046 × size × row +0x14 |
| pickups | 5 × height | up to 0.0018 |

Nothing is drawn on ground steeper than about 46° (normal's height under 0.7), objects and effect 80 excepted. The heights are those the logic found (`ground_at()`).

### Sprites

`sheet_draw()`: the record's animation names sheet, clip and picture, `formdata.bin` the tiles ([../formats/images-fonts.md](../formats/images-fonts.md#bmpchrformdatabin-sprite-tile-lists)); two triangles a tile, one `DrawPrimitiveUP` a sprite. A unit of the sheet is 0.01 × the clip list's scale × 0.05 × the
drawer's size. Of eight sides seen five are drawn: the tables `0x52743c` (which picture) and `0x52745c` (mirrored). There is one picture of a direction whatever the height of the camera.

The colour goes in through `ADDSIGNED`: texture + colour − 0.5, so **grey `0x7f7f7f` is neutral**.

| | colour |
|---|---|
| her | grey 96 + 32 × (how much sun reaches her, `0x9c48ef0`), + a red-yellow pulse under Super Armor, + blue-green after healing |
| the fairy | the same grey; `0x7f7f7f` when drawn as light |
| actors | `0x7f7f7f`; kind 66 black, with `MODULATE`: a silhouette. That operation is not put back: the opaque sprites after it in the actors' array are drawn at half brightness until one flashes ([engine-quirks.md](../findings/engine-quirks.md) 33) |
| hit | operation `ADD` with white: a white silhouette |
| poisoned | red and blue raised, green kept low: purple |

Alpha: the actor's fading in (+0xaa8) × the fading at −70; for see-through ones (+0x3d8 below 255) × that. In places with a sun or `maplight:` **lighting is on** while solid sprites are drawn. They have no normals, so only ambient counts: colour × (0.25 + `lightamb:`), before the `ADDSIGNED`. (While she is hidden by a script the
light is the one set last.) A renderer that forgets this has sprites that are too bright.

`0x9b273a8` hides her and the fairy; `0x9b277c4` her alone.

### One actor's model

`actor_model_draw()`: turned by π − yaw, scaled by 0.04 × two sizes of its kind and mirrored in x, moved; the pair 5 and 6 swings about a point beside it. Then the model is posed (`model_pose()`), its frames are multiplied out (`model_place()`) and drawn (`model_show()`), all on the processor but the skin.

| | colour operation |
|---|---|
| ordinary place | `MODULATE` with white: the texture as it is, lighting off |
| place with `chrlight:` (2 of them) | `ADDSIGNED` with the light |
| hit (+0x1c) | one brighter: `ADDSIGNED`, with `chrlight:` `ADDSMOOTH` |
| alpha below 255, or kind 62 reddening | texture × `TEXTUREFACTOR`, alpha of both multiplied |

Otherwise alpha is the texture's alone. The pass sets up four lights from `lightdir:`, `lightcolor:`, `lightamb:` (`0x9c3bdd0` as they are, `0x9c3c220` four fifths, two more that nothing uses). In a place with a sun each model asks by a ray whether the ground stands between it and the sun and takes the
first or the second; but since ordinary places draw models unlit, this shows only in the plain parts of spirits, of hit actors and of actors in places with `chrlight:`.
Shaded parts take the fixed record of the next section.

## Models and shaders

Three kinds of mesh reach the card:

| | loaded by | vertices | drawn by |
|---|---|---|---|
| ground, sky, static objects, rocks, ice | `map_mesh_load()` `0x45efa0` | position, normal, colour, one texture coordinate | `DrawSubset`, fixed function |
| a model's plain parts | `mesh_load()` `0x402ed0` | as in the file | `mesh_plain()` `0x404720`: material, texture, `DrawSubset`, world = its frame |
| a model's skinned parts | same, then `skin_shader()` `0x403bb0` | position, 0 to 3 weights, 4 bone numbers in a colour, normal, colour, texture coordinate | `mesh_shaded()`, a vertex shader |

The loader can build skins in four forms ([../formats/models.md](../formats/models.md#skinning-srcskinningc-srcskinformsc)); every model asks for form 3, the shader (+0x210, set once in `statics.c`). The other three are never used.

**A pose** (`posing.c`, `part_pose()` in `skinning.c`): keys at two times, blended by a weight; result per frame scale × rotation × translation, times the parent's. **The palette**: for each bone of a combination (offset matrix × frame matrix × view), 3 rows, transposed; at most 28 bones a combination. World matrices
are not used by the shader: the palette goes straight to view space.

### The vertex shaders

Eight, text in the exe, assembled for every model slot at loading (`model_shaders()` `0x4040a0`): four for 1 to 4 bones a vertex, twice. The first set is for places without `chrlight:` and for the spirits; the second for places with it and always for objects and fish. All do the same:

1. Bone numbers come as a colour (0 to 1, in the order z, y, x, w) and are multiplied by c0.w to give a register offset.
2. Position and normal are carried by each bone's 4 × 3 matrix and mixed by the weights; the last weight is 1 − the others. The result is in view space.
3. Position × projection → output.
4. Light: colour = min(1, c7 + c8 × max(0, N·c1)), N normalised.
5. **First set: diffuse = the vertex colour; the light is worked out and thrown away. Second set: diffuse = vertex colour × light** (alpha too).
6. Specular 0; the texture coordinate is passed on. Fog is not written.

| input | | constant | |
|---|---|---|---|
| v0 | position | c0 | 1, the material's power, 0, 765.01 (= 3 × 255: three registers a bone) |
| v1 | weights (not with one bone) | c1 | (0, 0, 1): the way to the light, in view space: a lamp at the camera |
| v2 | bone numbers | c2 .. c5 | projection, transposed; near 1, far 50000 |
| v3 | normal | c7 | the material's ambient / 4 + emissive (alpha not divided) |
| v4 | vertex colour | c8 | the material's diffuse |
| v5 | texture coordinate | c9 + 3k .. c11 + 3k | bone k |

c0, c7, c8 and the bones are set at every combination; c1 and c2 .. c5 only when a model is loaded, so a change of angle or aspect afterwards would not reach the skinned models.

In passes 9, 10 and 23 (`0x9dbe5b8` set) the material's diffuse and ambient are overwritten for good by the light record at `0x9c3c300`: with `maplight:` the pulsing light, dimmed by `0x9b2740c` (scripts after a boss's fall), else four fifths of `lightcolor:` and `lightamb:`; c7 is worked out just before, so it has the ambient of the draw before. `actor_model_draw()` puts (0 or 1 at random, 1, 0) into that ambient for every actor but kinds 4 to 6. With the first
set nothing of this is seen. With the second a greenish quarter with a flickering red is added: so the code says; we have not looked for it in play.

Vertex colours: the files' skinned meshes are cloned to a format with a colour (`skin_shader()`); what D3DX fills in is library code we have not read. It must be white, or models would not have their textures' colours.

### Writing a shader text

What the exe's assembler (D3DX 8.1, `D3DXAssembleShader` `0x493190`; `src/d3dx_asmin.c`, `src/d3dx_asmout.c`) takes. Probed, retail = port; the grammar is read off its tables. The assembler is laxer than the Direct3D that runs the result: unless told to skip it, it has d3d8.dll validate what it made.

| | |
|---|---|
| shape | the version, then `def`s, then instructions. A `def` behind an instruction is an error, and so is one with no instruction behind it. No instruction at all: "statement expected" (with flag 0). Line breaks are spaces: `mov r0, v0 mov r1, v1` is two instructions |
| version | `vs.a.b` or `ps.a.b`, a and b up to 255 (which of them runs is Direct3D's matter). Spaces and comments may stand around the dots |
| case | matters everywhere: `vs`, `mov`, `r0`, `oPos` |
| comments | `;` and `//` to the line's end, `/* .. */` (not nested) |
| `#line n "file"` | only in a line's first column; errors then name that line and file; `\\` in the name stands for one `\`. Any other `#` there is an error |
| instructions | vertex: `nop mov add sub mad mul dp3 dp4 frc rcp rsq min max slt sge exp log lit dst expp logp m4x4 m4x3 m3x4 m3x3 m3x2`. Pixel: the first nine, `lrp cnd cmp`, and up to ps.1.3 `tex texcoord texkill texbem texbeml texreg2ar texreg2gb texreg2rgb texm3x2pad texm3x2tex texm3x2depth texm3x3pad texm3x3tex texm3x3spec texm3x3vspec texm3x3 texdp3 texdp3tex`, from ps.1.4 `texld texcrd texkill texdepth bem phase` |
| modifiers (pixel only) | `_x2 _x4 _x8 _d2 _d4 _d8`, then `_sat`, on any instruction; `+` before one issues it with the last |
| registers | `v# r# c# a0`, `oPos oFog oPts oD# oT#`; pixel: `v# r# c# t#`. Numbers up to 8191. Index: `c[a0.x]`, `c[a0.x + 4 + 2]`, no minus |
| sources | `-r0`; swizzle of up to four of `xyzw` / `rgba`, the last repeated; pixel: `_bias _bx2 _x2 _dz _db _dw _da` on the name, `1 - r0` (any whole number before the minus will do) |
| destinations | write mask of `xyzw` / `rgba`, each once and in order |
| numbers | decimal; a point or exponent after the version makes a float, a closing `f` too; `def` values may have a sign |
| errors | `file(line) : (Assembly Error) text`, one a line. Only the first syntax error is reported: the grammar has no way to recover |
| odd | a byte over 0x7f or a 0 outside a comment ends the text there (syntax error). A word is cut at 255 bytes. `r_bias` is r0 with a bias |
| limits | about 490 instructions (491 to 498 by the last one's length; 247 numbers in one `c[..]` sum), then "yacc stack overflow": each waits on the parser's stack of 500 for the end of its list. A `#line` file name of over 531 bytes writes over the caller's stack |
| flags | 1 debug tokens (`FILE`, `LINE`; with no file name the whole text), 2 skip validation. A refused shader's code is still handed out, and the caller has to release it. No code asked for and no flag 2: a crash |

### Textures

Names, limits and loading: [../formats/images-fonts.md](../formats/images-fonts.md). For the renderer:

- Pure green becomes transparent black: in the BMPs of the sheets and in every texture of a model or the ground. With `ADD` or `ONE` / `ONE` black is nothing, so most effect sheets need no mask.
- Textures are freed by group number (`tex_free_group()`, `0x45e2a0`): 1 shared, 3 the field, 11 the map, others one a scene. The ground's are a list of their own.
- **Render targets**, all in the desktop's format:

| texture | surface | size | use |
|---|---|---|---|
| `0x9e6e028` | `0x9e6e010` | the back buffer's | the frame, for blur, cross-fade and after-image |
| `0x9e6e02c` | `0x9e6e014` | 1280 × 256 | the small copy the blur starts from |
| `0x9e6e030` | `0x9e6e018` | 128 × 128 | the magic circle |

The first keeps the frame's depth buffer; the other two are used without one.

### What D3DX makes of a model's weights

`ConvertToIndexedBlendedMesh` (`0x490a55`, `src/d3dx_skin.c`) builds what the skin shader draws. What that means for a replacement model:

- **4 bones a vertex**, on a card that blends 4 matrices: the 4 largest weights stay, the rest are dropped and the kept ones scaled to a sum of 1. Only such vertices are rescaled; the others keep what the file says, and the shader takes the last weight as 1 − the others.
- A bone listed twice for a vertex counts as two of the four.
- **A vertex no bone names** follows the first bone of its group's palette.
- **28 bones a group** (the game's choice). A group holds one material; faces join it first fit in the mesh's order, so that order decides the groups and draw calls. A face has at most 12 bones and always fits. A weight of 0 still takes a palette place.
- **256 bones at most**: D3DX keeps a face's bones as 256 bits and does not check.

## Two-dimensional drawing

`quad_add(to, from, record, colour)`: `to` is x, y, width, height on 640 × 480; `from` left, top, right, bottom in texels. It appends six vertices of 32 bytes to a batch at `0x539d88` (room for 8544 vertices, 1424 quads; not checked): position already on the screen with z = 0 and 1/w = 1, diffuse, specular (0), texture coordinate; format `0x1c4`.
`quad_flush()` draws the batch in one call. **The record only gives the texture's size**; the texture itself must be bound by the caller, and one batch has one texture and one set of states.

- Scaling: × real width / 640; x and y are then cut to whole pixels, width and height are not. `quad_add()` moves the texture's left and top edge in by half a texel, not the right and low ones; `quad_add_whole()` (`0x405bc0`) moves all four by half a texel. No half-pixel shift of the vertices.
- `0x9b27560`, `0x9b27564` are added in real pixels: the shaking of the picture. So the HUD and all menus shake with it.
- `quad_turned()` (`0x407160`) draws one square turned about its middle, at once, without the shaking.
- `draw_states()` (`0x47d2e0`) is the usual state for this layer: `MODULATE` for colour and alpha, `SRCALPHA` / `INVSRCALPHA`, fog off; point filter at 640 × 480, linear above. It does not touch the depth test: z = 0 passes always, and where depth writing is still on (passes after `effects_draw()` have it off) it would write 0.
- Glowing things use `ADD` or `ONE` / `ONE` around their flush.
- Text: one quad and one flush **a letter** (`text.c`), each with its own small texture.

**The map seen from above** in the corner (`map()` in `huddraw.c`): the map's 512 × 512 picture, 2 units a texel, scrolled so that she is in the middle: a piece of 144 × 144 texels, unscaled and not turned, alpha half; the texel in the middle is 256 − half of her x and z. On it her arrow, red dots for actors, pulsing blue-green ones for hidden chests that have appeared. If the save
allows, the floor mask's colours are laid over it, a dot every 4 pixels, one flush a row.

## Effects and shots

`effects_draw()` walks the 512 shots and 4096 effects (up to the last used one) once **for each layer**. All pictures are flat shapes in tables that `effect_quads_fill()` lays out at each map's start; a kind writes its tint, and often its cell, into the shared corners before it draws. For added light the *colour* is the
strength: fading is done by darkening the grey, not by alpha.

### Shapes

| address | shape | used by |
|---|---|---|
| `0x57e7a0` + 96n, n 0 .. 15 | facing quad, a cell of 32 × 32 from (0, 128) on, eight a row: 0 warm, 1 pink, 2 blue, 3 green, 4 cyan, 5 red, 6 yellow glow, 7 pale disc, 8 a small sun | most glows |
| `0x57f220` | facing quad whose cell is rewritten | the rest |
| `0x57d208`, `0x57d268`, `0x57d3e8` | streaks, pale or red; the last stands on its foot | sparks |
| `0x57f9a0`, `0x57f100`, `0x57f160`, `0x57fa60` | flat strips along a line | splinters, bolts, rays, the fishing line |
| `0x57f760`, `0x57d900`, `0x57e5c0`, `0x57dea0`, `0x57dae0` | rings of 10 pairs of points, 40° apart: a cone, cylinders, a skirt | columns, whirls |
| `0x57fb20` | an upright arch of 10 pairs | sweeps |
| `0x57d028` | a strip of 10 pairs, bent anew each frame | Fire Wall |
| `0x57cf38` | a small arch of 5 pairs | the light of loading |
| `0x57e080`, `0x57e0e0` | a whole texture lying | magic circles |

A ring spans 360° with 10 points 40° apart: the last pair lies on the first.

### Layers, in order

Sheets are in `bmp/`: S `effect_shot.bmp`, G `effect.bmp`, F `effect_fire.bmp`, M `effect_mfire.bmp`, B `effect_bomb.bmp`, W `effect_wt.bmp`, L `effect_sun.bmp`, O `effect_opa.bmp`, E `enemy2.bmp`. Unless said: `MODULATE`, `ONE` / `ONE`, depth tested and not written, no cull, unlit, facing the camera. e: effect, s: shot.

| # | sheet | kinds and look |
|---|---|---|
| 1 | model `ice01.x` | **ice**: s 11, 58, 71; e 26 round a stunned actor. `ADD`, cull CCW, lit by a dim light whose direction wanders |
| 2 | S; G with Fire or Water Crystal | **sword trails**: s 2, 3, 4, 22, 66, 69 (hers), 51, 52, 53 (enemies'). A string of up to 50 glows along an arc (15 with the Fire Crystal), growing to the head. Glow by crystal; with Poison, Paralysis or in the Darkness blow `ZERO` / `INVSRCCOLOR`: a dark trail; a critical blow golden and added |
| 3 | S | s 30, 42 blue ball, 36 red; 39, 41 crescent (39 twice, crossed); 20 red, 29, 47, 48 green smoke; 14 green ring; 18, 55 glow; 1, 40 fire ball |
| 4 | S | e 79 snow, 88 spores, 86 bubble; 90 rising spike; 66, 107 a ring that widens; 65, 97, 98, 114 two rings on the ground, tinted by +0x3c (green, yellow, orange, blue) |
| 5 | S | two bolts beside her and each actor while **paralysed** |
| 6 | F | e 18, 84 flame of 10 pictures; 76, 85, 75 columns of fire; 29, 95 lightning of 6; 74 bolts outwards |
| 7 | F | s 73, 74 a row of 40 flames; 70, 19, 43 lightning along the way |
| 8 | L | e 91 star and rings of a spell that bounces off |
| 9 | B | e 15, 106, 113 explosion of 16 pictures |
| | | *projection: far plane 500 from here* |
| 10 | G | s 44 light, 49 small sun, 12, 45, 46, 57, 61, 72 pale disc, 70 the same on the ground, 10, 50 a ray that opens and closes, **35 Fire Wall**: ten turning strips and a light at the foot |
| 11 | G | the effects below |
| 12 | circle | e 36 the magic circle on the ground, 256 ticks |
| 13 | W | e 17 ripple; 16, 145 splash. 17 and 145 have red pictures where `0x9b273d0` is set (map kinds 12 to 16) |
| 14 | M | `MODULATE4X`: e 36 four wisps round the circle; 6 .. 9 a flame in the colour of the stone |
| 15 | G | e 42 a flash; **no depth test**. s 35 a red glow |
| 16 | the last bound | e 117 `ZERO` / `INVSRCCOLOR`, no depth test: a dark ball. Its texture is whichever was bound last (a quirk) |
| 17 | F | e 146 dark lightning, same blend |
| 18 | O, E | `SRCALPHA` / `INVSRCCOLOR`: **pieces of the dead**: e 37 .. 40, 55 .. 58, 70 .. 73 (O), 122 .. 144 without 133 (E) |
| 19 | G | the fishing line, nine pieces, `SRCALPHA` / `INVSRCALPHA`, alpha 32 |
| 20 | S | `SRCALPHA` / `INVSRCCOLOR`: puffs: e 14, 27, 103, 89 white, 43 in the map's `smokecolor:`, 59 purple, 118 orange |
| 21 | S | `ZERO` / `INVSRCCOLOR`: e 13 black smoke |
| 22 | G | e 69 green glow, no depth test |

Layers 15 to 17 still have `MODULATE4X`.

**Layer 11**, all from sheet G:

| look | kinds |
|---|---|
| **streaks along their way** (`beam()`), thinning away | 1, 102 blue; 2, 64, 82 pale; 3 red; 83, 115 warm; 93 pale, from its foot; 94 warm and cyan by turns; 49, 119, 148 white shard; 44, 53, 99, 149 blue; 105 warm, long; 120 yellow |
| upright streak | 67 |
| splinters | 41 |
| sparks that shrink | 54, 78 |
| glows | 52, 112 blue; 4 warm; 19 facing, 20 on the ground: a red light that breathes (torches); 63 red; 31, 108, 110 green (110 twelve of them); 100, 101 pink; 104 cyan; 109 yellow; 35 blue, lying |
| growing balls | 10 blue, 11 green, 12 warm; 5, 92 fire of 8 pictures, 111 the same blue; 28 blue tail |
| stars | 34, 60 blue; 45 gold |
| spiked ring | 25 blue, 68 white |
| arches turning about an axis | 50, 51, 81 grey, 62 blue, 77 red, 87 dark blue |
| rings | 61 (Tornado's body), 65, 97, 114 four cones of light rising |
| blades round a point | 30, 46 eight; 47 yellow, 48 with little red: a wall of nine that swing |
| loading a spell | 32 the light over the fairy, in the first stone's colour; 33 arches that leave it |

Kinds drawn in other passes: 116, 121 (rock, pass 8), 96 (pass 13), 108 (twelve stones, pass 14), 21 grass, 22, 24 leaves (pass 15), 80 (shadows). Shots without a picture of their own: 5, 9, 13, 15 .. 17, 21, 24 .. 28, 32, 34, 54, 59, 60, 62, 63, 65, 67, 68; most leave effects behind them. For 147 no drawing code was found.

## Special things

**Sun and moon** (`sundraw.c`). A quad on the screen where `sunpos:` projects to, if it is in front. `moonpos:` 128 pixels, no flare. `sunpos:` a star of 8 + 20 v pixels, `sunset:` an orange sun of 96 + 2 v, both only within 448 pixels of the middle. v = nearness to the middle (1 .. 0) × `0x9b27464`, how much of the sun is free:
eight rays from points round the eye, 0 to 8, followed by a tenth of the way a frame.
**Flare:** 14 spots from `effect_sun.bmp` on the line from the sun through the middle (tables `0x4df418` place, `0x4df450` size, `0x4df488` picture), added, brightness and size with v / 8; then a white veil over the whole picture, up to a quarter.
The spots are drawn with `MODULATE`; the veil with `ADD`, so that it is white whatever the texture.

**Water.** The materials named `water..` in the ground's meshes are drawn with one picture for all: frame (count / `wateranimspeed:`) mod `wateranimnum:`, the count going up once a *drawn frame*. Alpha: texture × `wateralpha:` (`wateralpha_fish:` in her states 13 to 15). The vertices do not move, there is no reflection. The light layer uses the
**same** picture, not its own, on the triangles named `hikari..`.

**The magic circle.** `player_rings_draw()` (`0x40ade0`), at the end of the frame, draws five turning squares from `mahoujin1_1.tga` to `mahoujin3_1.tga` (by how many stones she can load) in the stone's colour (`0x9b275c8`) into the 128 × 128 target. The *next* frame lays it under her (`ring()` in `shadows.c`, size `0x9c48e10`) and under effects 36.

**Shaking** (`cam_shake_446a90(frames, x, y, k)`, `0x446a90`). For that many *drawn frames* the two-dimensional layer jumps by up to x / 2 and y / 2 real pixels, and eye and target together go up or down by up to k / 4, the last frame's offset added to the new.

**The after-image** (`scene_freeze()`, `0x458e40`; its name in the code is wrong). While `0x9dc1010` counts, the field and HUD are drawn into the frame texture, which `pause_wash()` (`0x459960`) then lays over the back buffer with alpha 255 − 200 sin(π t / n). **The back buffer is not cleared**: the old picture shows through, so the
renderer must keep it from frame to frame.

**The cross-fade** (`flash_458e20()`, `0x458e20`). `0x9dc100c` at 2: the frame is kept in the texture and shown. From 3 to 31 it lies over the new frames with alpha 255 − 8 t.

**Behind the pause menu** (`pause_blur()`, `0x459a90`). Counter `0x9dc1014`:

| step | |
|---|---|
| 2 | the scene goes into the frame texture |
| 3 | that is drawn small (640 × 256) into the 1280 × 256 target; the frame texture is cleared to blue (0x173c8c) and twelve copies of the small one are stretched over it, copy i without its outer 4i texels left and right and 2i above and below, tint 0xdcdcdc, alpha 20 |
| 3 .. 12 | it is laid over the uncleared back buffer with alpha 22 × step; from 4 on black bars grow to 32 |
| 13 .. 19 | the menu is closed: alpha falls by 32 a step over the scene, which is drawn again |

If a frame misses step 2 or 3 (with `fps` 1 or 2) the texture holds an old or unblurred picture.

**Fade** (`fade_over_draw()`, `0x459790`). A quad over everything, but the loading sign, alpha 256 / (length − 2) × count: black for kind 0, white for the others. The grids of cells that `fade.c` lays out are read by nothing.

**Fishing.** A caught fish is a flat model (`fish_board.x`) with the fish's own picture, turned to the camera. Fish that leave fade by 8 a tick after tick 64.

**Debug.** `0x9e6f6cc` (nothing sets it) draws the collision triangles in place of the ground, coloured by kind.

### Other scenes

Title, shop, world map, crawl, staff roll and menus use only the two-dimensional layer. An event (`event_draw()`, `0x45b270`) first sets a camera of its own (from 5000 along z to the origin, 45°, far plane 59000, depth test off) for a model behind the pictures, if the script has one; then backdrop, portraits, bubble, text.

## Settings that change the picture

| `chante.ini` | effect |
|---|---|
| `screen` | size; at 640 × 480 much of the two-dimensional layer is drawn with the point filter, text always linear |
| `usefog` = 1 | no fog |
| `usemipmap` = 1 | textures of ground and models without mip maps |
| `texlevel` | smaller textures, loose files only |
| `easydisp` | torch, barrel and candlestick as static models, not drawn once struck |
| `bgnodisp` | no sky, and no sun, moon or flare but in map kind 40 |
| `pfnouse` = 1 | behind the pause menu a blue veil in place of the blur |
| `sfnouse` = 1 | no after-image, no cross-fade (the hit stop stays) |
| `fps` | everything counted in drawn frames runs slower (below) |

## What a frame costs

- **Ground:** one draw for each material of each part in reach. Materials a place *(file)*: 1 to 765, middle 407, one place with 17 parts 2296 (minus the parts beyond its `mapviewarea:`, 1000). For each material the world matrix is set again for every part.
- **Sky** and **static objects:** one a material.
- **Models:** one a combination of up to 28 bones and one material.
- **Shadows:** one each for her, spirits, actors, pickups, trees and crystals. **Sprites:** one each, two for the fairy.
- **Effects:** one a quad; a trail up to 50, the flame row 40, Fire Wall 11, a dozen for the stones of effect 110. Weather is some hundreds of records.
- **Text:** one a letter.

None is batched, all loose quads go by `DrawPrimitiveUP`. On the processor: posing and up to ten ground queries for each model; a bubble sort of 128 depths; 4096 records looked at for some twenty layers.

## What drawing changes in the game

For anyone who wants to draw more or fewer frames than ticks. The original runs one frame a tick, or one for two or three with `fps`.

**It draws random numbers** (the same `rand()` as the logic: [engine-quirks.md](../findings/engine-quirks.md) 34):

| where | how many |
|---|---|
| `camera_tick()` while the picture shakes | up to 3 a frame (one each for x, y and k that are not 0), none in the last |
| `actor_model_draw()` | **1 for each model actor drawn** but kinds 4, 5, 6, seen or not |
| `event_draw()` | 1 for a scrolling backdrop that shakes, 1 for each portrait while portraits shake |

**It writes what the logic reads:**

| what | who reads it |
|---|---|
| **the joints** of model actors: places +0x6c4, matrices +0x73c, the ground under each +0x444 (`model_place()`) | fists and breath start there, hits are tried there, she is kept out of them, the target ring |
| the camera (`camera_tick()`): smoothed eye and target, floor height, lift | scripts and spells that start at the picture's edge (effects 6 .. 9); the view matrix below |
| the view matrix's copy `0x9e88978` | how deep an actor is (+0x440): fading, and who can be aimed at. The lock-on itself asks the live matrix where each actor stands in the picture |
| the shake counter `0x9b2755c` | itself: the length of a shake is in frames |
| the first-letter counter and "all shown" flag of events' text (`0x9e0bb3c`, `0x9e0c30c`) | the event's logic |

**It counts its own time** (looks only): the map's light, the water's frame, the light on ice, the circle's turning, the ring on the target, the black bars, the loading sign, a backdrop's glow, the sun's smoothed light.

So for 144 frames a second: run `camera_tick()`, `model_pose()` with `model_place()` and the counters once a tick, draw from copies in between, and give the red flicker and the shaking their own random numbers, or keep one call a tick for each to stay with the original's sequence. Skipping frames leaves the bosses' joints behind.

A small quirk of the same kind: the fish board has frames with the joints' names, and `model_place()` writes them to whichever actor was drawn last.

## Not known

- What fog does to animated objects: passes 4 and 7 have it on, their shader does not write it. Direct3D 8 leaves that to the driver.
- Whether the flicker of ambient light in the two `chrlight:` places can be seen.
- What `0x9b272e0` (ground doubled in brightness) and the roll `0x539d44` were for: read, never set. `0x9b27610` = 1 would blend see-through models normally: only ever 0.
- Values written for nobody: `0x4dee60`, `0x539d28`, `0x539d2c`, `0x539d38`, `0x9dbe5c4`.
