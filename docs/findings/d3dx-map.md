# D3DX8, libpng, zlib, libjpeg in the exe: the map for the port

Range `0x47f000` .. `0x4c208f` (the game's code ends before it; the CRT begins at `0x4c209c`). From the worklist of batch 105 and the IDA export, 2026-12-22.
Reached = entered by the corpus. Sizes in bytes. **Bold** = exported D3DX function, known by its arguments; COM methods are known by their vtable slot; `?` = a guess;
other names are descriptions (`C…` classes: ours). Left out: the CRT, `src/d3dxmath.c`.

## 1. In short

- **280 functions, 80,605 bytes reached.** All D3DX but for 20 of libjpeg (2,406 bytes), `png_sig_cmp` and one 11-byte `free` wrapper libjpeg shares with zlib. **No inflate runs.**
- The game's images are BMP and TGA only (`extract/` + `game/`: 652 and 184; PNG and JPEG only in `chan_manual/`). The loader tries BMP, PPM, DDS, JPG, PNG, TGA,
  DIB in this order (`0x49b164`), so every TGA first runs libjpeg up to "not a JPEG" and libpng's signature check.
- **zlib 1.1.3 and libpng 1.0.5 are the stock sources** (libpng with features switched off); libjpeg is 6a plus an MMX patch: section 2. They may be compiled, not ported.
- **The X file parser is not in the exe**: `0x492e98` loads `d3dxof.dll` and calls its `DirectXFileCreate`; the exe only walks `IDirectXFileData` objects.
- **Reached, but missed or cut by IDA** (now in `tools/ida/missed.tsv`, so the survey and `show.py` know them): `0x4a4dd4` (95 bytes, x87 D3DXVec3TransformNormal: jmp slot 6 of `0x4800fa`; ported with M1), `0x499e2e` (JPEG error exit: its
  `longjmp` returns to `0x499e49`), `0x499e4a` and `0x4a7a3e`, `0x4a7be5` (heads of `0x499e4e`, `0x4a7a42`, `0x4a7be9`: IDA cut them off: 4 bytes each).

## 2. Versions

| library | version | proof |
|---|---|---|
| zlib | 1.1.3 | string `0x4d9720`, passed to `inflateInit_` (`0x4b5feb`) by `0x4a7d60` |
| libpng | 1.0.5 | string `0x4d7e60`, passed to `png_create_read_struct` (`0x4a7d60`) by `0x49a85d` |
| libjpeg | 6a (7-Feb-96) | version text in `.rdata` (file offset 0xd7bbc); `jpeg_CreateDecompress(61, 424)` at `0x4a5e34` (6b: 62) |
| D3DX8 | 8.1 SDK | ps.1.4 opcodes (`phase` `texld` `texcrd`, `0x4d798c`..); D3DXIMAGE_INFO of 28 bytes with resource type and file format (`0x49b164`); OnLostDevice / OnResetDevice in ID3DXFont (11 slots) and ID3DXSprite (10): 8.0 has none of it (headers from memory). "Shader Assembler Version 0.91" `0x4d7e04` |

**How stock was tested.** The releases were compiled with Visual C++ 6 + the Processor Pack's `c2.dll` (13.00.9044) and compared with the exe, relocations masked. Flags that fit: `/Oxs /G6 /GF` (some functions: `/O1`).
The exe's compiler is a little newer: the rest differs in register choice. Sources: `$CHF_EPHE/vendor-src/`; `cl.sh`, `tools/`, `match-report.txt`: `$CHF_EPHE/vendor-build/`.

| | functions in the exe | byte-identical | same instructions ≥ 90 % | rest |
|---|---|---|---|---|
| zlib | 22 (7,685) | 13 | 5 | 4: `inflate` `0x4b6002`, `inflate_blocks` `0x4be313`, `inflate_fast` `0x4c1ddb`, `crc32` `0x4b7763`: no constant that points to another algorithm |
| libpng | 79 (14,669) | 42 | 29 | 8: seven under 130 bytes, and `png_handle_tRNS` `0x4b733e`: read side by side, same logic |
| libjpeg | 174 (45,624) | 55 | 89 | 30: the additions below, small ones, the reduced IDCTs, parts of jquant1 / 2 |

- All their messages in `.rdata` are in the stock sources.
- **libpng's build**, found by struct size (`png_struct` 412, `png_info` 64: `0x4b6369`) and field offsets (`0x4a83ea`): `PNG_NO_STDIO`; no progressive read, no user transform; of the ancillary
  chunks only gAMA, sRGB, tRNS; transforms expand, shift, pack, BGR, swap, dither, 16 to 8, filler, gamma; write side: flush and weighted-filter fields. Switches: `vendor-build/pngcfg-final.txt`.
- **libjpeg's additions**: an MMX probe (`0x4b48a6`, flag `0x5356e0`, asked once by `0x4a5e34`), read by three functions: YCC to RGB `0x4bbf76` (MMX `0x4bbe3a`), IDCT islow `0x4bf126` (C `0x4c0193`, MMX
  `0x4c05f5`), ifast `0x4bf172` (C `0x4c0cad`, MMX `0x4c1008`). The two C IDCTs are not stock's either. No `JPEGMEM` (`0x4b5766`). `boolean` is a byte (struct sizes 424 and 132 fit).

**Verdict.** zlib, libpng: compile the originals with these switches; nothing in the corpus tests them, so probe with made-up PNGs. libjpeg: the reached part is stock but for the probe: compile it too,
and add three functions only if JPEGs matter. All three allocate through `malloc` (`0x4b8978`, `0x4b63b8`): same source and order should keep the heap's addresses (not tried).

## 3. Reached functions by module (VA, size, name)

Plus the import thunks `0x47fb60` `0x4c2090` `0x4c2096`.

**M1 core** (31, 3885 B; **ported: `src/d3dx_core.c`**, with `0x4a4dd4`, `0x4800ed`, `0x4814c7`): 4800fa 6 D3DXVec3TransformNormal (slot 6); 4814d8 6 D3DXMatrixTransformation (slot 39); 482b53 692 its C body; 4834e3 83 **D3DXCreateBuffer**; 483536 168 **D3DXGetFVFVertexSize**; 48374d 200 FVF -> layout struct; 483815 28 put normal; 483831 28 put the matrix indices (LASTBETA_UBYTE4: where the last weight would be); 483871 65 texcoord sizes [8]; 483be3 34 vector ctor loop; 483c8e 3 empty ctor; 4851d4 360 converter init (from, to); 48533c 555 convert one vertex; 485567 22 stride of an FVF; 48557d 278 **D3DXComputeBoundingSphere** (centroid, radius); 4911e4 120 union of two FVFs; 4945db 92 read a registry value; 494637 37 CPUID has MMX; 49465c 153 MMX allowed (CPUID asked once, registry `DisableMMX` every time); 49472d 165 Intel SSE / SSE2 bits; 4947d2 180 CPU feature, by OS version; 494886 221 fill the math table; 494963 21 CBuffer dtor; 494978 38 CBuffer init(size); 4949ab 32 Release; 4949cb 10 GetBufferPointer; 494b78 28 del-dtor; 494bdb 24 CBuffer ctor; 494cd2 144 **D3DXDebugMute** (`DebugSetMute` of d3d8 / d3d8d, asked once: d3d8.dll has it, wine's too); 49505e 32 put uv; 4a5107 60 x87 asm into slots 0..7.

**M2 mesh** (28, 4501 B; **ported: `src/d3dx_mesh.c`**): 48392c 16 UnlockVertexBuffer; 48393c 35 LockIndexBuffer; 48395f 16 UnlockIndexBuffer; 48396f 10 GetNumFaces; 483979 10 GetFVF; 483983 10 GetOptions (skin: GetNumBones); 48398d 64 GetAttributeTable; 4839cd 122 CMesh16 dtor; 483a47 28 AddRef; 483a63 42 GetDevice; 483a8d 35 LockVertexBuffer; 483ab0 48 LockAttributeBuffer; 483ae0 5 UnlockAttributeBuffer; 483b53 10 GetNumVertices; 483b97 38 GetVertexBuffer; 483bbd 38 GetIndexBuffer; 483c50 31 lock IB, inner; 483c6f 31 lock VB, inner; 48412b 138 grow a DWORD array; 487547 294 DrawSubset; 487aa7 1204 resize: new VB / IB, vertex-cache query; 488491 518 copy contents of a mesh; 489e66 56 Release; 48a95e 352 CMesh16 ctor; 48aabe 457 CloneMeshFVF; 48ac87 445 clone faces, attributes, table; 48bb54 213 clone vertices (converts FVF); 48c4dd 235 **D3DXCreateMeshFVF**.

**M3 adjacency** (6, 3062 B; **ported: `src/d3dx_adjacency.c`**): 486c2d 78 edge hash: remove; 486c7b 222 edge hash: best match; 486d59 326 dot of two face normals (st0); 48766d 1082 ConvertPointRepsToAdjacency; 48b287 1150 GenerateAdjacency; 48b705 204 point-rep hash insert.

**M4 optimize** (11, 4873 B; **ported: `src/d3dx_optimize.c`**, with the two methods `0x48dca8` `0x48de4a`, which the game never reaches): 483740 13 qsort callback (attribute ids); 4845ac 230 compact faces, vertices; 484692 130 vertex remap by first use; 484714 304 list the attribute ids in use; 484bbe 100 remap a face's indices; 484cbf 220 swap two faces; 489072 1017 attribute sort + table; 48946b 624 split vertices shared by attributes; 489820 234 permute faces in place; 48d405 1672 Optimize core; 48fc31 329 clone, then optimize.

**M5 vcache** (18, 2690 B; **ported: `src/d3dx_vcache.c`**): 48423c 22 find edge (DWORD); 484348 24 find edge (WORD); 484d9b 35 valence lists init; 484dbe 23 valence lists free; 484df4 41 next face, lowest valence; 484eaf 72 FIFO init; 484ef7 40 FIFO has; 484f1f 38 FIFO push; 484f45 32 previous edge; 484fb0 83 neighbour over the edge; 4850d3 132 list unlink; 485157 76 list link; 4851a3 49 lower a valence; 489939 37 touch a vertex; 489b87 252 build the valence lists; 489c83 123 take a face; 48c0f2 845 vertex-cache order; 48ca91 766 driver: strip (`0x48bffc`) or cache order.

**M6 skin** (22, 4362 B; **ported: `src/d3dx_skin.c`**, with the 16-bit class's other slots but the three other forms of skinning: AddRef, QueryInterface, the mesh's answers, the bone influences read and set, GetMaxFaceInfluences `0x486385`): 483483 16 bone set ctor (32 B); 483493 36 bone set: count bits; 4834b7 13 bone ctor (12 B); 4834c4 31 bone dtor; 483c05 75 bone[] vector del-dtor; 483e6f 400 CSkinMesh init(n bones), caps; 4858a0 29 GetOriginalMesh; 48594e 153 GetMaxVertexInfluences; 485edb 583 per-vertex tables, 4 largest weights; 48616d 115 CSkinMesh16 dtor; 4861ed 20 GetDevice; 48627c 16 GetNumFaces; 4864d6 52 attach mesh; 48650a 23 attach mesh and bones; 489e12 28 del-dtor; 489ee2 24 Release; 489efa 44 CSkinMesh16 ctor; 48c43f 158 **D3DXCreateSkinMeshFromMesh**?; 48f7a1 82 bone set: union; 48f7f3 399 limit and normalise the weights; 4909d3 130 attribute count (and the bits that hold it); 490a55 1935 ConvertToIndexedBlendedMesh.

**M7 xread** (15, 5888 B; **ported: `src/d3dx_xread.c`**): 49179c 4634 read one Mesh object (13 stack arguments); 4949df 27 aligned buffer dtor; 4949fa 28 its del-dtor; 494a16 49 aligned buffer init (data moved to the next multiple of 16, the byte before it says how far); 494a47 36 bone-name table init; 494a6b 269 name table add; 494bf3 22 name table ctor; 494c09 28 name table del-dtor; 494c25 5 name table dtor; 494c2a 81 create the name table; 494c7b 87 create the aligned buffer; 49507e 18 face ctor; 495090 278 new vertex[n]; 4951a6 126 new face[n]; 4957c8 200 new corner[n].

**M8 xbuild** (6, 3204 B; **ported: `src/d3dx_xbuild.c`**): 494d62 42 corner of a face by point; 494d8c 261 4 floats -> D3DCOLOR; 495224 132 same attributes?; 4952a8 292 vertex array push (doubles); 4954f8 367 set normal / uv, split the vertex; 495890 2110 faces + corners -> ID3DXMesh.

**M9 xtop** (6, 3759 B; **ported: `src/d3dx_xtop.c`**): 49125c 1344 concatenate two meshes; 4929b6 280 **D3DXLoadSkinMeshFromXof**; 492ace 970 walk frames, collect meshes; 492e98 704 **D3DXLoadMeshFromX**; 494e91 249 pack materials into one buffer; 494f8a 212 join two material buffers. In the port: `dx_meshes_join`, `dx_skin_mesh_from_xof`, `dx_x_walk`, `dx_mesh_from_x`, `dx_materials_pack`, `dx_materials_join`. What M7 is given: `0x49179c` pops 0x34, 13 stack arguments (IDA puts two register arguments of its own before them).

**M10 asm front** (7, 5763 B; **ported: `src/d3dx_asmin.c`**, with `def` `0x497bc9`, the error list `0x496e91` and its buffer `0x4a5302`, 711 B the game never reaches): 493190 100 **D3DXAssembleShader**; 496d59 169 CAssembler ctor; 496e02 143 CAssembler dtor; 496fc7 1815 classify an opcode / register word; 497ebf 1304 lexer; 498d0e 1013 byacc parser; 4991c7 1219 Assemble.

**M11 asm emit** (14, 4483 B; **ported: `src/d3dx_asmout.c`**): 4976de 169 write mask; 497787 161 swizzle; 497828 929 register + modifiers; 497c72 214 debug token TEXT; 497d48 375 debug tokens FILE / LINE; 4983d7 2188 grammar action (by rule); 4a5143 16 stack ctor; 4a5153 14 stack dtor; 4a5161 110 stack push; 4a51cf 52 stack pop; 4a5203 8 stack: take the error; 4a520b 19 string list ctor; 4a521e 49 string list dtor; 4a524f 179 string list push.

**M12 texture** (15, 5633 B; **ported: `src/d3dx_texture.c`**; volumes stay behind gates): 493302 36 format -> descriptor; 493326 117 format distance; 49339b 226 nearest supported format; 49347d 49 16-bit PNG codes -> D3DFMT; 4934ae 223 **D3DXLoadSurfaceFromMemory**; 493660 810 check requirements (edx = usage); 49398a 40 **D3DXCheckTextureRequirements**; 4939b2 102 **D3DXCreateTexture**; 493a18 422 **D3DXLoadSurfaceFromSurface**; 493c44 740 **D3DXFilterTexture** (mip levels); 493f28 1651 texture from memory, all three kinds; 49459b 64 **D3DXCreateTextureFromFileInMemoryEx**; 49ec0e 105 Unlock; 49ec93 5 dtor; 49ec98 1043 Lock.

**M13 image** (10, 6617 B; **ported: `src/d3dx_image.c`**, with the deleting destructor `0x4996fc`; libpng behind the signature check stays behind gates): 49968a 25 CImage ctor; 4996a3 89 CImage dtor; 499718 1814 load DIB; 49a0e0 1191 load TGA; 49a587 646 load PPM; 49a85d 1430 load PNG (only its check runs); 49adf3 833 load DDS; 49b134 48 load BMP; 49b164 469 load: tries each reader; 4aa0b2 72 png_sig_cmp.

**M14 jpeg stub** (24, 3059 B; **ported: `src/d3dx_jpeg.c`**, with the error exit `0x499e2e`; a real JPEG's decoder stays behind gates): 499e4e 17 source: refill; 499e70 624 load JPG; 49a85c 1 empty callback; 4a5e34 192 jpeg_CreateDecompress; 4a5ef4 5 jpeg_destroy_decompress; 4a606c 154 jpeg_consume_input; 4a61ad 99 jpeg_read_header; 4a764d 151 first_marker; 4a76e4 493 read_markers; 4a7a42 38 reset_marker_reader; 4a7a68 125 jinit_marker_reader; 4a7be9 13 reset_error_mgr; 4a7bf6 76 jpeg_std_error; 4b48a6 50 MMX probe (added); 4b4cd5 147 consume_markers; 4b4d68 55 reset_input_controller; 4b4db0 65 jinit_input_controller; 4b4e06 252 alloc_small; 4b5655 225 free_pool; 4b5736 48 self_destruct; 4b5766 180 jinit_memory_mgr; 4b583c 27 jpeg_destroy; 4b8978 11 jpeg_get_small; 4bec0b 11 jpeg_free_small (= zcfree).

**M15 codec** (15, 3827 B; **ported: `src/d3dx_codec.c`**): 49f40b 19 CCodec dtor; 49fbb2 35 x87 to truncation; 49fbd5 588 CCodec ctor; 49fe3d 123 colour-type conversion set-up; 49feb8 204 quantise the colour key; 49ff84 112 colour key -> 0; 49fff4 236 R8G8B8 encode; 4a00e0 291 A8R8G8B8 encode; 4a1d83 140 R8G8B8 decode; 4a1e0f 166 A8R8G8B8 decode; 4a2f04 28 R8G8B8 ctor; 4a3018 28 A8R8G8B8 ctor; 4a3b10 5 dtor thunk; 4a3e9e 28 del-dtor; 4a3fe8 1824 create by format.

**M16 blt** (12, 3609 B; **ported: `src/d3dx_blt.c`**): 49b339 10 CBlt ctor; 49b343 30 CBlt dtor; 49bc82 294 box 2x2, 8888, C; 49bda8 49 its caller (ptr `0x534230`); 49bec1 278 box 2x2, 8888, MMX; 49bfd7 56 choose C / MMX; 49cc57 312 same format, size: copy; 49cd8f 241 same size: convert; 49ce80 514 filter NONE; 49d082 516 filter POINT; 49d286 1027 filter BOX 2D; 49eaf4 282 Blt: tries each.

**M17 blt filters** (8, 5738 B; **ported: `src/d3dx_filter.c`**): 49b361 13 triangle row ctor; 49b36e 9 triangle row dtor; 49b377 701 triangle weights; 49b634 76 row[] vector del-dtor; 49d6a9 1170 BOX 3D; 49dc3b 998 LINEAR 2D; 49e021 1841 LINEAR 3D; 49e752 930 TRIANGLE 2D.

**M18 font** (19, 2942 B, + 8 methods and the cache's lost-device half; **ported: `src/d3dx_font.c`**, 28 fns, with the other slots of its vtable `0x496238` QueryInterface, `0x496166` GetDevice, `0x49618c` GetLogFont, `0x4961b0` Begin, `0x4961f4` DrawTextW, `0x4961bf` End, `0x49621a` -> `0x4a5607` OnLostDevice, `0x496229` OnResetDevice; `0x49499e` AddRef is M19's): 493158 28 CFont del-dtor; 4931f4 111 **D3DXCreateFontIndirect**; 4932cf 51 **D3DXCreateFont**; 4960ce 58 CFont dtor; 496108 94 CFont init; 4961ce 38 DrawTextA; 49627c 24 Release; 496294 27 CFont ctor; 4a53ea 75 cache ctor; 4a5435 249 cache dtor; 4a552e 28 cache del-dtor; 4a554a 141 Begin; 4a55d7 48 End; 4a5607 122 lost device; 4a5682 186 create its textures (1 dynamic or 8 managed); 4a573c 35 put the DC's font back; 4a575f 12 cache release; 4a576b 321 cache init (DIB, DC, sprite); 4a58ac 1299 DrawText; 4a5dbf 117 get or make a cache. One cache a device, list at `0x9e9fe60`.

**M19 sprite** (10, 2692 B; **ported: `src/d3dx_sprite.c`**, with the other slots of its vtable `0x4963f9` `0x49499e` `0x496364` `0x4963b5` `0x4963f4`): 493174 28 CSprite del-dtor; 493263 108 **D3DXCreateSprite**; 4962af 64 CSprite dtor; 4962ef 117 CSprite init; 49638a 43 End; 49643d 24 Release; 496455 1084 Begin; 496891 215 Draw; 496968 979 DrawTransform; 496d3b 30 CSprite ctor.

### Not reached

| area | functions | bytes | callable from reached code on other data |
|---|---|---|---|
| math `0x47f000` .. `0x4833de` | 129 | 13,515 | `0x4800ed`, `0x4814c7` (first-call stubs); the rest is ported or unused |
| mesh, skin, PMesh .. `0x490fff` | 112 | 35,515 | 32-bit meshes (option 1, or 65,535 points): ctor `0x489f26`, resize `0x486e9f`, clone `0x48ae44`, skin `0x486156` `0x489eb6`; strip order `0x48bffc`; grow WORDs / faces `0x4841b5` `0x484252`; Optimize: `0x4833df`, VB in place `0x4896db`, `0x484844`, `0x4848e2`; the sort for an epsilon that is not 0 `0x48a770` |
| X reader, API .. `0x495fff` | 8 | 1,148 | normals to make up `0x495667`, face colours `0x4953cc`, texcoord offset `0x48384d`; volumes `0x49358d` `0x493bbe` |
| assembler .. `0x499689`, `0x4a5302` | 3 | 711 | errors `0x496e91`, their buffer `0x4a5302`, `def` `0x497bc9` (ported with M10) |
| font, sprite / image files / volume lock | 13 / 4 / 4 | 537 / 119 / 892 | COM slots; `0x4996fc`; volumes |
| blt .. `0x49ec0d` | 16 | 5,170 | box filters of the other formats `0x49c03e` .. `0x49cb18`; DXT copy `0x49baf4`; linear weights `0x49db3b`; triangle 3D `0x49b680` |
| codecs .. `0x4a475f`, DXT blocks `0x4aa1dd` .. `0x4abd9f` | 122 | 24,416 | 35 other formats' ctors out of `0x4a3fe8`; type conversion `0x49f421` |
| CPU-specific math: `0x4a4790`.., SSE `0x4abda0`.., 3DNow! `0x4ae070`.., `0x4b7870`.. | 138 | 36,412 | SSE, 3DNow!: only on another CPU. SSE2 (the table's 34, installer `0x4a48a0`, sines `0x4b7a60` `0x4b7b50`): ported, `src/d3dx_sse2.c` |
| libpng / zlib | 78 / 21 | 14,597 / 7,674 | a PNG |
| libjpeg | 154 | 43,218 | a JPEG |

## 4. Classes and structs

**`src/d3dx.h` has them all as C structs, sizes and offsets asserted, with the vtable and table addresses and the COM slots: use it, do not define again.** Where it and this table differ, it is right
(each field read in the code; `unknown_xx` = nobody saw a use).

Vtables are `.rdata`: in the standalone their slots still hold retail VAs; the port must fill in its own.

| class | size | vtable | ctor / dtor | fields |
|---|---|---|---|---|
| CBuffer (ID3DXBuffer) | 0x10 | `0x4d773c` (7; 5 del-dtor, 6 init) | `0x494bdb` `0x494963` | +4 refs, +8 size, +0xc data |
| .. aligned to 16 | 0x10 | `0x4d7758` | `0x494c7b` `0x4949df` | the byte before the data = the shift |
| .. name table | 0x18 | `0x4d7778` | `0x494bf3` `0x494c25` | pointers grow up from +0x10, text down from +0x14; full: x1.2 |
| CMesh (ID3DXMesh, 26 slots + 1 internal) | 0x70 | 16-bit `0x4d6320`, 32-bit `0x4d62b0` | `0x48a95e` `0x4839cd` | +4 FVF, +8 options, +0xc flags, +0x10 / 14 IB / VB pool, +0x18 / 1c IB / VB usage, +0x20 IDirect3D8, +0x24 device, +0x28 VB, +0x2c stride, +0x30 / 34 vertices / room, +0x38 vertex remap, +0x3c IB, +0x40 locked indices, +0x44 adjacency (3 WORDs), +0x48 attributes, +0x4c face remap, +0x50 / 54 attribute table (20 B rows) / count, +0x58 / 5c faces / room, +0x60 refs, +0x64 outer object, +0x68 / 6c cache size / restart length |
| .. flags +0xc | | | | 1 +0x44 valid, 2 +0x38, 4 +0x48, 8 +0x4c, 0x10 table, 0x20 VB shared, 0x80 ATI R100 |
| CSkinMesh (ID3DXSkinMesh, 28 slots) | 0x54 | 16-bit `0x4d6408`, 32-bit `0x4d6398` | `0x489efa` `0x48616d` | +4 bones, +8 count, +0xc most influences a vertex, +0x10 influences of each, +0x14 / 18 bone / weight tables (vertex x most), +0x1c the mesh (owned ref), +0x20 how many attributes, +0x28 the most different bones a face, +0x2c valid bits (1 +0xc, 2 +0x28, 4 the tables), +0x30 refs, +0x34 blend matrices of the device, +0x38 caps asked with software processing off (mixed device), +0x3c indexed blending or vs >= 1.1, +0x40 / 44 matrices / room, +0x48 / 4c / 50 vertices / room / bytes a vertex behind position and normal (GenerateSkinnedMesh) |
| bone | 0xc | | `0x4834b7` `0x4834c4` | n, vertices, weights; count before the array |
| FVF layout | 0x40 | | `0x48374d` | +0 FVF, +4 stride, +8 normal, +0xc point size, +0x10 / 14 diffuse / specular, +0x18 texcoords[8], +0x38 weights, +0x3c texcoord count |
| FVF converter | 0x124 | | `0x4851d4` | from +0 (sizes +0x40), to +0x60 (sizes +0xa0), what to copy +0xc0 .. +0x120 (the last: a weight that becomes 1 - the others) |
| X vertex / face / corner | 68 / 44 / 32 | | `0x495090` `0x4951a6` `0x4957c8` | vertex: position, +0xc colour, +0x1c uv, +0x24 normal, +0x30 first copy, +0x34 ring of copies, +0x38 set (byte), +0x3a smoothing group, +0x3c normals summed (words), +0x40 FVFData row; face: 3 points, +0xc flags (1 colour, 4 material, 8 needs a normal; the high four bits stay unwritten), +0x10 colour, +0x20 material, +0x24 attribute, +0x28 smoothing group (word); corner: point, face, +8 flags (1 normal, 2 uv), +0xc uv, +0x14 normal |
| valence lists / FIFO | 0x24 / 0x14 | | `0x484d9b` `0x484eaf` | mesh, adjacency, +8 heads[4], +0x10 faces (6 B: taken, valence, previous, next), +0x14 first, +0x16 count, +0x18 room, +0x20 a DWORD a face or 0 / next place +4, pushed in all +8, size +0xc, entries +0x10 |
| CImage | 0x54 | | `0x49968a` `0x4996a3` | +0 format, +4 pixels, +8 palette, +0xc w h d, +0x18 box, +0x30 / 34 pitches, +0x38 / 3c owns pixels / palette, +0x40 load pixels, +0x44 resource type, +0x48 file type, +0x4c next mip, +0x50 next face |
| CLockSurface | 0x10 | | `0x4a5143` (the assembler's stack has the same one) `0x49ec0e` | flags, surface, +8 staging surface, +0xc device |
| blt side | 0x4c | | | pixels, format, 2 pitches, +0x10 whole box, +0x28 box, +0x40 dither, +0x44 colour key, +0x48 palette |
| CBlt | 0xc | | `0x49b339` `0x49b343` | source codec, destination codec, filter |
| CCodec | 0x106c (YUV 0x109c, DXT 0x10c4) | `0x4d7ee8` R8G8B8, `0x4d7f08` A8R8G8B8, 35 more to `0x4d816c`; slots: dtor, decode row, encode row, quantise key | `0x49fbd5` `0x49f40b` | +4 format, +8 kind, +0xc packed, +0x10 key, +0x14 palettised, +0x18 pixels, +0x1c key as floats, +0x2c dither table, +0x30 palette (256 x 4 floats), +0x1030 box, +0x1048 / 104c conversion / its row, +0x1050 / 54 pitches, +0x1058 w h d, +0x1064 row bytes, +0x1068 pixel bytes |
| CFont (ID3DXFont) | 0x50 | `0x4d77dc` (11) | `0x496294` `0x4960ce` | +4 refs, +8 HFONT, +0xc LOGFONTA, +0x48 cache, +0x4c device |
| glyph cache, one a device | 0xb0 | list `0x9e9fe60`, next +0xac | `0x4a53ea` `0x4a5435` | refs, device, +8 current, +0xc sprite, +0x10 textures[8], +0x30 surfaces[8], +0x50 dynamic, +0x54 format, +0x58 64 x 16, +0x60 begun, +0x64 / 68 state blocks, +0x6c DC, +0x70 bitmap header, +0x98 DIB, +0xa0 its bits |
| CSprite (ID3DXSprite) | 0x20 | `0x4d7808` (10) | `0x496d3b` `0x4962af` | +4 refs, +8 device, +0xc begun, +0x10 / 14 state blocks, +0x18 blends by source alpha, +0x1c clips transformed vertices (or a pure device) |
| CAssembler | 0x3e8 | | `0x496d59` `0x496e02` | list of names +0, 7 DWORD stacks from +0x14 (the names' lines, integers, floats, parameter tokens, opcodes, `def` tokens, code), errors +0x84, +0x98 failed, +0x9c / a0 bytes of the `def` tokens / of the code, +0xa4 error count, +0xac pixel shader, +0xb0 debug, +0xb4 version, +0xb8 .. c4 source, +0xc8 token[256], +0x1c8 / 1cc opcode / its modifiers, +0x1d0 line, +0x1d4 file[256], +0x2d4 / 2d8 the last debug line / file, +0x3d8 inside a statement, +0x3dc its line, +0x3e0 / 3e4 errors name another line; `0x9e9fe38` = the current one |

Data: format table `0x4d7078` .. `*0x533510` (43 rows of 36 B: format, kind, bits, bits that are no colour (luminance of a bump map, lockable ..), A R G B bits, may be chosen; `0x4d7050` = the unknown format), kind table `0x4d7688` (5 x 5); dither tables `0x534238` (flat 0.5) and `0x5342b8` (4 x 4);
texcoord sizes `0x4d6298`; DDS formats `0x533d68`; parser tables `0x533588`..; box pointers `0x534230` / `34`; X template ids `0x4d6518`..; vertex-cache answer `0x9e9f248`...
Filters: 1 none, 2 point, 3 linear, 4 triangle, 5 box; 0x10000 .. 0x40000 mirror, 0x80000 dither; default 0x80004 (mips 5).

**A texture:** `0x493f28`: CImage (`0x49b164`), requirements (`0x493660`), CreateTexture (+ a system-memory twin, sent by UpdateTexture), `0x4934ae` per level = lock (`0x49ec98`), two codecs
(`0x4a3fe8`), first blt that accepts (`0x49eaf4`); missing levels: `0x493c44`. Only R8G8B8 and A8R8G8B8 are ever made. LINEAR and BOX 3D only refuse; `0x49e752` really scales, 19 times.

## 5. CPU-specific code; what Hex-Rays gets wrong

`rh_pin.c` answers: Intel, family 6, MMX, no SSE / SSE2 / 3DNow!; Windows XP; no registry value.

| choice | by | our pin |
|---|---|---|
| math table `0x532658` (57 slots; C defaults `0x532740`) | `0x494886`: `0x4a5107` always (8 x87 asm functions `0x4a4cab` .. `0x4a5079`), then 3DNow! `0x4a4a85`, SSE2 `0x4a48a0`, SSE `0x4a4790` | x87 asm, else C; `--pin-cpu sse2`: SSE2 |
| 2x2 box filter | `0x49bfd7` through `0x49465c` | MMX `0x49bec1` (the only MMX reached); width not a multiple of 4: C `0x49bc82` |
| JPEG IDCT, colours | `0x5356e0`; and `0x499e70` asks for ifast without MMX | MMX, islow (never reached) |

- **The SSE2 set** (`src/d3dx_sse2.c`; what a processor without 3DNow! takes, so every PC of the last ten years): slots 0 .. 11, 13, 16 .. 22, 24, 25, 27, 28, 30, 31, 47 .. 54; the other 23 keep x87 / C.
  Seventeen are a 14-byte frame set-up and a `jmp` to the body (IDA makes two functions of one: `tools/ida/missed.tsv`); most of them test the matrix's address and have a second path where it is not at a multiple of 16, the same
  sums with operands the other way round (another NaN, no other difference). `rcpps` / `rsqrtss` with one step of Newton's, so the last bits are the maker's of the processor. `D3DXVec2TransformCoord` `0x4abde0` multiplies by
  `rcp * rcp * w`, not by the reciprocal it has just refined (the game never calls it). `0x4ade80` (quaternion of a matrix) is x87 inside the set. The public functions are `jmp [slot]`: port code that stands for one looks at the slot.
- **Register arguments, real**: `0x493660` (edx = usage), `0x499e4e`, `0x4a7a42`, `0x4a7be9` (eax: cut-off heads). **False** (leftovers of a `this` or of `repe cmps`): `0x49179c`, `0x49eaf4`, `0x49d286`, `0x49d6a9`,
  `0x4a554a`, `0x496455`, `0x496968`, `0x4a5302`.
- **st0 results**: `0x486d59`; `0x494d8c` hands values to `_ftol` in st0. Calls into the math jump stubs (`0x47fdd7`, `0x4800fa`, `0x4814d8`) are shown without arguments.
- **Control word**: `0x49fbb2` sets truncation and keeps the old word in `0x9e9fe40`; the encoders (`0x49fff4`, `0x4a00e0`) put it back at the end; Hex-Rays drops both. Each channel is rounded to float, then `fistp`.
- Unsigned counts go to the FPU as 64-bit integers (`0x490a55`, `0x494a6b`, `0x49b377`). `0x496968` takes a RECT of integers shown as floats. `setjmp` in `0x499e70`, `0x49a85d`.

## 6. The split

`v` = through a vtable. What is not ported yet stays behind a gate, so all can start once M1 and one header with the structs of section 4 exist.

| module | entered at | needs | probe with | system / device to stand in for |
|---|---|---|---|---|
| M1 core | `0x483536` `0x48557d` `0x4834e3` `0x494886` | none | FVFs (exhaustive), points, buffers; + `0x4a4dd4` | registry, version, CPUID, GetProcAddress |
| M2 mesh | CMesh slots, `0x48c4dd` | M1 | made-up CMesh, 1 .. 50 faces | CreateVertexBuffer / IndexBuffer, their Lock, GetInfo(4), GetAdapterIdentifier, draw calls |
| M3 adjacency | slots 19, 21 | M1 M2 | index lists with shared, open and degenerate edges | IB / VB Lock |
| M4 optimize | slots 24, 25, `0x48fc31` | M1 M2 M5 | the same + attributes, every flag | as M2 |
| M5 vcache | `0x48ca91` | M1 | mesh + adjacency arrays: pure | none |
| M6 skin | `0x48c43f`, slots 18, 22, 25 | M1 M2 M4 | weights of 1 .. 6 bones, palettes 4 .. 30 | GetDeviceCaps, GetCreationParameters, render state 153 |
| M7 xread | `0x49179c` | M1 M6 M8 M9 | an IDirectXFileData made of blobs | the file object, setlocale |
| M8 xbuild | `0x495890` | M1 M2 | arrays of vertices, faces, corners | as M2 |
| M9 xtop | `0x492e98` `0x4929b6` | M1 M2 M6 M7 | nested frames, two meshes | LoadLibrary, IDirectXFile, enumerator |
| M10 asm front | `0x493190` | M1 M11 | the 8 shader texts `0x4d1280`.., own texts for each opcode | setlocale, registry, d3d8.dll `ValidateVertexShader` / `ValidatePixelShader` |
| M11 asm emit | `0x4983d7` (rule number) | none | token stacks; whole shaders with M10 | none |
| M12 texture | `0x49459b` `0x4934ae` `0x493a18` | M1 M13 M15 M16 | formats x sizes; small images | CheckDeviceFormat, caps, Create*, LockRect, CopyRects, UpdateTexture |
| M13 image | `0x49b164` | M12 (2 lookups) M14 | files: each BMP depth, RLE, TGA types, bad headers | none |
| M14 jpeg stub | `0x499e70` | M1 | any bytes that are no JPEG | malloc order |
| M15 codec | `0x4a3fe8`, slots | M1 | rows of pixels / floats, key, dither, palette | none |
| M16 blt | `0x49eaf4` | M1 M15v M17 | two memory blocks | none |
| M17 blt filters | called by M16 | M1 M15v | sizes 1 .. 17 squared, wrap / mirror | none |
| M18 font | `0x4932cf`, slots | M12 M19v | strings x DrawText flags | GDI, state blocks, LockRect |
| M19 sprite | `0x493263`, slots | M1 | rects, scales, angles | state blocks, SetRenderState, SetTextureStageState, DrawPrimitiveUP |

**Order.** (1) M1 + the header, alone: FVF layout, CBuffer, CMesh (M2 .. M6), CImage + blt side (M12, M13, M16), CCodec (M15 .. M17), X vertex / face (M7, M8).
(2) Nine in parallel, what they call in others behind gates: M2 M5 M10 M11 M13 M14 M15 M17 M19. (3) M3 M4 M8 M16 M12. (4) M6 M7 M9 M18. All add rows to `rh_hooks.c`,
`rhost.py`: merge one at a time.

**Called from `src/`:** `0x49459b` (assets.c, glyph.c, xfile.c), `0x4932cf` and Release `0x49627c` (font.c), `0x493190` `0x4929b6` `0x492e98` `0x48557d` (xfile.c), `0x483536` (xfile.c, fieldsmall.c), `0x494886`
(d3dxmath.c); by slot: CMesh 3 .. 6, 8, 10, 12 .. 15, 18, CSkinMesh 3, 8, 17, 18, 23 .. 27, CBuffer 3, Release. Not reached though `src/skinforms.c` calls them: GetMaxFaceInfluences `0x486385` (ported with M6),
ConvertToBlendedMesh `0x48fd7a`, GenerateSkinnedMesh `0x48f982`, UpdateSkinnedMesh `0x4859e7` (5,116 bytes: the other forms of skinning).

**Hard parts**
1. `0x49179c` + `0x495890` (6,744 bytes in two functions): every template of an X mesh, vertices split by normal and uv, x87 normals, the order of allocations.
2. `0x490a55` / `0x48d405` / `0x48c0f2`: palettes and face order decide the index buffers that are drawn; ties are broken by list order. The order also depends on the device: `0x487aa7` takes the cache size
   from GetInfo (none: 12 and 7; ATI R100: 0). Headless answers "none" (`rh_dev.c:510`).
3. `0x4983d7` + `0x496fc7` + `0x498d0e`: grammar rules known by number only. Equal tokens for the game's 8 texts are cheap to prove; other branches need own texts.

**Traps.** `0x49179c` and `0x4991c7` set LC_NUMERIC to "C" and back (`_strdup`: heap traffic). Freed blocks stay in the compared heap: a class must also write its vtable pointer and unused fields as retail does (FRONT, the dither table left in a freed codec).
`HeapValidate(GetProcessHeap())` runs in `0x48412b` and `0x4952a8`. `src/xfile.c:826` calls `0x48557d` a bounding box: it is centre + radius.

**What M1 learnt, for the next modules** (tools: `tools/port/README.md`)
- **NaNs**: `fadd / fsub / fmul dword` with two NaNs of which one signals gives the one in the register; gcc loads whichever it likes. `x87_adds / x87_subs / x87_muls` (`src/x87.h`; the memory
  operand by pointer) keep retail's order, `x87_moved` a float copied by `fld` / `fstp`. M15, M17, M16, M8: look at which operand retail loads, probe with signalling NaNs from the start.
- **CPUID**: `g_sys.cpuid`; a probe brings its own processor with `probelib.cpu(rows)`. All the others ask `0x49465c` (M16) through a gate: it has gates of its own.
- **Functions IDA missed** go into `tools/ida/missed.tsv` (then `show.py --raw`, `spdelta.py`, `pb rows` know them). M14 needs four: `0x499e2e`, `0x499e4a`, `0x4a7a3e`, `0x4a7be5`.
- **`and esp, -16` frames**: `"aligned": 16` in the registry. A function under 5 bytes (`0x483c8e`) has no room for the standalone's jump: `"hybrid": false`, and its callers do not call it.
- `dx_construct` (`0x483be3`) skips the empty constructor, so M8, M15 .. M17 gate it like any function; its 256 calls in the codec's constructor cost nothing.
- M2: `0x4851d4` + `0x48533c` have no gates but `0x4851d4`'s own callees are C: both may be called as C (`own`). The converter leaves the entries of texture coordinates past the common count unwritten.
- M2, M4, M12: `0x494cd2` is reached with 1 before and 0 after a call that may fail; its EAX is what `DebugSetMute` leaves there: nobody reads it.
- M5: the lists' heads are WORDs, `0xffff` ends them; `dx_valence.order` exists only when the last argument of `0x489b87` asks for it. `dx_fifo.pushed` counts all pushes, not the fill.
- M3: `0x48b287` goes the exact way for `epsilon == 0.0` only (-0 too); every other value, NaN and infinities included, sorts by x (`0x48a770`) and sweeps. `0x48766d` looks only at the faces of the attribute
  table's ranges (no table: all), returns what the vertex buffer's lock answered, and notices more edges than 3 x faces (overlapping ranges: E_FAIL) after writing them. Both divide by vertices / 3:
  a mesh of 1 or 2 vertices whose edges or positions reach a hash faults. Neighbours are DWORDs, all ones for none, also in a 16-bit mesh. `0x486c7b` rounds the best cosine so far to a float and holds
  the next one unrounded against it, so of two equal faces the later one wins whenever the rounding went down. `0x48b705` hashes the sum of the three dwords, so +0 and -0 weld only if the chain is the same.
- M10, M11: `0x4991c7` makes its two buffers with `0x494bdb` + slot 6 itself, not with `0x4834e3`; the parser finds its object in `0x9e9fe38`, set by the constructor.
- M13: `0x49b164` frees by the owner flags +0x38 / +0x3c between readers but leaves +0 and the sizes from the reader that failed: a reader's early writes show in the next one's image. For M12: DDS points into the file and owns nothing, TGA uncompressed top-down and DIB top-down (8 bits and more) too, PPM loads pixels whether +0x40 asks or not; `0x493f28` has the CImage on its stack, so the loader is never shadowed. `d3dx_jpeg.h` has `dx_setjmp` for libpng's and libjpeg's way out.
- M15: slots 1 and 2 take (y, z, float[4] row): `pixels + z * slice + y * pitch`; the dither row is `table + 32 (y & 3) + 4 (z & 3)`, then x & 3. The constructor writes the palette only for formats 40, 41. `0x49fbb2` keeps a whole dword in `0x9e9fe40`: the control word, above it the upper half of ECX (the dither table's address). The encoders clamp nothing: A8R8G8B8 or-s the shifted integers, a channel outside 0 .. 1 spills into those above. A row's end: R8G8B8 decode takes `+0x1064` bytes, A8R8G8B8 `width * 4`.
- M17, M16: the linear weights `0x49db3b` take the target size in EBX, the source size in EDI, wrap on the stack (`gcr1`, `src/gate.h`); they leave the FPU's control word in `0x9e9fe3c`, its
  high half whatever lay on the stack. The filters answer E_FAIL for "not my case", TRIANGLE also when its weights find no memory; BOX 3D cuts an odd source even in the codec itself.
- M19: with +0x1c 0 the sprite draws untransformed vertices (FVF 0x142) under matrices of its own, else 0x144.
- M12: `0x4934ae` never writes the dither field of the source side it builds on its stack, so the source's codec takes whatever the stack held and keeps the
  matching dither table (`0x534238` or `0x5342b8`) in a freed block. That is the difference once seen between the real device and the headless one: what
  their calls leave on the stack differs. The port's source side lies in retail's frame (`g_gate.buf`), so it gets the same dword.
- M12, M18: the game reaches volumes and cubes nowhere; `0x49358d` and `0x493bbe` stay gates. `0x493660` takes the usage in EDX (`gce`, `src/gate.h`).
  A card of largest width 0 gets no mip level at all (the count of the width's bits is a `while` loop).

### The grammar's rules

What `0x4983d7` is called with (byacc's rule + 1; tables `0x533520`..). 0, 1 (the whole text), 6 .. 9, 11, 12 (lists), 45, 46 (a float as it is) do nothing but the check for a stack that ran dry.

| rule | reads | the action |
|---|---|---|
| 4, 5 | `vs.a.b`, `ps.a.b` | the version token's number |
| 10 | `def c#, x, y, z, w` | to `0x497bc9` |
| 13 .. 17 | an instruction of 0 .. 4 parameters | opcode, then parameters, the modifiers or-ed into the first; vs: `sub` becomes `add` of the negated |
| 18, 19 | a destination, with `.mask` | the write mask |
| 20 .. 22 | a source: plain, `-`, `INT -` | the source modifier (the INT is not looked at) |
| 23, 24 | a source's register, with `.swizzle` | the swizzle |
| 25, 26 | a name, `name[..]` | the register's token (`0x497828`) |
| 27 .. 30 | inside brackets: `a0.x`, a number, either `+ ..` | the constant offset and the relative bit |
| 31 | the word `def` | the statement's line |
| 32 .. 41 | an opcode word (odd: with `+`) | opcode and modifiers on their stack, FILE / LINE tokens |
| 42 .. 44, 47 | a `def`'s number with a sign | to float |
| 48 .. 50 | an identifier, an integer, a float | copied / `atoi` / `sscanf`, on their stacks |

## 7. Open

- 8.1, 8.1a or 8.1b: no SDK at hand to compare; the exe has no Rich header.
- The twelve libpng / zlib functions below 90 %: only `png_handle_tRNS` was read whole against the source; for the others constants and structure offsets were compared. Probes with real PNGs settle it.
- libjpeg's two C IDCTs: whether they give stock's results (matters only for a JPEG).
- A real GPU's answer to GetInfo(4) (face order, `--target win` against headless): not measured.
- `d3dxof.dll` is the system's: an input the standalone still has (wine against Windows).
