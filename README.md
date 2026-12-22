# chantelise-foss

An open-source C reimplementation of the engine behind **Chantelise — A Tale of Two Sisters**
(EasyGameStation 2009 / Carpe Fulgur 2011 English release, Steam), aiming at a drop-in replacement for
`chantelise.exe` that behaves **frame for frame** like the original, for people who own a legitimate
copy of the game.

This is an **educational reverse-engineering and game-preservation project**. It ships **no game
assets, no decompiled binary and no copyrighted content**: you bring your own copy of the game. MIT
licensed (our code only; no rights to the original game are granted).

**Showcase:** <https://francesco149.github.io/chantelise-foss/> (built from `site/` by `tools/showcase/build.py`).

## Status (2026-12-22): the game's own code is ported, most of the libraries inside it are not — nothing to play yet

There is no download and no playable build. What the numbers below mean, with pictures: the showcase page.

- **The game's own code is written in C** (`src/`) and runs inside the test harness in place of the original's. Missing: the frame clock, which the
  harness supplies, and compiler leftovers.
- **Not yet ported: most of the libraries linked into the exe.** Direct3D 8's helper library (textures, fonts, models, shaders), libpng and zlib are
  still the original's code; the C runtime is mostly done. The map: [docs/findings/d3dx-map.md](docs/findings/d3dx-map.md).
- **Verified over a whole playthrough:** 34 recorded scenarios, 24 of them one playthrough from the first scene to the credits (619,043 frames,
  played by AI agents). With the port in place, the end state and every drawing call must equal the original's.
- **Not verified:** what no recording reaches (some side content, a few menu rows and spells) is checked on made-up inputs only, or not yet at all.
  The list is in [docs/FRONT.md](docs/FRONT.md).
- **No run without any original code yet.** With the game's own code blanked out and only the libraries left, the recorded playthrough runs from the first scene to the credits.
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
- The goal is a **standalone** exe that executes none of the original's code. It uses only the data
  sections of your own `chantelise.exe`, and it will be verified against the original over every recorded
  playthrough.

Plan: [docs/plans/phase0-foundation.md](docs/plans/phase0-foundation.md).

## Building

There is no game to build yet: the port is linked into the test harness. `nix develop` gives the tools (i686 mingw, wine); `tools/rhost/build.sh` builds the
harness, `make -C tests/host run` runs the tests that need no game files. Everything else needs your own copy of the game
([tools/rhost/README.md](tools/rhost/README.md)).

## Legal

Chantelise is © EasyGameStation / Carpe Fulgur. This project is not affiliated with or endorsed by
them. It contains no game data and must be used with a legitimately purchased copy.
