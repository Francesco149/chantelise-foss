# mutate.py: do the probes of a port file notice every small change to it?

Replaces the hand-planted bugs (`mutNNN.py`): every small change ("mutant") of `src/X.c` is planted in one copy of it, each active only while the dword
`chf_mut` is its number (0 = the source as it is), and run against the file's probes. A survivor = a missing probe, or a change without effect: say which.

```
tools/job run -- python3 tools/port/mutate.py src/X.c --probe P1.txt P2.txt      # gen, build, run (4 processes, 2 GB each), report
python3 tools/port/mutate.py --again DIR --probe NEW.txt                         # that run's survivors against new probes, added to its results
python3 tools/port/mutate.py --report DIR [--all]                                # DIR/report.txt has every mutant
python3 tools/port/mutate.py src/X.c [-o DIR]                                    # only the mutated copy + mutants.json
```
DIR: `$CHF_EPHE/mutate/X-<time>/` (`X.c`, `mutants.json`, `mutants.txt`, `probes.txt`, `tree/`, `results.json`, `report.txt`). From Python: `gen(src, out)`,
`run(out, probes, jobs, scenario, again=)`, `report(out)`. The probes: `rhost --probe` lines, all at one frame. The checkout itself is never changed.

**`tools/port/pb probe M` runs it for a module** (`mutants.py`) and keeps the reasons of the survivors in `tests/probes/M/mutants.py`. Alone: files from before batch 105.

## What is changed
| operator | change |
|---|---|
| constant | n → n + 1, n − 1 (0 → 1; beside `&` / `\|`: 2n, n − 1); a character the same; a data address → + 4; a float → × 1.001 and the other width (`0.9` / `0.9f`) |
| comparison | `<` → `<=`, `>`; `<=` → `<`, `>=`; … ; `==` ↔ `!=` |
| logic, half a condition | `&&` ↔ `\|\|`; either side alone |
| arithmetic | `+` ↔ `-`, `*` → `+`, `/` → `*`, `%` → `/`, `&` ↔ `\|`, `^` → `\|`, `<<` ↔ `>>`; the same for `+=` ..; `++` ↔ `--` |
| condition | of `if`, `while`, `for`, `?:` negated |
| unary | `!`, `~`, `-` left out |
| drop | an expression statement, a `break` / `continue` / `return` (not the last one) |

Left alone: retail code and import addresses (gate sites, callees, slots), a gate's argument count, array sizes, `case` labels, `static` data, `sizeof`, strings,
macros with `uintptr_t` (`W`, `AT` ..). Not made: another variable or an unrelated value in the same place (the changes above sit on the same operand).

A change that does not compile is dropped; one that gives the same machine code as the original (`same code`: no effect, proven by the compiler) or as another mutant (`same as another`) is not run.
A static helper or macro belongs to every retail function that reaches it: its probes are theirs.

## How it runs (`rhost --probe FILE --mutants LIST --mutant-part K/N`, `rh_mutants.h`)
- For each mutant its functions' probes until the first difference; the probe that caught last goes to the front.
- Retail's half of a probe runs once: its outcome is kept, then the port alone runs against it. That first run is also the baseline (`chf_mut` = 0: retail against port, then the port again); a probe
  that fails it is `BAD`, listed, not used. Every probe gets its baseline, also those no mutant needed.
- A pass looks only at the pages the kernel saw written (soft-dirty bits, `rh_state.c`), not at 207 MB: ~0.1 s a probe → a few ms; plain `--probe` runs too. Checked once a probe
  against a whole compare. On Windows: whole compares.
- **Fault, no return = caught**, with the reason in the results; an exit is an outcome like a return (caught unless retail exits with the same code). A fault or `rh_fatal` inside the mutant jumps back to the loop and the state is put back; a watch thread does the same after 0.5 s of
  processor time (20 s of clock). Retail's code and resources are read-only meanwhile, so that a runaway loop faults before it reaches rhost's data.
- After every catch the baseline runs again: if it no longer holds, the process ends (`damaged`) and the driver starts another. A process stuck outside the guard for 30 s ends itself.
- The processes share the list through files (`LIST.claims/mN`), each starting at another function. A mutant claimed without a result = `took its process down` (caught); if the claim says
  that a probe's own first run did it, `not run`.

## Reading a survivor
- Prove "missing probe": write it, `--again`: the mutant must be caught *and* the baseline hold. If the baseline does not, port and retail differ: a finding.
- "No effect" needs the reason from the code (bit already set, value only tested against 0, byte overwritten next).
- Common misses: a global that already holds the value at the frame (poke another one first); both halves of a condition always true together; bytes after the
  terminator all zero; malloc rounding a size away (stand in for it); a callee's arguments not hashed.

## Limits
- A stand-in for a callee that never returns (`__amsg_exit`) must not return: `noreturn` in `Fakes` (`probelib.py`), else retail itself writes through null after it.
- Writes outside retail's state (the port's own locals, the host's heap) are not compared, as in every shadow.
- Float code: a planted choice may move an x87 spill. The baseline shows it (probes `BAD`); none so far (`ailord.c`, batch 95: 702 of 702 equal).

## Measured (2026-12-22, 4 processes, the machine shared, load 30 .. 45)
| file | probes | mutants run | caught | survived | whole / runs |
|---|---|---|---|---|---|
| `crt_init.c` | 1343 | 1699 | 1574 | 125 (with 372 more probes: 32, none for want of a probe that can be written) | 317 s / 108 s |
| `crt_pure.c` | 2529 | 499 | 472 | 27 | 223 s / 137 s |
| `ailord.c` | 702 | 1538 | 1420 | 118 | ~7 min / 274 s |
