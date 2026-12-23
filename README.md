# chantelise-foss

An open-source C reimplementation of the engine behind **Chantelise — A Tale of Two Sisters**
(EasyGameStation 2009 / Carpe Fulgur 2011 English release, Steam), aiming at a drop-in replacement for
`chantelise.exe` that behaves **frame for frame** like the original, for people who own a legitimate
copy of the game.

This is an **educational reverse-engineering and game-preservation project**. It ships **no game
assets, no decompiled binary and no copyrighted content**: you bring your own copy of the game. MIT
licensed (our code only; no rights to the original game are granted).

**Showcase:** <https://francesco149.github.io/chantelise-foss/> (built from `site/` by `tools/showcase/build.py`).

## Status (2026-12-23): everything the game runs is ported; a test build of the program for players

What the numbers below mean, with pictures: the showcase page.

- **Everything the game runs is written in C** (`src/`): its own code, the C runtime, and what it uses of Direct3D 8's helper library, libpng and zlib
  ([docs/findings/d3dx-map.md](docs/findings/d3dx-map.md)). That library's faster maths for newer
  processors (SSE2) is included, because the original uses it on every modern PC. Left out: what never runs, and the variants for processors of around 2000
  (SSE, 3DNow!).
- **It runs without any of the original's code.** Only the data sections of your own exe are loaded. All scenarios below end that way in the same state as
  the untouched game, and a separate tool proves that nothing of the original is in our program ([tools/standalone/README.md](tools/standalone/README.md)).
- **Verified over a whole playthrough:** 34 recorded scenarios, 24 of them one playthrough from the first scene to the credits (619,043 frames,
  played by AI agents). With the port in place, the end state and every drawing call must equal the original's.
- **Not verified:** what no recording reaches (some side content, a few menu rows and spells) is checked on made-up inputs only, or not yet at all.
  The list is in [docs/FRONT.md](docs/FRONT.md).
- **The program for players**, `chantelise-standalone.exe` ([download the test build](https://github.com/Francesco149/chantelise-foss/releases/tag/nightly); it needs your own copy of the Steam release), runs on Windows 11 and under Wine. Tested beside the original: starts, hundreds of map loads and
  a 47-minute session (those two under Wine), saves in both directions, the opening movie, window sizes, full screen (which the original cannot start on a graphics card without
  16-bit modes). Results: [docs/findings/product-tests.md](docs/findings/product-tests.md). Not yet tried: a pad, sound by ear, more than one Windows PC.
- Chantelise runs on the same EasyGameStation engine as **Recettear**, the subject of the sibling project
  [openrecet](https://github.com/Francesco149/openrecet): 1,332 functions have a Recettear twin, the libraries match almost completely, the game code
  shares about a quarter of its bytes ([docs/findings/engine-overlap.md](docs/findings/engine-overlap.md)).

## How it is verified

The method comes from the sibling projects (openrecet, [OpenSummoners](https://github.com/Francesco149/OpenSummoners),
[DioramaEngine](https://github.com/Francesco149/DioramaEngine)):

- The user's original exe runs **inside our process**, deterministically: one virtual clock tick per
  frame, scripted input, fixed heap and handles. The same input always gives the same game state.
- Each ported function is checked against the original on identical state: beside it (per call, or on made-up inputs) and in place of it (the whole
  run must end in the same state, with the same drawing calls). Every small change planted in a newly ported file must be noticed by its tests.
- The **standalone** run executes none of the original's code: only the data sections of your own `chantelise.exe` are loaded, and every recorded
  scenario must end as it does with the original.

Plan: [docs/plans/phase0-foundation.md](docs/plans/phase0-foundation.md).

## Building

`nix develop` gives the tools (i686 mingw, wine); `tools/rhost/build.sh` builds the test harness and `build/rhost/chantelise-standalone.exe`
([how to use it](tools/standalone/RELEASE-README.txt)), `make -C tests/host run` runs the tests that need no game files. Everything else needs your own copy of the game
([tools/rhost/README.md](tools/rhost/README.md)).

## Legal

Chantelise is © EasyGameStation / Carpe Fulgur. This project is not affiliated with or endorsed by
them. It contains no game data and must be used with a legitimately purchased copy.
