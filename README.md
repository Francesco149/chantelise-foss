# chantelise-foss

An open-source C reimplementation of the engine behind **Chantelise — A Tale of Two Sisters**
(EasyGameStation 2009 / Carpe Fulgur 2011 English release, Steam), aiming at a drop-in replacement for
`chantelise.exe` that behaves **frame for frame** like the original, for people who own a legitimate
copy of the game.

This is an **educational reverse-engineering and game-preservation project**. It ships **no game
assets, no decompiled binary and no copyrighted content**: you bring your own copy of the game. MIT
licensed (our code only; no rights to the original game are granted).

**Showcase:** <https://francesco149.github.io/chantelise-foss/> (built from `site/` by `tools/showcase/build.py`).

## Status (2026-12-06): Phase 0, the foundation — nothing playable yet

**No part of the game is reimplemented yet.** What exists is the verification foundation: the original exe running
deterministically inside our process (rhost), an agent driver on top of it (`rd`), a corpus gate, and agent
playthroughs of Chapter 1 (4 legs, 75,104 frames: tutorial → town → Terran Ruins → Terran Golem) filed as the
regression scenarios the port will have to reproduce frame for frame.


- The Steam exe is identified and unpacked (SteamStub 2.1; our `tools/setup/unsteamstub21.py`, since
  Steamless crashes on it). The unpacked exe boots to the title with no Steam client.
- Chantelise runs on the same EasyGameStation engine as **Recettear**, the subject of the sibling
  project [openrecet](https://github.com/Francesco149/openrecet). Measured function by function:
  1,332 Chantelise functions have a Recettear twin. The statically linked libraries (D3DX8, libpng,
  zlib, MSVC6 CRT) match almost completely. The game code shares about a quarter of its bytes with
  Recettear (window/boot, D3D8 render passes, X-file mesh and animation loading, fonts, fades, menus,
  title, game over, ending). The archive format is identical. Details:
  [docs/findings/engine-overlap.md](docs/findings/engine-overlap.md).
- rhost: the original exe runs inside our process with a virtual clock, scripted input and pinned host
  state. Same input ⇒ same state hash; Windows real devices, Windows headless and wine headless agree on
  every scenario ([tools/rhost/README.md](tools/rhost/README.md)).
- Agents play the game through `rd` ([tools/drive/DRIVER.md](tools/drive/DRIVER.md)), leg by leg; each
  accepted leg is re-verified and becomes a scenario under `tests/scenarios/`.
- Next: driver navigation on winding maps, leg 4 (Chapter 2), then the first ported function with
  shadow / replace evidence (Phase 0.9). Open work: [docs/FRONT.md](docs/FRONT.md).

## How it is verified

The method comes from the sibling projects (openrecet, [OpenSummoners](https://github.com/Francesco149/OpenSummoners),
[DioramaEngine](https://github.com/Francesco149/DioramaEngine)):

- The user's original exe runs **inside our process**, deterministically: one virtual clock tick per
  frame, scripted input, fixed heap and handles. The same input always gives the same game state.
- Each ported function is checked against the original on identical state. It runs both beside the
  original (per call) and in place of it (the whole run must end in the same state, with the same
  pixels on every frame).
- The product is a **standalone** exe that executes none of the original's code. It uses only the data
  sections of your own `chantelise.exe`, and it is verified against the original over every recorded
  playthrough.

Plan: [docs/plans/phase0-foundation.md](docs/plans/phase0-foundation.md).

## Building

Nothing to build yet beyond the tools. Dev shell: `nix develop`. The port will target i686 Windows
(mingw), Direct3D 8.

## Legal

Chantelise is © EasyGameStation / Carpe Fulgur. This project is not affiliated with or endorsed by
them. It contains no game data and must be used with a legitimately purchased copy.
