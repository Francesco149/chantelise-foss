"""runs.py — how pb starts, remembers and judges a corpus run.

State = build/port/ of this worktree: runs/<label>.json {job, digest, ..}, so the labels of two worktrees never meet. A run's directory is the one
its own job's log names. `digest` = everything that decides its result (sources, rhost, scenarios, probe files): when it is not the
worktree's any more, the run proves nothing about it."""
import contextlib, fcntl, glob, hashlib, json, os, re, shutil, subprocess, sys, time

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
sys.path[:0] = [os.path.join(ROOT, "tools", "rhost"), os.path.join(ROOT, "tools")]
import job       # noqa: E402  tools/job.py
import portreg   # noqa: E402

EPHE = os.environ.get("CHF_EPHE", "/mnt/ephemeral/chantelise-foss")
CAP = os.environ.get("CAP_RUN", "/opt/src/nix-lab/utils/cap-run.sh")
STATE = os.path.join(ROOT, "build", "port")
SHARED = os.path.join(EPHE, "port")
FAILED = re.compile(r"FATAL|DIVERGE|diverge=[1-9]")
PENDING = 75


def use(root):
    """judge another worktree's runs (land --from)"""
    global ROOT, STATE
    ROOT, STATE = root, os.path.join(root, "build", "port")
    portreg.DIR = os.path.join(root, "tools", "rhost", "ports")


def files(root, *subs, skip=()):
    out = []
    for sub in subs:
        p = os.path.join(root, sub)
        if os.path.isfile(p):
            out.append(sub)
        for d, dirs, fs in os.walk(p, followlinks=True):
            dirs[:] = sorted(x for x in dirs if x != "__pycache__")
            out += [os.path.relpath(os.path.join(d, f), root) for f in fs]
    return sorted(f for f in out if f not in skip and not f.endswith(".pyc"))


def digest(root, subs, skip=()):
    h = hashlib.sha256()
    for f in files(root, *subs, skip=skip):
        h.update(f.encode() + b"\0" + hashlib.sha256(open(os.path.join(root, f), "rb").read()).digest())
    return h.hexdigest()[:16]


BUILD_INPUTS = ("src", "tests/host", "tools/rhost", "tests/scenarios", "flake.nix", "flake.lock")


def tree_digest(root=None):
    """what a full gate depends on"""
    return digest(root or ROOT, BUILD_INPUTS, skip=("tools/rhost/README.md",))


def probe_digest(name, root=None):
    """… and what a module's probes depend on besides"""
    root = root or ROOT
    other = [f"tools/port/{f}" for f in ("README.md", "MUTATE.md", "BRIEF.md", "sweep.sh", "gate.sh", "pb", "land.py", "runs.py", "checks.py")]
    return tree_digest(root) + "-" + digest(root, (f"tests/probes/{name}", "tools/port"), skip=(*other, f"tests/probes/{name}/land.json", f"tests/probes/{name}/mutants.py"))      # mutants.py: reasons, read by the verdict only


def core_digest(root=None):
    """what the drawing stream of a pure retail run depends on: the scenarios and rhost without its hooks and port objects"""
    root = root or ROOT
    skip = {f"tools/rhost/{f}" for f in ("README.md", "rh_hooks.c", "rh_mutants.h", "rh_sa.c", "rh_state.c", "rh_snap.c", "rh_live.c", "softdirty.c", "build.sh", "rhost.py", "portreg.py",
                                         "check_gates.py", "check_eax.py", "streams.py")}
    skip |= {f for f in files(root, "tools/rhost/ports", "tools/rhost/win")}
    return digest(root, ("tools/rhost", "tests/scenarios", "flake.lock"), skip=skip)


def capped(mem, *argv):
    return ["nice", "-n", "12", CAP, "-m", str(mem), "--", *argv]


# ---- the build: rhost.exe is of these sources, by content (a copied file may keep an old time) ----
def exe_sha():
    p = os.path.join(ROOT, "build", "rhost", "rhost.exe")
    return hashlib.sha256(open(p, "rb").read()).hexdigest() if os.path.exists(p) else ""


def built():
    import rhost
    p = os.path.join(STATE, "built.json")
    return not rhost.stale() and os.path.exists(p) and json.load(open(p)) == {"digest": tree_digest(), "exe": exe_sha()}


def record_build(before):
    """after a build that ended with 0; `before` = tree_digest() at its start"""
    if tree_digest() != before:
        raise SystemExit("the sources changed during the build: again")
    with open(os.path.join(STATE, "built.json"), "w") as f:
        json.dump({"digest": before, "exe": exe_sha()}, f)


# ---- room: other projects use this machine ----
def free_mb():
    """what we may still take: the project's own limit (tools/job.py: one slice for all its runs) and 4 GB always left to the others"""
    return job.slice_free_mb()


def idle_percent(span=2.0):
    def cpu():
        v = [int(x) for x in open("/proc/stat").readline().split()[1:9]]
        return v[3] + v[4], sum(v)
    a = cpu()
    time.sleep(span)
    b = cpu()
    return 100 * (b[0] - a[0]) // max(1, b[1] - a[1])


def wait_room(idle, mb, seconds=200):
    end = time.time() + seconds
    while not (free_mb() >= mb and idle_percent() >= idle):
        if time.time() > end:
            raise SystemExit(f"no room: want {mb} MB and {idle}% idle, have {free_mb()} MB, {idle_percent()}%. Nothing started")
        time.sleep(3)


def _alive(h):
    if time.time() - h["t"] < 420 and not h["jobs"]:          # still building
        return os.path.exists(f"/proc/{h['pid']}")
    return any(not os.path.exists(os.path.join(EPHE, "jobs", j, "rc")) and _running(j) for j in h["jobs"])


def _running(j):
    try:
        return job.state(j) == "running"
    except SystemExit:
        return False


def turn(who, seconds):
    """the bug steps of all worktrees take turns: 4 processes of ~1 GB and 1700 compiler runs each (2026-12-22: three at once filled the machine). A second one
    only when the project's memory (9 GB, tools/job.py) has room for it. → True, or False when it is not our turn after `seconds`"""
    end = time.time() + seconds
    while True:
        with lock("turn", shared=True):
            p = os.path.join(SHARED, "turn.json")
            hs = [h for h in (json.load(open(p)) if os.path.exists(p) else []) if h["who"] != who and _alive(h)]
            mine = not hs or (len(hs) < 2 and all(h["jobs"] and time.time() - h["t"] > 60 for h in hs) and free_mb() >= 5000)
            if mine:
                hs.append({"who": who, "pid": os.getpid(), "t": time.time(), "jobs": []})
            with open(p + ".tmp", "w") as f:
                json.dump(hs, f)
            os.replace(p + ".tmp", p)
        if mine:
            return True
        if time.time() > end:
            print("waiting for its turn behind " + ", ".join(h["who"] for h in hs))
            return False
        time.sleep(5)


def turn_jobs(who, jobs):
    with lock("turn", shared=True):
        p = os.path.join(SHARED, "turn.json")
        hs = json.load(open(p))
        for h in hs:
            if h["who"] == who:
                h.update(jobs=jobs, t=time.time())
        with open(p + ".tmp", "w") as f:
            json.dump(hs, f)
        os.replace(p + ".tmp", p)


# ---- a run ----
class Run:
    def __init__(self, label, state=None, path=None):
        self.label, self.path = label, path or os.path.join(state or STATE, "runs", label + ".json")
        self.d = json.load(open(self.path)) if os.path.exists(self.path) else None

    def __getitem__(self, k):
        return self.d[k]

    @property
    def jobdir(self):
        """the job's directory, or what keep() put aside of it: tools/job drops finished jobs after three days"""
        kept = os.path.join(self.path[:-5] + ".job", self.d["job"])
        return kept if os.path.exists(kept) else os.path.join(EPHE, "jobs", self.d["job"])

    def keep(self):
        """rc and log of the finished job, next to the run's record"""
        src, kept = os.path.join(EPHE, "jobs", self.d["job"]), os.path.join(self.path[:-5] + ".job", self.d["job"])
        if os.path.exists(os.path.join(src, "rc")) and not os.path.exists(kept):
            tmp = kept + f".{os.getpid()}"
            os.makedirs(tmp)
            for f in ("log", "rc"):
                shutil.copy2(os.path.join(src, f), tmp)
            try:
                os.rename(tmp, kept)
            except OSError:                                   # another worktree waiting for the same pure run was first
                shutil.rmtree(tmp)

    @property
    def rc(self):
        """'0' .. , None while it runs, 'lost' when its process went without an exit code"""
        p = os.path.join(self.jobdir, "rc")
        if os.path.exists(p):
            return open(p).read().strip()
        try:
            return None if job.state(self.d["job"]) == "running" else "lost"
        except SystemExit:
            return "lost"

    @property
    def log(self):
        p = os.path.join(self.jobdir, "log")
        return open(p, errors="replace").read() if os.path.exists(p) else ""

    @property
    def dir(self):
        """the run directory its job's log names: at its start, and again at its end"""
        named = re.findall(r"^\[wine batch \S+ .*→ (/\S+?)\]$", self.log, re.M)
        if len(set(named)) > 1:
            raise SystemExit(f"{self.label}: its log names several run directories: {sorted(set(named))}")
        return named[-1] if named else None

    def texts(self):
        return {f.split("/")[-2]: open(f, errors="replace").read() for f in sorted(glob.glob((self.dir or "/nonexistent") + "/*/rhost.log"))}

    def failures(self):
        return [f"{s}: {l[:260]}" for s, t in self.texts().items() for l in t.splitlines() if FAILED.search(l)]

    def progress(self):
        t = self.texts().values()
        return f"{self.label}: {'rc ' + self.rc if self.rc else 'running'}, {sum('RESULT status=ok' in x for x in t)} ok / {len(t)} started / {len(self.failures())} failure lines"


def start(label, args, mem, digest, tree=ROOT, path=None, **more):
    """a `corpus --check` run, detached through tools/job under the memory cap → Run"""
    old = Run(label, path=path)
    if old.d and old.rc is None:
        raise SystemExit(f"{label} is still running (job {old['job']}): `pb wait`, or `tools/job stop {old['job']}`")
    env = dict(os.environ)
    own = os.path.join(EPHE, "wineprefix-headless-b")
    if os.path.isdir(own):
        env.setdefault("RHOST_WINEPREFIX_HL", own)
    argv = capped(mem, sys.executable, "tools/rhost/rhost.py", "corpus", "--check", *args, "--target", "wine", "--headless", "--wine-timeout", "14400")
    for _ in range(40):                                       # job ids: the second + our pid
        try:
            jid = job.start(argv, label=f"pb {os.path.basename(ROOT)}: {label}", env=env, cwd=tree)
            break
        except FileExistsError:
            time.sleep(0.3)
    else:
        raise SystemExit(f"{label}: no job id")
    p = old.path
    os.makedirs(os.path.dirname(p), exist_ok=True)
    shutil.rmtree(p[:-5] + ".job", ignore_errors=True)
    with open(p, "w") as f:
        json.dump({"job": jid, "digest": digest, "args": args, "t0": time.time(), "worktree": ROOT, **more}, f, indent=1)
    print(f"started {label}: job {jid}", flush=True)
    return Run(label, path=path)


def wait(runs, budget):
    """until all have ended or BUDGET s are over → the ones still running"""
    end, left = time.time() + budget, list(runs)
    while True:
        for r in [r for r in left if r.rc is not None]:
            left.remove(r)
            r.keep()
            at = os.path.getmtime(os.path.join(r.jobdir, "rc")) if r.rc != "lost" else time.time()
            print(f"ended {r.label}: rc {r.rc}, {at - r['t0']:.0f} s", flush=True)
        if not left or time.time() > end:
            return left
        time.sleep(1)


# ---- verdicts: [] = clean ----
def clean(r, digest=None):
    """rc 0, no FATAL / divergence anywhere in its logs, and of the state of the worktree that is judged"""
    if not r.d:
        return [f"{r.label}: never run"]
    if r.rc is None:
        return [f"{r.label}: still running"]
    out = [f"{r.label}: rc {r.rc}"] if r.rc != "0" else []
    if digest and r["digest"] != digest:
        out.append(f"{r.label}: the worktree has changed since this run")
    if r.rc != "lost" and not (r.dir and r.texts()):
        out.append(f"{r.label}: no run directory")
    return out + [f"{r.label}: {x}" for x in r.failures()[:12]]


def cut_clean(r, digest=None):
    """a shadow run stopped at a frame (--frames): its end state is no scenario's, its comparisons count"""
    out = [x for x in clean(r, digest) if x != f"{r.label}: rc 1"]
    for s, t in r.texts().items() if r.d and r.rc is not None else ():
        if not re.search(r"^RESULT status=ok", t, re.M) or not re.search(r"hook-result shadow \w+ calls=\d+ diverge=0 skipped=\d+ compared=[1-9]", t):
            out.append(f"{r.label}: {s}: not finished, or nothing compared")
    return out


def probes_clean(r, digest=None):
    out = clean(r, digest)
    if r.d and r.rc is not None and not out:
        n = len(r["lines"])
        if not any(f"probe-result compared={n} diverge=0 skipped=0\n" in t for t in r.texts().values()):
            out.append(f"{r.label}: not all of its {n} probes were compared: " + "; ".join(l for t in r.texts().values() for l in re.findall(r"^probe-(?:result .*)", t, re.M)))
    if out and r.d and r.rc is not None:                      # died on the way: at which probe
        for t in r.texts().values():
            died = [] if re.search(r"^probe-result ", t, re.M) else re.findall(r"^(exception .*)\n(exception in probe .*)", t, re.M)
            out += [f"{r.label}: {x[:300]}" for x in (died[-1] if died else ())]
    return out


def corpus_line(r):
    m = re.findall(r"^CORPUS CHECK(?: --hybrid)? wine-headless: (\d+)/(\d+) PASS", r.log, re.M)
    return (int(m[-1][0]), int(m[-1][1])) if m else (0, -1)


def scenarios():
    return len(glob.glob(os.path.join(ROOT, "tests", "scenarios", "*", "trace.jsonl")))


def pure_run():
    return Run("pure", path=os.path.join(SHARED, f"pure-{core_digest()}.json"))


def streams(pure, full):
    """every device call's running hash, the pure run's samples against the gated run's → (problems, text)"""
    p = subprocess.run([sys.executable, os.path.join(ROOT, "tools", "rhost", "streams.py"), pure.dir or "-", full.dir or "-"], capture_output=True, text=True)
    m = re.search(r"^total (\d+) samples / (\d+) scenarios: all equal$", p.stdout, re.M)
    if p.returncode or not m or int(m[2]) != len(pure.texts()) or not int(m[1]):          # streams.py itself refuses a missing sample
        return ["drawing streams: " + (p.stdout[-900:] + p.stderr[-300:]).strip()], ""
    return [], f"{m[1]} samples / {m[2]} scenarios"


def gate_verdict():
    """→ (problems, "34/34", "4646 samples / 34 scenarios")"""
    full, pure = Run("gate"), pure_run()
    bad = clean(full, tree_digest())
    n, of = corpus_line(full) if full.d else (0, -1)
    if n != of or of != scenarios() or "--hybrid" not in (full["args"] if full.d else ()):
        bad.append(f"gate: {n}/{of} PASS, want {scenarios()}/{scenarios()} replaced")
    p = clean(pure)
    if not p and corpus_line(pure) != (scenarios(), scenarios()):
        p.append(f"pure: {corpus_line(pure)}")
    if bad or p:
        return bad + p, "", ""
    s, text = streams(pure, full)
    return s, f"{n}/{of}", text


@contextlib.contextmanager
def lock(name, shared=False):
    d = SHARED if shared else STATE
    os.makedirs(d, exist_ok=True)
    with open(os.path.join(d, f".{name}.lock"), "w") as f:
        fcntl.flock(f, fcntl.LOCK_EX)
        yield
