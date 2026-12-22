# tools/port — port a module: `pb`

One module of `src/` = new files only, so several agents port in parallel worktrees without touching the same file. Hooks, gates and probes
themselves: `tools/rhost/README.md` "Port hooks". What to port and how to probe it: `docs/plans/libraries.md`. Model: `crt_init`.

| a module's file | what |
|---|---|
| `src/M.c`, `src/M.h` | the port |
| `tools/rhost/ports/M.json` | registry: functions, gate rows, facts for the static checks |
| `tests/probes/M/probes.py` | `make(build) → Probes` |
| `tests/probes/M/mutants.py` | `NO_EFFECT`: the changes of the source no probe can notice, each with its reason (none: no file) |
| `tests/probes/M/system.c` (any name) | a made-up system, compiled when probed |
| `tests/probes/M/land.json` | commit body and docs lines |

A change to a file that exists already (a shared header, `probelib.py`) is no part of a module: commit it to the branch first, on its own.
No byte of the game's exe in any of them: write addresses, read the exe at run time (`checks.Exe`).

## Order of work
```sh
tools/port/pb rows M            # gate rows from the disassembly into the registry file: read them, do not trust them
tools/port/pb check M           # static checks, gate rows, build, host tests, check_gates, check_eax, check_all_ported
tools/port/pb probe M           # probes, every small change of the source, a short replaced run, side by side (--bugs none while drafting: never lands)
tools/port/sweep.sh [M..]         # every module's probes once more, without planted changes (rhost's way of probing changed); via tools/job run
tools/port/pb shadow M --only '^leg-01-plains$' [--frames N] [--fns a,b]    # functions the corpus reaches: compared call by call (--fns: those a shadowed driver hides)
tools/port/pb pure              # pure retail run for the drawing streams: once per rhost core, shared in $CHF_EPHE/port/
tools/port/gate.sh              # check, pure, gate in one, waiting for a free machine; via tools/job run
tools/port/pb gate              # the corpus replaced, all INT3 but the library functions still retail's (`--standalone-lib`, `tools/rhost/still_retail.tsv`): 34 scenarios in 14 runs, 6.6 GB (waits for the room, or starts nothing), ~25 min
tools/port/pb wait M|gate|pure  # exit 75 = PENDING: call again. pb status = all runs
git commit; CHF_AI_COAUTHOR='<model> <noreply@anthropic.com>' tools/port/pb land M.. --from WORKTREE [--dry-run]     # in the checkout that gets it
```
**Memory:** every run of the project, from every worktree, lives in one slice with one hard limit (`chf.slice`, 9 GB: `tools/job.py`, `CHF_MEM_MB`); when it is full one of OURS dies (rc 137), never
the desktop. `pb` starts nothing that does not fit and leaves 4 GB to the others. Never start a run around it, nor a script that loads whole exports without `cap-run.sh`.
Runs go through `tools/job` under `cap-run.sh`; records in `build/port/` of the worktree (`runs/<label>.json`), so labels never collide.
Each record holds a digest of what the run depends on: edit `src/`, `tools/rhost/`, a scenario or (probes) the module's probes and the run no longer
counts. READMEs and `land.json` do not matter. Several modules at once: put their files into one worktree, `check` and `probe` each, one `gate`, one `land`.

## Which functions there are
IDA's list is not all: `tools/ida/missed.tsv` holds the code it made no function of (reached by a tail jump or a stored address only) or cut the head off; `tools/ida/funcs.py` =
both, read by `show.py`, `spdelta.py`, the survey and the page's count. **`check_all_ported.py`** asks the exe instead: every entry of the game's range reached from the entry point,
WinMain and the code pointers in data needs a port row or a line with its reason in `no_row.tsv`; `--size VA` measures a new one. 2026-12-22: it found the 14 map scripts nobody had seen.

## Registry: `tools/rhost/ports/M.json` (read by `portreg.py`; an unknown key stops the build)
- `title`, `sources`, `headers`.
- `functions[]`: `name`, `va`, `call` (C, stack arguments `a[0]..`, registers `f->ecx`), `ret` = `eax` (default, compared) / `void` (EAX dead) /
  `st0` (a double) / `set` (`call` is a statement that sets `r`). Optional: `pops` (bytes retail pops), `noeax`, `entry` (reached through a pointer), `steal`, `jsite`
  (a tail jmp to it), `stride` (every Nth call shadowed; 1, 0 = not in `VERIFY_HOOKS`), `hybrid` (true), `replace_only` (why it cannot run twice), `buf` (depth of
  the frame's lowest local: `g_gate.buf`), `aligned` (`and esp, -8` frame: true; `-16`: 16).
- `gates[]`: `[site, function, offset, note?]`, offset = ESP depth at the call - 4 x arguments; a tail jmp: another 4 less.
- `static`: `args` {callee: argument count} and `own` [retail callees the port calls as C] (both merged over all modules), `com_args` {site: count} (indirect calls),
  `site_args` {site: count} (over `args`), `pops` {function: [`SITE=BYTES`]} (spdelta's `--pops`), `tail` [sites that are a jmp], `indirect` (indirect calls the port makes
  without a gate), `only_retail` / `only_port` (float constants one side has, looked at), `raw_constants` (retail stores floats as bits).

`build.sh` writes `build/rhost/port_*.inc` from it; `rhost.py`, `check_gates.py`, `check_eax.py` read it. Modules before `crt_init` stay in `rh_hooks.c`.

## Probes and planted bugs
`probelib.py`: addresses (`S1 .. S5`, `AR`, `FS`, `BUF`, the hash `H`), `put` / `mem` / `jump`, `Fakes` (stand-ins that hash their arguments; an answer may be `Then(first, then)` or `Runs(code)`), `System` (compile a made-up
system, `.imports(slot=..)`), `Probes(seed).add(va, args, pokes)`. Every function needs a probe or a compared shadow call.
**The bug step** = `mutants` (`MUTATE.md`): every small change of the module's `.c` files, one build, 4 processes. A change no probe notices needs a probe, or an entry with
the reason in `NO_EFFECT`; the open ones are written as entries to `build/port/M/mutants/open.txt`. The reasons are read by the verdict only: `pb wait M` after an edit, no new run.
What a probe caught once stays caught while the sources, rhost and that very probe line are unchanged: a second round runs only what is open. The bug steps of all worktrees take turns
(4 GB each): `PENDING` with "waiting for its turn" = call again.
`--bugs planted`: a list by hand (`tests/probes/M/planted.py`: `BUGS` = `(right, wrong, va[, "all"])`), for what `mutate.py` does not make (another variable, a call in another order).
Another step: `tools/port/NAME.py` with the same `prepare` / `verdict` (`whole`); a run of `prepare`'s may be `(lines, "more rhost.exe arguments")`.

## `pb land` refuses when
the gate, a probe run, the short replaced run or a shadow has not ended with 0, shows `FATAL` / a divergence, names another directory than its job, or is of another state of the
worktree; the gate is not N/N over every scenario; a drawing sample is missing or differs; a planted bug is not caught; a function was never compared; the target + the
module's files is not the gated tree byte for byte (`src`, `tests/host`, `tools/rhost`, `tools/port`, scenarios, probes) or has other hook lists; the target is not clean; a docs anchor is not
there once; `CHF_AI_COAUTHOR` is not set. It commits each module with its evidence line, then the docs (`README` table, `PROGRESS`, `FRONT` when `land.json` has `front`: [old, new]).
`land.json`: `body`, `note` (README table), `progress` (`{probes}` `{bugs}` `{gate}` `{streams}` `{function}`), `front`.
