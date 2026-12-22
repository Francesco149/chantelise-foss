"""land.py — `pb land`: commit gated modules with the evidence their runs give, or refuse. Nothing is taken from memory: every verdict is read
again from the runs' own logs, and every run must be of the worktree as it is now."""
import filecmp, glob, importlib, importlib.util, json, os, re, shutil, subprocess, sys, tempfile

import runs
import portreg
from runs import Run

COMPARED = ("src", "tests/host", "tools/rhost", "tools/port", "tests/scenarios")
DOCS = ("tools/rhost/README.md", "tools/port/README.md")


def refuse(why):
    sys.exit(f"{why}\nnothing committed")


def git(repo, *a):
    p = subprocess.run(["git", "-C", repo, "-c", f"core.hooksPath={repo}/tools/git-hooks", *a], capture_output=True, text=True)
    if p.returncode:
        raise RuntimeError(f"git {' '.join(a[:2])}: {(p.stderr + p.stdout)[-600:]}")
    return p.stdout


def changed(repo):
    return [l[3:] for l in git(repo, "status", "--short", "-uall").splitlines() if not l[3:].startswith(".claude/")]


def module_files(root, m):
    """all a module may bring: new files only (tools/port/README.md)"""
    return sorted(set(m.sources) | {f"tools/rhost/ports/{m.name}.json"} | set(runs.files(root, f"tests/probes/{m.name}")))


def copy(files, a, b):
    for f in files:
        os.makedirs(os.path.dirname(os.path.join(b, f)), exist_ok=True)
        shutil.copy2(os.path.join(a, f), os.path.join(b, f))


def differ(a, b, subs):
    fa, fb = (set(runs.files(x, *subs, skip=DOCS)) for x in (a, b))
    return sorted(fa ^ fb) + sorted(f for f in fa & fb if not filecmp.cmp(os.path.join(a, f), os.path.join(b, f), False))


def hooks(tree):
    q = "import sys, json; sys.path.insert(0, sys.argv[1] + '/tools/rhost'); import rhost; print(json.dumps([rhost.HYBRID_HOOKS, list(rhost.VERIFY_HOOKS.items())]))"
    return json.loads(subprocess.run([sys.executable, "-B", "-c", q, tree], capture_output=True, text=True, check=True).stdout)


STALE = "the worktree has changed since these runs: the list is theirs, not a proof"


def bugs_verdict(m, d, root):
    """the bug step's verdict, once its runs are known to be whole → (caught, planted, missed). Runs of an older state of the worktree are still read,
    so that what survived can be looked at after an edit; they prove nothing: `missed` ends with STALE"""
    stale, texts, digest, step = False, [], runs.probe_digest(m.name, root), importlib.import_module(d["step"])
    counted = lambda r, t: [] if (x := re.search(r"^probe-result compared=(\d+) diverge=\d+ skipped=(\d+)$", t, re.M)) and int(x[1]) + int(x[2]) == len(r["lines"]) else ["not all its probes ran"]
    for l in d["bugs"]:
        r = Run(l)
        t = "".join(r.texts().values()) if r.d else ""
        bad = [w for w, x in (("never run", not r.d), ("not finished", r.d and r.rc not in ("0", "1")), ("of another state of the worktree", r.d and r["digest"] != digest),
                              ("stopped by a FATAL", "FATAL" in t)) if x] or getattr(step, "whole", counted)(r, t)
        if bad and bad != ["of another state of the worktree"]:
            return 0, 0, [f"{l}: {', '.join(bad)}"]
        stale |= bool(bad)
        texts.append(t)
    p = os.path.join(root, "tests", "probes", m.name, d["step"] + ".py")
    spec = None
    if os.path.exists(p):
        s = importlib.util.spec_from_file_location(f"bugs_{m.name}", p)
        spec = importlib.util.module_from_spec(s)
        s.loader.exec_module(spec)
    n, of, missed = step.verdict(m, spec, texts)
    return n, of, missed + [STALE] * stale


def evidence(m, root):
    """→ (["crt_isctype: 88 probes, 0 divergences", ..], {placeholder: text}); refuses when a run is not clean or a function was never compared"""
    digest, probes = runs.tree_digest(root), runs.probe_digest(m.name, root)
    p = os.path.join(runs.STATE, f"check-{m.name}.json")
    c = json.load(open(p)) if os.path.exists(p) else refuse(f"{m.name}: `pb check` was never run")
    if c["digest"] != digest or c["problems"]:
        refuse(f"{m.name}: `pb check`: " + ("; ".join(c["problems"][:5]) or "the worktree has changed since"))
    p = os.path.join(runs.STATE, f"probe-{m.name}.json")
    d = json.load(open(p)) if os.path.exists(p) else None
    shadows, bad = [], []
    for f in sorted(glob.glob(os.path.join(runs.STATE, "runs", f"{m.name}-shadow-*.json"))):
        r = Run(os.path.basename(f)[:-5])
        if r["digest"] != digest:
            print(f"{r.label}: of another state of the worktree, not used")
            continue
        bad += runs.cut_clean(r) if r["cut"] else runs.clean(r)
        shadows.append(r)
    if not d and not shadows:
        refuse(f"{m.name}: neither probed nor shadowed")
    values = {"probes": "0", "bugs": "none"}
    probed, replaced = [], [Run("gate")]
    if d:
        probed = [Run(l) for l in d["probes"]]
        for r in probed:
            bad += runs.probes_clean(r, probes)
        short = Run(d["hybrid"])
        bad += runs.clean(short, probes)
        replaced.append(short)
        n, of, missed = bugs_verdict(m, d, root) if d["bugs"] else (0, 0, ["no bugs were planted"])
        bad += [f"planted bug not caught, {x}" for x in missed]
        values.update(probes=f"{sum(len(r['lines']) for r in probed):,}", bugs=f"{of} planted bugs, {n} caught" + (f", {of - n} without effect (each looked at)" if n < of else ""))
    if bad:
        refuse("\n".join(f"{m.name}: {x}" for x in bad))
    tot = {}
    for r in shadows:
        for t in r.texts().values():
            for n, dv, k in re.findall(r"^hook-result shadow (\w+) calls=\d+ diverge=(\d+) skipped=\d+ compared=(\d+)", t, re.M):
                x = tot.setdefault(n, [0, 0])
                x[0] += int(k)
                x[1] += int(dv)
    said, calls = [], None
    for f in m.functions:
        n = sum(v == f.va for r in probed for v in r["lines"])
        k, dv = tot.get(f.name, (0, 0))
        if dv:
            refuse(f"{f.name}: {dv} divergences")
        if n or k:
            said.append(f"{f.name}: " + ", ".join([f"{k} compares"] * bool(k) + [f"{n} probes"] * bool(n)) + ", 0 divergences")
            values[f.name] = str(k or n)
        elif f.replace_only:                                  # what opens files or devices cannot run twice: its replaced calls are the evidence
            if calls is None:
                calls = "".join(t for r in replaced for t in r.texts().values())
            c = sum(map(int, re.findall(rf"^hook-result replace {f.name} calls=(\d+)", calls, re.M)))
            if not c:
                refuse(f"{f.name}: replace only, and never called")
            said.append(f"{f.name}: replace only ({f.replace_only}), {c} calls")
        else:
            refuse(f"{f.name}: UNVERIFIED (never compared)")
    where = [f"{d['scenario']}"] * bool(d) + [r["scenario"] for r in shadows]
    values["scenarios"] = ", ".join(dict.fromkeys(where))
    return said, values


def docs(repo, items, gate, drawn):
    """the docs with every module's lines in → {path: text}; refuses on an anchor that is not there exactly once"""
    T = {p: open(os.path.join(repo, p)).read() for p in ("tools/rhost/README.md", "docs/PROGRESS.md", "docs/FRONT.md")}
    for m, n, L, _, values in items:
        fns = ", ".join(f"`{f.name}` `0x{f.va:x}`" for f in m.functions)
        entry = ", ".join(f"`{f.name}`" for f in m.functions if f.entry)
        row = f"| batch {n} | {fns} (`{next(p for p in m.sources if p.endswith('.c'))}`{'; ' + entry + ' `.entry`' if entry else ''}) | `run_gen` / `post_gen` | {L['note']} |"
        t = T["tools/rhost/README.md"].split("\n")
        at = [k for k, l in enumerate(t) if l.startswith("| batch ")]
        if not at:
            refuse("tools/rhost/README.md: no `| batch ` row to put the module's after")
        t.insert(at[-1] + 1, row)
        T["tools/rhost/README.md"] = "\n".join(t)
        put = {**values, "gate": gate, "streams": drawn}
        said = re.sub(r"\{(\w+)\}", lambda x: put[x[1]] if x[1] in put else refuse(f"{m.name}: land.json progress: {x[0]} is not known"), L["progress"])
        T["docs/PROGRESS.md"] = T["docs/PROGRESS.md"].rstrip("\n") + f"\n- Batch {n}: {said}\n"
        if L.get("front"):
            old, new = L["front"]
            if T["docs/FRONT.md"].count(old) != 1:
                refuse(f"{m.name}: land.json front: its text is {T['docs/FRONT.md'].count(old)} times in docs/FRONT.md")
            T["docs/FRONT.md"] = T["docs/FRONT.md"].replace(old, new)
    return T


def commit(repo, paths, *message):
    """exactly these paths, or none: a refused commit leaves the checkout as it was"""
    try:
        git(repo, "add", "--", *paths)
        git(repo, "commit", "-q", *[x for t in message for x in ("-m", t)], "--", *paths)
    except RuntimeError as e:
        git(repo, "reset", "-q", "--", *paths)
        for p in paths:
            if git(repo, "ls-tree", "HEAD", "--", p):
                git(repo, "checkout", "-q", "HEAD", "--", p)
            else:
                os.remove(os.path.join(repo, p))
        sys.exit(f"{e}\nthis commit was taken back; the ones before it stay")


def cmd_land(a):
    repo, tree = os.path.realpath(a.into), os.path.realpath(a.source)
    if repo == tree:
        refuse("--from is the checkout that would get the commits")
    if not re.fullmatch(r"[^<>\n]+ <\S+@\S+>", os.environ.get("CHF_AI_COAUTHOR", "")):
        refuse("CHF_AI_COAUTHOR is not set: the trailer names the model that did the work")
    runs.use(tree)
    mods = {m.name: m for m in portreg.modules()}
    if set(a.modules) - set(mods):
        refuse(f"{tree} has no module {sorted(set(a.modules) - set(mods))}")
    bad, gate, drawn = runs.gate_verdict()
    if bad:
        refuse("the gate has not passed:\n" + "\n".join(bad))
    print(f"gate {gate}, drawing streams equal: {drawn}")
    table = [int(x) for x in re.findall(r"^\| batch (\d+) \|", open(os.path.join(repo, "tools/rhost/README.md")).read(), re.M)]
    items = []
    for k, name in enumerate(a.modules):
        p = os.path.join(tree, "tests", "probes", name, "land.json")
        L = json.load(open(p)) if os.path.exists(p) else refuse(f"{p} is missing")
        said, values = evidence(mods[name], tree)
        items.append((mods[name], (a.batch or max(table, default=0) + 1) + k, L, said, values))
        print(f"{name}: {values['probes']} probes, {values['bugs']}; {len(said)} functions verified")
    if changed(repo):
        refuse(f"{repo} is not clean: {changed(repo)[:5]}")
    subs = COMPARED + tuple(f"tests/probes/{n}" for n in a.modules)
    head = git(repo, "rev-parse", "HEAD").strip()
    with tempfile.TemporaryDirectory(prefix="dry-", dir=runs.STATE) as tmp:      # a fresh clone + the modules' files must be the gated tree
        dry = os.path.join(tmp, "repo")
        git("/", "clone", "-q", "--no-hardlinks", repo, dry)
        for m, *_ in items:
            copy(module_files(tree, m), tree, dry)
        d = differ(dry, tree, subs)
        if d:
            refuse(f"{repo} + the modules' files is not the gated tree: {d[:12]}{' ..' if len(d) > 12 else ''}\n"
                   "(a module brings new files only; what else changed must be on the branch first, then gate again)")
        if hooks(dry) != hooks(tree):
            refuse("the hook lists differ from the gated tree's")
        text = docs(repo, items, gate, drawn)                 # the docs' anchors, before anything is committed
        if a.dry_run:
            print("dry run: would land " + ", ".join(f"{m.name} as batch {n}" for m, n, *_ in items))
            return 0
        if changed(repo) or git(repo, "rev-parse", "HEAD").strip() != head:
            refuse(f"{repo} changed meanwhile")
        for m, n, L, said, values in items:
            files = module_files(tree, m)
            copy(files, tree, repo)
            files = [f for f in files if f in changed(repo)]
            if not files:
                refuse(f"{m.name}: all of it is in {repo} already")
            fns = ", ".join(("FUN_00" if not k else "_00") + f"{f.va:x}" for k, f in enumerate(m.functions))
            commit(repo, files, f"port: standalone loop batch {n} — {m.title}", f"{next(p for p in m.sources if p.endswith('.c'))}: {fns}. {L['body']}",
                   f"rhost shadow: {'; '.join(said)} ({values['scenarios']}); {values['bugs']}; replace: corpus --check --hybrid {gate} PASS (wine headless), "
                   f"drawing streams equal ({drawn})")
        print("the checkout = the gated tree" if not differ(repo, dry, subs) else "THE CHECKOUT DIFFERS FROM THE GATED TREE")
    paths = [p for p, t in text.items() if t != open(os.path.join(repo, p)).read()]
    for p in paths:
        with open(os.path.join(repo, p), "w") as f:
            f.write(text[p])
    commit(repo, paths, f"docs: batch{'es' if len(items) > 1 else ''} {', '.join(str(n) for _, n, *_ in items)} evidence")
    print(git(repo, "log", "-n", str(len(items) + 1), "--format=%h %s"), end="")
    return 0
