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
   rhost pins an MMX-only CPU so every host runs the x87 / MMX paths (`docs/findings/rhost-boot.md`); `--pin-cpu sse2`: the same with SSE2,
   D3DX's maths as on a PC of today (`docs/findings/d3dx-map.md` section 5).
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
   with 3 on every path (`0x421ea6`): it always opens with the three fireballs; 1, 2 and 4 only follow from those, and 5, the gust of its wings, never comes. Recettear: not checked.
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
28. `[chantelise]` The fairy's hints: `FUN_0046ec70` tests the number of the hint **before** (`0x9b27370`), not of the new one (`0x46ec7c`..`0x46ec99`). With "Chante's Advice" off (`0x9c5a954` = 1) the first hint
    numbered 200 or more on a map still comes; after it none of any number until the next map start zeroes the number. Code-read (asm). Recettear: not checked.
29. `[chantelise]` Leaving the church (scene 11, `FUN_00477800`) releases none of the nine textures `FUN_0045fdf0` loaded (groups 7 and 10): the only callers of the two releases (`0x45fef0`, `0x45fbc0`) are the shops, the
    world map and the menus over the field. Each visit takes nine more of the 160 places at `0x9e0cf38` until a shop or the world map is left; when they are full, a message box for each picture. Code-read (asm), not tried. Recettear: not checked.
30. `[chantelise]` `~` in a text costs the byte behind it: `FUN_00466ee0` replaces it **in the caller's string** by the two bytes of the wide tilde (`0x466f01`, `0x466f04`). For whoever writes texts: put a space after it, as
    the game's own do. Code-read (asm). Recettear: not checked.
31. `[chantelise]` The debug page of the save flags (`FUN_00457d60`, off in the retail exe: 12) is right for its first 32 rows only: the later pages add 1, 2 or 3 to the address instead of 512 a page (`0x457e1b`), while the editor
    changes the byte the row's number means. Code-read (asm). Recettear: not checked.
32. `[chantelise]` Buttons 6 and 7 (turning the camera) work from a key only if button 5 (pause) of the same row of bindings is on a key or on nothing: `FUN_00465850` tests button 5's number for all three (`0x465e2d`, `0x465e5d`).
    Put pause on a pad and the camera keys of that row are dead. Code-read (asm). Recettear: not checked.
33. `[chantelise]` Shadow Elise (kind 66) is drawn as a silhouette by setting the texture stage to `MODULATE` (`0x437622`), which `FUN_004360f0` never puts back in its loop: opaque sprite actors after her in the array come out at
    half brightness, until one that flashes from a hit resets it (`FUN_004346d0`, `0x434ab8`). Code-read (asm), not looked for in play. Recettear: not checked.
34. `[chantelise]` Drawing takes from the same `rand()` as the game: `FUN_00431ad0` one number for **every actor with a 3D model** in every drawn frame (`0x431f05`; for a red flicker that two places could show), the shaking camera up
    to three. So with a boss about, luck depends on the frames drawn: other at `fps` 1 or 2 than at 0. Code-read (asm); the port keeps it. All of them: `docs/engine/rendering.md`. Recettear: not checked.
35. `[chantelise]` The Archdevil's bombs (`FUN_00423ff0`, state 8): the loop is written for ten, one every 16 ticks (`0x4246d4`), but the state ends on tick 90 (`0x4246d9`): six come. Code-read (asm). Recettear: not checked.
36. `[chantelise]` The common enemies' attack clock runs 0..159 and strikes on tick 100 + w, w = `rand() & 63` (`FUN_00426a50`: `0x426afe`, `0x426b19`..`0x426b2b`, and its likes): for w 60 to 63 the tick never comes. One round in 16
    passes without an attack. Code-read (asm). Recettear: not checked.
37. `[chantelise]` The two Shadow Elises share the lowest health, written to both each tick (`FUN_004558b0`, `0x455a91`..`0x455ae5`), but only a hit makes one die: when one falls the other stands at 0 and needs one more hit, of
    any strength. Seen in play (leg 18) and in the asm. Recettear: not checked.
38. `[chantelise]` Opening the chest of the Survival Dungeon's floor 20 or 30 also sets the story bytes +0x37fd / +0x37fe (`FUN_00437ef0`: `0x437f6c`, `0x437f8f`), which mean "seen" for the scene of the Familiar Forest's kind 45
    (`0x44cf8a`) and the Rat Hole's opening (`0x44d4a7`). The dungeon opens before the forest: who has been that deep never gets those two scenes ((7, 2), (7, 3)) in the story. Code-read (asm). Recettear: not checked.
39. `[chantelise]` The fourth fishing rod (item 75) cannot be had. Two places give it: the chest of the Survival Dungeon's floor 60, which never appears (`FUN_0044d7d0` shows it on every boss floor but that one, `FUN_00453840` leaves it
    out in a run), and a gift after floor 60 with the event (9, 7) if slot byte +0x37f0 is set (`0x44d87b`): the fisherman sets that byte at his first talk (`0x449600`) and clears it in the next free tick (`0x44953c`), as he hands
    over the first rod. No shop page, exchange, recipe, map row or drop has it. Code-read (asm and tables). Recettear: not checked.
40. `[chantelise]` The shove of the Volcanic Crab (`FUN_00438480`, `0x4397b8`..`0x4397ec`) divides the blow's x by its speed but multiplies z by it. For the sword (speed 1) both are right; a spell flying at 0.5 pushes four times as far
    along x as along z for the same way: line up on x when driving it into a pit by magic. Code-read (asm). Recettear: not checked.
41. `[chantelise]` A caught fish is least + `rand() % (most - least)` long (`0x47346c`..`0x47347a`): the "longest" of `fish.txt` is never reached, the best is a tenth of a unit less. Code-read (asm). Recettear: not checked.
42. `[chantelise]` Title menu: leaving a page sets the hand's x by the **row** (`0x47cac4`), moving it by the row's **item** (`0x47d28a`; table `0x5319b8`). They differ once "Jukebox Mode" is listed: back from it the hand stands 16 pixels off
    (28 without the story's two entries) until the next move. Code-read (asm). Recettear: not checked.
43. `[chantelise]` The last two figures of the practice clock and of the best times are 99ths of a second, 0 to 98 (ticks × 99 / 60 % 99: `0x409c4b`..`0x409c7e`, `0x477f18`). A tick is 1 to 2 of them; the times are kept in ticks.
    Code-read (asm). Recettear: not checked.
44. `[chantelise]` The villager who walks (kind 57, `FUN_00426f60`) sets off when a clock that starts at 1 equals 10 × its dealt place 0..7 (`0x4270d7`..`0x427107`): dealt 0 it stands still for the whole visit. Code-read (asm). Recettear: not checked.
45. `[chantelise]` A two-byte letter the glyph font does not have is skipped the first time only: `FUN_00466ee0` marks the cache record as used (`0x466fe1`) before it finds no glyph (`0x4670a2`), so the next time the record is found and
    drawn with whatever texture and width it had. For whoever translates: such letters look like random other ones. Code-read (asm), not tried. Recettear: not checked.
46. `[chantelise]` D3DX's BMP reader takes the pixels from right behind the header and the palette and never reads the file header's offset (`FUN_0049b134`, `FUN_00499718`). A BITFIELDS bitmap with the usual 40-byte header has its
    three masks there, so they are read as pixels and the picture stands 12 bytes off (16-bit: 6 pixels). For whoever replaces a picture: BITFIELDS with a 108-byte header, and no gap before the pixels. Probed (retail = port). Recettear: same D3DX, not checked.
47. `[chantelise]` D3DX's picture readers hold nothing inside its row or the picture: a TGA run that crosses a line's end goes on beside the line, out of the buffer on the last one; a BMP palette of more than 256 entries overflows its
    0x400 bytes; an RLE4 absolute run of 4n+1 pixels desynchronises the stream; after an RLE delta an end of line returns to the row the delta left (`FUN_0049a0e0`, `FUN_00499718`). Probed (retail = port). Recettear: not checked.
48. `[chantelise]` D3DX's shader assembler takes about 490 instructions at most: its byacc grammar's lists are right-recursive, so each instruction waits on the parser's stack of 500 (`FUN_00498d0e`, "yacc stack overflow"). A byte over 0x7f
    or a 0 outside a comment ends the text for the parser, and a `#line` file name of over 531 bytes writes over `FUN_00493190`'s frame. For whoever writes a shader: `docs/engine/rendering.md`. Probed (retail = port) but for the
    531-byte overflow, which is code-read. Recettear: same D3DX, not checked.
49. `[chantelise]` D3DX's font takes a tile's place on the screen as an unsigned number (`0x4a5d1e`..`0x4a5d42`): a Windows-font string that begins left of or above the screen loses every 64 x 16 tile whose corner is outside, instead of being cut
    at the edge. Only with `fontmode1` / `fontmode2`. Probed (retail = port). Recettear: same D3DX, not checked.
50. `[chantelise]` D3DX's loading of a whole `.x` file (`FUN_00492e98`, `FUN_00492ace`): a `FrameTransformMatrix` moves only what stands behind it in its frame, and nothing at the top level; a frame whose last child is a `{name}` reference fails
    the whole load (`0x492dae` → `0x492e19`); a mesh without materials takes another mesh's. For whoever makes a map: `docs/formats/models.md`. Probed (retail = port) on made-up objects; what the real `d3dxof.dll` answers a reference is
    not checked. Recettear: same D3DX, not checked.
51. `[chantelise]` D3DX's X reader gives a `Mesh` only its inline children: `{ name }` there is passed over without a word (`FUN_0049179c`: the child is asked for `IDirectXFileData`, `0x491abe`, and left out when it is not one), while a material list follows references to its materials. A vertex that `MeshVertexColors` leaves out keeps the colour (1, 1, 1, 0): white, fully see-through.
52. `[chantelise]` Full screen the game asks Direct3D for R5G6B5 and for nothing else (`FUN_00464c90`), does not look whether a device came of it, and reads through its null pointer at the first texture (`0x464ee7`). Graphics cards that offer
    32-bit modes only (seen: Windows 11 with an NVIDIA card, `CreateDevice` = `0x8876086c`, all four sizes) crash at the start with `winmode=0`; Windows' "reduced colour mode" for the exe helps in part: 4 of 20 starts still died,
    of a fault on a thread of Direct3D's. The product draws into
    a window over the whole monitor instead (`tools/rhost/rh_product.c` "the device"). Recettear: not checked.
