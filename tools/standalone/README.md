# tools/standalone: the program without the original's code, and the proof

| binary (`tools/rhost/build.sh` makes both) | what | for |
|---|---|---|
| `build/rhost/chantelise-standalone.exe` | **the product**: the port on the real platform (clock, window, Direct3D, sound, keyboard, pads), the data sections of the user's `chantelise.exe` | playing; players' text: `RELEASE-README.txt` |
| `build/rhost/rhost.exe --standalone` | the same port objects on the harness' deterministic platform | the gate |

## The product (`tools/rhost/rh_product.c`)
- **Built from** the port's objects as rhost has them, and `rhost.c` (log, import table, stacks), `rh_hooks.c`, `rh_sa.c`, `rh_shot.c`, `rh_enlarge.c`, `rh_product.c` with `-DRH_PRODUCT`. Nothing else of the harness is in it. Hook set:
  `rhost.py standalone-spec` = the gate's and the clock (`src/clock.c`, whose place in rhost a virtual one takes). Base 0x100000 and the check of the game's range as for rhost.
- **The exe**: a path as argument (file or folder), else `exe=` in `chantelise-standalone.ini` beside it, else its own folder; names in UTF-8, any letters (`play/folders.sh`). sha256 of the file as Steam installs it or of the unpacked one, else a message with what was found.
  The entry point is a constant: SteamStub's file names its own. `.bind` is not mapped.
- **From the code section** come two tables of DirectInput's library, lists of a keyboard's and a joystick's objects (`rh_sa.c` `TABLES`): read into memory of their own, each row checked. The headless harness never looked at them.
- **What stands between game and system**: the list at the top of `rh_product.c`. The x87 control word is the game's own doing: it does not ask for FPU_PRESERVE and sets 53 bits after the device is made (`win_main()`).
- **D3DX's maths is the processor's**: SSE2 as the original takes it (`src/d3dx_sse2.c`). 3DNow! is hidden, and SSE where there is no SSE2 (then x87): those two sets are not ported (PORT-DEBT `d3dx-simd`).
- **Log and audit**: `<game>\chantelise-foss\`, else (no game there, or not writable) `%LOCALAPPDATA%\chantelise-foss\`. A place that is not ported, or a crash: address, the port functions being run, a message box. No manifest on purpose: with one, Windows would no longer
  redirect writes under Program Files, and saves would lie elsewhere than the original's.
- **Errors**: a fault nobody takes ends in a message box with its address, on both threads. Windows never gets the address of the game's own filter (`0x4ceba6`): it asks on threads of its own, and the
  trampoline there belongs to the thread at work: the question alone broke the main thread's lists (2026-12-23). Seen on cutestation with Windows' "reduced colour mode", where a thread of Direct3D's jumps to 0 while the full-screen
  device is made. That fault is the system's and ends the program in the original too (4 of 20 starts; ours 9 of 28, without a word but for the log's line "the system asks about exception"): `docs/findings/product-windows.md`. A call out of the game that comes back with functions left
  behind (Windows swallows faults in a window procedure) has its lists put right and a line in the log. `--fault main|loader|system|window` makes each of them;
  `--fault reset`: every 600 frames the device is "lost" and the game resets it (`frame_draw()`'s `reset()`, which no recorded run reaches): looked at in full screen and in a window, title, field, pause menu: whole.
- **Full screen** (`winmode=0`) is a window without a frame or menu over the whole monitor, the picture (size by `screen`) enlarged to 4 : 3 with a linear filter (`rh_enlarge.c`: copied into a texture, drawn into a swap chain of
  the monitor's size with the black bars, every state put back; Present's own stretch takes the nearest pixel on Windows, and stays the way out where a card refuses), the pointer hidden (`rh_product.c` "the device"). The original's own way fails on
  today's machines twice: the card refuses the 16-bit mode, and Direct3D 8 on Windows 11 can die on a thread of its own while it takes the screen; after a failed try Windows also puts the exe under a compatibility layer by itself
  (registry `AppCompatFlags\Layers`, `DWM8And16BitMitigation`). No device at all is a message, not a crash.
- **Test runs**: `--frames N`, `--shot-at F,..`, `--shot-every N` (pictures of the back buffer), `--log-every N`, `--run DIR`.

## The two threads
The game loads on a second thread while the first goes on drawing (`docs/engine/system.md` "The loader threads"). The original has no lock, and more is at stake than the flags it uses: its C runtime is the single-threaded one (one heap made
with `HEAP_NO_SERIALIZE`, one list of files), and the archive's decoder keeps all its state in globals. Both threads come there, so the original itself can break. On top, our trampoline (`rh_hooks.c`: registers, frames, gate contexts, the
hook stack's top) is one per process, and `rhost.exe` runs the loader alone between two frames: it says nothing about this.

**So one thread runs the game's code at a time, by turns:**
- the main thread gives its turn away where it waits anyway (Sleep, WaitMessage, a message box, the window's own loops) and once between two frames; when frames come late and it never waits, half as long as it has had the turn;
- the loader gives it back at the next port function it enters once the main thread wants it, except while the C runtime, the archive's decoder, D3DX's shader assembler or its letters' caches are at work;
- while the system reads an `.x` file for the loader (`CreateEnumObject`, `GetNextDataObject`: up to 1.4 s for a big map) the turn is lent: the main thread may take it, the loader then waits for it when the call is over;
- each thread has its own trampoline state, exchanged with the turn; its stack, x87 state and exception list are its own anyway;
- one loader after the other, in the order they were started: they share the handle at `0x9dc0f80` and the loader's stack.

**Why that is safe.** A turn changes hands only (a) in the main thread inside a system call or between frames, (b) in the loader at the entry of a function, when nothing of the trampoline's shared variables is in use. Each such order of events is one
the original's two threads could have had; those left out are the ones that break it. What D3DX keeps between calls was listed twice, from the original's machine code (instructions that name an address) and from the port's source and objects (2026-12-23: the objects hold no variable of their own but the call tables
filled at the start, so every shared one is an address the source names; writes through a pointer are in this list): the shader parser's stacks and `0x9e9fe38` (assembler), the list at `0x9e9fe60` (letters' caches; its destructor
`0x4a5435` is only called from inside the guarded range), and answers that are the same whoever asks: the maths table, `0x533514`, `0x533518`, `0x534230`, the mute flags, the vertex cache's size, the control word `0x9e9fe40`.
**What would not be safe:** a loader calling into the window of the main thread (SendMessage) while that waits for its turn. None does; a loader's message box gives the turn away first.
**What it costs:** the longest wait of a frame is the loader's longest piece without a function entry, ~10 ms on the first map since the turn is lent (before: 66 to 88, on big maps up to 1412: `docs/findings/product-tests.md`). The log has a line for each load: time, processor time, frames drawn, longest wait and
what it waited for.

## The proof
`rhost.exe --standalone` (`tools/rhost/rh_sa.c`) maps the data sections of the user's exe only; its code range is INT3 but for a jump into the port at every ported entry.
`prove_no_retail_code.py` derives that again from the files:

    /opt/src/nix-lab/utils/cap-run.sh -m 1500 python3 tools/standalone/prove_no_retail_code.py [--spans build/port/spans.tsv] [--audit RUN/standalone_audit.txt ..]

| check | passes when |
|---|---|
| image | what is copied from the exe is data: no executable section, no function IDA knows |
| tables | the two DirectInput tables hold lists of objects, no function |
| product | nothing executable in the game's range, the built-in hook set, no way to map a code section; no shared data excused |
| bytes, code | no stretch shared with retail's code of 128 bytes or a whole function (the same C gives the same encoding here and there: listed) |
| bytes, data | no 16-byte window of retail's data; constant fill, counters and ASCII text aside |
| audit | the run's own account, written before its first instruction: verdict OK, INT3 but the jumps, nothing executable elsewhere, the jumps = the gate's hooks |

A table found by "bytes, data" is read from the user's exe instead: `RETAIL_STATIC(va, T, name, dims) = { .. }` (`src/retail_data.h`).
Not proven here: that the port is right (the gates do that), and the resource section `.rsrc` (Windows reads it out of the user's file).

## The record and the release
`tools/port/gate.sh` (every scenario without the original's code), then `tools/ci/standalone_ready --record`: judges those runs itself, runs the proof over both exes and every run's audit, writes `tools/ci/standalone_gate.json` with the
sha256 of the sources and of the product. Commit it. `tools/ci/standalone_ready` says whether the record is of the present source. Builds are equal byte for byte, so the release workflow (`.github/workflows/nightly.yml`) publishes only the
very file that was proven. `tools/ci/daily_build.py` pushes and starts it when the release is over a day old and the program has changed (on since 2026-12-23: `git config chantelise.dailybuild`); it runs at session start and after
commits and merges on master.
