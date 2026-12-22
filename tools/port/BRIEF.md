# Porting one module: the brief every agent gets

The launching message names the module, its functions and what is particular. This file holds the rest.

**You work alone in a git worktree.** First `git log -1`: it must contain the commit you were given, else `git merge --ff-only <it>`. Commit there, in logical units, only your
paths (`export CHF_AI_COAUTHOR='<your exact model name> <noreply@anthropic.com>'`). Never touch another checkout, never push.

**Read first:** `tools/port/README.md` (the tool), `docs/plans/libraries.md` "Probing library code", `tools/rhost/README.md` "Port hooks", for D3DX `docs/findings/d3dx-map.md` (your module's row,
section 4 for structs, 5 for what Hex-Rays gets wrong). Model of a module: `crt_init` (`src/`, `tools/rhost/ports/`, `tests/probes/`).
Retail: `python3 tools/ida/show.py VA [--asm]`, `tools/ida/spdelta.py`, `tools/ida/fold.py`; the assembly decides, not Hex-Rays.

**The port**
- EXACT OR FAIL: same state, same return, same order of writes into memory that stays, same allocations in the same order, same calls into the system and the device with the same arguments.
  Never an approximation, never a guess: if a probe cannot show it, improve the probe.
- Own words and own names: readable C with a comment that says what a function does and what is odd about it. No decompiler output, no retail bytes in any file.
- Each function cites `FUN_00xxxxxx`; an unported callee is a bare VA behind one gate a call site. A sibling module's function is a gate until that module lands.
- Objects hold retail's vtable addresses (compared state); a slot is called through what it holds. In the standalone the entry VAs are jumps to the port.
- Freed blocks stay compared: write every field retail writes, also in what is freed next. Leave unwritten what retail leaves unwritten.
- x87: what retail keeps in st0 past an `fst` is a `long double`; mind `0.9` / `0.9f`; unsigned counts go to the FPU as 64-bit.
- Oddities of retail: `docs/findings/engine-quirks.md` only if the player or a modder could notice; the rest stays a comment.

**Proof, in this order**
1. `pb rows M`, read them; `pb check M` clean.
2. Draft with `pb probe M --bugs none` until port = retail everywhere (a minute); only then `pb probe M` clean: every function probed, port = retail, and every small change of your source caught or explained in `NO_EFFECT`. A survivor is a missing probe until shown
   otherwise; "no effect" needs a reason from the code, never "unlikely". Expect several rounds: this is where the errors are found.
3. `pb shadow M --only '^leg-01-plains$'` (and another leg if yours is not reached there) for functions the corpus reaches: 0 divergences.
4. No `pb gate`, no `pb land`: modules are gated together by the session that launched you.
5. `land.json` filled in (`body`, `note`, `progress`), so that landing needs no more words. Then commit.

**Rules of the machine**
- The machine ran out of memory twice on 2026-12-22 and took every session down: whatever the kernel ends in the editor's scope ends the editor. `git merge blank` (or `master`) first if your worktree
  is older than `pb`'s own limit (`tools/port/pb` looks at `/proc/self/cgroup`). In `probes.py` never size anything from a made-up input without a bound (a count of 0xfffffffe asked for 25.7 GB; `pb` now stops
  a generator at 2 GB, the `MemoryError` names the line). Your own scripts that read whole exports or logs: `CAP_SLICE=chf.slice /opt/src/nix-lab/utils/cap-run.sh -m 1500 -- python3 ..`. rc 137 = out of memory: use less, do not raise the limit.
- No tool call and no idle wait over 4 minutes (poll `pb wait M --budget 170`, exit 75 = pending; also when it waits for its turn behind another module). Every poll re-reads your whole
  context: write the next module function, the reasons or `land.json` meanwhile instead of polling often; read files in parts, print little. Runs only through `pb` / `tools/job`; heavy commands under `cap-run.sh`. Another gate runs beside you:
  if `pb` says there is no room, wait and try again.
- **A gate wants the machine alone.** The session that launched you says by message when one starts and when it is over: between the two write, read, build, `pb check`; no `pb probe`, no `pb shadow`, no corpus run.
- A big module's `pb probe` prepares its planted changes for minutes before it returns: start it with `tools/job run -- tools/port/pb probe M --room 3000` (it waits that long for its turn and for memory), then `pb wait M`. After an edit `pb wait M` still lists what survived, as a list to work from, not a proof.
- Stop only what you started, by job id. Shell = zsh: an unquoted `$var` is not split.
- Tool trouble: fix it at the root if it is small and in `tools/port` (a commit of its own), else report it.

**Report, at most 40 lines:** what is ported (functions, bytes), probes / changes caught / explained, shadow counts, whatever retail does that surprised you, what you could not prove and why,
what the tool lacked, the last commit's hash.
