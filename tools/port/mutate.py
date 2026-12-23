#!/usr/bin/env python3
"""mutate.py — do the probes of a port file notice every small change to it? (tools/port/MUTATE.md)

    mutate.py SRC.c [-o DIR]                    the mutated copy + mutants.json, nothing run
    mutate.py SRC.c --probe FILE [FILE..]       … built and run under rhost, then the report (~minutes: under tools/job)
    mutate.py --again DIR --probe FILE [FILE..] that run's survivors against new probes, added to its results
    mutate.py --report DIR [--all]              the report of a run again

Every change ("mutant") is planted in one copy of the source, active only while the dword chf_mut (rh_mutants.h) is its number; 0 = the source as it is.
Importable: gen(src, out) → the mutants; run(out, probes) → the results; report(out) → the text."""
import argparse, bisect, collections, concurrent.futures as cf, hashlib, json, os, re, shlex, shutil, subprocess, sys, time

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
EPHE = os.environ.get("CHF_EPHE", "/mnt/ephemeral/chantelise-foss")
CAP = "/opt/src/nix-lab/utils/cap-run.sh"
CC = os.environ.get("RHOST_CC", "i686-w64-mingw32-gcc")
TEXT = (0x401000, 0x4d1278)                          # retail's code and import slots: gate sites and callees, left alone
DATA = (0x4d1278, 0x9ec0000)                         # .rdata .. .bss: an address there moves by a dword

TOK = re.compile(r"""(?P<ws>\s+|\\\n)|(?P<com>/\*.*?\*/|//[^\n]*)|(?P<pp>^[ \t]*\#(?:\\\n|/\*.*?\*/|[^\n])*)|(?P<str>"(?:\\.|[^"\\])*")|(?P<chr>'(?:\\.|[^'\\])+')
 |(?P<num>0[xX][0-9a-fA-F]+[uUlL]*|(?:\d+\.\d*|\.\d+|\d+(?=[eE]))(?:[eE][-+]?\d+)?[fFlL]?|\d+[uUlL]*)|(?P<id>[A-Za-z_]\w*)
 |(?P<op><<=|>>=|\.\.\.|->|\+\+|--|<<|>>|<=|>=|==|!=|&&|\|\||[-+*/%&|^]=|[-+*/%&|^~!<>=?:;,.(){}\[\]\#])""", re.S | re.M | re.X)
T = collections.namedtuple("T", "k t s e")
PREC = {"*": 10, "/": 10, "%": 10, "+": 9, "-": 9, "<<": 8, ">>": 8, "<": 7, ">": 7, "<=": 7, ">=": 7, "==": 6, "!=": 6, "&": 5, "^": 4, "|": 3, "&&": 2, "||": 1}
ASSIGN = {"=", "+=", "-=", "*=", "/=", "%=", "&=", "|=", "^=", "<<=", ">>="}
KEYWORD = {"return", "case", "else", "do", "goto", "if", "while", "for", "switch", "break", "continue", "default", "sizeof"}
TYPE = {"const", "volatile", "static", "register", "struct", "union", "enum", "unsigned", "signed", "int", "char", "short", "long", "float", "double", "void", "extern", "inline", "typedef"}
OTHER = {"<": ("<=", ">"), "<=": ("<", ">="), ">": (">=", "<"), ">=": (">", "<="), "==": ("!=",), "!=": ("==",), "+": ("-",), "-": ("+",), "*": ("+",), "/": ("*",), "%": ("/",),
         "&": ("|",), "|": ("&",), "^": ("|",), "<<": (">>",), ">>": ("<<",), "&&": ("||",), "||": ("&&",)}
OTHER_ASSIGN = {"+=": "-=", "-=": "+=", "*=": "+=", "/=": "*=", "%=": "/=", "&=": "|=", "|=": "&=", "^=": "|=", "<<=": ">>=", ">>=": "<<="}


def is_type(t):
    return t.k == "id" and (t.t in TYPE or t.t.endswith("_t"))


def tokens(s, at=0, end=None):
    out, end = [], len(s) if end is None else end
    while at < end:
        m = TOK.match(s, at, end)
        if not m:
            raise SystemExit(f"mutate: cannot read {s[at:at + 40]!r}")
        if m.lastgroup != "ws":
            out.append(T(m.lastgroup, m.group(), m.start(), m.end()))
        at = m.end()
    return out


def number(t, mask=False):
    """→ [(text, what)] in place of an integer, float or character constant: the same type. mask: beside & or |, where the next bit says more than + 1"""
    if t[0] == "'":
        return [(f"({t} + 1)", "constant"), (f"({t} - 1)", "constant")]
    if re.search(r"[.]|[eE]", t) and not t.lower().startswith("0x"):
        m = re.fullmatch(r"(.*?)([fFlL]?)", t); v = float(m[1])
        return [(repr(v * 1.001 if v else 1.0) + m[2], "float")] + ([(m[1], "float width")] if m[2] in ("f", "F") else [(m[1] + "f", "float width")] if not m[2] else [])
    m = re.fullmatch(r"(0[xX][0-9a-fA-F]+|\d+)([uUlL]*)", t)
    hexa = m[1][:2].lower() == "0x"; v = int(m[1], 16 if hexa else 8 if len(m[1]) > 1 and m[1][0] == "0" else 10); u = "u" in m[2].lower()
    if hexa and TEXT[0] <= v < TEXT[1]:
        return []
    vs = [v + 4] if hexa and DATA[0] <= v < DATA[1] else [1] if v == 0 else [2 * v if mask else v + 1, v - 1]
    if "l" not in m[2].lower():
        vs = [x & 0xffffffff for x in vs]
        if not u:
            vs = [x for x in vs if (x > 0x7fffffff) == (v > 0x7fffffff)]
    return [((hex(x) if hexa else str(x)) + m[2], "address" if len(vs) == 1 and v else "constant") for x in vs]


class Body:
    """the edits of one function body or macro body: (start, end, before, after, operator, wrap), wrap(number, inner text) = the planted form"""

    def __init__(self, src, toks, macro=False, loops=()):
        """loops: macros that stand for a `for (..)` or `if (..)`"""
        self.src = src; self.control = {"if", "while", "for", "switch", *loops}; self.t = t = [x for x in toks if x.k not in ("com", "pp")]
        self.edits = []; self.mate = {}; st = []; self.header = set()
        for i, x in enumerate(t):
            if x.k == "op" and x.t in "([{":
                st.append(i)
            elif x.k == "op" and x.t in ")]}":
                j = st.pop(); self.mate[i] = j; self.mate[j] = i
                if x.t == ")" and j and t[j - 1].t in self.control:
                    self.header.add(i)
        self.skip = [False] * len(t)
        if not macro:
            self.statements()
        self.contexts()
        self.expressions()

    def txt(self, a, b):                             # tokens a .. b
        return self.src[self.t[a].s:self.t[b].e]

    def add(self, a, b, after, op, wrap=None):
        before = self.txt(a, b)
        self.edits.append((self.t[a].s, self.t[b].e, before, after, op, wrap or (lambda n, inner: f"(chf_mut == {n} ? ({after}) : ({inner}))")))

    # ---- what a token is
    def cast(self, i):                               # ) of a cast
        a = self.mate[i]; g = self.t[a + 1:i]
        return bool(g) and all(x.k == "id" or x.t == "*" for x in g) and (is_type(g[0]) or (g[-1].t == "*" and len(g) > 1)) and not (a and self.t[a - 1].t == "sizeof")

    def ends_operand(self, i):
        if i < 0:
            return False
        x = self.t[i]
        if x.k in ("num", "chr", "str"):
            return True
        if x.k == "id":
            return x.t not in KEYWORD and not is_type(x)
        if x.t == ")":
            return i not in self.header and not self.cast(i)
        return x.t == "]" or (x.t in ("++", "--") and self.ends_operand(i - 1))

    def binary(self, i):
        x = self.t[i]
        return x.k == "op" and x.t in PREC and (x.t not in "+-*&" or self.ends_operand(i - 1))

    # ---- extents
    def left(self, i, prec):                         # first token of what ends at i - 1, up to an operator binding less than prec
        j = i - 1
        while j >= 0:
            x = self.t[j]
            if x.k == "op" and x.t in ")]}":
                if j in self.header or x.t == "}" and not (self.mate[j] and self.t[self.mate[j] - 1].t == ")" and self.mate[j] - 1 not in self.header):
                    break
                j = self.mate[j] - 1; continue
            if x.k == "op" and (x.t in "([{;,?:" or x.t in ASSIGN or (self.binary(j) and PREC[x.t] < prec)) or x.t in KEYWORD - {"sizeof"}:
                break
            j -= 1
        return j + 1

    def right(self, i, prec):                        # last token of what begins at i + 1
        j = i + 1; n = len(self.t)
        while j < n:
            x = self.t[j]
            if x.k == "op":
                if x.t in "([{":
                    j = self.mate[j] + 1; continue
                if x.t in ")]};," or (prec > -1 and (x.t in "?:" or x.t in ASSIGN)) or (j > i + 1 and self.binary(j) and PREC[x.t] <= prec):
                    break
            j += 1
        return j - 1

    def primary_left(self, i):                       # the postfix expression ending at i
        while True:
            x = self.t[i]
            if x.t in ")]":
                i = self.mate[i]
                if i and self.ends_operand(i - 1):
                    i -= 1; continue
                return i
            if i and self.t[i - 1].t in (".", "->"):
                i -= 2; continue
            return i

    def unary_right(self, i):                        # the unary expression beginning at i
        n = len(self.t)
        while i < n and (self.t[i].t in ("*", "&", "-", "+", "!", "~", "++", "--") or (self.t[i].t == "(" and self.cast(self.mate[i]))):
            i = self.mate[i] + 1 if self.t[i].t == "(" else i + 1
        if self.t[i].t == "(":
            i = self.mate[i]
        while i + 1 < n:
            y = self.t[i + 1].t
            if y in ("(", "["):
                i = self.mate[i + 1]
            elif y in (".", "->"):
                i += 2
            elif y in ("++", "--"):
                i += 1
            else:
                break
        return i

    # ---- statements: dropped one by one; what must stay constant marked
    def statements(self):
        t, i, n = self.t, 0, len(self.t)
        while i < n:
            x = t[i]
            if x.t in ("{", "}", ";", "else", "do"):
                i += 1; continue
            if x.t in self.control:
                i = self.mate[i + 1] + 1; continue
            if x.t in ("case", "default") or (x.k == "id" and i + 1 < n and t[i + 1].t == ":"):
                while t[i].t != ":":
                    self.skip[i] = True; i += 1
                i += 1; continue
            e = i
            while t[e].t != ";":
                e = self.mate[e] + 1 if t[e].t in ("(", "[", "{") else e + 1
            decl = is_type(x) or (x.k == "id" and t[i + 1].k == "id" and x.t not in KEYWORD)
            if decl:
                if any(y.t in ("static", "enum", "extern", "typedef") for y in t[i:i + 3]):
                    self.skip[i:e + 1] = [True] * (e + 1 - i)
                j = i; init = False
                while j < e:
                    if t[j].t == "=":
                        init = True
                    elif t[j].t == ",":
                        init = False
                    if t[j].t in ("(", "[", "{"):
                        if t[j].t == "[" and not init:
                            self.skip[j:self.mate[j]] = [True] * (self.mate[j] - j)
                        j = self.mate[j]
                    j += 1
            elif x.t in ("asm", "__asm__"):
                self.skip[i:e + 1] = [True] * (e + 1 - i)
            elif not (x.t == "return" and e >= n - 2):   # not the function's last return
                self.add(i, e, "", "drop " + (x.t if x.t in ("return", "break", "continue", "goto") else "statement"), lambda k, inner: f"{{ if (chf_mut != {k}) {inner} }}")
            i = e + 1

    def contexts(self):
        t = self.t
        for i, x in enumerate(t):
            if x.t == "sizeof" and i + 1 < len(t) and t[i + 1].t == "(":
                self.skip[i:self.mate[i + 1]] = [True] * (self.mate[i + 1] - i)
            if x.t == "[" and i and t[i - 1].t in ("{", ","):    # a designated initialiser
                self.skip[i:self.mate[i]] = [True] * (self.mate[i] - i)
            count = {"gcn": 2, "callf": 2, "call": 3}.get(x.t) # a gate's argument count goes with the array
            if count and i + 1 < len(t) and t[i + 1].t == "(":
                j, k = i + 2, 0
                while k < count:
                    k += t[j].t == ","; j = self.mate[j] + 1 if t[j].t in ("(", "[", "{") else j + 1
                if t[j].k == "num":
                    self.skip[j] = True

    def expressions(self):
        t = self.t
        for i, x in enumerate(t):
            if self.skip[i]:
                continue
            if x.k in ("num", "chr"):
                bits = ('&', '|', '&=', '|='); mask = i and t[i - 1].t in bits or i + 1 < len(t) and t[i + 1].t in bits
                for after, op in number(x.t, mask):
                    self.add(i, i, after, op)
            elif x.t in ("if", "while", "for") and i + 1 < len(t) and t[i + 1].t == "(":
                a, b = i + 2, self.mate[i + 1] - 1
                if x.t == "for":
                    semi = [j for j in range(a, b + 1) if t[j].t == ";"]
                    a, b = semi[0] + 1, semi[1] - 1
                if a <= b and not (t[a].k == "num" and a == b):
                    self.add(a, b, f"!({self.txt(a, b)})", "condition")
            elif x.t == "?":
                a = self.left(i, 1); self.add(a, i - 1, f"!({self.txt(a, i - 1)})", "condition")
            elif x.k != "op":
                continue
            elif x.t in OTHER_ASSIGN:
                a, b = self.left(i, 99), self.right(i, -1)
                self.add(a, b, f"{self.txt(a, i - 1)} {OTHER_ASSIGN[x.t]} {self.txt(i + 1, b)}", "assignment")
            elif x.t in ("++", "--"):
                o = "--" if x.t == "++" else "++"
                if self.ends_operand(i - 1):
                    a = self.primary_left(i - 1); self.add(a, i, self.txt(a, i - 1) + o, "step")
                else:
                    b = self.unary_right(i + 1); self.add(i, b, o + self.txt(i + 1, b), "step")
            elif self.binary(i):
                a, b = self.left(i, PREC[x.t]), self.right(i, PREC[x.t]); l, r = self.txt(a, i - 1), self.txt(i + 1, b)
                for o in OTHER[x.t]:
                    self.add(a, b, f"{l} {o} {r}", "logic" if x.t in ("&&", "||") else "comparison" if x.t in ("<", "<=", ">", ">=", "==", "!=") else "arithmetic")
                if x.t in ("&&", "||"):
                    self.add(a, b, f"!!({l})", "half a condition"); self.add(a, b, f"!!({r})", "half a condition")
            elif x.t in ("!", "~", "-"):
                b = self.unary_right(i + 1); v = self.txt(i + 1, b)
                self.add(i, b, f"!!({v})" if x.t == "!" else v, "unary")


def render(src, a, b, edits):
    """src[a:b] with the edits (nested or apart, outermost first) planted; edits = [(start, end, number, wrap)]"""
    out, at, i = [], a, 0
    while i < len(edits):
        s, e, n, wrap = edits[i]; j = i + 1
        while j < len(edits) and edits[j][0] < e:
            assert edits[j][1] <= e, (src[s:e], src[edits[j][0]:edits[j][1]])
            j += 1
        out += [src[at:s], wrap(n, render(src, s, e, edits[i + 1:j]))]; at, i = e, j
    return "".join(out) + src[at:b]


def functions(src):
    """→ ({name: (VAs, tokens of the body)}, {macro: tokens of its body})"""
    tk = tokens(src); fns, macros = {}, {}
    for x in tk:
        m = x.k == "pp" and re.match(r"\s*#\s*define\s+(\w+)(\([^)]*\))?", x.t)
        if m and "uintptr_t" not in x.t and "sizeof" not in x.t:
            macros[m[1]] = [y for y in tokens(src, x.s + m.end(), x.e) if y.k != "com"]
    i, vas, code = 0, [], [x for x in tk if x.k != "pp"]
    while i < len(code):
        x = code[i]
        if x.k == "com":
            vas += [f"0x{v}" for v in re.findall(r"(?:FUN|\w)_00([0-9a-fA-F]{6})\b", x.t)]; i += 1; continue
        j = i; name = None; body = None
        while j < len(code) and code[j].t != ";":        # one definition or declaration
            if code[j].t == "(" and code[j - 1].k == "id" and name is None:
                name = code[j - 1].t
            if code[j].t in ("(", "[", "{"):
                d, k = 0, j
                while True:
                    d += code[k].t in ("(", "[", "{") if code[k].k == "op" else 0; d -= code[k].t in (")", "]", "}") if code[k].k == "op" else 0
                    if d == 0:
                        break
                    k += 1
                if code[j].t == "{" and [y for y in code[i:j] if y.k != "com"][-1].t == ")":
                    body = code[j:k + 1]; j = k; break
                j = k
            j += 1
        if body:
            fns[name] = (sorted(set(vas), key=vas.index), body)
        vas = []; i = j + 1
    return fns, macros


def port_flags():
    m = re.search(r"^PORT_CFLAGS=\((.*)\)", open(os.path.join(ROOT, "tools/rhost/build.sh")).read(), re.M)
    return [x for x in shlex.split(m[1]) if not x.startswith(("-I", "-W"))] + ["-Werror=vla"]


def compile_one(path, text, how):
    """→ the assembly's digest ('' with -fsyntax-only), None: does not compile"""
    r = subprocess.run([CC, *port_flags(), "-I", os.path.dirname(path), *how, "-x", "c", "-o", "-", "-"], input=text.encode(), capture_output=True)
    if r.returncode:
        return None
    return hashlib.sha1(re.sub(rb'^\s*\.(file|ident).*$', b"", r.stdout, flags=re.M)).hexdigest()


def gen(path, out, workers=12, first=0):
    """write out/<name>.c (every live mutant planted), out/mutants.json, out/mutants.txt (rhost's list) → the mutants, numbered from first + 1"""
    path = os.path.abspath(path); src = open(path).read(); os.makedirs(out, exist_ok=True)
    fns, macros = functions(src)
    parts = {n: (body, False) for n, (_, body) in fns.items()} | {n: (body, True) for n, body in macros.items()}
    uses = {n: {x.t for x in body if x.k == "id" and x.t in parts and x.t != n} for n, (body, _) in parts.items()}

    def owners(name):                                # the retail functions a part belongs to: its own, else those of what uses it
        seen, todo, vas = set(), [name], []
        while todo:
            n = todo.pop()
            if n in seen:
                continue
            seen.add(n)
            if n in fns and fns[n][0]:
                vas += [v for v in fns[n][0] if v not in vas]
            else:
                todo += sorted(m for m in parts if n in uses[m])
        return sorted(vas)
    lines = [m.end() for m in re.finditer("\n", src)]; loops = {n for n, b in macros.items() if b and b[0].t in ("for", "if", "while")}
    ms, edits = [], []
    for name, (body, macro) in parts.items():
        if not body:
            continue
        for s, e, before, after, op, wrap in Body(src, body, macro, loops).edits:
            edits.append((s, e, wrap, dict(fn=owners(name), name=name, line=bisect.bisect_right(lines, s) + 1, col=s - ([0] + lines)[bisect.bisect_right(lines, s)], op=op, before=before, after=after)))
    edits.sort(key=lambda x: (x[0], -x[1]))
    for n, (s, e, wrap, m) in enumerate(edits, first + 1):
        ms.append(dict(n=n, **m, status="live"))
    pool = cf.ThreadPoolExecutor(workers)
    whole = compile_one(path, src, ["-S"]); assert whole, f"{path} does not compile"
    seen = {whole: 0}
    codes = pool.map(lambda x: compile_one(path, src[:x[0]] + (x[3]["after"] if x[3]["after"] == "" else f"({x[3]['after']})") + (";" if x[3]["after"] == "" else "") + src[x[1]:], ["-S"]), edits)
    for m, c in zip(ms, codes):
        if c is None:
            m["status"] = "does not compile"
        elif c in seen:
            m["status"] = "same code"; m["as"] = seen[c]     # the compiler proves it: 0 = as the original
        else:
            seen[c] = m["n"]
    head = "extern volatile int32_t chf_mut;                     /* planted by tools/port/mutate.py: never commit this file */\n"

    def plant(keep):
        inc = [m.end() for m in re.finditer(r"^\s*#\s*include.*\n", src, re.M)][-1]
        es = [(s, e, m["n"], w) for (s, e, w, _), m in zip(edits, ms) if m["n"] in keep]
        return src[:inc] + head + render(src, inc, len(src), es)
    live = {m["n"] for m in ms if m["status"] == "live"}
    text = plant(live)
    for how in (["-fsyntax-only"], ["-S"]):          # compiles as a plain change, not as a choice: a constant is needed there
        if compile_one(path, text, ["-S"]) is not None:
            break
        for n, c in zip(sorted(live), pool.map(lambda n: compile_one(path, plant({n}), how), sorted(live))):   # -S: what only the code generator refuses (a shuffle's immediate)
            if c is None:
                ms[n - 1 - first]["status"] = "does not compile"; live.discard(n)
        text = plant(live)
    assert compile_one(path, text, ["-S"]), "the mutants do not compile together"
    pool.shutdown()
    open(os.path.join(out, os.path.basename(path)), "w").write(text)
    json.dump(dict(src=path, sha=hashlib.sha1(open(path, "rb").read()).hexdigest(), mutants=ms), open(os.path.join(out, "mutants.json"), "w"), indent=0)
    with open(os.path.join(out, "mutants.txt"), "w") as f:
        f.writelines(f"{m['n']} {','.join(v[2:] for v in m['fn']) or '0'}\n" for m in ms if m["status"] == "live")
    return ms


def build(out):
    """the tree to run: this checkout's src + tools with the mutated file, built"""
    name = os.path.basename(json.load(open(os.path.join(out, "mutants.json")))["src"]); tree = os.path.join(out, "tree")
    skip = shutil.ignore_patterns("__pycache__")
    for d in ("src", "tools"):
        shutil.copytree(os.path.join(ROOT, d), os.path.join(tree, d), ignore=skip, dirs_exist_ok=True)
    for d in ("docs", "tests"):
        if not os.path.lexists(os.path.join(tree, d)):
            os.symlink(os.path.join(ROOT, d), os.path.join(tree, d))
    shutil.copyfile(os.path.join(out, name), os.path.join(tree, "src", name))
    r = subprocess.run([CAP, "-m", "3072", "--", os.path.join(tree, "tools/rhost/build.sh")], capture_output=True, text=True)
    if r.returncode:
        raise SystemExit("mutate: the tree does not build\n" + r.stderr[-3000:])
    return tree


LINE = re.compile(r"^mutant (\d+) (caught|survived|noprobe)(?: probe=(\d+))? tried=(\d+)(?: fn=\w+)? ?(.*)$", re.M)


def collect(texts, lst):
    """the runs' rhost.log → {number: result} for every mutant of the list"""
    claims, res = lst + ".claims", {}
    for t in texts:
        for m in LINE.finditer(t):
            res[int(m[1])] = dict(result=m[2], probe=m[3] and int(m[3]), tried=int(m[4]), why=m[5].strip())
    taken = {int(x[1:]) for x in os.listdir(claims) if x[0] == "m"}
    for k in {int(l.split()[0]) for l in open(lst)} - res.keys():
        note = open(os.path.join(claims, f"m{k}")).read() if k in taken else ""
        gone = k in taken and "itself" not in note   # else a probe kills the process with nothing planted: no verdict
        res[k] = dict(result="caught" if gone else "not run", why="took its process down " + note if gone else note, probe=None, tried=0)
    return res


def bad_probes(texts):
    return sorted({l for t in texts for l in re.findall(r"^mutant-base BAD (.{0,200})", t, re.M)})


def run(out, probes, jobs=4, scenario="leg-01-plains", restarts=12, mem=2000, again=False):
    """the mutants against the probes in `jobs` rhost processes sharing the list; a process that dies is replaced. again: a run's survivors against new probes"""
    out = os.path.abspath(out); z = lambda p: "Z:" + p; old, tag = None, ""
    if again:
        old = json.load(open(os.path.join(out, "results.json"))); d = json.load(open(os.path.join(out, "mutants.json"))); tree = os.path.join(out, "tree"); tag = time.strftime("-%H%M%S")
        if hashlib.sha1(open(d["src"], "rb").read()).hexdigest() != d["sha"]:
            raise SystemExit(f"mutate: {d['src']} has changed since that run: a new one")
        left = {int(k) for k, v in old["results"].items() if v["result"] != "caught"}
        open(os.path.join(out, f"mutants{tag}.txt"), "w").writelines(l for l in open(os.path.join(out, "mutants.txt")) if int(l.split()[0]) in left)
    else:
        tree = build(out)
    probe = os.path.join(out, f"probes{tag}.txt"); open(probe, "w").write("".join(open(p).read().rstrip("\n") + "\n" for p in probes))
    lst = os.path.join(out, f"mutants{tag}.txt"); claims = lst + ".claims"; os.makedirs(claims)
    want = {int(l.split()[0]) for l in open(lst)}; t0 = time.time(); live, logs, n = {}, [], 0

    def start(part):
        nonlocal n
        log = open(os.path.join(out, f"run{tag}{n}.txt"), "w"); n += 1
        p = subprocess.Popen(["nice", "-n", "10", CAP, "-m", str(mem), "--", sys.executable, os.path.join(tree, "tools/rhost/rhost.py"), "run", scenario, "--target", "wine", "--headless",
                              "--hook", "shadow:camera_reset", "--wine-timeout", "14400", "--extra", f"--probe {z(probe)} --mutants {z(lst)} --mutant-part {part}/{jobs}"],
                             stdout=log, stderr=subprocess.STDOUT, cwd=tree)
        live[p] = (part, log.name)
    for k in range(jobs):
        start(k); time.sleep(1.5)                    # the run directory's name has the second in it
    while live:
        time.sleep(1)
        for p in [p for p in live if p.poll() is not None]:
            part, name = live.pop(p); txt = open(name).read(); m = re.search(r"→ (/\S+)\]", txt)
            log = m and os.path.join(m[1], scenario, "rhost.log")
            if log and os.path.exists(log):
                logs.append(log)
            taken = {int(x[1:]) for x in os.listdir(claims) if x[0] == "m"}
            if want - taken and n < jobs + restarts:
                print(f"[mutate] a process ended with {len(want - taken)} mutants to go: another one ({name})", flush=True); start(part)
    txt = [open(l, errors="replace").read() for l in logs]; res = collect(txt, lst)
    base = {int(a): b for t in txt for a, b in re.findall(r"^mutant-base (\d+) (ok|bad)", t, re.M)}
    info = dict(seconds=round(time.time() - t0), processes=n, logs=logs, probes=len(open(probe).read().splitlines()), base_ok=sum(v == "ok" for v in base.values()),
                base_bad=bad_probes(txt), damaged=re.findall(r"^mutants: the process is damaged after.*", "\n".join(txt), re.M))
    if old:
        res = {int(k): v for k, v in old["results"].items()} | {k: v | dict(result=old["results"][str(k)]["result"] if v["result"] in ("noprobe", "not run") else v["result"], tried=v["tried"] + old["results"][str(k)]["tried"]) for k, v in res.items()}; o = old["info"]
        info = dict(seconds=o["seconds"] + info["seconds"], processes=o["processes"] + n, logs=o["logs"] + logs, probes=o["probes"] + info["probes"], base_ok=o["base_ok"] + info["base_ok"],
                    base_bad=o["base_bad"] + info["base_bad"], damaged=o["damaged"] + info["damaged"])
    json.dump(dict(info=info, results=res), open(os.path.join(out, "results.json"), "w"), indent=0)
    return res


def report(out, everything=False):
    d = json.load(open(os.path.join(out, "mutants.json"))); ms = d["mutants"]; src = open(d["src"]).read().split("\n"); L = []
    p = os.path.join(out, "results.json"); r = json.load(open(p)) if os.path.exists(p) else dict(info={}, results={}); res, info = r["results"], r["info"]
    key = lambda m: " ".join(m["fn"][:3]) + (" .." if len(m["fn"]) > 3 else "") + f" {m['name']}"
    state = lambda m: res.get(str(m["n"]), {}).get("result", "not run") if m["status"] == "live" else "same as another" if m["status"] == "same code" and m["as"] else m["status"]
    by = collections.OrderedDict()
    for m in ms:
        by.setdefault(key(m), collections.Counter())[state(m)] += 1
    cols = ["caught", "survived", "noprobe", "not run", "same code", "same as another", "does not compile"]; tot = sum(by.values(), collections.Counter())
    L.append(f"{os.path.basename(d['src'])}: {len(ms)} mutants, " + ", ".join(f"{tot[c]} {c}" for c in cols if tot[c]))
    if info:
        how = collections.Counter(re.sub(r" at \w+$| [0-9a-f]{8} at.*|^\d+ dwords.*|^eax.*|^x87.*|^st0.*", "", x["why"]) or "difference" for x in res.values() if x["result"] == "caught")
        L.append(f"probes {info['probes']}, unmutated: {info['base_ok']} equal, {len(info['base_bad'])} not usable; {info['seconds']} s, {info['processes']} processes, {len(info['damaged'])} replaced after damage; caught by: " + ", ".join(f"{k} {v}" for k, v in how.most_common()))
        L += ["  BAD " + x for x in info["base_bad"]]
    L += ["", " | ".join(["function"] + cols)] + [" | ".join([k] + [str(c[x] or "") for x in cols]) for k, c in by.items()]
    for want in ["survived", "noprobe", "not run"] if info else []:
        sel = [m for m in ms if state(m) == want]
        L += ["", f"## {want}: {len(sel)}"] if sel else []; last = None
        for m in sel:
            if m["line"] != last:
                L.append(f"{key(m)} line {m['line']}: {src[m['line'] - 1].strip()[:200]}"); last = m["line"]
            c = src[m["line"] - 1][max(m["col"] - 24, 0):m["col"]].lstrip()
            L.append(f"    {m['n']} [{m['op']}] {c}«{m['before'][:110]}»  ->  {m['after'][:110] or '(nothing)'}   ({res.get(str(m['n']), {}).get('tried', 0)} probes)")
    if everything:
        L += ["", "## all"] + [f"{m['n']} line {m['line']} [{m['op']}] {state(m)}{' ' + str(m['as']) if m.get('as') else ''}: {m['before'][:90]} -> {m['after'][:90]}   {res.get(str(m['n']), {}).get('why', '')}" for m in ms]
    return "\n".join(L)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("src", nargs="?"); ap.add_argument("-o", "--out"); ap.add_argument("--probe", nargs="+"); ap.add_argument("-j", "--jobs", type=int, default=4)
    ap.add_argument("--scenario", default="leg-01-plains", help="the run whose frame the probes name"); ap.add_argument("--report", metavar="DIR"); ap.add_argument("--again", metavar="DIR"); ap.add_argument("--all", action="store_true", help="the report lists every mutant")
    a = ap.parse_args()
    if a.report:
        print(report(a.report, a.all)); return
    if a.again and a.probe:
        run(a.again, a.probe, a.jobs, a.scenario, again=True); txt = report(a.again, a.all); open(os.path.join(a.again, "report.txt"), "w").write(report(a.again, True) + "\n"); print(txt); return
    if not a.src:
        ap.error("SRC.c, --again DIR --probe FILE or --report DIR")
    out = a.out or os.path.join(EPHE, "mutate", os.path.basename(a.src)[:-2] + time.strftime("-%m%d-%H%M%S")); t0 = time.time()
    ms = gen(a.src, out); print(f"{sum(m['status'] == 'live' for m in ms)} of {len(ms)} mutants live, {time.time() - t0:.0f} s → {out}", flush=True)
    if a.probe:
        run(out, a.probe, a.jobs, a.scenario)
    txt = report(out, a.all); open(os.path.join(out, "report.txt"), "w").write(report(out, True) + "\n"); print(txt)


if __name__ == "__main__":
    main()
