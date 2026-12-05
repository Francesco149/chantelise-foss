# Engine quirks (retail ground truth only)

Tag each `[shared]` (Recettear does the same: cite `../openrecet/docs/findings/engine-quirks.md §N`)
or `[chantelise]` (differs / Chantelise-only). Port notes, test counts and stubs do NOT go here.

1. `[shared]` `.data1` (0x8e0 bytes at `0x9ea2000`) is byte-identical to Recettear's `.data1`
   (`0x964f000`). Contents not yet read.
2. `[shared]` In-game x87 control word 0x027F (Windows + wine, rhost 2026-12-05), as Recettear
   (`../openrecet` engine-quirks: D3D8 CreateDevice without FPU_PRESERVE).
3. `[chantelise]` The frame pacer `FUN_004661a0` runs `fps-mode + 1` logic steps (`FUN_00466030`, which
   polls the pads itself) per render, against a period table {50, 100, 150} in thirds of a ms
   (`docs/findings/rhost-boot.md`). Recettear's pacer `0x47be92` calls its input poll once per tick.
4. `[shared]` The static D3DX8 picks MMX / 3DNow! / SSE paths from CPUID (10 sites, `0x494637..0x4a4a85`);
   rhost pins an MMX-only CPU so every host runs the x87 / MMX paths (`docs/findings/rhost-boot.md`).
5. `[chantelise]` Dialogue "fully revealed" tests read per-row drawn-char counts that the glyph path zeroes
   (message window `unk_9DC3E18[]`) or never writes (bubble `0x57cdac[]`): the event's 15-tick input guard
   counts from the reveal start (`docs/findings/dialogue.md`). Recettear: not checked.
