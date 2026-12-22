# The library stage: CRT, D3DX8, libpng, zlib (2026-12-20)

The game's own code is ported (batches 1 .. 99 and `rooms`; left: the clock `0x465f30`, rhost's, and compiler leftovers). What the standalone still lacks is
the statically linked part, `0x47f000` .. `0x4d0bb7`; `--standalone-lib` runs without the game's code and without every library function that is ported or that no run is known to reach (`tools/rhost/still_retail.tsv`: 261 functions, 77,528 bytes left on 2026-12-22, all but 765 of them the modules M2 .. M19). Map: which library functions `src/` calls, what hangs below each, what the corpus reaches:

| part | reached by the corpus | way |
|---|---|---|
| CRT (MSVC6 libcmt, FLIRT-named) | ~31 KB | port like game code, state at retail's VAs, system calls through one gate per site (DE's way: `../DioramaEngine/docs/findings/msvc-crt.md`; its CRT is MSVC 2008: the model, not the source) |
| D3DX8 (math, textures, fonts, skinning, the X file parser) | ~84 KB with png / zlib / jpeg | port; the math table is done (batch 89) |
| libpng, zlib 1.1.3 | (in the above) | upstream source of the same version only where every call shadows equal; else port |

Order: each step leaves fewer gates from `src/` into the libraries.
1. (batches 101, 102) CRT, pure: strings, numbers in and out, memory, time arithmetic. No system call: `--probe` with made-up arguments, exhaustively where the domain allows.
2. (batch 100) CRT, heap: malloc / free / new / delete over the small-block heap. rhost fixes the heap's place, not its policy: the port must hand out the same addresses.
3. (batches 103, 104) CRT, stdio: fopen .. fclose, fread, fseek, fgets, sprintf / sscanf over it.
4. CRT, start: what is set up before `WinMain` (batch 105); `start`, `exit`, `setlocale`, string types, case, wide characters (batch 106); the open files at the end, `_snprintf` (batch 107). Left: what is no
   C function: `_ftol`, `_alloca_probe`, `_setjmp3` / `longjmp`, `__EH_prolog`, `__NLG_Notify`, the vector constructor iterators (their callers are C: the port needs them only where retail
   code still calls them).
5. D3DX by the modules of `docs/findings/d3dx-map.md` section 6 (M1 .. M19, 80,605 bytes reached): M1 + the shared struct header alone; then M2 M5 M10 M11 M13 M14 M15 M17 M19 side by
   side, M3 M4 M8 M12 M16, M6 M7 M9 M18. One agent, one worktree, one module; registry rows and probes as files of their own (`tools/port/`).
   Decided 2026-12-22: the game's images are BMP and TGA only, so inflate, the PNG and the JPEG decoder never run. What does run (libjpeg's reject path, `png_sig_cmp`) is ported in
   M14; the bodies are the stock zlib 1.1.3 / libpng 1.0.5 (`$CHF_EPHE/vendor-build/match-report.txt`, switches in `pngcfg-final.txt`): not ported, a trap that names itself (PORT-DEBT)
   until a file needs them. The `.x` parser is the system's `d3dxof.dll`: an outside input like `d3d8.dll`.
6. `corpus --check --standalone`, `prove_no_retail_code`.

Tool: `tools/port/pb` (`tools/port/README.md`), one module = new files only, in a worktree of its own. Gate per batch as before: probes or shadow with planted bugs (each switched on alone), replaced corpus 34/34, drawing streams equal.

## What of the C runtime cannot run (2026-12-22)
Read from the exe, not from the corpus. In the standalone each is a trap that names itself; `pb gate` runs without them (none is in `still_retail.tsv`):
- **The locale's set-up**: `___init_time` `0x4cae30`, `___init_numeric` `0x4cb39f`, `___init_monetary` `0x4cb5ab`, `___init_ctype` `0x4cb7e6` and what only they call (`__get_lc_time`, `__free_lc_time`,
  `__get_lc_lconv`, `__free_lc_lconv`, `_fix_grouping`, `___getlocaleinfo`, `___crtGetStringTypeW`, `___crtGetLocaleInfoA/W`). `setlocale` has two callers (`0x49179c`, `0x4991c7`, both D3DX): each asks
  for the numbers' locale, sets "C" only if it is another one, and puts the old one back. At start it is "C" and nobody sets another. The one way in: `_strdup` of the name "C" fails (no memory).
- **C++ exceptions**: the exe has no `_CxxThrowException`, and its one `RaiseException` (`0x4ca0b0`, in `__raise_exc`) is the maths library's own error report, so nothing of the exe throws one. `___CxxFrameHandler`, `___InternalCxxFrameHandler`, `FindHandler`, `CallCatchBlock`,
  `BuildCatchObject`, `___FrameUnwindToState`, .., `terminate` `0x4c7f15`, `_inconsistency` `0x4c7f6b`, `_abort`, `_raise` run only for a C++ exception thrown by a system DLL through a frame of the game's.
- **`_pow`** (`__CIpow` `0x4c4230`): two callers, both in the PNG reader (`0x49a85d`, `0x4a98fc`), which never runs. `_acos` (`__CIacos` `0x4c3010`): `0x4817f4` and `0x481d97`, entries 23 and 55
  of D3DX's maths table. Nothing reads entry 23; entry 55 is read by `0x481d91` alone, for `0x482fa0` alone (the set-up of a quaternion squad): entry 45, whose
  only reader, the stub `0x482044`, nothing calls.
- `__CIfmod` `0x4c210a`: one caller, `0x401a30`, ported with its own exact remainder (`src/skinning.c`).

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
