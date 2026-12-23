# Findings index

How the game works is in [`../engine/`](../engine/README.md), its files in [`../formats/`](../formats/README.md). Here: the quirks, the libraries, Recettear, and what was measured or is needed by the tools only.

- `engine-quirks.md` — the original's oddities, numbered (`[shared]` with Recettear / `[chantelise]`); the engine docs cite them by number.
- `cut-content.md` — what the game carries and never shows: a prequel story, the Elma & Elise pause art, the epilogue card, unobtainable items; what was refuted (2026-12-23).
- `engine-overlap.md` — Chantelise ↔ Recettear: shared libraries, twins, layouts, formats (2026-12-05).
- `d3dx-map.md` — the static D3DX8, libpng, zlib, libjpeg: 280 reached functions by module, versions, classes, CPU-specific code, the split for the port (2026-12-22).
- `rhost-boot.md` — what rhost binds to: main loop / pacer / input / host dependencies + the CPUID pin decision (2026-12-05).
- `product-windows.md` — the standalone on a real Windows desktop beside the original: faults, saves, full screen, the movie, sessions (2026-12-23).

- `product-tests.md` — the product under wine against the original: loads, a long session, saves, the movie, screen modes, closing (2026-12-23).

Cut on 2026-12-22 to what the engine and format docs do not hold:

- `title-flow.md` — title → new game as seen, the trace's anchors, headless ≡ real, wine / Windows device differences.
- `dialogue.md` — addresses of the event runner, message window and bubble, the script commands' handlers, DLG_/EVENT_/BUBBLE_ anchors, the glyph textures' volatile range.
- `screen-text.md` — the draw sinks the `text` command hooks (`0x466d00`, `0x40a750`), named pictures.
- `field-state.md` — measured movement, actors and stones as the legs met them, the meadow tutorial's order.
- `map-exits.md` — the driver's names for exits, what was seen live, the Terran Ruins' lines (three of their scripts are not yet in `../engine/maps.md`).
- `map-collision.md` — floor query exact against retail on 357,777 ticks, the audit of all 119 map files, measured player motion.
- `kernel-soft-dirty/` — not the game: Linux loses the soft-dirty mark of pages being moved (`../PROGRESS.md`): a reproducer, and a patch to Linux (GPL-2.0).
