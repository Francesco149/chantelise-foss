"""checks.py — the static checks of a port module against the disassembly (`pb check`), and its gate rows (`pb rows`).

What a run would show late or never: a constant only one side has, a retail call the port lacks, a gate at no call, a wrong callee, a string
at the wrong call, an indirect call nobody counted, a gate row that is not depth - 4 x arguments. The module's registry file says under
`static` what the disassembly cannot: see tools/port/README.md."""
import json, os, re, struct, subprocess, sys

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path.insert(0, os.path.join(ROOT, "tools", "rhost"))
import portreg   # noqa: E402

EPHE = os.environ.get("CHF_EPHE", "/mnt/ephemeral/chantelise-foss")
STATIC_KEYS = {"args", "own", "com_args", "site_args", "pops", "tail", "indirect", "only_retail", "only_port", "raw_constants"}
STR = r"4df|4e|5[0-3]"                                      # where retail's constant data and strings are: 0x4df000 .. 0x53ffff


class Exe:
    """dwords of the user's exe, to read the constants its code names"""
    def __init__(self):
        self.b = open(os.path.join(EPHE, "game", "chantelise.unpacked.exe"), "rb").read()
        pe = struct.unpack_from("<I", self.b, 0x3C)[0]
        n, opt = struct.unpack_from("<H", self.b, pe + 6)[0], struct.unpack_from("<H", self.b, pe + 20)[0]
        self.s = [struct.unpack_from("<IIII", self.b, pe + 24 + opt + 40 * i + 8) for i in range(n)]

    def read(self, va, n):
        for size, rva, raw, off in self.s:
            if rva <= va - 0x400000 < rva + raw:
                return self.b[off + va - 0x400000 - rva:][:n]


def tool(*a):
    p = subprocess.run([sys.executable, *a], capture_output=True, text=True, cwd=ROOT)
    if p.returncode:
        raise SystemExit(f"{' '.join(a)}: {p.stderr[-400:]}")
    return p.stdout


def single(x):
    return struct.unpack("<f", struct.pack("<f", float(x)))[0]


def union(key):
    """callee facts hold for every module: `args` {VA: n}, `own` [VA], merged over the registry"""
    out = {}
    for m in portreg.modules():
        v = m.static.get(key, {})
        for k, n in (v.items() if isinstance(v, dict) else ((x, True) for x in v)):
            if out.setdefault(int(k, 16), n) != n:
                raise SystemExit(f"registry: {key} of {k} is {n} in {m.name} and {out[int(k, 16)]} elsewhere")
    return out


def bad_steal(f):
    """the first `steal` bytes run from a copy, with a jump back behind them: whole instructions, none that is relative to its place"""
    exe = os.path.join(EPHE, "game", "chantelise.unpacked.exe")
    t = subprocess.run(["objdump", "-d", "-w", "-M", "intel", f"--start-address={f.va:#x}", f"--stop-address={f.va + f.steal + 16:#x}", exe], capture_output=True, text=True, check=True).stdout
    ends, at = [], f.va
    for m in re.finditer(r"^\s*([0-9a-f]+):\t((?:[0-9a-f]{2} )+)\s*\t(\S+)", t, re.M):
        if at >= f.va + f.steal:
            break
        if m[3].startswith(("j", "call", "loop")):
            return [f"{f.name}: steal {f.steal} takes along a {m[3]} at 0x{m[1]}, which is relative to its place"]
        at = int(m[1], 16) + len(m[2].split())
        ends.append(at - f.va)
    ok = [n for n in ends if n >= 5]
    return [] if f.steal in ok else [f"{f.name}: steal {f.steal} ends inside an instruction (or is under 5); {next(iter(ok), 'more')} does not"]


def static(m):
    """→ (problems, gate rows [(site, fn, offset)] as the disassembly gives them)"""
    st, bad, rows = m.static, [], []
    if set(st) - STATIC_KEYS:
        return [f"static: unknown keys {sorted(set(st) - STATIC_KEYS)}"], []
    args, own, exe = union("args"), union("own"), Exe()
    for f in m.functions:
        if f.steal:
            bad += bad_steal(f)
    com = {int(k, 16): n for k, n in st.get("com_args", {}).items()}
    site_args = {int(k, 16): n for k, n in st.get("site_args", {}).items()}
    tail = {int(x, 16) for x in st.get("tail", [])}
    src = "".join(open(os.path.join(ROOT, p)).read() for p in m.sources if p.endswith(".c"))
    body = re.sub(r"/\*.*?\*/", "", src, flags=re.S)
    raw = {f.va: tool("tools/ida/show.py", hex(f.va), "--raw") for f in m.functions}
    # constants: every float / double retail loads against every float literal of the port
    retail, port = set(), {single(x) for x in re.findall(r"(?<![\w.])(\d+\.\d+)f", body)}
    for f in m.functions:
        for t in (tool("tools/ida/show.py", hex(f.va), "--asm"), tool("tools/ida/spdelta.py", hex(f.va))):
            for kind, a in re.findall(r"\b(flt|dbl)_(4[0-9A-F]{5})", t):
                b = exe.read(int(a, 16), 8 if kind == "dbl" else 4)
                if b:
                    retail.add(single(struct.unpack("<d" if kind == "dbl" else "<f", b)[0]))
    bits = set()                                            # constants retail stores or pushes as raw bits
    if st.get("raw_constants"):
        for t in raw.values():
            bits |= {struct.unpack("<f", bytes.fromhex(h.zfill(8))[::-1])[0] for h in re.findall(r"(?:push\s+|,)0x([0-9a-f]{7,8})\b", t)}
    near = lambda v, q: v in q or -v in q
    a = sorted(v for v in retail if not near(v, port) and v not in st.get("only_retail", []))
    b = sorted(v for v in port if v and not near(v, retail) and not near(v, bits) and v not in st.get("only_port", []))
    bad += [f"constants only retail has: {a}"] * bool(a) + [f"constants only the port has: {b}"] * bool(b)
    # calls: every retail call is a gate of the port, or one the port makes itself
    sites = {int(x, 16) for x in re.findall(r"\b(0x4[0-9a-f]{5})\b(?!u)", re.sub(r"RETAIL_STATIC\(0x[0-9a-f]+", "", body))}
    n_indirect, tails = 0, []
    for f in m.functions:
        depth = {int(x, 16): int(d, 16) for x, d in re.findall(r"^([0-9a-f]{8})\s+(0x[0-9a-f]+)\s",
                 tool("tools/ida/spdelta.py", hex(f.va), "--all", *portreg.spdelta_args(f.va)), re.M)}
        for x, t in ((int(x, 16), t) for x, t in re.findall(r"^\s*([0-9a-f]+):.*?call\s+(\S.*?)\s*$", raw[f.va], re.M)):
            t = int(t, 16) if re.fullmatch(r"0x[0-9a-f]+", t) else t
            if x in sites:
                w = re.search(r"0x%x\b(?!u),\s*0x(4[0-9a-f]{5})u" % x, body)
                if w and isinstance(t, int) and int(w[1], 16) != t:
                    bad.append(f"0x{x:x} calls 0x{t:x}, the port's gate 0x{w[1]}")
                n = site_args.get(x, args.get(t, 0) if isinstance(t, int) else com.get(x, 0))
                if x not in depth:
                    bad.append(f"0x{x:x}: spdelta gives no single depth (static.pops)")
                else:
                    rows.append((x, f.va, depth[x] - 4 * n))
                sites.discard(x)
            elif isinstance(t, str):
                n_indirect += 1
            elif t not in own:
                bad.append(f"retail's call 0x{x:x} -> 0x{t:x}: neither a gate nor in `own`")
        for x in sorted(tail & sites):                      # a tail jmp: the callee finds its arguments where this function's were
            if re.search(r"^\s*%x:.*\sjmp\s" % x, raw[f.va], re.M) and x in depth:
                tails.append((x, f.va, depth[x] - 4 - 4 * site_args.get(x, com.get(x, 0))))
                sites.discard(x)
    if sites:
        bad.append(f"gates of the port at no call: {[hex(x) for x in sorted(sites)]}")
    if n_indirect != st.get("indirect", 0):
        bad.append(f"indirect calls the port makes itself: {n_indirect}, recorded {st.get('indirect', 0)}")
    # which address goes to which call: the constants pushed before a site against those the port's statement names there
    plain, named = body, {}
    for n, v in re.findall(r"#define\s+(\w+)\s+(0x[0-9a-f]+u)\b", body):
        plain = re.sub(r"\b%s\b" % n, v, plain)
    for s in re.split(r"[;{}]", plain):
        at = [int(x, 16) for x in re.findall(r"\b0x(4[0-9a-f]{5})\b(?!u)", s)]
        if len(at) == 1:
            named.setdefault(at[0], set()).update(int(x, 16) for x in re.findall(r"\b0x((?:%s)[0-9a-f]{3,4})u\b" % STR, s) if len(x) == 6)
    for t in raw.values():
        pushed = set()
        for x, op, arg in re.findall(r"^\s*([0-9a-f]+):.*?\s(push|call|j\w+)\s+(\S+)", t, re.M):
            if op == "push":
                if re.fullmatch(r"0x(?:%s)[0-9a-f]{3,4}" % STR, arg) and len(arg) == 8:
                    pushed.add(int(arg, 16))
            elif op == "call":
                mine = named.get(int(x, 16), set())
                if pushed and mine and not mine & pushed:
                    bad.append(f"0x{x}: retail passes {[hex(v) for v in pushed]}, the port {[hex(v) for v in mine]}")
                pushed = set()
    return bad, rows + tails


def gate_rows(m, rows):
    """the registry's gate rows against the derived ones"""
    want, have = {(s, f): o for s, f, o in rows}, {(s, f): o for s, f, o, _ in m.gates}
    sign = lambda o: "none" if o is None else hex(o)
    return [f"gate 0x{k[0]:x} in 0x{k[1]:x}: registry {sign(have.get(k))}, disassembly {sign(want.get(k))}"
            for k in sorted(set(want) | set(have)) if want.get(k) != have.get(k)]


def write_rows(m, rows):
    """`pb rows M`: the derived rows into the registry file, nothing else of it touched"""
    p = os.path.join(portreg.DIR, m.name + ".json")
    s = open(p).read()
    note = {int(g[0], 16): f', {json.dumps(g[3], ensure_ascii=False)}' for g in json.loads(s)["gates"] if len(g) > 3}
    cell = [f'["0x{a:x}", "0x{f:x}", "{hex(o)}"{note.get(a, "")}]' for a, f, o in rows]
    new, n = re.subn(r'"gates": \[(?:\s*\[[^\[\]]*\],?)*\s*\]', lambda _: '"gates": [\n  ' + ",\n  ".join(", ".join(cell[i:i + 4]) for i in range(0, len(cell), 4)) + "\n ]", s)
    if n != 1:
        raise SystemExit(f"{p}: want one \"gates\": [..]")
    with open(p, "w") as f:
        f.write(new)
