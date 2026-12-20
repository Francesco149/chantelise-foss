# The library stage: CRT, D3DX8, libpng, zlib (2026-12-20)

The game's own code is ported (batches 1 .. 99; left: the clock `0x465f30`, rhost's, and compiler leftovers). What the standalone still lacks is
the statically linked part, `0x47f000` .. `0x4d0bb7`. Map: which library functions `src/` calls, what hangs below each, what the corpus reaches:

| part | reached by the corpus | way |
|---|---|---|
| CRT (MSVC6 libcmt, FLIRT-named) | ~31 KB | port like game code, state at retail's VAs, system calls through one gate per site (DE's way: `../DioramaEngine/docs/findings/msvc-crt.md`; its CRT is MSVC 2008: the model, not the source) |
| D3DX8 (math, textures, fonts, skinning, the X file parser) | ~84 KB with png / zlib / jpeg | port; the math table is done (batch 89) |
| libpng, zlib 1.1.3 | (in the above) | upstream source of the same version only where every call shadows equal; else port |

Order: each step leaves fewer gates from `src/` into the libraries.
1. CRT, pure: strings, numbers in and out, memory, time arithmetic. No system call: `--probe` with made-up arguments, exhaustively where the domain allows.
2. CRT, heap: malloc / free / new / delete over the small-block heap. rhost fixes the heap's place, not its policy: the port must hand out the same addresses.
3. CRT, stdio: fopen .. fclose, fread, fseek, fgets, sprintf / sscanf over it.
4. CRT, start: `start` `0x4c2ec9` .. `WinMain`, the initializer tables, exit.
5. D3DX: textures (read, convert, filter, mips), then png / zlib below them, fonts, the X file reader, the mesh and skin functions.
6. `corpus --check --standalone`, `prove_no_retail_code`.

Gate per batch as before: probes or shadow with planted bugs (each switched on alone), replaced corpus 34/34, drawing streams equal.
