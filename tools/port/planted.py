"""planted.py — the planted-bug step of `pb probe`: do the probes see a wrong port?

tests/probes/<module>/planted.py lists BUGS = [(right text, wrong text, va[, "all"]), ..]: each text once in the module's sources. All go into
one build of a copied tree, every one behind `MUT == k`, a dword its probe lines set, so one run tries them all: every probe of the bug's
function, a sample of 300 when there are more ("all": no sample, for a bug few of them see). A wrong text may use BUG (0 / 1) as a term instead.

Any other step can take its place (`pb probe --bugs NAME` = tools/port/NAME.py) with the same two functions:
  prepare(m, tree, probes, spec) → {run label: [probe lines]}     edits the sources of the copied tree, before it is built
  verdict(m, spec, texts) → (n caught, n planted, [what was missed])        texts: the runs' rhost.log
"""
import os, random, re

from probelib import MUT, i

SAMPLE = 300   # 2026-12-22: at 110 the one probe on crt_cvtdate's midnight was left out and its bug went unseen


def _switch(s, k, right, wrong):
    """s with `right` replaced by an expression that is `wrong` while MUT == k; only one operand or operator may differ"""
    if "BUG" in wrong:
        return s.replace(right, wrong.replace("BUG", f"(MUT == {k})"))
    h = t = 0
    word = lambda c: c.isalnum() or c in "_."
    while h < min(len(right), len(wrong)) and right[h] == wrong[h]:
        h += 1
    while h and word(right[h - 1]):
        h -= 1
    while t < min(len(right), len(wrong)) - h and right[-1 - t] == wrong[-1 - t]:
        t += 1
    while t and word(right[len(right) - t]):
        t -= 1
    x, y = right[h:len(right) - t], wrong[h:len(wrong) - t]
    if right[h - 1:h] == "'" == right[h + 1:h + 2]:                                   # a character constant
        h, t, x, y = h - 1, t - 1, right[h - 1:h + 2], wrong[h - 1:h + 2]
    if not (re.fullmatch(r"-?[\w.]+|'.'", x) and re.fullmatch(r"-?[\w.]+|'.'", y)):
        raise SystemExit(f"planted bug {k}: {x!r} -> {y!r} is no single operand: write it with BUG")
    return s.replace(right, right[:h] + f"(MUT == {k} ? {y} : {x})" + right[len(right) - t:])


def prepare(m, tree, probes, spec):
    paths = [os.path.join(tree, p) for p in m.sources if p.endswith(".c")]
    text = {p: open(p).read() for p in paths}
    lines = {"a": [], "b": [], "c": []}
    for k, (right, wrong, va, *how) in enumerate(spec.BUGS, 1):
        at = [p for p in paths if right in text[p]]
        if right == wrong or len(at) != 1 or text[at[0]].count(right) != 1:
            raise SystemExit(f"planted bug {k}: {right!r} must be once in {m.sources} and differ from its replacement")
        text[at[0]] = _switch(text[at[0]], k, right, wrong)
        mine = [p for p in probes.all if p[0] == va]
        if not mine:
            raise SystemExit(f"planted bug {k}: no probe of 0x{va:x}")
        if len(mine) > SAMPLE and "all" not in how:
            mine = random.Random(f"{va:x} {k}").sample(mine, SAMPLE)      # its own seed: another bug or probe more does not move it
        lines["abc"[k % 3]] += [probes.line(p, {MUT: i(k)}.items()) for p in mine]
    for p, s in text.items():
        end = [e.end() for e in re.finditer(r"^#include .*\n", s, re.M)][-1]
        with open(p, "w") as f:
            f.write(s[:end] + f"#define MUT (*(volatile int32_t *)(uintptr_t)0x{MUT:x}u)\n" + s[end:])
    return {k: v for k, v in lines.items() if v}


def verdict(m, spec, texts):
    seen = {int(x, 16) for t in texts for x in re.findall(r"^probe DIVERGE .*\b%x=(\w+)" % MUT, t, re.M)}
    n = len(spec.BUGS)
    return len(seen & set(range(1, n + 1))), n, [f"{k}: {spec.BUGS[k - 1][0]!r} -> {spec.BUGS[k - 1][1]!r}" for k in range(1, n + 1) if k not in seen]
