"""mutants.py — the bug step of `pb probe` (its default): every small change of the module's .c files (mutate.py, MUTATE.md) against its probes.

A change no probe notices must get a probe, or a line in tests/probes/<module>/mutants.py that says why nobody could notice it:
  NO_EFFECT = [("function", "its source line, stripped", "before", "after", "why"), ..]        one entry a change; the same change twice in a line: two entries
`pb probe` writes the ones still open as such entries, reason empty, to build/port/<module>/mutants/open.txt. An entry whose change is caught by now is refused too.

prepare / verdict: the interface of planted.py. whole(run, text) → what is wrong with one run, instead of the count of its probes."""
import collections, hashlib, json, os, re, shutil

import mutate, runs

JOBS = 4


def _known(m):
    """(file, {change: the digest of the probe line that caught it}) of earlier runs of the same sources and rhost: what that very probe still in the list caught needs no run"""
    p = os.path.join(runs.STATE, "mutants-kept", f"{m.name}-caught-{runs.digest(runs.ROOT, ('src', 'tools/rhost', 'tools/port/mutate.py'))[:16]}.json")
    return p, json.load(open(p)) if os.path.exists(p) else {}


def _line(l):
    return hashlib.sha1(l.encode()).hexdigest()[:16]


def _dir(m):
    return os.path.join(runs.STATE, m.name, "mutants")


def _gen(path, out, first):
    """mutate.gen, kept by what it depends on: some 1700 compiler runs a time"""
    dep = [path, os.path.join(runs.ROOT, "tools/rhost/build.sh"), mutate.__file__] + [os.path.join(runs.ROOT, f) for f in runs.files(runs.ROOT, "src") if f.endswith(".h")]
    h = hashlib.sha1(b"\0".join(open(p, "rb").read() for p in dep) + b"%d" % first).hexdigest()[:16]
    kept = os.path.join(runs.STATE, "mutants-kept", f"{os.path.basename(path)[:-2]}-{h}")
    if not os.path.exists(os.path.join(kept, "mutants.txt")):
        mutate.gen(path, kept + ".new", first=first)
        shutil.rmtree(kept, ignore_errors=True)
        os.rename(kept + ".new", kept)
    shutil.copytree(kept, out)
    return json.load(open(os.path.join(out, "mutants.json")))["mutants"]


def _small(m, tree):
    """rhost.exe links at 0x200000 and the game lies from 0x400000: the planted copy must fit between them beside everything else (2026-12-23: it
    ran 24 KB over, and the game's image overwrote rhost's constants: a crash at boot). The files that are not under test, built for size"""
    for p in runs.files(tree, "src"):
        if p.endswith(".c") and p not in m.sources:
            f = os.path.join(tree, p)
            text = open(f, "rb").read()
            open(f, "wb").write(b'#pragma GCC optimize ("Os")\n' + text)


def prepare(m, tree, probes, spec):
    _small(m, tree)
    d, n, lst = _dir(m), 0, ""
    for p in [p for p in m.sources if p.endswith(".c")]:
        out = os.path.join(d, os.path.basename(p)[:-2])
        ms = _gen(os.path.join(runs.ROOT, p), out, n)
        shutil.copyfile(os.path.join(out, os.path.basename(p)), os.path.join(tree, p))
        lst += open(os.path.join(out, "mutants.txt")).read()
        n += len(ms)
    lines = [probes.line(p) for p in probes.all]
    have, known = {_line(l) for l in lines}, _known(m)[1]
    kept = {k for k, l in known.items() if l in have}
    path = os.path.join(d, "mutants.txt")
    with open(path, "w") as f:
        f.writelines(l + "\n" for l in lst.splitlines() if l.split()[0] not in kept)
    with open(os.path.join(d, "kept.json"), "w") as f:
        json.dump(sorted(kept), f)
    os.makedirs(path + ".claims")
    if kept:
        print(f"{len(kept)} changes caught before by probes that are still there; {n} in all")
    return {k + 1: (lines, f"--mutants Z:{path} --mutant-part {k}/{JOBS}") for k in range(JOBS)}


def whole(r, text):
    return []                                                # a mutant may take its process down: what the others did not make up for, verdict finds


def verdict(m, spec, texts):
    d = _dir(m)
    res = mutate.collect(texts, os.path.join(d, "mutants.txt"))
    lines = [l for l in open(os.path.join(runs.STATE, m.name, f"{m.name}-bugs-1.txt")).read().split("\n") if l]
    path, known = _known(m)
    known.update({str(k): _line(lines[r["probe"]]) for k, r in res.items() if r["result"] == "caught" and r["probe"] is not None})
    with open(path, "w") as f:
        json.dump(known, f)
    kept = json.load(open(os.path.join(d, "kept.json")))
    res.update({int(k): dict(result="caught", probe=None, tried=0, why="before") for k in kept})
    n = sum(1 for _ in open(os.path.join(d, "..", f"{m.name}-bugs-1.txt")))
    left = set(range(n)) - {int(k) for t in texts for k in re.findall(r"^mutant-base (\d+) (?:ok|bad)$", t, re.M)}
    missed = [f"{len(left)} probes were never tried on the source as it is (the first: {min(left)}): `pb probe` again"] if left else []
    if not any(re.search(r"^mutants-done$", t, re.M) for t in texts):
        missed.append("no process came to the end of the list")
    missed += [f"a probe that port and retail do not agree on, or that breaks the process: {x}" for x in mutate.bad_probes(texts)]
    open_, caught, n = collections.defaultdict(list), 0, 0
    for p in [p for p in m.sources if p.endswith(".c")]:
        j = json.load(open(os.path.join(d, os.path.basename(p)[:-2], "mutants.json")))
        src = open(j["src"]).read().split("\n")
        for x in j["mutants"]:
            if x["status"] != "live":
                continue
            n += 1
            r = res[x["n"]]
            if r["result"] == "caught":
                caught += 1
            elif r["result"] == "not run":
                missed.append(f"change {x['n']} was not tried ({r['why'] or 'its process ended first'}): `pb probe` again")
            else:
                open_[(x["name"], src[x["line"] - 1].strip(), x["before"], x["after"])].append((p, x, r))
    said = collections.defaultdict(list)
    for *k, why in getattr(spec, "NO_EFFECT", ()):
        said[tuple(k)].append(why.strip())
    lines = []
    for k, xs in open_.items():
        why = said.pop(k, [])
        if len(why) == len(xs) and all(why):
            continue
        for p, x, r in xs:
            missed.append(f"{p}:{x['line']} {x['name']}: {x['before'][:80]!r} -> {x['after'][:80]!r}" + (" (no probe of its function)" if r["result"] == "noprobe" else f" ({r['tried']} probes)"))
            lines.append(repr((*k, "")) + ",\n")
    missed += [f"NO_EFFECT has {k[0]}: {k[2][:60]!r} -> {k[3][:60]!r}, which is caught or not there any more: take it out" for k in said]
    with open(os.path.join(d, "open.txt"), "w") as f:
        f.writelines(lines)
    if lines:
        print(f"{len(lines)} changes no probe notices: {os.path.join(d, 'open.txt')}")
    return caught, n, missed
