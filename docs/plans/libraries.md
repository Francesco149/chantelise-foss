# The library stage: CRT, D3DX8, libpng, zlib (2026-12-20)

The game's own code is ported (batches 1 .. 99; left: 14 map scripts found missing on 2026-12-22, `docs/FRONT.md`; the clock `0x465f30`, rhost's, and compiler leftovers). What the standalone still lacks is
the statically linked part, `0x47f000` .. `0x4d0bb7`; `--standalone-lib` runs the game's part alone. Map: which library functions `src/` calls, what hangs below each, what the corpus reaches:

| part | reached by the corpus | way |
|---|---|---|
| CRT (MSVC6 libcmt, FLIRT-named) | ~31 KB | port like game code, state at retail's VAs, system calls through one gate per site (DE's way: `../DioramaEngine/docs/findings/msvc-crt.md`; its CRT is MSVC 2008: the model, not the source) |
| D3DX8 (math, textures, fonts, skinning, the X file parser) | ~84 KB with png / zlib / jpeg | port; the math table is done (batch 89) |
| libpng, zlib 1.1.3 | (in the above) | upstream source of the same version only where every call shadows equal; else port |

Order: each step leaves fewer gates from `src/` into the libraries.
1. (batches 101, 102) CRT, pure: strings, numbers in and out, memory, time arithmetic. No system call: `--probe` with made-up arguments, exhaustively where the domain allows.
2. (batch 100) CRT, heap: malloc / free / new / delete over the small-block heap. rhost fixes the heap's place, not its policy: the port must hand out the same addresses.
3. (batches 103, 104) CRT, stdio: fopen .. fclose, fread, fseek, fgets, sprintf / sscanf over it.
4. CRT, start: what is set up before `WinMain` (batch 105). Left: `start` `0x4c2ec9`, `_cinit`, `_doexit` / `__amsg_exit`, `setlocale`, `__crtGetStringTypeA` `0x4ce08d`,
   `__crtLCMapStringA` `0x4ce32d`, `tolower`, `_chsize`, `wctomb` / `mbtowc`; and what is no C function: `_ftol`, `_alloca_probe`, `_setjmp3` / `longjmp`, `__EH_prolog`,
   `__NLG_Notify`, the vector constructor iterators (their callers are C: the port needs them only where retail code still calls them).
5. D3DX by the modules of `docs/findings/d3dx-map.md` section 6 (M1 .. M19, 80,605 bytes reached): M1 + the shared struct header alone; then M2 M5 M10 M11 M13 M14 M15 M17 M19 side by
   side, M3 M4 M8 M12 M16, M6 M7 M9 M18. One agent, one worktree, one module; registry rows and probes as files of their own (`tools/port/`).
   Decided 2026-12-22: the game's images are BMP and TGA only, so inflate, the PNG and the JPEG decoder never run. What does run (libjpeg's reject path, `png_sig_cmp`) is ported in
   M14; the bodies are the stock zlib 1.1.3 / libpng 1.0.5 (`$CHF_EPHE/vendor-build/match-report.txt`, switches in `pngcfg-final.txt`): not ported, a trap that names itself (PORT-DEBT)
   until a file needs them. The `.x` parser is the system's `d3dxof.dll`: an outside input like `d3d8.dll`.
6. `corpus --check --standalone`, `prove_no_retail_code`.

Tool: `tools/port/pb` (`tools/port/README.md`), one module = new files only, in a worktree of its own. Gate per batch as before: probes or shadow with planted bugs (each switched on alone), replaced corpus 34/34, drawing streams equal.

## Probing library code (learnt in batches 100 .. 105)
- **A shadowed function's gates lead to retail**: a probe of `sprintf` alone compares retail's `_output` with itself. Probe each function directly (cores over a made-up
  `FILE`); planted bugs show it (19 of 67 caught, then 66).
- A function that has gates of its own is reached through a gate, never by a C call (`gate: site outside its function`).
- The system: compile it. A few C functions built to a flat blob, put over retail's import slots by the probe line, every argument into a hash (files, handles, clocks, code pages).
  Do not trim the blob: the zeros at its end can be a `ret 4`'s.
- A probe must not make the heap commit new pages (skipped, and the run's end state is off): stand in for `_malloc`.
- Planted bugs are made and judged by `tools/port/mutate.py` (`tools/port/MUTATE.md`): every small change of the file, not the ones the author thought of. Batch 105: 125 of 1699 survived its probes, 93 of them for want of a probe.
- Hand-planted bugs (`pb probe --bugs planted`) caught by a few probes only need every probe of their function, not a sample (`"all"`; under 300 probes nothing is sampled); one that changes nothing is replaced by one that does.
- Cost: a few ms a probe under wine (only the pages the kernel saw written are compared; before, ~0.1 s for two passes over 207 MB).
