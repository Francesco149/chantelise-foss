# Engine overlap: Chantelise ↔ Recettear (EGS engine family)

Measured 2026-12-05 on the Steam builds: `chantelise.unpacked.exe` (sha256 `4f531e11…`, link stamp
2011-08-07) vs `recettear.unpacked.exe` (`ab7d1d95…`, 2010-10-07). Both exported by the same IDA
9.4 exporter (`tools/ida/ida.py export steam recet`), matched by `tools/xgame/crosswalk.py` (exact
tiers) + `tools/xgame/fuzzy.py` (codegen-robust tiers). Re-run both after any re-export; the
numbers below are what they printed; `site/data/overlap.json` (`tools/showcase/build.py --refresh-overlap`) holds the same aggregates per 64 KB. Every pair is a **lead** for porting: Chantelise's own retail
code under rhost is the only proof.

## Summary

| layer | Chantelise VA range | overlap with Recettear |
|---|---|---|
| game code (EGS engine + game logic) | `0x401000..0x47efff`; counted here: `..0x478c4f` (760 fns ≥ 8 B, 472 KB), the ~40 fns above it were taken for library code until 2026-12-22 | 131 twins: 3.0 % of bytes byte-identical, 24.4 % incl. fuzzy/graph twins (F=66, G=20) |
| static libraries | `0x47f000..0x4d0bb7` | ~100 %: D3DX8, libpng, zlib 1.1.3, MSVC6 CRT, same order as Recettear's `0x49097c..` |
| PE layout | | same sections; `.data1` (0x8e0 bytes) **byte-identical**; `.data` BSS 0x99c3614 vs 0x9126838 |
| imports | | 148 vs 164; Chantelise's set ⊂ Recettear's + `GDI32!GetTextExtentPoint32A` |
| toolchain | | MSVC6 (linker 6.0) both; CRT entry identical (OEP `0x4c2ec9` ≙ Recettear `0x5046c7`) |
| data files | | same archive (`lnkdatas.bin` + `bin/data*.bin` 10 MiB LZSS + `bmpdata.bin` overlay): openrecet's `tools/extract/data-bin.py` reads all 952 entries unchanged |
| config | | `chante.ini` ≈ `recet.ini` `[setup]` keys minus `usetree uselighttex nolight nolight_s toorioff s_easydisp` (Recettear-only), `[option]` pad map differs (no `skill*`, no `[config] se/mu`) |
| saves | | `save.dat` in the game dir (both) |

Whole-exe totals (crosswalk.py): 2,180 Chantelise fns ≥ 8 B (814 KB); 1,246 matched (57.2 % of
fns, 39.2 % of bytes); tiers B=1136 (identical masked bytes) M=4 S=12 P=94; 1,246 / 3,024 Recettear
fns have a twin.

## What the numbers mean

- **Shared source tree, different builds.** Even the weakest fuzzy pairs read as the same function:
  e.g. Chantelise `0x406ca0` ≙ Recettear `0x405d70` (881 vs 911 B): the same D3D render-state
  sequence (`SetRenderState` 28/27/19/20, vtable +200/+244/+304) and the **same struct offsets**
  (`+6780 +6784 +6788 +6792 +6796` of the scene object), calling the D3DX projection twin
  (Chantelise `0x478c80` ≙ Recettear `0x490c78`, the "project" fn of
  `../recettear-mod-loader/docs/ENGINE-MAP.md`). Shared debug strings too (`KANI:%4d`,
  `OPENCOUNT:%4d`, `COUNT:%4d`), shared `vs.1.1` shader text, the EGS/Carpe Fulgur URL dialog.
- **Why bytes rarely match in game code:** Recettear's game code keeps frame pointers (1,341
  `push ebp; mov ebp,esp` prologues) where Chantelise's mostly omits them (608), so instruction
  sequences shift even when the C is the same; plus 2 years of edits. The static libraries were linked
  as prebuilt objects, so they match byte for byte.
- **Shared engine core (twins found):** window/boot and the desktop/Progman enum (`0x401000`), the
  config dialog (`0x405650`), the D3D8 device + render-state passes, X-file mesh/anim loader (strings
  `Frame `/`Mesh `/`Plane`, `add_add`/`add_shade`/`anim:`: `0x45e6d0`, `0x45c6e0`), event window /
  `bmp/ivent/ive_window.tga` (`0x45aa90`), fade, font draw, title, game-over, ending/staff roll
  (`bmp/end/end_screen%02d.tga`), result screen, pause menu, input. In openrecet's port these twins
  sit in `main.c sim.c scene1_render.c scene_pause.c scene_day_end.c scene_worldmap.c fade.c
  font_draw.c input.c movie.c render_quad.c scene_title.c scene_gameover.c …`: 99 of 131 game twins
  are already ported or verified there (82 ported, 17 verified) → a direct head start.
- **Chantelise-only (no twin; the action-RPG half):** the big game-logic fns: `0x471280` (23 KB,
  `CG:%d GOOOO:%d`), `0x43b020` (14 KB), `0x4079f0` (11.6 KB, HUD/number formatting), `0x443b50`
  (`EFFECT :%4d`), `0x4619a0` (map loader: `backcolor: chrlight: deathheight:`), `0x438480`
  (`ANG:%f TREENO:%3d`), `0x447eb0` (town NPC talk), `0x4217e0`/`0x4567e0` (enemy `ALGO`/`STAT`),
  `0x4426c0` (`ESHOT`), `0x46ce40` (ground collision `GROUND A/B`), `0x46ba50`/`0x469da0`
  (equipment / stats menus), `0x477b60` (best-time / treasure records).

## Consequences for the port

1. **Start where the twins are**: boot, device, render passes, mesh/anim loading, fonts, fades, menus,
   title, game over. Read openrecet's port of the twin (`recet:0x…` → its `src/*.c`) as the first
   draft; verify against Chantelise's code (offsets, constants, call order can differ).
2. **D3DX8 is statically linked** in both: the port must reproduce or bind the exact static-lib code
   (openrecet measured its D3DX8 twin differing Intel vs AMD on the *system* DLL; the static copy is
   deterministic CPU code: port it like game code, or link the same object semantics).
3. **libpng/zlib/CRT**: port by replacement (OSS/DE did the CRT: 136 rows) or use bit-identical
   upstream sources (libpng/zlib 1.1.3-era) where the standalone proof allows; decide per the
   standalone gate.
4. **Formats**: archive reader shared (`docs/formats/README.md`); `bmp/`, `xfile/`, `iv/*.ivt`,
   `idx/*.idx`, `fontdata.bin`/`fontidx.bin` are the same families as Recettear's (`../openrecet/docs/formats/`).
5. **Shared quirks**: record each engine quirk with `[shared]` + openrecet's record when Recettear
   behaves the same; this file stays the index of the overlap.

## Reproduce

```
python3 tools/setup/unsteamstub21.py $CHF_EPHE/game/chantelise.exe $CHF_EPHE/game/chantelise.unpacked.exe
tools/job run -- python3 tools/ida/ida.py export steam recet     # ~2 min each on cutestation
python3 tools/xgame/crosswalk.py && python3 tools/xgame/fuzzy.py # TSVs in $CHF_EPHE/xgame/ (never commit)
```

Open: class recovery (`rtti_vtables=0` both: `/GR-`, C-with-methods, OSS's `oss_ida_classes.py`
path); per-subsystem overlap once the KB names the Chantelise fns; data-layout overlap (scene object
offsets look shared: map the globals).
