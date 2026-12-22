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
6. `[chantelise]` The event-file loader `sub_45C6E0` (`iv/ivN_M.ivt`; archive path: `malloc(0x10000)` +
   `r_data_stream_read_430070`, no terminator) reads **one byte past the file end** after the last line's `\r\n`
   (`Block[size]`); if that stale heap byte is `\r` / `\n` the line loop's `v3 != size` test is skipped over and it
   copies past the file into the 1 KB stack line buffer `v110` → crash (`0x45c7b5`, write to `0x59800000` under rhost).
   [RD leg04] rhost hit it on `iv1_9` (Elma Ch2, 1713 bytes): the 64 KB block still held `iv1_8` (post-Golem event),
   whose bytes 1713..1714 are `0d 0a` (block `0x200199d0`). rhost's SMALL heap hands back the same block LIFO per size
   class with its old contents; the real NT heap evidently doesn't keep it intact between those two events (players
   don't crash), so the outcome depends on undefined data (pillar 5). Recettear: not checked.
   rhost answer (owner 2026-12-06, policy (a)): **every heap allocation starts zeroed** (`rh_heap.c arena_alloc`), so
   the over-read sees 0 = no crash; legs 1–4 replay to the same end rng (`rd check` PASS ×5, leg 4 verify `780aa60c`).
7. `[chantelise]` With `chante.ini` `fontmode1=1` the message font is **remade every tick**: `FUN_00406150` keeps it only if the int height
   equals `22·w · 0.0015625f` as x87 computes it, 22.0000003… at 640 (the float constant is above 1/640), so never. rhost 2026-12-10
   `intro-event-font1`: 1,095 `0x405e60` calls in 2,273 frames. The canonical ini has both font modes 0. Recettear: not checked.
8. `[chantelise]` The static D3DXCreateFont (`0x4932cf`) copies a stack `LOGFONTA` that `GetObjectA` fills only up to the face name's NUL:
   the `lfFaceName` tail in the font object (`0x50000d10` / `d14`, `0x50045410` / `414` under rhost) is dead stack (`UNDEF_READ`, never read
   past the NUL). Masked in the two font scenarios only. Recettear: not checked.
9. `[chantelise]` `FUN_0047b5e0` (bgm) and `FUN_0047c1e0` (SE) pass the state slot's **value** (0 after its release), not its address, as the
   new segment state's QueryInterface out pointer: the slot never holds a state. Code-read, both ports keep it. Recettear: not checked.
10. `[chantelise]` `FUN_004648b0` never frees the malloc'd `save.dat` image: a leak per title-menu entry (code-read). Recettear: not checked.
11. `[chantelise]` `FUN_00430070` (archive read) retries a `bin/dataNNN.bin` that fails to open (3 tries, 500 ms apart), but its failure count is
   never cleared: after one failure a retry that opens is not decoded and sleeps again, forever (a malloc'd block leaked each round); after two
   it returns the row's size with nothing decoded. Code-read, the port keeps it (`src/archive.c`). Recettear (`recet:0x4346bf`): not checked.
12. `[chantelise]` The font editor `FUN_004064a0` runs only if `0x9dc0fc8`, which no instruction in the exe writes (two reads): dead debug code.
   Ported from the code; only its early-out can be verified. Recettear: not checked. The debug grid over the frame (`FUN_00457d60`) hangs on the
    same switch: dead as well.
13. `[chantelise]` The ground query `FUN_0042ebd0` retries a miss at (x + 0.001, z), (x + 0.001, z + 0.001), (x, z) and (x + 0.001, z + 0.001) again,
    but looks at the answer only after the 1st, 4th and 5th try: the 2nd and 3rd are computed and dropped. Recettear: not checked.
14. `[chantelise]` The enemies' turn-to-player step `FUN_0041bbd0` snaps to the player's direction when the angle is within one step, and also when it
    is more than pi - step off: an enemy facing exactly away turns round at once. Recettear: not checked.
15. `[chantelise]` The wall ray `FUN_0042f110` fills all four plane fields of its hit record (+0x30..+0x3c) with the plane's **x**; the ground query
   `FUN_0042ebd0` copies x, y, z, d there. Recettear: not checked.
16. `[chantelise]` The second wall ray `FUN_0042f5d0` (camera, markers) returns the nearest hit's distance but leaves in `0x5e1440` the normal of the
   **last** triangle crossed in mesh order, not the nearest one's. Recettear (lead `0x432e50`): not checked.
17. `[chantelise]` The golem's script (`0x4df934`, 12 steps of ticks + action; `FUN_004295a0`) has an action 0 and an action 1 for a punch, but both set arm 0:
   only action 2 (random) ever uses the other arm. Recettear: not checked.
18. `[chantelise]` `FUN_00402ed0` (mesh from an .x file) returns success when the bone table's allocation fails; with `0x539d34` > 0 it opens each texture, reads
   40 bytes and drops them (code-read). `FUN_00402820` leaves the model pointing at a tree it deletes when the bounds pass fails (code-read). Recettear: not checked.
19. `[chantelise]` The floor mask `FUN_004604f0` puts byte 24 of the BMP header (the height's bits 16..23) at bit 18, not 16: wrong only for a picture over
   65,535 rows, which the game has none of (code-read). Recettear: not checked.
20. `[chantelise]` The collision build `FUN_0042e380` skips degenerate faces but then takes a mesh's bounds over as many triangles as it **read**: the ones past
   those it kept are left over from earlier maps and count too. Recettear: not checked.
21. `[chantelise]` Slow motion (`FUN_00440890`) drops two field ticks of three whole, effects included: nothing moves at a third of the speed, everything
   steps every third tick. Recettear: not checked.
22. `[chantelise]` The crab (`FUN_00424c00`) draws two randoms for its sidestep and then always starts from "straight ahead": only her bearing decides. The
   draws still advance the RNG. Recettear: not checked.
23. `[chantelise]` The wyvern on the ground (`FUN_004217e0`) picks its next attack by distance, bearing and a random draw (1, 3, 4 or 5), then overwrites it
   with 3 on every path: it always opens with the three fireballs; 1, 2 and 4 only follow from those. Recettear: not checked.
24. `[chantelise]` A hit (`FUN_00438480`) throws an actor along the shot's velocity; if x and z of it are both 0, z becomes 0.01 (`0x438a1a`) and is then scaled to
   full strength: always towards world +z. `FUN_00441450` leaves these of her shots without one: the charged blows (kinds 62, 63, 65..69), Hammerball (8), Fire Wall (35),
   Meteor Impact (23), the fishing float (27). Code-read (asm). Recettear: not checked.
25. `[chantelise]` The coins of a kill (`FUN_004467c0`) are paid as (n / 100) % 10 hundreds, a fifty and tens: an n of 1000 pays nothing. Only actor kind 80 (500 coins) gets there,
   doubled by the Coin Emblem (`0x42a322`): with it on, it drops no coins. Code-read (asm). Recettear: not checked.
26. `[chantelise]` Tornado sets +0x434 of an actor it throws to 30 (`0x4394ef`), which scales its vertical step by 0.1 (0.2 if paralysed; `FUN_0042c860`). `FUN_0042d220` counts it
   down only on its paths for the loose boss parts (`0x42d986`, `0x42dbed`), not on the common one (`0x42d61b`..`0x42d653`); no other instruction found clears it but a new spawn: a common
   enemy keeps falling and jumping at a tenth. Code-read (asm), not looked for in play. Recettear: not checked.
27. `[chantelise]` A new shot inherits what its record's last one left. `FUN_00441450` (hers) never clears the pierce count +0xba, only writes it when the mix has earth: a plain Fire Ball,
   Thunderball, Aqua Splash, Icicle Edge or Clusterbomb can go on through enemies. `FUN_004426c0` (actors') does not clear +0xb8 / +0xb9 (paralysis, poison), which `FUN_00438480` gives to
   actors whatever the shot's side, nor +0x70 / +0x78, which kind 59 adds to her place as it homes (`0x43c8a8`) and never sets. Code-read (asm). Recettear: not checked.
