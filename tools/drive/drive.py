#!/usr/bin/env python3
"""rd — drive retail Chantelise live, at savestate speed, and turn what you did into a verified trace.

Forked 2026-12-05 from openrecet's tools/drive/drive.py (Recettear, same EGS engine); its Recettear-only parts are
dropped (README.md "Not yet").

One command per call; the run directory is the state. Behind a run sits a LIVE rhost process
(retail on the headless devices, `rhost --live`): it steps ticks on demand, reads memory, takes
in-process savestates and runs the exploration search. That process is only a cache — a run is
its MOVIE (every input since boot); a dead session is rebuilt by replaying it.

    rd new R --from fresh | SCENARIO[@F] | RUN[:CK|@F] | save:PATH          start a run
    rd play R "A . A*3 .*30 D*4"  [--until EXPR] [--avoid EXPR] [--watch EXPR,..] [--every N]
    rd tap R "A" [--n 40] [--gap 8] [--until EXPR] [--text]               press, release, repeat
    rd status R | rd text R | rd eval R EXPR.. [--at CK | --at-frame F] | rd ram R list | read VA [N] | dwords VA [N] | str VA | define NAME .. | mark | diff
    rd scan R --from F [--to T] --watch EXPR,.. [--every N] [--changes] [--where EXPR] [--at-run RUN] [--fresh]
                                                rows of state at earlier frames: the movie replayed in a side session
    rd ck R save NAME | load NAME | list        rd undo R        rd rewind R --to F
    rd search R --goal EXPR --cell TUPLE [--avoid EXPR] [--actions SPEC ..] [--hold N [--hold-actions SPEC ..]] [--apply] [-j N]
    rd look R [--at F,F..]      rd strip R --from F --to F [--every N]    pictures (real-device replay)
    rd verify R [--real]        rd check R TASK.md      rd lint TASK.md --on RUN..
    rd file R NAME              tests/scenarios/NAME (a flat trace from boot)
    rd stop R | rd stop --all | rd ls

Hosts: RD_HOST=wine (default: under wine on this box) | win (natively on the Windows box, C:\\chf-rhost\\runs\\drive).
Method and the full reference: tools/drive/README.md; the one-page card for a driving agent: tools/drive/DRIVER.md.
"""
import argparse
import ast
import math
import fcntl
import json
import os
import re
import shutil
import signal
import socket
import subprocess
import sys
import threading
import time

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, "..", ".."))
sys.path.insert(0, os.path.join(ROOT, "tools", "rhost"))
import rhost as RH  # noqa: E402

RUNS = os.environ.get("RD_RUNS", os.path.join(RH.EPHE, "drive", "runs"))
SESS = os.path.join(RH.WINE_ROOT, "runs", "drive")          # live sessions' rhost run dirs (C:\chf-rhost\runs\drive\..)
VARS = os.path.join(HERE, "vars.json")
EXE_WIN = f"{RH.WROOT}\\game\\{RH.EXE}"

# ------------------------------------------------------------------ buttons / input specs
# Chantelise's input mask (word_9E6D7F8 held, docs/findings/title-flow.md "Input edges"): game code tests the edge |
# autorepeat dword 0x9e6d7fc — 0x10 confirm, 0x20 cancel, 0x100 pause (scene != 0), autorepeat 0x40000 / 0x80000 up /
# down = held 0x4 / 0x8, 0x10000 / 0x20000 right / left = held 0x1 / 0x2 (seen live 2026-12-05: on the title Options page
# held 0x2 lowers MUSIC 9 -> 7, 0x1 raises it to 8; the poll's default joystick map gives POV 90 deg / +X to bit 0x1).
# 0x40: held-only read (the prologue fast-forward: +40/tick; 0x20 +10/tick). Other bits: raw hex (0x80, 0x200).
BTN = {"R": 0x1, "L": 0x2, "U": 0x4, "D": 0x8, "A": 0x10, "B": 0x20, "C": 0x40, "X": 0x80, "P": 0x100}
BTN_ORDER = "UDLRABCXP"


def mask_name(m):
    return "".join(k for k in BTN_ORDER if m & BTN[k]) or "."


def parse_token(t):
    """one token → [(mask, n, esc)]: RA*8, .*30, 0x11*4, ~ (ESC key press on a no-button tick), ~A"""
    m = re.fullmatch(r"(~?)([A-Za-z0-9.]*?)(?:\*(\d+))?", t)
    if not m or (not m.group(1) and not m.group(2)):
        raise SystemExit(f"bad input token {t!r} (e.g. A  UA*8  .*30  ~  0x11*4)")
    esc, body, n = bool(m.group(1)), m.group(2) or ".", int(m.group(3) or 1)
    if body.lower().startswith("0x"):
        mask = int(body, 16)
    elif body == ".":
        mask = 0
    else:
        mask = 0
        for ch in body.upper():
            if ch not in BTN:
                raise SystemExit(f"bad button {ch!r} in {t!r} (buttons: {' '.join(BTN)}; . = none; ~ = ESC key)")
            mask |= BTN[ch]
    return [(mask, n, esc)]


def parse_spec(spec):
    """"A . (A .*7)x12 R*40" → [(mask, n, esc)]"""
    spec = spec.strip().strip("\"'`").strip()
    out, i = [], 0
    while i < len(spec):
        if spec[i].isspace():
            i += 1
        elif spec[i] == "{":                    # {EXPR}*N: the mask is the expression's value, read before each tick
            j = spec.find("}", i)
            if j < 0:
                raise SystemExit("unclosed { in the input spec: {pad(ex - px, ez - pz) | A}*12")
            m = re.match(r"\*(\d+)", spec[j + 1:])
            out.append((("expr", spec[i + 1:j]), int(m.group(1)) if m else 1, False))
            i = j + 1 + (m.end() if m else 0)
        elif spec[i] == "(":
            j, depth, brace = i, 0, 0            # the group's own ")": nested groups and {EXPR} parentheses skipped
            while j < len(spec):
                ch = spec[j]
                brace += (ch == "{") - (ch == "}")
                if not brace:
                    depth += (ch == "(") - (ch == ")")
                    if depth == 0:
                        break
                j += 1
            if j >= len(spec):
                raise SystemExit("unclosed ( in the input spec")
            m = re.match(r"x(\d+)", spec[j + 1:])
            if not m:
                raise SystemExit("a group needs a repeat count: (A .*7)x12")
            out += parse_spec(spec[i + 1:j]) * int(m.group(1))
            i = j + 1 + m.end()
        else:
            j = i
            while j < len(spec) and not spec[j].isspace() and spec[j] != "(":
                j += 1
            out += parse_token(spec[i:j])
            i = j
    return out


def spec_to_run(items, prog=None):
    """[(mask, n, esc)] → (segments "m:n,m:n", [esc ticks], total); prog(expr) → program id, for {EXPR} masks"""
    segs, escs, t = [], [], 0
    for mask, n, esc in items:
        if n <= 0:
            continue
        if esc:
            escs.append(t + 1)
        if segs and segs[-1][0] == mask:
            segs[-1][1] += n
        else:
            segs.append([mask, n])
        t += n
    def one(m):
        if isinstance(m, tuple):
            if prog is None:
                raise SystemExit("{EXPR} masks need a live session (play / tap / search actions)")
            return f"p{prog(m[1])}"
        return f"{m:x}"
    return ",".join(f"{one(m)}:{n}" for m, n in segs), escs, t


def segs_to_spec(path):
    """server path "10:2,0:8" → "A*2 .*8\""""
    out = []
    for s in filter(None, path.split(",")):
        m, n = s.split(":")
        out.append(mask_name(int(m, 16)) + (f"*{n}" if n != "1" else ""))
    return " ".join(out)


# ------------------------------------------------------------------ expressions → postfix programs
# rh_live.c limits: a command line is split into at most 600 tokens (`prog ID` + 598: a longer program is cut
# SILENTLY), the VM stack holds 64 values, NPROG 256 program ids (the client wraps its ids at 250), `eval` takes
# 64 ids, `run s=` 32, `run esc=` / `rng=` 16 each, a command line 64 KiB.
MAX_PROG_TOKENS = 598
MAX_STACK = 64
EVAL_CHUNK = 48                   # programs defined + evaluated per `eval` (< 64 ids, far from the id wrap at 250)
MAX_SAMPLED = 96
MAX_RUN_OPS = 16
MAX_LINE = 60000

_ARITY = {"r8": 1, "r16": 1, "r32": 1, "s8": 1, "s16": 1, "s32": 1, "f32": 1, "f64": 1, "~": 1, "not": 1, "neg": 1, "abs": 1,
          "sqrt": 1, "sin": 1, "cos": 1, "sel": 3, "frame": 0, "rng": 0, "slot": 0}
_BINARY = {"+", "-", "*", "/", "//", "%", "&", "|", "^", "<<", ">>", "<", "<=", ">", ">=", "==", "!=", "and", "or", "min", "max",
           "atan2", "hypot", "pow"}


def stack_depth(tokens):
    """the VM stack's high-water mark for a postfix program (an each.K.L body runs on its own stack)"""
    sp = hi = 0
    i = 0
    while i < len(tokens):
        t = tokens[i]
        i += 1
        if t.startswith("each."):
            k, L = t.split(".")[1], int(t.split(".")[2])
            hi = max(hi, stack_depth(tokens[i:i + L]))
            i += L
            sp += 0 if k == "with" else -2
            continue
        if t in _BINARY:
            sp -= 1
        elif t in _ARITY:
            sp += 1 - _ARITY[t]
        else:
            sp += 1
        hi = max(hi, sp)
    return hi


def prog_check(tokens, what="expression"):
    """a program the server runs as written: ≤ MAX_PROG_TOKENS tokens (more are cut without an error), ≤ MAX_STACK deep"""
    if len(tokens) > MAX_PROG_TOKENS:
        raise SystemExit(f"{what}: {len(tokens)} postfix tokens > {MAX_PROG_TOKENS} (the live server's limit). Values read by "
                         "eval / --watch / scan may be sums of programs (a top-level `+`, sum(..), actors(..)); a stop condition "
                         "(--until, --avoid, --goal, --score, a task step) is one program: narrow it")
    if stack_depth(tokens) > MAX_STACK:
        raise SystemExit(f"{what}: needs a stack of {stack_depth(tokens)} values > {MAX_STACK}: nest less (a + (b + (c + ..))) → a + b + c ..)")
    return tokens


def split_top(s, sep=","):
    """"a, hypot(b, c), (d, e)" → ["a", "hypot(b, c)", "(d, e)"]: split on SEP outside brackets only; empty items dropped"""
    out, depth, cur = [], 0, []
    for ch in s or "":
        if ch in "([{":
            depth += 1
        elif ch in ")]}":
            depth -= 1
        if ch == sep and depth == 0:
            out.append("".join(cur)); cur = []
        else:
            cur.append(ch)
    out.append("".join(cur))
    return [x.strip() for x in out if x.strip()]


POOL_FNS = ("count", "total", "minof", "maxof", "argmin", "argmax", "nearest", "nearest_dist", "at")
TYPES ={"u8": "r8", "s8": "s8", "u16": "r16", "s16": "s16", "u32": "r32", "s32": "s32", "i32": "s32", "f32": "f32", "f64": "f64"}
BINOP = {ast.Add: "+", ast.Sub: "-", ast.Mult: "*", ast.Div: "/", ast.FloorDiv: "//", ast.Mod: "%", ast.BitAnd: "&",
         ast.BitOr: "|", ast.BitXor: "^", ast.LShift: "<<", ast.RShift: ">>"}
CMPOP = {ast.Lt: "<", ast.LtE: "<=", ast.Gt: ">", ast.GtE: ">=", ast.Eq: "==", ast.NotEq: "!="}


class Vars:
    """named state: tools/drive/vars.json (shared, committed) + <run>/vars.json (the run's own)"""

    def __init__(self, run_dir=None, also=()):
        """ALSO: other runs' dirs whose names are visible too (below this run's own)"""
        self.defs, self.local_path = {}, run_dir and os.path.join(run_dir, "vars.json")
        for p in [VARS] + [os.path.join(d, "vars.json") for d in also] + [self.local_path]:
            if p and os.path.exists(p):
                self.defs.update({k: v for k, v in json.load(open(p)).items() if not k.startswith("_")})

    def define(self, name, d, shared=False):
        p = VARS if shared else self.local_path
        cur = json.load(open(p)) if os.path.exists(p) else {}
        cur[name] = d
        json.dump(cur, open(p + ".tmp", "w"), indent=1)
        os.replace(p + ".tmp", p)
        self.defs[name] = d

    def compile(self, expr, depth=0):
        """infix (Python syntax over named vars) → list of postfix tokens"""
        try:
            tree = ast.parse(expr.strip(), mode="eval").body
        except SyntaxError as e:
            raise SystemExit(f"bad expression {expr!r}: {e.msg}")
        return self._c(tree, depth, expr)

    def _c(self, n, depth, src):
        c = lambda x: self._c(x, depth, src)
        if isinstance(n, ast.Constant) and isinstance(n.value, (int, float, bool)):
            return [repr(float(n.value)) if isinstance(n.value, float) else str(int(n.value))]
        if isinstance(n, ast.Name):
            if n.id in ("frame", "rng"):
                return [n.id]
            if n.id == "slot":
                if not self._in_pool:
                    raise SystemExit(f"`slot` is the pool slot's address: only inside count / total / minof / maxof / argmin / argmax / "
                                     f"nearest / at ({src!r})")
                return ["slot"]
            if n.id == "pi" and "pi" not in self.defs:
                return [repr(math.pi)]
            if n.id not in self.defs and n.id.isupper() and all(ch in BTN for ch in n.id):
                return [str(sum({BTN[ch] for ch in n.id}))]         # a button mask: A, UR, B
            if n.id not in self.defs:
                raise SystemExit(f"unknown name {n.id!r} in {src!r} — `rd ram R list`, or define it (`rd ram R define`)")
            if depth > 12:
                raise SystemExit(f"variable definitions recurse at {n.id!r}")
            d = self.defs[n.id]
            if "pool" in d:
                raise SystemExit(f"{n.id!r} is a pool: use it as count({n.id}, COND), nearest({n.id}), at({n.id}, I, EXPR) .. ({src!r})")
            if "expr" in d:
                return self.compile(d["expr"], depth + 1)
            return [str(int(str(d["addr"]), 16)), TYPES[d.get("type", "s32")]]
        if isinstance(n, ast.Call) and isinstance(n.func, ast.Name):
            f = n.func.id
            if f in TYPES and len(n.args) == 1:
                return c(n.args[0]) + [TYPES[f]]
            if f in ("min", "max") and len(n.args) >= 2:
                out = c(n.args[0])
                for a in n.args[1:]:
                    out += c(a) + [f]
                return out
            if f == "sum":
                return self._fold([c(e) for e in self._sum_args(n, src)])
            if f == "abs" and len(n.args) == 1:
                return c(n.args[0]) + ["abs"]
            if f == "int" and len(n.args) == 1:
                return c(n.args[0]) + ["1", "//"]
            if f in ("sqrt", "sin", "cos") and len(n.args) == 1:
                return c(n.args[0]) + [f]
            if f in ("atan2", "hypot", "pow") and len(n.args) == 2:
                return c(n.args[0]) + c(n.args[1]) + [f]
            if f in POOL_FNS:
                return self._pool_fn(f, n, depth, src)
            if f == "walk" and len(n.args) == 2:
                return self._walk(n.args[0], n.args[1], depth, src)
            raise SystemExit(f"unknown function {f}() in {src!r} (u8 s8 u16 s16 u32 s32 f32 f64 min max abs int sqrt sin cos atan2 hypot pow sum; "
                             f"pools: {' '.join(POOL_FNS)}; walk)")
        if isinstance(n, ast.BinOp) and isinstance(n.op, ast.Pow):
            return c(n.left) + c(n.right) + ["pow"]
        if isinstance(n, ast.BinOp) and type(n.op) in BINOP:
            return c(n.left) + c(n.right) + [BINOP[type(n.op)]]
        if isinstance(n, ast.UnaryOp):
            if isinstance(n.op, ast.USub):
                return c(n.operand) + ["neg"]
            if isinstance(n.op, ast.Not):
                return c(n.operand) + ["not"]
            if isinstance(n.op, ast.Invert):
                return c(n.operand) + ["~"]
            if isinstance(n.op, ast.UAdd):
                return c(n.operand)
        if isinstance(n, ast.BoolOp):
            out = c(n.values[0])
            for v in n.values[1:]:
                out += c(v) + ["and" if isinstance(n.op, ast.And) else "or"]
            return out
        if isinstance(n, ast.IfExp):
            return c(n.test) + c(n.body) + c(n.orelse) + ["sel"]
        if isinstance(n, ast.Compare):
            out, left = None, n.left
            for op, right in zip(n.ops, n.comparators):
                if isinstance(op, (ast.In, ast.NotIn)):
                    if not isinstance(right, (ast.Tuple, ast.List)) or not right.elts:
                        raise SystemExit(f"`in` needs a tuple of values in {src!r}")
                    one = None
                    for e in right.elts:
                        t = c(left) + c(e) + ["=="]
                        one = t if one is None else one + t + ["or"]
                    if isinstance(op, ast.NotIn):
                        one += ["not"]
                elif type(op) in CMPOP:
                    one = c(left) + c(right) + [CMPOP[type(op)]]
                else:
                    raise SystemExit(f"unsupported comparison in {src!r}")
                out = one if out is None else out + one + ["and"]
                left = right
            return out
        raise SystemExit(f"unsupported syntax in {src!r}: {ast.dump(n)[:80]}")

    _in_pool = 0

    def _pool(self, n, src):
        if not isinstance(n, ast.Name) or "pool" not in self.defs.get(n.id, {}):
            pools = [k for k, d in self.defs.items() if isinstance(d, dict) and "pool" in d]
            raise SystemExit(f"first argument must be a pool name ({', '.join(pools) or 'none defined'}) in {src!r}")
        return self.defs[n.id]["pool"]

    def _body(self, expr_or_node, depth, src):
        """compile with `slot` bound (a pool body)"""
        self._in_pool += 1
        try:
            if isinstance(expr_or_node, str):
                return self.compile(expr_or_node, depth + 1)
            return self._c(expr_or_node, depth, src)
        finally:
            self._in_pool -= 1

    def _pool_fn(self, f, n, depth, src):
        """count(P[, COND]) total(P, EXPR[, COND]) minof / maxof / argmin / argmax(P, KEY[, COND]) nearest(P[, COND])
        nearest_dist(P[, COND]) at(P, I, EXPR): one each.K.L fold the server loops (no unrolling, no slot cap). COND is ANDed
        with the pool's `live`; KEY / EXPR / COND see the slot through `slot` and names defined over it."""
        a = n.args
        P = self._pool(a[0], src) if a else self._pool(None, src)
        hdr = [str(int(str(P["base"]), 16)), str(int(P["stride"])), str(int(P["n"]))]
        live = self._body(P["live"], depth, src) if P.get("live") else None
        def cond(node):
            cc = self._body(node, depth, src) if node is not None else None
            if live and cc:
                return live + cc + ["and"]
            return live or cc or ["1"]
        dist = None
        if P.get("x") and P.get("z") and "px" in self.defs and "pz" in self.defs:
            dist = self._body(f"hypot({P['x']} - px, {P['z']} - pz)", depth, src)
        need = {"count": (1, 2), "total": (2, 3), "minof": (2, 3), "maxof": (2, 3), "argmin": (2, 3), "argmax": (2, 3),
                "nearest": (1, 2), "nearest_dist": (1, 2), "at": (3, 3)}[f]
        if not need[0] <= len(a) <= need[1]:
            raise SystemExit(f"{f}() takes {need[0]}..{need[1]} arguments ({src!r})")
        if f == "count":
            body, k = cond(a[1] if len(a) > 1 else None), "count"
        elif f == "total":
            v = self._body(a[1], depth, src)
            body, k = cond(a[2] if len(a) > 2 else None) + v + ["*"], "sum"
        elif f in ("minof", "maxof", "argmin", "argmax"):
            body = cond(a[2] if len(a) > 2 else None) + self._body(a[1], depth, src)
            k = {"minof": "min", "maxof": "max"}.get(f, f)
        elif f in ("nearest", "nearest_dist"):
            if dist is None:
                raise SystemExit(f"{f}() needs the pool's x / z fields and names px / pz ({src!r})")
            body, k = cond(a[1] if len(a) > 1 else None) + dist, "argmin" if f == "nearest" else "min"
        else:                                                  # at(P, I, EXPR): slot = base + I*stride
            idx = self._c(a[1], depth, src)
            body = self._body(a[2], depth, src)
            return idx + [str(int(P["stride"])), "*", hdr[0], "+", f"each.with.{len(body)}"] + body
        return hdr + [f"each.{k}.{len(body)}"] + body

    def _walk(self, xn, zn, depth, src):
        """walk(X, Z): the 8-way mask (U D L R) steering the player toward (X, Z) relative to the camera: forward f =
        look-at − camera (xz), right r = (−fz, fx) (field-state.md: camera looking +z ⇒ R = −x). Pressed: U when the
        target's forward part F > 0.4142·|its right part S|, D when F < −0.4142·|S|, R / L when ±S > 0.4142·|F| (22.5° sectors)."""
        for nm in ("px", "pz", "camx", "camz", "lookx", "lookz"):
            if nm not in self.defs:
                raise SystemExit(f"walk() needs the name {nm!r} ({src!r})")
        X, Z = ast.unparse(xn), ast.unparse(zn)
        dx, dz, fx, fz = f"(({X}) - px)", f"(({Z}) - pz)", "(lookx - camx)", "(lookz - camz)"
        F, S = f"({dx} * {fx} + {dz} * {fz})", f"({dz} * {fx} - {dx} * {fz})"
        e = (f"(4 if {F} > 0.4142 * abs({S}) else 0) + (8 if {F} < -0.4142 * abs({S}) else 0) + "
             f"(1 if {S} > 0.4142 * abs({F}) else 0) + (2 if {S} < -0.4142 * abs({F}) else 0)")
        return self.compile(e, depth + 1)

    @staticmethod
    def _fold(terms):
        """[t1, t2, t3] → t1 t2 + t3 + (a left fold: the stack stays 2 deep)"""
        out = list(terms[0]) if terms else ["0"]
        for t in terms[1:]:
            out += t + ["+"]
        return out

    @staticmethod
    def _sum_args(n, src):
        """sum(e1, e2, ..) or sum((e1, e2, ..)) / sum([..]) → the element nodes"""
        if n.keywords:
            raise SystemExit(f"sum() takes no keywords in {src!r}")
        if len(n.args) == 1 and isinstance(n.args[0], (ast.Tuple, ast.List)):
            return n.args[0].elts
        if len(n.args) == 1 and not isinstance(n.args[0], ast.Constant):
            raise SystemExit(f"sum() takes the terms themselves: sum(a, b, c) or sum((a, b, c)) — no comprehensions ({src!r})")
        return n.args

    def _terms(self, n, depth, src):
        """the top-level summands of an expression: [(sign, tokens)] (a + b - c, sum(..), actors(..), a name defined as one)"""
        if isinstance(n, ast.BinOp) and isinstance(n.op, (ast.Add, ast.Sub)):
            right = self._terms(n.right, depth, src)
            if isinstance(n.op, ast.Sub):
                right = [(-s, t) for s, t in right]
            return self._terms(n.left, depth, src) + right
        if isinstance(n, ast.Call) and isinstance(n.func, ast.Name) and n.func.id == "sum":
            return [x for e in self._sum_args(n, src) for x in self._terms(e, depth, src)]
        if isinstance(n, ast.Name) and n.id in self.defs and "expr" in self.defs[n.id] and depth <= 12:
            d = self.defs[n.id]["expr"]
            try:
                return self._terms(ast.parse(d.strip(), mode="eval").body, depth + 1, d)
            except SyntaxError as e:
                raise SystemExit(f"bad expression {d!r}: {e.msg}")
        return [(1, self._c(n, depth, src))]

    def compile_parts(self, expr):
        """infix → [tokens, ..] whose values SUM to the expression's: one program when it fits the server's limits, else
        its top-level summands packed into programs that do (for values read by eval / --watch / scan)"""
        toks = self.compile(expr)
        if len(toks) <= MAX_PROG_TOKENS and stack_depth(toks) <= MAX_STACK:
            return [toks]
        terms = self._terms(ast.parse(expr.strip(), mode="eval").body, 0, expr)
        if len(terms) == 1:
            prog_check(toks, repr(expr))                     # not a sum: nothing to split
        parts, cur = [], None
        for s, t in terms:
            if len(t) + 1 > MAX_PROG_TOKENS or stack_depth(t) + 1 > MAX_STACK:
                prog_check(["0"] + t + ["+"], f"a summand of {expr!r}")
            if cur is not None and len(cur) + len(t) + 1 <= MAX_PROG_TOKENS:
                cur += t + (["+"] if s > 0 else ["-"])
            else:
                if cur is not None:
                    parts.append(cur)
                cur = t + ([] if s > 0 else ["neg"])
        parts.append(cur)
        return parts

    def program(self, expr, what=None):
        """infix → ONE program (a stop condition, a goal, a mask): SystemExit when it exceeds the server's limits"""
        return prog_check(self.compile(expr), what or repr(expr))

    def compile_tuple(self, expr):
        """"(scene, px//1, pz//1)" → [tokens, tokens, ..]"""
        tree = ast.parse(expr.strip(), mode="eval").body
        elts = tree.elts if isinstance(tree, ast.Tuple) else [tree]
        return [self._c(e, 0, expr) for e in elts]


# ------------------------------------------------------------------ the movie
class Movie:
    """every input since boot: ops (frame, kind, value), kind m(ask) / e(sc) / r(ngseed); + the start save"""

    def __init__(self, save=None, ops=None, frame=0, ini=None):
        self.save, self.ops, self.frame = save, ops or [], frame
        self.ini = ini      # chante.ini overrides "section.key=value,..." (the trace's {"ini"} op)

    @staticmethod
    def from_server(text, save):
        kv = dict(t.split("=", 1) for t in text.split()[1:] if "=" in t)
        ops = []
        for o in filter(None, kv.get("ops", "").split(",")):
            k, rest = o[0], o[1:]
            if k == "e":
                ops.append((int(rest), "e", 0))
            else:
                f, v = rest.split(":")
                ops.append((int(f), k, int(v, 16)))
        return Movie(save, ops, int(kv["frame"]))

    @staticmethod
    def load(path):
        mv = Movie()
        for line in open(path):
            line = line.strip()
            if not line.startswith("{"):
                continue
            d = json.loads(line)
            if "savefile" in d:
                mv.save = None if d["savefile"] == "@fresh" else RH.save_ref_path(d["savefile"], os.path.dirname(path))
            elif "ini" in d:
                mv.ini = d["ini"]
            elif "rngseed" in d:
                mv.ops.append((int(d["rngseed"][0]), "r", int(d["rngseed"][1])))
            elif "esc" in d:
                mv.ops.append((int(d["esc"]), "e", 0))
            elif "frame" in d:
                mv.ops.append((int(d["frame"]), "m", int(str(d["buttons"]), 16) if isinstance(d["buttons"], str) else int(d["buttons"])))
            elif "end" in d:
                mv.frame = int(d["end"])
        if not mv.frame and mv.ops:
            mv.frame = max(o[0] for o in mv.ops)
        return mv

    def write(self, path, comment="", rel_to=None):
        """a flat rhost trace: replays to exactly self.frame (`--frames`), or to its last op + tail"""
        with open(path + ".tmp", "w") as f:
            f.write(f"# rhost flat trace (rd movie{': ' + comment if comment else ''}): frame-absolute from boot; replays deterministically in rhost\n")
            if self.save and os.path.dirname(os.path.abspath(self.save)) == os.path.abspath(RH.SAVES):
                ref = "save:" + os.path.basename(self.save)[:-4]              # by digest: saves are never committed
            elif self.save:
                ref = os.path.relpath(self.save, rel_to or os.path.dirname(path))
            if self.save:
                f.write(json.dumps({"savefile": ref}) + "\n")
            else:
                f.write('{"savefile": "@fresh"}\n')
            if self.ini:
                f.write(json.dumps({"ini": self.ini}) + "\n")
            last = 0
            for fr, k, v in self.ops:
                if fr > self.frame:
                    break
                if k == "m":
                    f.write(f'{{"frame": {fr}, "buttons": "0x{v:04x}"}}\n'); last = v
                elif k == "e":
                    f.write(f'{{"esc": {fr}}}\n')
                else:
                    f.write(f'{{"rngseed": [{fr}, {v}]}}\n')
            f.write(f'{{"frame": {self.frame}, "buttons": "0x{last:04x}"}}\n')
        os.replace(path + ".tmp", path)

    def truncated(self, frame):
        return Movie(self.save, [o for o in self.ops if o[0] <= frame], min(frame, self.frame), self.ini)

    def mask_at(self, frame):
        m = 0
        for fr, k, v in self.ops:
            if fr > frame:
                break
            if k == "m":
                m = v
        return m

    def run_args(self, lo, hi):
        """the inputs of ticks lo+1..hi as a live `run` command's arguments"""
        segs, escs, rngs = [], [], []
        cur, at = self.mask_at(lo), lo + 1
        for fr, k, v in self.ops:
            if fr <= lo or fr > hi:
                continue
            if k == "m":
                if fr > at:
                    segs.append((cur, fr - at)); at = fr
                cur = v
            elif k == "e":
                escs.append(fr - lo)
            else:
                rngs.append((fr - lo, v))
        if hi + 1 > at:
            segs.append((cur, hi + 1 - at))
        s = ",".join(f"{m:x}:{n}" for m, n in segs)
        if escs:
            s += " esc=" + ",".join(map(str, escs))
        if rngs:
            s += " rng=" + ",".join(f"{t}:{v:x}" for t, v in rngs)
        return s

    def chunks(self, lo, hi, max_ticks=4000):
        """ticks lo+1..hi as [(a, b)] windows whose `run` fits the server: ≤ MAX_RUN_OPS ESC and rngseed ops each (it drops
        the rest silently), a line < MAX_LINE"""
        out, a = [], lo
        while a < hi:
            b = min(hi, a + max_ticks)
            while b > a + 1:
                esc = sum(1 for f, k, _ in self.ops if a < f <= b and k == "e")
                rng = sum(1 for f, k, _ in self.ops if a < f <= b and k == "r")
                if esc <= MAX_RUN_OPS and rng <= MAX_RUN_OPS and len(self.run_args(a, b)) < MAX_LINE:
                    break
                b = a + (b - a) // 2
            out.append((a, b))
            a = b
        return out


# ------------------------------------------------------------------ a live rhost process
class SessionEnded(Exception):
    """the rhost process went away mid-command: the game exited (EXIT on the title, a quit dialog) or crashed"""


class Live:
    def __init__(self, port, timeout=3600):
        last = None
        for _ in range(150):
            try:
                self.s = socket.create_connection(("127.0.0.1", port), timeout=5)
                break
            except OSError as e:
                last = e
                time.sleep(0.1)
        else:
            raise OSError(f"cannot connect to the live session on port {port}: {last}")
        self.s.settimeout(timeout)
        self.s.setsockopt(socket.IPPROTO_TCP, socket.TCP_NODELAY, 1)
        self.f = self.s.makefile("rwb")
        self.nprog = 0

    def cmd(self, line, check=True):
        self.f.write(line.encode() + b"\n")
        self.f.flush()
        r = self.f.readline().decode(errors="replace").rstrip("\n")
        if not r:
            raise SessionEnded()
        if check and not r.startswith("ok"):
            raise SystemExit(f"live: {r}\n  (command: {line[:200]})")
        return r

    @staticmethod
    def kv(r):
        return dict(t.split("=", 1) for t in r.split()[1:] if "=" in t)

    def prog(self, tokens):
        prog_check(tokens, "program " + " ".join(tokens[:8]) + (" …" if len(tokens) > 8 else ""))
        if self.nprog >= 250:
            self.nprog = 0
        pid = self.nprog
        self.nprog += 1
        self.cmd(f"prog {pid} " + " ".join(tokens))
        return pid

    def close(self):
        try:
            self.s.close()
        except OSError:
            pass


def num(v):
    if v != v or v in (float("inf"), float("-inf")):        # NaN / inf (an f32 column reading garbage)
        return v
    return int(v) if v == int(v) and abs(v) < 1e15 else v


def eval_exprs(lv, V, exprs):
    """the expressions' values now; batched (EVAL_CHUNK programs per `eval`), an over-long sum split (compile_parts)"""
    flat = [(i, p) for i, e in enumerate(exprs) for p in V.compile_parts(e)]
    vals = [0.0] * len(exprs)
    for c in range(0, len(flat), EVAL_CHUNK):
        batch = flat[c:c + EVAL_CHUNK]
        ids = [lv.prog(p) for _, p in batch]
        for (i, _), x in zip(batch, Live.kv(lv.cmd("eval " + ",".join(map(str, ids))))["v"].split(":")):
            vals[i] += float(x)
    return [num(v) for v in vals]


def sampled_cols(lv, V, exprs, room=MAX_SAMPLED):
    """programs for sampled columns (`run s=`) → (ids, slices): a column's value = the sum of its slice of the row"""
    ids, slices = [], []
    for e in exprs:
        parts = V.compile_parts(e)
        slices.append((len(ids), len(ids) + len(parts)))
        ids += [None] * len(parts)
        if len(ids) > room:
            raise SystemExit(f"at most {room} sampled programs per run (the live server's limit; a long sum column "
                             f"takes several): {len(ids)}+ for {len(exprs)} columns — split the watch list over two calls")
        for k, p in enumerate(parts):
            ids[slices[-1][0] + k] = lv.prog(p)
    return ids, slices


def fold_row(vals, slices):
    return [num(sum(vals[a:b])) for a, b in slices]


def parse_samples(text):
    """`run … e=1` samples "f:v:v;f:v:v" → [(frame, [float])]"""
    rows = []
    for row in filter(None, (text or "").split(";")):
        p = row.split(":")
        rows.append((int(p[0]), [float(x) for x in p[1:]]))
    return rows


def wine_env():
    """live sessions run without an X display, in the headless prefix (rhost.py wine_prefix: why it is separate)"""
    return {k: v for k, v in dict(os.environ, WINEPREFIX=RH.wine_prefix(True), WINEDEBUG="-all", **RH.NO_DISK_EVENTS).items()
            if k not in ("DISPLAY", "WAYLAND_DISPLAY")}


def staged_exe(host="wine"):
    """build if stale, stage the build content-addressed (wine root, or bin\\<sha> on the Windows box) → its Windows path"""
    if host == "win":
        RH.ensure_staged()
        return RH.bin_dir() + "\\rhost.exe"
    RH.wine_stage()
    return RH.bin_dir() + "\\rhost.exe"


# ---- where live sessions run. RD_HOST=wine (default): under wine on this box (headless prefix, admit_local).
# RD_HOST=win: natively on the Windows box (ssh $RHOST_WIN, session 0 — fine for the fake devices): started detached
# through WMI (sshd kills its job's processes on disconnect; a Win32_Process.Create child is not in that job), admitted
# by a machine-wide gate (one Global\chf-rhost-admit mutex: our rhost.exe processes under C:\chf-rhost < cap
# (queue\procs.txt, default 12) and > 1.5 GB free RAM, plus RD_WIN_MAX_SESSIONS live rd sessions); reached through an ssh
# local forward whose remote command waits on the rhost PID (the forward ends with the process). A session keeps the
# host it started on (session.json "host"); a rebuilt session takes the current choice.
# (openrecet's third host, the bunker NixOS box, is not carried over.)
RD_HOST = os.environ.get("RD_HOST", "wine")
HOSTS = ("wine", "win")
WIN_MAX_SESSIONS = int(os.environ.get("RD_WIN_MAX_SESSIONS", "8"))
WIN_ADMIT_WAIT = float(os.environ.get("RD_WIN_ADMIT_WAIT", "60"))
WIN_SESS = f"{RH.WROOT}\\runs\\drive"


def pick_host():
    if RD_HOST not in HOSTS:
        raise SystemExit(f"RD_HOST={RD_HOST!r}: wine | win")
    return RD_HOST


def local_listening(port):
    """is something LISTENing on 127.0.0.1:PORT here (the ssh forward is up)?"""
    for f in ("/proc/net/tcp", "/proc/net/tcp6"):
        try:
            for l in open(f).readlines()[1:]:
                p = l.split()
                if p[3] == "0A" and int(p[1].rsplit(":", 1)[1], 16) == port:
                    return True
        except OSError:
            pass
    return False


def free_local_port():
    s = socket.socket()
    s.bind(("127.0.0.1", 0))
    p = s.getsockname()[1]
    s.close()
    return p


def win_ps(ps, host=None):
    """a PowerShell command on the Windows box → (rc, stdout); transient ssh failures retried (RH.ssh_win's rule).
    No timeout: never kill ssh to the Windows box mid-command (CLAUDE.md Hosts)"""
    for attempt in range(4):
        r = subprocess.run(["ssh", "-o", "BatchMode=yes", "-o", "ConnectTimeout=8", host or RH.WIN, ps], text=True, capture_output=True)
        if r.returncode == 255 and RH.SSH_TRANSIENT.search(r.stderr) and attempt < 3:
            time.sleep(2 + 3 * attempt)
            continue
        return r.returncode, r.stdout
    return r.returncode, r.stdout


class NotAdmitted(SystemExit):
    """the Windows box's admission gave no slot in time"""


def win_spawn(name, ld, rhost_args, wait, tag):
    """ld (a local dir with the session's files) → C:\\chf-rhost\\runs\\drive\\NAME; start rhost there detached, admitted;
    → (windows pid, its live port)"""
    RH.win_disk_guard()   # a full C: wedges the box's sshd: refuse, and tell the agent to report it (no host fallback)
    exe = staged_exe("win")
    rd = f"{WIN_SESS}\\{name}"
    win_ps(f"New-Item -ItemType Directory -Force '{WIN_SESS}' | Out-Null")
    RH.scp(ld, f"{RH.WIN}:{WIN_SESS.replace(chr(92), '/')}/", recursive=True)
    shutil.rmtree(ld, ignore_errors=True)
    cl = " ".join([exe] + [f'"{x}"' if " " in x else x for x in rhost_args])
    q = f"{RH.WROOT}\\queue"
    ps = ("$ErrorActionPreference = 'Stop'\n"
          f"$rd = '{rd}'; $cl = '{cl.replace(chr(39), chr(39) * 2)}'\n"
          "$m = New-Object System.Threading.Mutex($false, 'Global\\chf-rhost-admit')\n"
          f"$deadline = (Get-Date).AddSeconds({wait}); $wpid = 0\n"
          "while ($true) {\n"
          f"  $cap = 12; try {{ $cap = [int](Get-Content '{q}\\procs.txt' -TotalCount 1 -ErrorAction Stop) }} catch {{}}\n"
          "  try { [void]$m.WaitOne() } catch [System.Threading.AbandonedMutexException] {}\n"
          f"  $ours = @(Get-CimInstance Win32_Process -Filter \"Name='rhost.exe'\" | Where-Object {{ $_.ExecutablePath -like '{RH.WROOT}\\*' }})\n"
          "  $n = $ours.Count; $mine = @($ours | Where-Object { $_.CommandLine -like '*\\runs\\drive\\*' }).Count\n"
          "  $free = (Get-CimInstance Win32_OperatingSystem).FreePhysicalMemory\n"
          f"  if ($mine -lt {WIN_MAX_SESSIONS} -and ($n -eq 0 -or ($n -lt $cap -and $free -gt 1500000))) {{\n"
          "    $r = Invoke-CimMethod -ClassName Win32_Process -MethodName Create -Arguments @{ CommandLine = $cl; CurrentDirectory = $rd }\n"
          "    $wpid = $r.ProcessId\n"
          f"    try {{ if ((Get-Content '{q}\\priority.txt' -TotalCount 1 -ErrorAction Stop).Trim() -eq 'low') {{ (Get-Process -Id $wpid).PriorityClass = 'BelowNormal' }} }} catch {{}}\n"
          "    Start-Sleep -Milliseconds 300; $m.ReleaseMutex(); break }\n"
          "  $m.ReleaseMutex()\n"
          f"  if ((Get-Date) -gt $deadline) {{ \"NOADMIT $n rhost processes (cap $cap), $mine rd sessions (cap {WIN_MAX_SESSIONS}), $([int]($free / 1024)) MB free (floor 1465)\"; Remove-Item $rd -Recurse -Force -ErrorAction SilentlyContinue; exit 0 }}\n"
          "  Start-Sleep -Milliseconds 500 }\n"
          "$t0 = Get-Date\n"
          "while (!(Test-Path \"$rd\\live.port\")) {\n"
          "  if (!(Get-Process -Id $wpid -ErrorAction SilentlyContinue) -or ((Get-Date) - $t0).TotalSeconds -gt 120) {\n"
          "    \"NOSTART pid $wpid\"; if (Test-Path \"$rd\\rhost.log\") { Get-Content \"$rd\\rhost.log\" -Tail 8 }; exit 0 }\n"
          "  Start-Sleep -Milliseconds 50 }\n"
          "\"LIVE $wpid \" + (Get-Content \"$rd\\live.port\" -TotalCount 1)\n")
    rc, out = win_ps(ps)
    m = re.search(r"^LIVE (\d+) (\d+) ", out, re.M)
    if not m:
        if "NOADMIT" in out:
            raise NotAdmitted(f"live session {tag} on {RH.WIN}: not admitted — " + out.split("NOADMIT", 1)[1].strip() +
                              ". Stop idle sessions (`./rd ls`, `./rd stop R`) or wait.")
        raise SystemExit(f"the live session did not start on {RH.WIN} ({rd}, rc {rc})\n{out[-800:]}")
    return int(m.group(1)), int(m.group(2))


def win_forward(wpid, wport):
    """an ssh local forward to the session's port, alive exactly as long as the Windows process → (ssh pid, local port)"""
    for attempt in range(4):
        lp = free_local_port()
        f = subprocess.Popen(["ssh", "-o", "BatchMode=yes", "-o", "ExitOnForwardFailure=yes", "-o", "ServerAliveInterval=30",
                              "-o", "ServerAliveCountMax=4", "-L", f"127.0.0.1:{lp}:127.0.0.1:{wport}", RH.WIN,
                              f"Wait-Process -Id {wpid} -ErrorAction SilentlyContinue"],
                             stdin=subprocess.DEVNULL, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, start_new_session=True)
        t0 = time.time()
        while f.poll() is None and time.time() - t0 < 30:
            if local_listening(lp):
                return f.pid, lp
            time.sleep(0.05)
        try:
            os.killpg(f.pid, signal.SIGKILL)       # only a forward that never came up (its remote command is a wait)
        except (ProcessLookupError, PermissionError):
            pass
        f.wait()
        time.sleep(1 + 2 * attempt)
    raise SystemExit(f"no ssh forward to the live session (pid {wpid}, port {wport}) on {RH.WIN}")


def spawn_live(tag, movie, upto=None, idle=1800, wait=300, host=None, src_trace=None, limit=None):
    """a live rhost (headless) on HOST (pick_host()): replays MOVIE to frame UPTO first — or SRC_TRACE (any dialect) up to
    LIMIT — → the session dict {host, pid, port, rundir[, fwd, wport]}: `port` is always a local port (wine: the session's
    own; win: the ssh forward's). Admitted by the host's machine-wide gate: WAIT seconds for a slot, else SystemExit"""
    host = host or pick_host()
    name = f"{tag}-{os.getpid()}-{int(time.time() * 1000) % 10 ** 9}"
    if host == "win":
        ld = os.path.join(RUNS, ".winstage", name)
        os.makedirs(ld)
    else:
        exe = staged_exe("wine")
        os.makedirs(SESS, exist_ok=True)
        ld = os.path.join(SESS, name)
        os.makedirs(ld)
    win = f"{WIN_SESS}\\{name}"
    RH.put_ini(ld, movie.ini or RH.trace_ini(src_trace))
    if os.path.exists(RH.VOLATILE):
        shutil.copy(RH.VOLATILE, ld)
    if movie.save:
        open(os.path.join(ld, "save.dat"), "wb").write(RH.save_bytes(movie.save))
    args = ["--exe", EXE_WIN, "--game", f"{RH.WROOT}\\game", "--run", win, "--live", "0", "--live-idle", str(idle)]
    if src_trace:
        shutil.copy(src_trace, os.path.join(ld, "trace.jsonl"))
        args += ["--trace", win + "\\trace.jsonl"] + (["--frames", str(limit)] if limit else [])
    else:
        upto = movie.frame if upto is None else upto
        seed = next((v for f, k, v in movie.ops if k == "r" and f == 0), None)
        if seed is not None:
            args += ["--seed", str(seed)]
        if upto > 0:
            movie.truncated(upto).write(os.path.join(ld, "trace.jsonl"))
            args += ["--trace", win + "\\trace.jsonl", "--frames", str(upto)]
    if host == "win":
        try:
            wpid, wport = win_spawn(name, ld, args, min(wait, WIN_ADMIT_WAIT), tag)
        finally:
            shutil.rmtree(ld, ignore_errors=True)
        s = {"host": "win", "ssh": RH.WIN, "pid": wpid, "wport": wport, "rundir": win}
        try:
            s["fwd"], s["port"] = win_forward(wpid, wport)
        except BaseException:
            kill_session(s)
            raise
        return s
    try:
        with RH.admit_local(wait=wait, what=f"live session {tag}"):
            p = subprocess.Popen(["wine", exe] + args, stdout=open(os.path.join(ld, "stdout.txt"), "w"), stderr=subprocess.DEVNULL,
                                 env=wine_env(), start_new_session=True, cwd=ld)
    except SystemExit:
        shutil.rmtree(ld, ignore_errors=True)
        raise
    pf = os.path.join(ld, "live.port")
    t0 = time.time()
    while not os.path.exists(pf):
        if p.poll() is not None or time.time() - t0 > 120:
            tail = open(os.path.join(ld, "rhost.log"), errors="replace").read()[-600:] if os.path.exists(os.path.join(ld, "rhost.log")) else ""
            if p.poll() is None:
                os.killpg(p.pid, signal.SIGKILL)
            raise SystemExit(f"the live session did not start ({ld})\n{tail}")
        time.sleep(0.05)
    return {"host": "wine", "pid": p.pid, "port": int(open(pf).read().split()[0]), "rundir": ld}


def kill_session(s):
    """end OUR session (never by name): wine — its process group; win — the ssh forward, then the Windows process by PID
    after checking its command line is this session's; drop its run dir"""
    if not s:
        return
    if s.get("host", "wine") == "win":
        if s.get("fwd"):
            try:
                os.killpg(s["fwd"], signal.SIGKILL)    # the forward's remote command only waits on the session's PID
            except (ProcessLookupError, PermissionError):
                pass
        rd = s.get("rundir", "")
        if not rd.startswith(WIN_SESS + "\\") or not s.get("pid"):
            return
        win_ps(host=s.get("ssh"), ps=f"$p = Get-CimInstance Win32_Process -Filter 'ProcessId={int(s['pid'])}'; "
               f"if ($p -and $p.Name -eq 'rhost.exe' -and $p.CommandLine -like '*{rd}*') {{ Stop-Process -Id {int(s['pid'])} -Force; "
               f"Wait-Process -Id {int(s['pid'])} -Timeout 10 -ErrorAction SilentlyContinue }}; "
               f"Remove-Item '{rd}' -Recurse -Force -ErrorAction SilentlyContinue; exit 0")   # the box it started on
        return
    try:
        os.killpg(s["pid"], signal.SIGKILL)
    except (ProcessLookupError, PermissionError):
        pass
    try:                        # a killpg can take the wineserver and leave wineboot's system processes behind
        RH.reap_wine_orphans()
    except Exception:
        pass
    rundir = s.get("rundir")
    if rundir and os.path.realpath(rundir).startswith(os.path.realpath(SESS) + os.sep):
        shutil.rmtree(rundir, ignore_errors=True)


def pid_alive(pid):
    try:
        os.kill(pid, 0)
        return True
    except (ProcessLookupError, PermissionError):
        return False


def sess_alive(s):
    """win: the forward lives exactly as long as the Windows process (its remote command waits on it)"""
    return bool(s) and pid_alive(s["fwd"] if s.get("host", "wine") == "win" else s["pid"])


def sess_file(s, f, dst):
    """copy file F of the session's run dir to DST → True when it exists"""
    if s.get("host", "wine") == "win":
        return subprocess.run(["scp", "-q", f"{s.get('ssh', RH.WIN)}:{s['rundir'].replace(chr(92), '/')}/{f}", dst], capture_output=True).returncode == 0 \
            and os.path.exists(dst)
    src = os.path.join(s["rundir"], f)
    if not os.path.exists(src):
        return False
    shutil.copy(src, dst)
    return True


def bin_id():
    """the live-session binary identity: a session of another rhost build is rebuilt by replay"""
    return RH.file_sha12(os.path.join(RH.BUILD, "rhost.exe"))


# ------------------------------------------------------------------ a run
class Run:
    def __init__(self, name, create=False, lock=True):
        """lock=False: a read-only view (movie, checkpoints, names) that never writes the run and does not wait for it"""
        if not re.fullmatch(r"[A-Za-z0-9][A-Za-z0-9._-]*", name):
            raise SystemExit(f"bad run name {name!r}")
        self.name, self.dir = name, os.path.join(RUNS, name)
        if create:
            os.makedirs(self.dir, exist_ok=True)
        elif not os.path.exists(os.path.join(self.dir, "meta.json")):
            raise SystemExit(f"no run {name!r} (rd ls; rd new {name} --from ..)")
        self.lock = None
        if lock:
            self.lock = open(os.path.join(self.dir, ".lock"), "w")
            try:
                fcntl.flock(self.lock, fcntl.LOCK_EX | fcntl.LOCK_NB)
            except OSError:
                self.lock.close()
                raise SystemExit(f"run {name} is busy: another rd command is working on it — wait for it")
        self.meta_p, self.sess_p, self.movie_p = (os.path.join(self.dir, f) for f in ("meta.json", "session.json", "movie.jsonl"))
        self.meta = json.load(open(self.meta_p)) if os.path.exists(self.meta_p) else {"checkpoints": {}, "poked": False}
        self.movie = Movie.load(self.movie_p) if os.path.exists(self.movie_p) else Movie()
        self.vars = Vars(self.dir)
        self.live, self.sess = None, None

    # ---- persistence
    def save_meta(self):
        self.meta["frame"] = self.movie.frame
        json.dump(self.meta, open(self.meta_p + ".tmp", "w"), indent=1)
        os.replace(self.meta_p + ".tmp", self.meta_p)

    def save_sess(self):
        json.dump(self.sess, open(self.sess_p + ".tmp", "w"))
        os.replace(self.sess_p + ".tmp", self.sess_p)

    def sync_movie(self):
        """the server's movie is the truth after any step / restore"""
        r = self.live.cmd("movie")
        ini = self.movie.ini
        self.movie = Movie.from_server(r, self.movie.save)
        self.movie.ini = ini
        self.movie.write(self.movie_p, comment=self.name, rel_to=self.dir)
        if "poked=1" in r:
            self.meta["poked"] = True
        self.save_meta()

    # ---- the session
    def attach(self, cached_only=False):
        """a live session at the movie's head: the cached one if it is still there and in step, else a fresh replay
        (cached_only: None instead of the replay)"""
        if self.live:
            return self.live
        s = json.load(open(self.sess_p)) if os.path.exists(self.sess_p) else None
        if s and sess_alive(s) and s.get("bin") == bin_id():
            try:
                lv = Live(s["port"])
                if int(Live.kv(lv.cmd("ping"))["frame"]) == self.movie.frame:
                    self.live, self.sess = lv, s
                    return lv
                lv.close()
            except (OSError, SessionEnded):
                pass
        if cached_only:
            return None
        if s:
            kill_session(s)
            if s.get("snaps") or s.get("mark") is not None:
                print("[the session was rebuilt (it ended, or rhost was rebuilt): its savestates are gone — checkpoints load by replay, "
                      "`ram mark` has to be taken again]")
        t0 = time.time()
        h = spawn_live(self.name, self.movie)
        try:
            self.live = Live(h["port"])
            k = Live.kv(self.live.cmd("ping"))
        except BaseException:
            kill_session(h)
            raise
        if int(k["frame"]) != self.movie.frame:
            raise SystemExit(f"the replayed session is at frame {k['frame']}, the movie at {self.movie.frame} (see {h['rundir']}/rhost.log on {h['host']})")
        self.sess = dict(h, epoch=int(k["epoch"]), snaps={}, mark=None, bin=bin_id())
        self.save_sess()
        if self.movie.frame > 2000:
            print(f"[session rebuilt by replaying {self.movie.frame} frames in {time.time() - t0:.1f}s]")
        return self.live

    def stop(self):
        s = json.load(open(self.sess_p)) if os.path.exists(self.sess_p) else None
        if s:
            kill_session(s)
            for w in s.get("workers", []):
                kill_session(w)
            os.remove(self.sess_p)

    def epoch_check(self, r):
        """an anchor on the server (explicit, or a search's) invalidated every savestate id we hold"""
        e = Live.kv(r).get("epoch")
        if e and int(e) != self.sess["epoch"]:
            if self.sess.get("mark") is not None:
                print("[the search re-anchored the savestates: the `ram mark` is gone — mark again before the action you want to diff]")
            self.sess.update(epoch=int(e), snaps={}, mark=None)    # undo entries name their (pid, epoch): stale ones replay

    def snap(self):
        r = self.live.cmd("snap")
        self.epoch_check(r)
        return int(Live.kv(r)["id"])

    def sid_ok(self, u):
        """is the undo entry's savestate one of THIS session's (same process, no re-anchor since)?"""
        return bool(self.sess and u.get("sid") is not None and u.get("pid") == self.sess["pid"] and u.get("epoch") == self.sess["epoch"])

    def push_undo(self, tail=False):
        """before every state-changing command: a savestate (instant undo while the session lives) + what a replay
        needs when it does not — the frame, the checkpoints, and for a step back in time (ck load, rewind: tail=True)
        a copy of the movie it cuts. The stack lives in meta.json: it survives session rebuilds."""
        u = {"sid": self.snap() if self.live else None, "pid": self.sess and self.sess["pid"], "epoch": self.sess and self.sess["epoch"],
             "frame": self.movie.frame, "cks": dict(self.meta.get("checkpoints", {})), "tail": None}
        if tail:
            os.makedirs(os.path.join(self.dir, "undo"), exist_ok=True)
            u["tail"] = f"undo/{int(time.time() * 1000)}-f{self.movie.frame}.jsonl"
            self.movie.write(os.path.join(self.dir, u["tail"]), comment=self.name + " (undo copy)")
        stack = self.meta.setdefault("undo", [])
        stack.append(u)
        while len(stack) > 8:
            old = stack.pop(0)
            if self.sid_ok(old) and old["sid"] not in ({v[0] for v in self.sess["snaps"].values()} | {self.sess.get("mark")}):
                self.live.cmd(f"free {old['sid']}", check=False)
            if old.get("tail") and os.path.exists(os.path.join(self.dir, old["tail"])):
                os.remove(os.path.join(self.dir, old["tail"]))
        self.save_meta()

    def drop_undo(self):
        """take back the entry a command pushed when it ended up changing nothing (a search that applied no path): `rd undo`
        must step back over the last change, not over a no-op"""
        stack = self.meta.get("undo", [])
        if not stack:
            return
        u = stack.pop()
        if self.live and self.sid_ok(u) and u["sid"] not in ({v[0] for v in self.sess["snaps"].values()} | {self.sess.get("mark")}):
            self.live.cmd(f"free {u['sid']}", check=False)
        if u.get("tail") and os.path.exists(os.path.join(self.dir, u["tail"])):
            os.remove(os.path.join(self.dir, u["tail"]))
        self.save_meta()

    CK_SNAP_MAX = 24                                   # live checkpoint savestates kept per session; older ones replay

    def free_ck_snaps(self, names=None):
        """free the live savestates of checkpoints NAMES (dropped or overwritten), then keep at most CK_SNAP_MAX of the
        rest (oldest freed first; their checkpoints stay, `ck load` replays to them). Savestates the undo stack or the
        ram mark hold are never freed. Without this a long drive (~110 `ck save`) exhausted the pool (2026-11-15)."""
        if not self.sess or not self.live:
            return
        snaps = self.sess.setdefault("snaps", {})
        keep = {u.get("sid") for u in self.meta.get("undo", []) if self.sid_ok(u)} | {self.sess.get("mark")}
        drop = [n for n in (names or []) if n in snaps]
        rest = [n for n in snaps if n not in drop]
        drop += rest[:max(0, len(rest) - self.CK_SNAP_MAX)]
        for n in drop:
            sid = snaps.pop(n)[0]
            if sid not in keep and sid not in {v[0] for v in snaps.values()}:
                self.live.cmd(f"free {sid}", check=False)

    # ---- reading state
    def ev(self, *exprs):
        return eval_exprs(self.attach(), self.vars, exprs)

    def status_line(self):
        lv = self.attach()
        k = Live.kv(lv.cmd("ping"))
        names = [n for n, d in self.vars.defs.items() if d.get("status")]
        vals = self.ev(*names) if names else []
        s = f"frame {k['frame']}  rng {k['rng']}  " + "  ".join(f"{n}={fmt(v)}" for n, v in zip(names, vals))
        if self.meta.get("poked"):
            s += "  [POKED: memory was written by hand — this run's movie does not reproduce it]"
        return s

    # ---- acting
    def play(self, spec, until=None, avoid=None, watch=(), every=0, quiet=False, rows=40, undo=True, changes=False):
        lv = self.attach()
        segs, escs, total = spec_to_run(parse_spec(spec), lambda e: lv.prog(self.vars.compile(e)))
        if not total:
            raise SystemExit("empty input spec")
        if undo:
            self.push_undo()
        cmd = f"run {segs}"
        if escs:
            cmd += " esc=" + ",".join(map(str, escs))
        if until:
            cmd += f" u={lv.prog(self.vars.compile(until))}"
        if avoid:
            cmd += f" a={lv.prog(self.vars.compile(avoid))}"
        ids, wsl = sampled_cols(lv, self.vars, watch)
        ev_names = [n for n, d in self.vars.defs.items() if d.get("event")]
        if any(self.vars.defs[n].get("maps") for n in ev_names):   # [RD leg14] 38 names fell off the 32-program cap: a name
            m_now = int(Live.kv(lv.cmd("eval " + str(lv.prog(self.vars.program("map")))))["v"].split(":")[0])  # with "maps" is tracked on those maps only
            ev_names = [n for n in ev_names if m_now in self.vars.defs[n].get("maps", [m_now])]
        if len(ids) + len(ev_names) > MAX_SAMPLED:      # the watch columns first; the event names get what is left
            if not quiet:
                print(f"[--watch takes {len(ids)} of the {MAX_SAMPLED} sampled programs: events not tracked this call: "
                      f"{' '.join(ev_names[MAX_SAMPLED - len(ids):])}]")
            ev_names = ev_names[:MAX_SAMPLED - len(ids)]
        ids += [lv.prog(self.vars.program(e)) for e in ev_names]
        nw = len(ids) - len(ev_names)
        cols = list(watch) + ev_names
        prev0 = None
        if cols:
            cmd += " s=" + ",".join(map(str, ids))
            cmd += f" e={every if (every and watch) else 1}"
            if ev_names:                                # the values before the first tick: a change ON it is an event too
                ev_ids = ids[nw:]
                prev0 = [float(f"{float(x):.9g}") for x in Live.kv(lv.cmd("eval " + ",".join(map(str, ev_ids))))["v"].split(":")]
        r = lv.cmd(cmd)
        k = Live.kv(r)
        self.sync_movie()
        self.save_sess()
        out = {"ran": int(k["ran"]), "stop": k["stop"], "frame": int(k["frame"]), "rows": [], "events": []}
        if cols and k.get("samples"):
            prev = prev0
            for f, vals in parse_samples(k["samples"]):
                if watch and (not every or (f - (out["frame"] - out["ran"])) % every == 0):
                    out["rows"].append((f, fold_row(vals[:nw], wsl)))
                evs = vals[nw:]
                if prev is not None:
                    for n, a, b in zip(ev_names, prev, evs):
                        if a != b:
                            out["events"].append((f, n, a, b))
                prev = evs
        if not quiet:
            print(f"ran {out['ran']} ticks ({out['stop']})  " + self.status_line())
            by = {}
            for f, n, a, b in out["events"]:
                by.setdefault(n, []).append((f, a, b))
            busy = {n for n, v in by.items() if len(v) > 8}        # a counter / a position: one line, not one per tick
            for n in sorted(busy):
                v = by[n]
                vals = [x[1] for x in v] + [v[-1][2]]
                print(f"  {n}: {len(v)} changes f{v[0][0]}..f{v[-1][0]}, {fmt(v[0][1])} → {fmt(v[-1][2])} (range {fmt(min(vals))}..{fmt(max(vals))}); "
                      f"first f{v[0][0]} {fmt(v[0][1])}→{fmt(v[0][2])}, last f{v[-1][0]} {fmt(v[-1][1])}→{fmt(v[-1][2])}")
            sparse = [e for e in out["events"] if e[1] not in busy]
            for f, n, a, b in sparse[:60]:
                print(f"  f{f}: {n} {fmt(a)} → {fmt(b)}")
            if len(sparse) > 60:
                print(f"  … {len(sparse) - 60} more events")
            if watch:
                print("  frame  " + "  ".join(watch))
                if changes:                         # only the rows whose watched values differ from the row before
                    kept, prev = [], None
                    for f, vals in out["rows"]:
                        if vals != prev:
                            kept.append((f, vals))
                        prev = vals
                    out["rows"] = kept
                if len(out["rows"]) > rows:
                    print(f"  … {len(out['rows']) - rows} earlier rows not shown (--rows N)")
                for f, vals in out["rows"][-rows:]:
                    print(f"  {f:6d} " + "  ".join(fmt(v) for v in vals))
        return out

    def load_frame(self, frame, sid=None, movie=None):
        """go to FRAME of this movie (or of MOVIE: an undo's copy): by savestate when one is held, else by a fresh
        replay of the prefix"""
        if sid is not None and self.live:
            r = self.live.cmd(f"restore {sid}", check=False)
            if r.startswith("ok") and int(Live.kv(r)["frame"]) == frame:
                self.sync_movie()
                return "savestate"
        if self.live:
            self.live.close()
        self.stop()
        self.live = None
        self.movie = (movie or self.movie).truncated(frame)
        self.movie.write(self.movie_p, comment=self.name, rel_to=self.dir)
        self.save_meta()
        self.attach()
        return "replay"

    def close(self):
        if self.live:
            self.live.close()
            self.live = None
        if self.lock:
            self.lock.close()
            self.lock = None


def fmt(v):
    if isinstance(v, float) and (v != v or v in (float("inf"), float("-inf"))):
        return str(v)
    if isinstance(v, float) and v != int(v):
        return f"{v:.4f}".rstrip("0").rstrip(".")
    return str(int(v))


# ------------------------------------------------------------------ earlier frames: rd scan / rd eval --at-frame
def replay_window(lv, movie, at, lo, hi, V, exprs):
    """LV stands at frame AT (≤ LO) of MOVIE: feed it MOVIE's own inputs (masks, ESC posts, rngseed ops) to LO, then
    sample EXPRS after every tick LO..HI → [(frame, [values])]. LO == HI: one row, any number of expressions."""
    k = Live.kv(lv.cmd("ping"))
    if int(k["frame"]) != at:
        raise SystemExit(f"scan: the session is at frame {k['frame']}, expected {at}")
    for a, b in movie.chunks(at, lo):
        k = Live.kv(lv.cmd("run " + movie.run_args(a, b)))
        if int(k["frame"]) != b:
            raise SystemExit(f"scan: the replay stopped at frame {k['frame']} (run {a}..{b}: {k.get('stop')})")
    if lo == hi:
        return [(lo, eval_exprs(lv, V, exprs))]
    ids, sl = sampled_cols(lv, V, exprs)
    first = [float(f"{float(x):.9g}") for x in Live.kv(lv.cmd("eval " + ",".join(map(str, ids))))["v"].split(":")]
    rows = [(lo, fold_row(first, sl))]           # (%.9g: as `run` prints its samples — one value, one spelling)
    for a, b in movie.chunks(lo, hi):
        k = Live.kv(lv.cmd(f"run {movie.run_args(a, b)} s={','.join(map(str, ids))} e=1"))
        got = parse_samples(k.get("samples"))
        if int(k["frame"]) != b or len(got) != b - a:
            raise SystemExit(f"scan: run {a}..{b} ended at frame {k['frame']} with {len(got)} rows")
        rows += [(f, fold_row(v, sl)) for f, v in got]
    return rows


def scan_frames(movie, V, lo, hi, exprs, live_run=None, tag="scan"):
    """EXPRS at every frame LO..HI of MOVIE's replay → (rows, info). Never changes a run. Two ways:
    - LIVE_RUN (a locked Run whose live session plays exactly MOVIE) holds a checkpoint savestate at or before LO: take a
      savestate at its head, restore the nearest checkpoint (after checking the session's movie there is MOVIE's), play
      MOVIE's inputs on, restore the head, free the savestate. The run's movie, checkpoints, undo stack stay as they were;
    - else a FRESH side session (the best host, as `rd new` picks it) replays MOVIE from boot to LO; stopped afterwards."""
    t0, info = time.time(), {}
    if live_run is not None and live_run.attach(cached_only=True):
        r, lv = live_run, live_run.live
        cks = r.meta.get("checkpoints", {})
        cands = [(sf, n, sid) for n, (sid, sf) in (r.sess.get("snaps") or {}).items()
                 if n in cks and cks[n]["frame"] == sf and sf <= lo]
        if r.movie.frame <= lo:
            cands.append((r.movie.frame, "head", None))
        best = max(cands, default=None)
        if best and best[2] is None:                    # the head itself (LO = HI = the run's frame)
            rows = replay_window(lv, movie, best[0], lo, hi, V, exprs)
            return rows, dict(how="the run's live session at its head", host=r.sess.get("host", "wine"), reach=0,
                              wall=time.time() - t0)
        if best:
            sf, n, sid = best
            sr = lv.cmd("snap", check=False)
            if sr.startswith("ok") and int(Live.kv(sr).get("epoch", -1)) == r.sess.get("epoch"):
                here = int(Live.kv(sr)["id"])
                try:
                    rr = lv.cmd(f"restore {sid}", check=False)
                    if rr.startswith("ok") and int(Live.kv(rr)["frame"]) == sf and \
                            Movie.from_server(lv.cmd("movie"), None).ops == movie.truncated(sf).ops:
                        rows = replay_window(lv, movie, sf, lo, hi, V, exprs)
                        return rows, dict(how=f"the run's live session from checkpoint {n} (f{sf})", host=r.sess.get("host", "wine"),
                                          reach=lo - sf, wall=time.time() - t0)
                    print(f"[checkpoint {n}'s savestate is not this movie's any more: replaying from boot instead]")
                finally:
                    lv.cmd(f"restore {here}")
                    lv.cmd(f"free {here}")
                    k = Live.kv(lv.cmd("ping"))
                    if int(k["frame"]) != r.movie.frame:
                        raise SystemExit(f"scan: the run's session did not return to its head (f{k['frame']}, movie f{r.movie.frame})")
            elif sr.startswith("ok"):                    # (the session.json epoch was stale: keep the truth)
                lv.cmd(f"free {Live.kv(sr)['id']}", check=False)
                r.epoch_check(sr)
                r.save_sess()
    h = spawn_live(tag, movie.truncated(hi), upto=lo, idle=300)
    try:
        lv = Live(h["port"])
        try:
            lv.cmd("ping")                              # answers once the replay to LO is done
            t1 = time.time()
            rows = replay_window(lv, movie, lo, lo, hi, V, exprs)
        finally:
            lv.close()
    finally:
        kill_session(h)
    return rows, dict(how=f"a fresh session replaying from boot", host=h["host"], reach=lo, wall=time.time() - t0,
                      spawn=t1 - t0, sample=time.time() - t1)


# ------------------------------------------------------------------ start points
def resolve_start(src):
    """--from → (Movie, replay source trace or None, frame limit)"""
    if src == "fresh":
        return Movie(None, [], 0), None, None
    if src.startswith("save:"):                      # save:DIGEST (`rd save R` kept it in $CHF_EPHE/saves) or a save.dat path
        if re.fullmatch(r"[0-9a-f]{16}", src[5:]):
            return Movie(RH.save_ref_path(src, ""), [], 0), None, None
        if not os.path.exists(src[5:]):
            raise SystemExit(f"--from {src}: no such file")
        return Movie(os.path.abspath(src[5:]), [], 0), None, None
    m = re.fullmatch(r"([^:@]+)(?::([^@]+))?(?:@(\d+))?", src)
    if not m:
        raise SystemExit(f"--from {src!r}: fresh | SCENARIO[@F] | RUN[:CHECKPOINT|@F] | save:PATH")
    name, ck, fr = m.group(1), m.group(2), m.group(3) and int(m.group(3))
    rd = os.path.join(RUNS, name)
    if os.path.exists(os.path.join(rd, "movie.jsonl")):
        mv = Movie.load(os.path.join(rd, "movie.jsonl"))
        if ck:
            cks = json.load(open(os.path.join(rd, "meta.json"))).get("checkpoints", {})
            if ck not in cks:
                raise SystemExit(f"run {name} has no checkpoint {ck!r} ({', '.join(cks) or 'none'})")
            fr = cks[ck]["frame"]
        return (mv.truncated(fr) if fr is not None else mv), None, None
    if os.path.exists(os.path.join(RH.scen_dir(name), "trace.jsonl")):
        tr, save = RH.scenario_inputs(name)
        return Movie(save, [], 0, RH.trace_ini(tr)), tr, fr
    raise SystemExit(f"--from {src!r}: no such run or scenario")


def cmd_new(a):
    rd = os.path.join(RUNS, a.run)
    if os.path.exists(os.path.join(rd, "meta.json")):
        if not a.force:
            raise SystemExit(f"run {a.run} exists (--force replaces it)")
        r = Run(a.run); r.stop(); r.close()
        shutil.rmtree(rd)
    mv, trace, limit = resolve_start(a.src)
    if a.ini:     # on top of the start's own (a scenario start replays its inputs under the combined ini)
        mv.ini = ",".join(filter(None, [mv.ini, a.ini]))
        RH.ini_text(mv.ini)       # validate
    r = Run(a.run, create=True)
    src_vars = os.path.join(RUNS, re.split(r"[:@]", a.src)[0], "vars.json")
    if not trace and os.path.exists(src_vars) and not a.src.startswith(("save:", "fresh")):
        shutil.copyfile(src_vars, os.path.join(r.dir, "vars.json"))      # a run started from a run keeps its names
        print(f"[run-local names inherited from {re.split(r'[:@]', a.src)[0]}]")
    r.meta.update(created=time.strftime("%Y-%m-%d %H:%M:%S"), start=a.src)
    r.movie = mv
    if trace:
        # an existing scenario (any trace dialect): replay it in a live session; its resolved inputs become our movie
        t0 = time.time()
        h = spawn_live(a.run + "-new", mv, src_trace=trace, limit=limit)
        try:
            r.live = Live(h["port"])
            k = Live.kv(r.live.cmd("ping"))
        except BaseException:
            kill_session(h)
            raise
        r.sess = dict(h, epoch=int(k["epoch"]), snaps={}, mark=None, bin=bin_id())
        r.sync_movie()
        r.save_sess()
        r.meta["start_frame"] = r.movie.frame          # where the start prefix ends (rd check judges after it)
        r.save_meta()
        print(f"[replayed {a.src} to frame {r.movie.frame} in {time.time() - t0:.1f}s]")
    else:
        r.movie.write(r.movie_p, comment=a.run, rel_to=r.dir)
        r.save_meta()
        r.attach()
    print(f"run {a.run}: {r.status_line()}")
    r.close()


# [RD leg14] a stop / accept state counts only if LOOK more ticks of neutral input (mask 0) from it keep --avoid false: the
# chase / walk / search ends used to sit on a hit already on its way (hp 45 → 14 kept by chase). Measured on map 28
# (leg-14-wyvern@139840, Elise idle): a thunderball spawns at f139960 and lands f140005 (45 ticks, 22 hp); breath shot 37 ticks
# (f127929 → f127966), head swing at state-4 tick 50. 30 catches each of them in its last 30 ticks; earlier there are ≥ 9 units
# of walking (0.3 / tick) left to dodge — the next search's job (50 also turned away states next to an enemy merely starting
# an attack). Cost: rhost `peek` ≈ 2 ms / tick on wine (30 ticks ≈ 60 ms, savestate + restore included).
LOOK = 30


def peek(lv, V, avoid, n=LOOK):
    """the first tick (1..n) at which `avoid` turns true over n neutral ticks from here (rhost `peek`: savestate, play,
    restore: the state and movie stay), 0 = none"""
    if not n or not avoid:
        return 0
    return int(Live.kv(lv.cmd(f"peek {int(n)} a={lv.prog(V.compile(avoid))}"))["hit"])


class SafeTrail:
    """[RD leg14] savestates along a walk / chase (one per step, the start always kept); finish() checks the end state with
    a look-ahead and, when it is unsafe (or the command stopped on --avoid), goes back to the latest kept state whose
    look-ahead is clean (the start when none is)"""
    def __init__(self, r, avoid, n=LOOK, keep=16):
        self.r, self.avoid, self.n, self.keep = r, avoid, n, keep
        self.lv = r.attach()
        self.snaps = []                                        # [(frame, sid)], [0] = the start

    def mark(self):
        if not self.avoid or not self.n:
            return
        k = Live.kv(self.lv.cmd("snap", check=False))
        if "id" not in k:
            return                                             # pool full: fewer back-off points, nothing else
        fr, sid = int(k["frame"]), int(k["id"])
        if self.snaps and self.snaps[-1][0] == fr:
            self.lv.cmd(f"free {sid}", check=False)
            return
        self.snaps.append((fr, sid))
        if len(self.snaps) > self.keep:
            self.lv.cmd(f"free {self.snaps.pop(1)[1]}", check=False)

    def finish(self, fired=False):
        """→ None (the end state is kept: safe) or a message (backed off: the state is the safe point now)"""
        try:
            if not self.avoid or not self.n:
                return None
            f_end = int(Live.kv(self.lv.cmd("ping"))["frame"])
            hit = 1 if fired else peek(self.lv, self.r.vars, self.avoid, self.n)
            if not hit:
                return None
            why = "stopped on --avoid" if fired else f"a hit on its way (--avoid true {hit} ticks into standing still)"
            for fr, sid in reversed(self.snaps):
                if fr >= f_end:
                    continue
                if not self.lv.cmd(f"restore {sid}", check=False).startswith("ok"):
                    continue
                if not peek(self.lv, self.r.vars, self.avoid, self.n):
                    self.r.sync_movie()
                    return f"{why} at f{f_end}: backed off to the last safe point f{fr} ({f_end - fr} ticks back)"
            if self.snaps:
                self.lv.cmd(f"restore {self.snaps[0][1]}", check=False)
                self.r.sync_movie()
                return f"{why} at f{f_end}: no safe point on the way: back at the start f{self.snaps[0][0]} (not safe either)"
            return f"{why} at f{f_end}: no savestate to back off to (kept)"
        finally:
            self.drop()

    def drop(self):
        for _, sid in self.snaps:
            self.lv.cmd(f"free {sid}", check=False)
        self.snaps = []


def look_warn(r, lv, hp0, n=LOOK):
    """no --avoid given: only say when standing still here gets hit within n ticks"""
    h = peek(lv, r.vars, f"hp < {r.ev('hp')[0]}", n) if n else 0
    if h:
        print(f"  ⚠ a hit lands {h} ticks into standing still here (no --avoid given: kept; --avoid 'hp < {hp0:g}' backs off)")


def cmd_play(a):
    r = Run(a.run)
    r.play(a.spec, until=a.until, avoid=a.avoid, watch=split_top(a.watch), every=a.every, rows=a.rows, changes=a.changes)
    r.close()


def cmd_walk(a):
    """steer toward (X, Z) with walk(X, Z) (camera-relative, re-read every tick) in chunks; stop on arrival (within --tol),
    --until / --avoid, a map change or an event start, or a stall (distance gained < --stall over the last 60 ticks)"""
    if len(a.points) % 2 or not a.points:
        raise SystemExit("walk takes X Z [X Z ..] (waypoints in order)")
    pts = [(a.points[i], a.points[i + 1]) for i in range(0, len(a.points), 2)]
    for i, (X, Z) in enumerate(pts):
        if not walk_one(a, X, Z, last=i == len(pts) - 1):
            break


def walk_one(a, X, Z, last):
    """one leg of cmd_walk → True when it arrived"""
    r = Run(a.run)
    tol = a.tol if last else max(a.tol, 1.5)
    d_expr = f"hypot(px - ({X}), pz - ({Z}))"
    stop = f"{d_expr} < {tol}"
    if a.until:
        stop = f"({stop}) or ({a.until})"
    lv = r.attach()
    ev = lambda e: float(Live.kv(lv.cmd(f"eval {lv.prog(r.vars.program(e))}"))["v"])
    map0, ev0, f0, sc0 = ev("map"), ev("event"), r.movie.frame, ev("scene")
    avoid = f"map != {int(map0)} or scene != {int(sc0)}" + ("" if ev0 else " or event != 0") + (f" or ({a.avoid})" if a.avoid else "")
    mask = f"walk({X}, {Z})" + (f" | {a.add}" if a.add else "")
    if not a.no_nav and not a.until and not a.add:
        try:
            Xf, Zf = float(X), float(Z)
        except ValueError:
            Xf = Zf = None
        gd = Xf is not None and nav_detour(map0, Xf, Zf, ev("px"), ev("pz"), tol=max(tol, 1.5))
        if gd:                                                 # the learned graph knows a wall is in the way
            trail = SafeTrail(r, a.avoid, a.look)
            trail.mark()
            ok, msg = nav_to(r, Xf, Zf, tol=max(tol, 1.5), avoid=a.avoid, time_limit=a.nav_time)
            back = trail.finish()
            px, pz = r.ev("px", "pz")
            print(f"walk → ({X}, {Z}): the learned map routes around ({gd:.0f} ticks vs straight "
                  f"{ev(d_expr) / NAV_SPEED:.0f}): nav: {msg}; at ({px:.2f}, {pz:.2f})  " + r.status_line())
            if back:
                print(f"  look-ahead: {back}  " + r.status_line())
            elif not a.avoid:
                look_warn(r, lv, r.ev("hp")[0], a.look)
            r.close()
            return ok and not back
    r.push_undo()
    trail = SafeTrail(r, a.avoid, a.look)                     # [RD leg14] back-off points: one per 30-tick step
    hist, why = [(r.movie.frame, ev(d_expr))], "max ticks"
    while r.movie.frame - f0 < a.max:
        trail.mark()
        n = min(30, a.max - (r.movie.frame - f0))
        o = r.play(f"{{{mask}}}*{n}", until=stop, avoid=avoid, quiet=True, undo=False)
        hist.append((r.movie.frame, ev(d_expr)))
        if o["stop"] == "until":
            why = "arrived" if ev(d_expr) < tol else "until"
            break
        if o["stop"] == "avoid":
            why = "map changed" if ev("map") != map0 else f"scene changed → {int(ev('scene'))}" if ev("scene") != sc0 else "event started" if (not ev0 and ev("event")) else "avoid"
            break
        old = [h for h in hist if h[0] <= r.movie.frame - 60]
        if old and old[-1][1] - hist[-1][1] < a.stall:
            why = f"stalled (distance {old[-1][1]:.2f} at f{old[-1][0]} → {hist[-1][1]:.2f})"
            break
    px, pz = ev("px"), ev("pz")
    print(f"walk → ({X}, {Z}): {why} after {r.movie.frame - f0} ticks; at ({px:.2f}, {pz:.2f}), distance {ev(d_expr):.2f}, "
          f"mask now {mask_name(int(ev(mask)))}  " + r.status_line())
    if why.startswith("stalled") and not a.no_nav:            # [owner 2026-12-06] route around it: A* on savestates
        ok, msg = nav_to(r, X, Z, tol=max(tol, 1.5), avoid=a.avoid, time_limit=a.nav_time)
        px, pz = r.ev("px", "pz")
        print(f"  nav → ({X}, {Z}): {msg}; at ({px:.2f}, {pz:.2f})  " + r.status_line())
        why = "arrived" if ok else why
    elif why.startswith("stalled"):
        print("  (an obstacle / wall / a slope: `rd nav`, a waypoint around it, or `rd look` the spot)")
    if why in ("map changed", "event started") or why.startswith("scene changed"):
        trail.drop()                                           # a new map / an event: nothing to back off to
    else:
        back = trail.finish(fired=why == "avoid")
        if back:
            print(f"  look-ahead: {back}  " + r.status_line())
            why = "backed off"
        elif not a.avoid:
            look_warn(r, lv, r.ev("hp")[0], a.look)
    r.close()
    return why == "arrived"


def cmd_chase(a):
    """steer toward the nearest live actor matching COND: the target is picked on the host every --every ticks and
    steered with walk(x, z) on plain numbers (a nested nearest() inside walk() overflows the server's program limit).
    Stops within --within of it, when none is left, on --until / --avoid, a map / scene change or an event start."""
    r = Run(a.run)
    cond = a.cond
    pool = getattr(a, "pool", "actor") or "actor"             # [RD leg03b] --pool obj: walk to field objects (stones, heals)
    fx, fy, fz, ft = ("o_x", "o_y", "o_z", "o_kind") if pool == "obj" else ("a_x", "a_y", "a_z", "a_type")
    if pool == "obj":                                          # [RD leg11] stones fallen into the void (y ~ -2000) stay listed
        cond = f"({cond}) and o_y > deathh" if cond else "o_y > deathh"
    sel = f"nearest({pool}, {cond})" if cond else f"nearest({pool})"
    map0, sc0, ev0 = r.ev("map", "scene", "event")
    avoid = f"map != {int(map0)} or scene != {int(sc0)}" + ("" if ev0 else " or event != 0") + (f" or ({a.avoid})" if a.avoid else "")
    f0, why = r.movie.frame, "max ticks"
    r.push_undo()
    trail = SafeTrail(r, a.avoid, a.look)                     # [RD leg14] back-off points (one per step) for the end check
    hist = []                                                  # (frame, slot, distance): stall = same slot, no progress
    navved = set()
    t_end = time.time() + a.time if a.time else None           # [RD leg05] fight's --time: nav fallbacks fit what is left
    def nav_tl():
        return a.nav_time if t_end is None else max(3.0, min(a.nav_time, t_end - time.time() - 3))
    planned, Wc = {}, []                                       # slot → mesh plan; the walk graph (built once per call)

    def plan_to(i, tx, ty, tz):
        """[RD leg14] the mesh route to the target's LEVEL (the highest standable floor at / below its y + 1.5 within 2 cells:
        a flier's floor too) → plan dict (+ "level"), {"ok": False, "why"} when no floor is under it, None = no mesh"""
        M = mesh_mod()
        if not Wc:
            mp, dh, wf = r.ev("map", "deathh", WALLFLOOR)
            try:
                Wc.append(M.Walk(M.load(int(mp)), deathh=dh, walls=bool(wf), max_drop=a.max_drop or 60.0))
            except (SystemExit, Exception) as e:               # a map without a collision file
                print(f"  chase: no mesh on map {int(mp)} ({type(e).__name__}: {e}): straight steer + nav fallback", flush=True)
                Wc.append(None)
        W = Wc[0]
        if W is None:
            return None
        i0, j0 = math.floor(tx / W.c), math.floor(tz / W.c)
        lvl = max((v for di in range(-2, 3) for dj in range(-2, 3) for v in W.levels(i0 + di, j0 + dj) if v <= ty + 1.5), default=None)
        if lvl is None:
            return {"ok": False, "why": f"no standable floor under it (y {ty:.1f}: over the void / in the air)", "level": None}
        px_, py_, pz_ = r.ev("px", "py", "pz")
        P = W.path((px_, py_, pz_), (tx, tz), lvl, tol=max(a.within, 1.5), ytol=2.0, time_limit=max(2.0, min(10.0, nav_tl() * 0.3)))
        P.update(level=lvl, W=W, map=int(map0), walls=W.walls)
        return P

    i = -1
    while r.movie.frame - f0 < a.max:
        if t_end is not None and time.time() > t_end:
            why = "time"
            break
        i = int(r.ev(sel)[0])
        if i < 0:
            why = "no target left"
            break
        tx, tz, d, ty, dy = r.ev(f"at({pool}, {i}, {fx})", f"at({pool}, {i}, {fz})", f"at({pool}, {i}, hypot({fx} - px, {fz} - pz))",
                                 f"at({pool}, {i}, {ft})", f"at({pool}, {i}, {fy}) - py")
        if d < a.within:
            why = f"within {a.within} of slot {i} (type {int(ty)}, distance {d:.2f}, height {dy:+.1f})"
            if pool == "obj" and not a.no_pick:                # [RD leg04b] stones need an `A` press; walking over one doesn't
                cn = f"count({pool}, {cond})" if cond else f"count({pool})"
                n0 = r.ev(cn)[0]
                # [RD leg05] A at 2.5 missed stones lying on stair steps (y 0.4-2 up): step onto it first (≤ 20 ticks), then A
                r.play(f"{{walk({tx}, {tz})}}*20", until=f"hypot(({tx}) - px, ({tz}) - pz) < 0.6 or {cn} < {int(n0)}",
                       avoid=avoid, quiet=True, undo=False)
                if r.ev(cn)[0] >= n0:
                    r.play("A .*8", avoid=avoid, quiet=True, undo=False)
                n1 = r.ev(cn)[0]
                why += f"; pressed A: {int(n0)} → {int(n1)} left" + ("" if n1 < n0 else " (not picked up: closer / again?)")
            break
        if not a.no_nav and i not in planned:                  # [RD leg14] plan to the target's level first (mesh)
            ty_ = r.ev(f"at({pool}, {i}, {fy})")[0]
            P = planned[i] = plan_to(i, tx, ty_, tz)
            if P is not None and not P["ok"] and P["why"].startswith("search budget"):
                print(f"  chase: mesh planner out of time on slot {i} ({P['why']}): straight steer + nav fallback", flush=True)
                P = planned[i] = None
            if P is not None and not P["ok"]:
                why = (f"unreachable slot {i} (type {int(ty)}): no route to its level"
                       + (f" y {P['level']:.1f}" if P.get("level") is not None else "") + f" ({P['why'] or 'no route'}; "
                       f"{d:.1f} away, height {dy:+.1f}): lock on + magic, or walk around")
                break
            wps = (P or {}).get("waypoints", [])
            if P is not None and (len(wps) > 2 or any(w["kind"] in ("drop", "jump") for w in wps)):
                navved.add(i)                                  # not one straight walk on this level: follow the plan
                trail.mark()
                ok, msg = nav_to(r, tx, tz, tol=max(a.within, 1.5), avoid=a.avoid, time_limit=nav_tl(), Y=P["level"], ytol=2.0,
                                 plan=P, max_drop=a.max_drop or 60.0)
                print(f"  chase: mesh route to slot {i}'s level y {P['level']:.1f} ({len(wps) - 1} waypoints, "
                      f"{sum(w['kind'] == 'drop' for w in wps)} drops, {sum(w['kind'] == 'jump' for w in wps)} jumps): {msg}", flush=True)
                hist = []
                continue
        if not a.no_nav and i not in navved and d > 2 * a.within and planned.get(i) is None:
            px_, pz_ = r.ev("px", "pz")
            gd = nav_detour(map0, tx, tz, px_, pz_, tol=max(a.within, 1.5))
            if gd:                                             # the learned graph says a wall is in the way: nav first
                navved.add(i)
                ok, msg = nav_to(r, tx, tz, tol=max(a.within, 1.5), avoid=a.avoid, time_limit=nav_tl())
                print(f"  chase: the learned map routes around to slot {i} ({gd:.0f} ticks vs straight {d / NAV_SPEED:.0f}): "
                      f"nav → ({tx:.1f}, {tz:.1f}): {msg}", flush=True)
                hist = []
                continue
        hist = [h for h in hist if h[1] == i] + [(r.movie.frame, i, d)]
        old = [h for h in hist if h[0] <= r.movie.frame - a.stall_ticks]
        if old and old[-1][2] - d < a.stall and not a.no_nav and i not in navved:
            navved.add(i)                                      # [owner 2026-12-06] once per slot: route to where it is now
            ok, msg = nav_to(r, tx, tz, tol=max(a.within, 1.5), avoid=a.avoid, time_limit=nav_tl())
            print(f"  chase: straight line stalled on slot {i}: nav → ({tx:.1f}, {tz:.1f}): {msg}", flush=True)
            hist = []
            continue
        if old and old[-1][2] - d < a.stall:
            why = (f"stalled on slot {i} (type {int(ty)}): distance {old[-1][2]:.2f} at f{old[-1][0]} → {d:.2f}, height {dy:+.1f} "
                   f"(unreachable? a wall / ledge / a floating target: lock on + magic, or walk around)")
            break
        stop = f"hypot(({tx}) - px, ({tz}) - pz) < {a.within}" + (f" or ({a.until})" if a.until else "")
        trail.mark()
        n = min(a.every, a.max - (r.movie.frame - f0))
        mask = f"walk({tx}, {tz})" + (f" | {a.add}" if a.add else "")
        o = r.play(f"{{{mask}}}*{n}", until=stop, avoid=avoid, quiet=True, undo=False)
        if o["stop"] == "until" and a.until and r.ev(a.until)[0]:
            why = "until"
            break
        if o["stop"] == "avoid":
            m, sc, ev = r.ev("map", "scene", "event")
            why = "map changed" if m != map0 else f"scene changed → {int(sc)}" if sc != sc0 else "event started" if (ev and not ev0) else "avoid"
            break
    if why == "max ticks" and i >= 0:                          # [RD leg05] the last step ended inside --within: say so
        d = r.ev(f"at({pool}, {i}, hypot({fx} - px, {fz} - pz))")[0]
        if d < a.within:
            why = f"within {a.within} of slot {i} at the tick limit (distance {d:.2f}; not picked up: run chase again)"
    print(f"chase {cond or 'any actor'}: {why} after {r.movie.frame - f0} ticks  " + r.status_line())
    back = None
    if why in ("map changed", "event started") or why.startswith("scene changed"):
        trail.drop()
    else:                                                      # [RD leg14] kept hp 45 → 14 on --avoid; ended on hits in flight
        back = trail.finish(fired=why == "avoid")
        if back:
            print(f"  look-ahead: {back}  " + r.status_line())
        elif not a.avoid:
            look_warn(r, r.attach(), r.ev("hp")[0], a.look)
    r.close()
    if back:
        raise SystemExit(4)                                    # fight: approach by search (dodging) or skip the slot
    if why.startswith(("stalled", "unreachable")) or why in ("max ticks", "time"):
        raise SystemExit(3)                                    # loops: stop chasing this target


# ------------------------------------------------------------------ pool listing [RD leg05b: drivers wrote /tmp scripts for it]
POOL_FIELDS = {   # name: (vars.json pool, field offsets from `slot`: (label, off, 'i' s32 | 'f' f32)); offsets = vars.json a_* / o_* / p_*
    "actor": [("type", 0x420, "i"), ("hp", 0x428, "f"), ("x", 0x3e0, "f"), ("y", 0x3e4, "f"), ("z", 0x3e8, "f"), ("down", 2700, "i"),
              ("face", 1052, "f")],
    "obj": [("kind", 0x28, "i"), ("x", 0, "f"), ("y", 4, "f"), ("z", 8, "f")],
    "prop": [("kind", -0x1dc, "i"), ("state", 0, "i"), ("hits", -4, "i"), ("x", -612, "f"), ("y", -608, "f"), ("z", -604, "f")],
    "haz": [("kind", 0, "i"), ("x", 88, "f"), ("y", 92, "f"), ("z", 96, "f")],
}
# [RD leg11/13] an obj below the map's death height (`deathh`, stage.idx deathheight) lies on the void floor: never reachable
POOL_LIVE = {"actor": lambda v: v["_live"] != 0, "obj": lambda v: v["kind"] != -1, "prop": lambda v: v["kind"] != -1,
             "haz": lambda v: v["kind"] != 0}


TYPE_STATS = 0x524a00                                          # [RD leg17] dword_524A00: 25 dwords per actor type
TYPE_FIELDS = {0: "hp", 1: "coins", 2: "Atk", 3: "Def", 4: "Magic", 5: "M-Def", 6: "element", 17: "stone%/hit", 21: "drop item",
               22: "drop chance"}
ELEMENTS = {0: "fire", 1: "water", 2: "wind", 3: "earth", 4: "none"}


def cmd_typestat(a):
    """decode actor types' stat rows from the exe's table (live memory): hp (before the stage multiplier), Atk, Def, Magic, M-Def,
    element, stone chance, drop; the rest raw"""
    import struct
    r = Run(a.run)
    lv = r.attach()
    for t in a.types:
        h = bytes.fromhex(lv.cmd(f"r {TYPE_STATS + 100 * t:x} 100").split()[1])
        vi, vf = struct.unpack("<25i", h), struct.unpack("<25f", h)
        # fields 7..13, 17, 18, 19 hold floats (17 = 20.0 = the stone %): show a field as float when its bits are clearly one
        v = [f"{vf[i]:g}" if abs(vi[i]) >= 0x01000000 else str(vi[i]) for i in range(25)]
        named = "  ".join(f"{TYPE_FIELDS[i]} {v[i]}" + (f" ({ELEMENTS.get(vi[i], '?')})" if i == 6 else "") for i in sorted(TYPE_FIELDS))
        rest = " ".join(f"[{i}]{v[i]}" for i in range(25) if i not in TYPE_FIELDS and vi[i])
        print(f"type {t:3d}: {named}" + (f"   other: {rest}" if rest else ""))
    print("(hp / damage scale by the stage multiplier: mechanics.md [RD leg15])")
    r.close()


def cmd_pool(a):
    """every live slot of a pool in one memory read: slot, fields, distance / height to Elise; sorted by distance"""
    import struct
    r = Run(a.run)
    P = r.vars.defs[a.pool]["pool"]
    base, stride, n = int(P["base"], 16), int(P["stride"]), int(P["n"])
    F = POOL_FIELDS[a.pool] + ([("_live", 0x424, "i")] if a.pool == "actor" else [])
    lo = min(0, min(o for _, o, _ in F))
    hi = max(o for _, o, _ in F) + 4
    lv = r.attach()
    h = bytes.fromhex(lv.cmd(f"r {base + lo:x} {stride * (n - 1) + hi - lo}").split()[1])
    px, py, pz, dh = r.ev("px", "py", "pz", "deathh")
    rows = []
    void = 0
    for i in range(n):
        v = {}
        for k, o, t in F:
            j = i * stride + o - lo
            v[k] = struct.unpack("<i" if t == "i" else "<f", h[j:j + 4])[0]
        if a.pool == "obj" and v["kind"] != -1 and v["y"] <= dh:
            void += 1
            continue
        if not POOL_LIVE[a.pool](v):
            continue
        v.pop("_live", None)
        d = ((v["x"] - px) ** 2 + (v["z"] - pz) ** 2) ** 0.5
        rows.append((d, i, v))
    rows.sort(key=lambda t: (t[0], t[1]))
    if a.kind is not None:
        k0 = "type" if a.pool == "actor" else "kind"
        rows = [t for t in rows if t[2][k0] in a.kind]
    print(f"{a.pool}: {len(rows)} live (base 0x{base:x} stride {stride}; slot VA = base + stride*i)  you ({px:.1f}, {py:.1f}, {pz:.1f})"
          + (f"  [{void} below the death height {dh:g} left out]" if void else ""))
    for d, i, v in rows[:a.max]:
        print(f"  [{i:3d}] dist {d:6.1f} dy {v['y'] - py:+6.1f}  " + "  ".join(
            f"{k} {v[k]:.4g}" if isinstance(v[k], float) else f"{k} {v[k]}" for k in v))
    r.close()


# ------------------------------------------------------------------ navigation: A* on savestates [owner 2026-12-06: before leg 4]
NAV_DIR = os.path.join(RH.EPHE, "drive", "nav")               # learned cell graphs, one per map (cold-safe: rebuilt by play)
NAV_DIRS = [(1, 0), (-1, 0), (0, 1), (0, -1), (0.7071, 0.7071), (-0.7071, 0.7071), (0.7071, -0.7071), (-0.7071, -0.7071)]
NAV_SPEED = 0.3                                                # walking speed per tick (field-state.md): the heuristic's unit


def nav_graph_path(m):
    return os.path.join(NAV_DIR, f"map{int(m)}.json")


def nav_graph_load(m, cs):
    """the cells learned on map M by earlier navs: {cell: {cell2: ticks}} (cell = 'i,j,k' at cell size cs)"""
    p = nav_graph_path(m)
    try:
        g = json.load(open(p))
    except (OSError, ValueError):
        return {}
    return g.get("edges", {}) if g.get("cs") == cs else {}


def nav_graph_save(m, cs, edges):
    os.makedirs(NAV_DIR, exist_ok=True)
    p = nav_graph_path(m)
    tmp = p + f".{os.getpid()}"
    json.dump({"cs": cs, "edges": edges}, open(tmp, "w"))
    os.replace(tmp, p)


def nav_guide(edges, cs, X, Z, tol):
    """learned guide: ticks from each learned (x, z) cell to the goal, Dijkstra from the cells near (X, Z) over the reversed
    edges; keyed 'i,j' (heights folded: ground at py −3.0 sits on a height-bucket edge, a learned trail and a nav's root
    disagreed on it [RD nav])"""
    import heapq
    rev = {}
    for a_, outs in edges.items():
        for b_, t in outs.items():
            rev.setdefault(b_, []).append((a_, t))
    guide, pq = {}, []
    for c in set(edges) | set(rev):
        i, j, _ = map(int, c.split(","))
        if math.hypot((i + 0.5) * cs - X, (j + 0.5) * cs - Z) < tol + cs:
            guide[c] = 0.0
            pq.append((0.0, c))
    heapq.heapify(pq)
    while pq:
        d, c = heapq.heappop(pq)
        if d > guide.get(c, 1e18):
            continue
        for a_, t in rev.get(c, ()):
            if d + t < guide.get(a_, 1e18):
                guide[a_] = d + t
                heapq.heappush(pq, (d + t, a_))
    g2 = {}
    for c_, v in guide.items():
        k2 = c_.rsplit(",", 1)[0]
        g2[k2] = min(v, g2.get(k2, 1e18))
    return g2


def nav_detour(m, X, Z, px, pz, tol=1.5, cs=4.0):
    """does the learned graph of map m say the straight line from (px, pz) to (X, Z) is not walkable? It does when it routes
    from the player's cell to the goal and the line crosses a cell nobody walked through (the length ratio missed the Cave:
    its learned route was 545 ticks vs 471 straight, the straight chase slid along walls 550 ticks taking 21 hp [RD nav])
    → the learned route in ticks (walk / chase then nav at once), else None"""
    edges = nav_graph_load(m, cs)
    if not edges:
        return None
    gd = nav_guide(edges, cs, X, Z, tol).get(f"{math.floor(px / cs)},{math.floor(pz / cs)}")
    if gd is None:
        return None
    known = set()
    for a_, o in edges.items():
        for c in (a_, *o):
            known.add(c.rsplit(",", 1)[0])
    n = max(1, int(math.hypot(X - px, Z - pz) / (cs / 4)))
    for k in range(1, n):
        x, z = px + (X - px) * k / n, pz + (Z - pz) * k / n
        if f"{math.floor(x / cs)},{math.floor(z / cs)}" not in known:
            return gd
    return None


def mesh_plan(r, X, Z, Y=None, tol=1.5, ytol=1.0, jump=True, time_limit=15.0, W=None, max_drop=60.0):
    """the walk-graph route (tools/drive/mesh.py Walk.path) from Elise to (X, Z[, Y]) on this map → plan dict (+ "W": the
    graph, for replans), or None when the map has no usable mesh (the error is printed)"""
    M = mesh_mod()
    mp, px, py, pz, dh, wf = r.ev("map", "px", "py", "pz", "deathh", WALLFLOOR)
    try:
        W = W or M.Walk(M.load(int(mp)), deathh=dh, walls=bool(wf), max_drop=max_drop or 60.0)
        P = W.path((px, py, pz), (X, Z), Y, tol=tol, ytol=max(ytol, 2.0), jumps=jump, time_limit=time_limit)
    except (SystemExit, Exception) as e:                       # a map without a collision file / a parse failure
        print(f"  mesh: no plan on map {int(mp)} ({type(e).__name__}: {e}): plain search", flush=True)
        return None
    P["map"], P["walls"], P["W"] = int(mp), bool(wf), W
    return P


def nav_steer(r, lv, wp, tol, ytol, avoid_id, max_ticks, jump=False, standing=False):
    """walk(x, z) straight at a mesh waypoint (no search): one `run` per 10 ticks; a jump waypoint holds B on the first
    2 ticks. Arrival = within tol and |py − y| < ytol (+ vy == 0 when standing). Fails (state restored) on avoid, a stall
    (< 0.6 closer in 45 ticks), a fall to > 3 below the waypoint's level (landed on a lower floor), or max_ticks
    → (arrived, ticks, why)"""
    V = r.vars
    x, y, z = wp["x"], wp["y"], wp["z"]
    d = f"hypot(px - ({x}), pz - ({z}))"
    u = lv.prog(V.compile(f"{d} < {tol} and abs(py - ({y})) < {ytol}" + (" and vy == 0" if standing else "")))
    w = lv.prog(V.compile(f"walk({x}, {z})"))
    sid = int(Live.kv(lv.cmd("snap"))["id"])
    q = ",".join(str(lv.prog(V.compile(e))) for e in ("py", "vy", d, "px", "pz"))
    ticks, why, hist, ok, at, good = 0, "max ticks", [], False, None, None
    y_lo = min(y, float(Live.kv(lv.cmd(f"eval {q}"))["v"].split(":")[0])) - 3   # below both ends = fell (lower floor / void)
    if jump:
        wj = lv.prog(V.compile(f"walk({x}, {z}) | {BTN['B']}"))
        k = Live.kv(lv.cmd(f"run p{wj}:2 u={u} a={avoid_id}"))
        ticks += int(k["ran"])
        why = "avoid" if k["stop"] == "avoid" else why
    while ticks < max_ticks and why != "avoid":
        k = Live.kv(lv.cmd(f"run p{w}:10 u={u} a={avoid_id}"))
        ticks += int(k["ran"])
        if k["stop"] == "until":
            ok, why = True, "arrived"
            break
        if k["stop"] == "avoid":
            why = "avoid"
            break
        py_, vy_, dd, px_, pz_ = (float(v) for v in Live.kv(lv.cmd(f"eval {q}"))["v"].split(":"))
        at = (px_, py_, pz_)
        if py_ < y_lo:
            why = f"fell below the waypoint (y {py_:.1f} vs {y:.1f})"
            break
        good = (px_, py_, pz_)
        hist.append((ticks, dd))
        old = [h for h in hist if h[0] <= ticks - 45]
        if old and old[-1][1] - dd < 0.6:
            why = f"stalled at distance {dd:.1f}"
            break
    if not ok:
        lv.cmd(f"restore {sid}")
    lv.cmd(f"free {sid}", check=False)
    nav_steer.at, nav_steer.good = at, good                    # where it stopped / was last on its level (before the restore):
    #                                                            replans block there
    return ok, ticks, why


def nav_to(r, X, Z, tol=1.5, cs=4.0, step=14, avoid=None, time_limit=60.0, weight=3.0, jump=False, best=True, patience=60,
           hp_cost=30.0, Y=None, ytol=1.0, grounded=False, leave=False, leave_to=None, mesh=True, plan_time=None, quiet=False,
           plan=None, max_drop=60.0):
    """mesh-guided navigation [owner 2026-12-08]: plan a level-aware route on the map's collision mesh (mesh_plan), then
    follow it waypoint by waypoint — a straight walk(x, z) steer first (nav_steer), the savestate A* (nav_search, Y = the
    waypoint's level, short limit) when the steer fails — and finish with nav_search to the real goal with every option
    (tol, Y / ytol / grounded, leave / leave_to). A failed segment falls back to the plain search from where she is, with
    the time left. mesh=False, or no usable plan (no mesh, no route within 3 of the goal): nav_search alone, as before.
    plan = a mesh_plan result already made (chase / fight: planned to the target's level); max_drop = the planner's drop cap.
    → (arrived, message)"""
    kw = dict(cs=cs, step=step, avoid=avoid, weight=weight, best=best, patience=patience, hp_cost=hp_cost)
    if not mesh:
        return nav_search(r, X, Z, tol=tol, time_limit=time_limit, jump=jump, Y=Y, ytol=ytol, grounded=grounded, leave=leave,
                          leave_to=leave_to, **kw)
    t0 = time.time()
    X, Z = (float(r.ev(str(v))[0]) for v in (X, Z))
    P = plan or mesh_plan(r, X, Z, None if Y is None else float(Y), tol=max(tol, 0.75), ytol=ytol, jump=True,
                          time_limit=plan_time if plan_time else max(3.0, min(15.0, time_limit * 0.3)), max_drop=max_drop)
    if P is not None and not quiet:
        print(f"  map {P['map']} " + "\n".join(mesh_mod().plan_lines(P)), flush=True)
    wps = (P or {}).get("waypoints", [])
    usable = P is not None and len(wps) > 1 and (P["ok"] or P.get("dist", 1e9) < 3.0)
    if not usable:
        if P is not None and not quiet:
            print("  mesh: no route to the goal: plain search", flush=True)
        return nav_search(r, X, Z, tol=tol, time_limit=max(3.0, time_limit - (time.time() - t0)), jump=jump, Y=Y, ytol=ytol,
                          grounded=grounded, leave=leave, leave_to=leave_to, **kw)
    lv = r.attach()
    m0, sc0, ev0 = r.ev("map", "scene", "event")
    av = f"map != {int(m0)} or scene != {int(sc0)}" + ("" if ev0 else " or event != 0") + (f" or ({avoid})" if avoid else "")
    r.push_undo()
    f0, hp0 = r.movie.frame, r.ev("hp")[0]
    log, failed, replans, nwp = [], None, 0, 0
    inner = wps[1:-1] if P["ok"] else wps[1:]                   # the goal itself: the final nav_search (all options)
    n = 0
    while n < len(inner):
        wp = inner[n]
        n += 1
        left = time_limit - (time.time() - t0)
        if left < 3:
            failed = f"time limit before waypoint {n}"
            break
        air = wp["kind"] in ("drop", "jump")
        nxt = inner[n] if n < len(inner) else None
        stol = 0.5 if (nxt and nxt["kind"] in ("drop", "jump")) else (1.0 if air else 1.5)   # take-off points: tight
        px, py, pz = r.ev("px", "py", "pz")
        a_id = lv.prog(r.vars.compile(av))                    # program ids are a 250-slot ring: compile it fresh each time
        ok, t, why = nav_steer(r, lv, wp, stol, 1.0 if air else 2.0, a_id, max_ticks=int(
            math.hypot(wp["x"] - px, wp["z"] - pz) / NAV_SPEED * 1.6 + 60 + (200 if air else 0)),
            jump=wp["kind"] == "jump", standing=air)
        stall = nav_steer.at if why.startswith("stalled") else None
        how = "steer"
        if not ok:
            r.sync_movie()
            ok, msg = nav_search(r, wp["x"], wp["z"], tol=max(stol, 1.5), time_limit=min(left - 2, 6.0 if air else 10.0),
                                 jump=jump or wp["kind"] == "jump",
                                 Y=wp["y"], ytol=1.0 if air else 2.0, grounded=air, undo=False, **dict(kw, best=False))
            how = f"steer {why} → search: {msg.split(' (')[0]}"
        nwp += ok
        px, py, pz = r.ev("px", "py", "pz")
        log.append(f"    wp {n} {wp['kind']} ({wp['x']:.1f}, {wp['y']:.1f}, {wp['z']:.1f}): {'ok' if ok else 'FAILED'} by {how}; "
                   f"at ({px:.1f}, {py:.1f}, {pz:.1f}) f{int(Live.kv(lv.cmd('ping'))['frame'])}")
        if not quiet:
            print(log[-1], flush=True)
        if ok:
            continue
        fell = why.startswith("fell") and nav_steer.good is not None
        if (stall or air or fell) and replans < 4 and time_limit - (time.time() - t0) > 8:
            # a wall the mesh does not know (retail's side collision): block those walk edges (learned, per map) and replan;
            # a jump / drop that missed: block that edge
            replans += 1
            if air:
                P["W"].block_edge(wp["edge"])
                nb, stall = 1, nav_steer.at or (wp["x"], wp["y"], wp["z"])
            else:
                stall = stall or nav_steer.good
                nb = P["W"].block_near(stall[0], stall[1], stall[2], wp["x"] - stall[0], wp["z"] - stall[2])
                # nothing new near there (her restored start is elsewhere): block this leg of the route itself
                nb += P["W"].block_chain([tuple(c) for c in P["nodes"]], inner[n - 2]["ci"] if n >= 2 else 0, wp["ci"], stall)
            P2 = None if nb == 0 else mesh_plan(r, X, Z, None if Y is None else float(Y), tol=max(tol, 0.75), ytol=ytol, jump=True, W=P["W"],
                           time_limit=max(3.0, min(10.0, (time_limit - (time.time() - t0)) * 0.3)))
            if P2 and len(P2["waypoints"]) > 1 and (P2["ok"] or P2.get("dist", 1e9) < 3.0):
                if not quiet:
                    print(f"  mesh: {why} at ({stall[0]:.1f}, {stall[1]:.1f}, {stall[2]:.1f}): {nb} edges blocked (learned); "
                          f"replan {replans}:\n" + "\n".join(mesh_mod().plan_lines(P2)), flush=True)
                P, wps = P2, P2["waypoints"]
                inner = wps[1:-1] if P["ok"] else wps[1:]
                n = 0
                continue
        failed = f"waypoint {n} ({wp['kind']})"
        break
    left = max(3.0, time_limit - (time.time() - t0))
    if failed is None and not leave and not leave_to:           # the goal: a straight steer first, then the full search
        g = {"x": X, "z": Z, "y": wps[-1]["y"] if Y is None else float(Y)}
        a_id = lv.prog(r.vars.compile(av))
        lastj = wps[-1]["kind"] == "jump"                      # the goal is across a gap / up a lip: jump at once
        ok, t, why = nav_steer(r, lv, g, tol, ytol if Y is not None else 50.0, a_id, jump=lastj,
                               max_ticks=int(math.hypot(X - r.ev("px")[0], Z - r.ev("pz")[0]) / NAV_SPEED * 1.6 + 60), standing=grounded)
        if ok:
            r.sync_movie()
            r.save_sess()
            fr = r.movie.frame
            return True, (f"arrived by the mesh plan ({nwp + 1} waypoints, {replans} replans) in {fr - f0} ticks, hp {hp0:g} → {r.ev('hp')[0]:g} "
                          f"({time.time() - t0:.1f}s)")
    if failed and not quiet:
        print(f"  mesh: {failed} failed: plain search to the goal from here ({left:.0f}s left)", flush=True)
    r.sync_movie()
    ok, msg = nav_search(r, X, Z, tol=tol, time_limit=left, jump=jump or wps[-1]["kind"] == "jump", Y=Y, ytol=ytol, grounded=grounded,
                         leave=leave, leave_to=leave_to, undo=False, **kw)
    r.sync_movie()
    r.save_sess()
    if r.movie.frame == f0:
        r.drop_undo()
    return ok, (f"mesh plan {nwp} waypoints reached" + (f" ({failed} failed)" if failed else "") + f", {replans} replans, then search: {msg}; "
                f"total {r.movie.frame - f0} ticks, {time.time() - t0:.1f}s")


def nav_search(r, X, Z, tol=1.5, cs=4.0, step=14, avoid=None, time_limit=60.0, weight=3.0, jump=False, best=True, patience=60,
               hp_cost=30.0, Y=None, ytol=1.0, grounded=False, leave=False, leave_to=None, undo=True):
    """A* from the player's position to within `tol` of (X, Z) on in-process savestates: a node = a savestate in a grid cell
    (cs units on x / z, 6 on height); an expansion restores it and walks `step` ticks in each of 8 WORLD directions
    (`walk(px + dx, pz + dz)`, camera-relative re-read per tick), and with `jump` also each direction with a jump press;
    a move that leaves the cell makes a node (kept when the cell is new or reached cheaper). g = ticks + hp_cost per hp lost
    (routes that take hits lose to ones that don't, without forbidding them: --avoid does that), h = straight
    distance / 0.3 per tick, or the ticks along the cells learned on this map by earlier navs (NAV_DIR) when they reach the
    goal. Stops on arrival (the state stays there: the movie holds the path), on time_limit (best=True: goes to the node
    nearest the goal), when the open set is empty, or when within 3·cs of the goal no node got closer for `patience`
    expansions (the goal point is inside a wall / prop: [RD nav] the Cave exit's walk point was). Every arrival / move is real play: enemies, hits, doors as they are.
    Y (+ ytol): arrival also needs |py − Y| < ytol (a ledge / upper floor; "closest" then counts height too); grounded: and
    vy == 0 (standing, not mid-jump / falling) [leg-4 gap]. leave: a map change counts as arrival (target a point past an
    exit) instead of a pruned move. The best-effort "nearest node" is only ever a standing one (vy == 0): [RD leg04b] it was
    mid-fall into lava.
    undo=False: the caller pushed the undo entry (mesh-guided nav_to: one entry for the whole route).
    → (arrived: bool, message)"""
    import heapq
    lv = r.attach()
    X, Z = (float(r.ev(str(v))[0]) for v in (X, Z))           # numbers or expressions (walk passes its waypoints as text)
    m0, sc0, ev0 = r.ev("map", "scene", "event")
    V = r.vars
    dist = f"hypot(px - ({X}), pz - ({Z}))"
    av = ("" if leave else f"map != {int(m0)} or ") + f"scene != {int(sc0)}" + ("" if ev0 else " or event != 0") + (f" or ({avoid})" if avoid else "")
    until = f"{dist} < {tol}" + (f" and abs(py - ({float(Y)})) < {ytol}" if Y is not None else "") + (" and vy == 0" if grounded else "")
    if leave_to:                                               # [RD leg10] --leave went FORWARD to map 24 instead of to the world map:
        leave = True                                           # only a change where LEAVE_TO holds arrives; any other is pruned
        chg = f"(map != {int(m0)} or scene != {int(sc0)})"
        av = f"({chg} and not ({leave_to}))" + ("" if ev0 else f" or (event != 0 and not {chg})") + (f" or ({avoid})" if avoid else "")
        until = f"({until}) or ({chg} and ({leave_to}))"
    elif leave:
        until = f"({until}) or map != {int(m0)}"
    u_id, a_id = lv.prog(V.compile(until)), lv.prog(V.compile(av))

    def gdist(p):                                              # distance to the goal (with height when Y is given)
        d = math.hypot(p[0] - X, p[2] - Z)
        return d if Y is None else math.hypot(d, max(0.0, abs(p[1] - float(Y)) - ytol))
    pos_ids = [lv.prog(V.compile(e)) for e in ("px", "py", "pz", "hp", "vy")]
    idle = lv.prog(V.compile("0"))
    acts = []                                                  # (name, segments)
    for dx, dz in NAV_DIRS:
        w = lv.prog(V.compile(f"walk(px + ({dx * 10:.4f}), pz + ({dz * 10:.4f}))"))
        acts.append(f"p{w}:{step}")
        if jump:
            wj = lv.prog(V.compile(f"walk(px + ({dx * 10:.4f}), pz + ({dz * 10:.4f})) | {BTN['B']}"))
            acts.append(f"p{wj}:2,p{w}:{step * 2 - 2}")

    def pos():
        return [float(x) for x in Live.kv(lv.cmd("eval " + ",".join(map(str, pos_ids))))["v"].split(":")]

    def cell(p):
        return f"{math.floor(p[0] / cs)},{math.floor(p[2] / cs)},{math.floor(p[1] / 6 + 0.5)}"

    edges = nav_graph_load(m0, cs)
    g2 = nav_guide(edges, cs, X, Z, tol)

    def h(p, c):
        e = math.hypot(p[0] - X, p[2] - Z) / NAV_SPEED
        gd = g2.get(c.rsplit(",", 1)[0])
        return e if gd is None else max(e, gd)

    t0 = time.time()
    if undo:
        r.push_undo()
    mine = set()                                               # savestates this search took (freed at the end)

    def take():
        k = lv.cmd("snap", check=False)
        if not k.startswith("ok"):
            return None
        r.epoch_check(k)
        sid = int(Live.kv(k)["id"])
        mine.add(sid)
        return sid

    def free(sid):
        if sid in mine:
            lv.cmd(f"free {sid}", check=False)
            mine.discard(sid)

    p0 = pos()
    if r.ev(until)[0]:
        if undo:
            r.drop_undo()
        return True, "already there"
    root = take()
    if root is None:
        if undo:
            r.drop_undo()
        return False, "no savestate (pool full: free checkpoints or `rd stop`)"
    c0 = cell(p0)
    bestg = {c0: 0}
    adir = [NAV_DIRS[i // (2 if jump else 1)] for i in range(len(acts))]

    def order(p):
        """the moves best first: toward the lowest-guide (learned) cell one cell away, else toward the goal"""
        def key(i):
            dx, dz = adir[i]
            q = (p[0] + dx * cs, p[1], p[2] + dz * cs)
            return h(q, cell(q)) + (i % 2 if jump else 0) * 0.01
        return sorted(range(len(acts)), key=key)
    node = {c0: [root, p0, 0, order(p0)]}                      # cell → [sid, pos, g, moves not tried yet]
    heap = [(weight * h(p0, c0), 0, c0)]
    closest = (gdist(p0), c0, root)
    last_better = 0
    learned, expanded, ticks, why, goal = 0, 0, 0, "open set empty (walled in? try --jump, a smaller --cs, or a nearer goal)", None
    moved = False                                              # did any move leave its cell? (no: Elise ignores input)
    while heap:
        if time.time() - t0 > time_limit:
            why = f"time limit {time_limit:g}s"
            break
        if closest[0] < 3 * cs and expanded - last_better > patience:
            why = f"no closer node in {patience} expansions near the goal (the point is in a wall? a nearer --tol / another point)"
            break
        f, g, c = heapq.heappop(heap)
        nd = node.get(c)
        if not nd or nd[2] != g:
            continue
        sid, p, _, todo = nd
        expanded += 1
        # partial expansion: moves best first; after the first one that makes a node no worse than this one (f), this node
        # goes back on the heap a little worse, its other moves wait (a right guide costs ~1 move per cell, not 8)
        while todo:
            i = todo.pop(0)
            if lv.cmd(f"restore {sid}", check=False).split()[0] != "ok":
                why = "a savestate vanished (re-anchored?)"
                heap, todo = [], []
                break
            k = Live.kv(lv.cmd(f"run {acts[i]} u={u_id} a={a_id}"))
            ran = int(k["ran"])
            ticks += ran
            if k["stop"] == "avoid":
                continue
            q = pos()
            cq = cell(q)
            gq = g + ran + hp_cost * max(0.0, p[3] - q[3])
            if k["stop"] == "until":
                goal = (cq, q, gq)
                break
            if cq == c and leave:                              # [RD leg04b] an exit edge crossed inside the cell: the map
                k = Live.kv(lv.cmd(f"run p{idle}:30 u={u_id} a={a_id}"))   # flips ~16 ticks later, input ignored
                ran += int(k["ran"]); ticks += int(k["ran"])
                if k["stop"] == "until":
                    q = pos()
                    goal = (cell(q), q, g + ran)
                    break
            if cq == c:
                continue                                       # blocked (or too short a move): no new node
            moved = True
            o = edges.setdefault(c, {})
            if cq not in o or ran < o[cq]:
                learned += cq not in o
                o[cq] = ran
            if gq >= bestg.get(cq, 1e18):
                continue
            nsid = take()
            if nsid is None:                                   # pool full: drop the worst open node
                worst = max((x for x in node if x != c and node[x][0] != closest[2]),
                            key=lambda x: node[x][2] + h(node[x][1], x), default=None)
                if worst is not None:
                    free(node.pop(worst)[0])
                nsid = take()
                if nsid is None:
                    continue
            old = node.get(cq)
            if old and old[0] != closest[2]:
                free(old[0])
            bestg[cq] = gq
            node[cq] = [nsid, q, gq, order(q)]
            d = gdist(q)
            if d < closest[0] and q[4] == 0:
                if d < closest[0] - 0.5:
                    last_better = expanded
                closest = (d, cq, nsid)
            fq = gq + weight * h(q, cq)
            heapq.heappush(heap, (fq, gq, cq))
            if fq <= f + step and todo:
                heapq.heappush(heap, (f + step, g, c))     # the rest of this node's moves, later
                break
        if goal:
            break
        if not todo:
            node.pop(c, None)
            if sid != root and sid != closest[2]:
                free(sid)
    if not goal and not heap and not moved:
        why = ("no move left the start cell: the player is not controllable here (sliding / clear banner / knock-back / event?) "
               "— play a few ticks (`rd tap R '.*30'`) and retry [RD leg04b]")
    nav_graph_save(m0, cs, edges)
    stats = f"{expanded} cells expanded, {ticks} ticks, {time.time() - t0:.1f}s, {learned} new edges learned (map {int(m0)}: {len(edges)} cells known)"
    if goal:
        fr = int(Live.kv(lv.cmd("ping"))["frame"])
        msg = f"arrived in {fr - r.movie.frame} ticks, hp {p0[3]:g} → {goal[1][3]:g} ({stats})"
        ok = True
    else:
        ok = False
        if best and closest[2] != root:
            lv.cmd(f"restore {closest[2]}")
            msg = f"{why}: went to the nearest node, distance {closest[0]:.2f} ({stats})"
        else:
            lv.cmd(f"restore {root}")
            msg = f"{why}: stayed (nearest node distance {closest[0]:.2f}; {stats})"
    keep = {u.get("sid") for u in r.meta.get("undo", [])} | {v[0] for v in r.sess.get("snaps", {}).values()} | {r.sess.get("mark")}
    for s_ in list(mine):
        if s_ not in keep:
            free(s_)
    r.sync_movie()
    r.save_sess()
    if not ok and not (best and closest[2] != root) and undo:
        r.drop_undo()
    return ok, msg


def nav_show(m, cs, me=None, goal=None):
    """the cells learned on map m as ASCII: north (+z) up, +x LEFT (as the default camera shows it: L = +x); `@` you,
    `G` the goal, `#` cells on two height levels, `.` one"""
    edges = nav_graph_load(m, cs)
    ij = {}
    for a_, o in edges.items():
        for c in [a_, *o]:
            i, j, k = map(int, c.split(","))
            ij.setdefault((i, j), set()).add(k)
    if not ij:
        print(f"map {m}: nothing learned at cell size {cs:g} yet ({nav_graph_path(m)})")
        return
    mark = {}
    for ch, pt in (("G", goal), ("@", me)):
        if pt:
            mark[(math.floor(pt[0] / cs), math.floor(pt[1] / cs))] = ch
    I = [i for i, _ in ij] + [k[0] for k in mark]
    J = [j for _, j in ij] + [k[1] for k in mark]
    print(f"map {m}: {len(ij)} cells of {cs:g} units; x {max(I) * cs + cs:g} (left) .. {min(I) * cs:g} (right), rows = z")
    for j in range(max(J), min(J) - 1, -1):
        row = "".join(mark.get((i, j)) or (("#" if len(ij[(i, j)]) > 1 else ".") if (i, j) in ij else " ")
                      for i in range(max(I), min(I) - 1, -1))
        print(f"{j * cs:6g} {row}")


def nav_learn(src, cs, lo=None, hi=None, tag="navlearn"):
    """add the cells a movie's player walked through to the maps' learned graphs (positions every tick: consecutive cells
    on one map = an edge, ticks = time spent in the first). SRC = a run (its movie) or a filed scenario (replayed once to
    get its resolved inputs, then scanned): map knowledge, not inputs — the movie is never copied."""
    mv, trace, limit = resolve_start(src)
    if trace:
        h = spawn_live(tag + "-res", mv, src_trace=trace, limit=limit)
        try:
            lv = Live(h["port"])
            mv = Movie.from_server(lv.cmd("movie"), mv.save)
            lv.close()
        finally:
            kill_session(h)
    lo = max(1, lo or 1)
    hi = min(mv.frame, hi or mv.frame)
    rows, info = scan_frames(mv, Vars(), lo, hi, ["map", "scene", "px", "py", "pz"], tag=tag)
    graphs, prev, learned = {}, None, 0
    for f, (m, sc, px, py, pz) in rows:
        if sc != 1:
            prev = None
            continue
        c = f"{math.floor(px / cs)},{math.floor(pz / cs)},{math.floor(py / 6 + 0.5)}"
        if prev and prev[0] == m and prev[1] != c and math.hypot(px - prev[3], pz - prev[4]) < 2.0:
            g = graphs.setdefault(m, nav_graph_load(m, cs))
            o = g.setdefault(prev[1], {})
            t = max(1, f - prev[2])
            if prev[1] not in o and c not in o:
                learned += 1
            if c not in o or t < o[c]:
                o[c] = t
        if not prev or prev[1] != c or prev[0] != m:
            prev = (m, c, f, px, pz)
        else:
            prev = (m, c, prev[2], px, pz)
    for m, g in graphs.items():
        nav_graph_save(m, cs, g)
    print(f"learned from {src} f{lo}..f{hi} ({info['how']}, {info['wall']:.0f}s): {learned} new edges; "
          + ", ".join(f"map {int(m)}: {len(g)} cells" for m, g in sorted(graphs.items())))


def plan_png(P, path, scale=4):
    """the mesh plan over a top-down heightmap (+x LEFT, +z up, as `rd heightmap`): background = highest floor above
    deathh (dimmed), the route's cells in their own level's colour, waypoints numbered (red ring = drop landing, magenta =
    jump landing, white = walk)"""
    from PIL import Image, ImageDraw
    M = mesh_mod()
    me = M.load(P["map"])
    W = M.Walk(me, walls=P["walls"])
    nodes = P["nodes"]
    xs = [W.centre(n[0], n[1])[0] for n in nodes] + [w["x"] for w in P["waypoints"]]
    zs = [W.centre(n[0], n[1])[1] for n in nodes] + [w["z"] for w in P["waypoints"]]
    x0, x1, z0, z1 = math.floor(min(xs)) - 15, math.ceil(max(xs)) + 15, math.floor(min(zs)) - 15, math.ceil(max(zs)) + 15
    if x1 - x0 < 140:                                          # room for the caption
        x0, x1 = x0 - (140 - (x1 - x0)) // 2, x0 - (140 - (x1 - x0)) // 2 + 140
    nx, nz, R = me.raster(x0, x1, z0, z1, 1.0, walls=P["walls"])
    dh = W.deathh
    H = {k: max([h for h in v if h > dh], default=None) for k, v in R.items()}
    ys = [h for h in H.values() if h is not None] + [W.levels(*n[:2])[n[2]] for n in nodes]
    lo, hi = min(ys), max(ys)
    ramp = [(40, 40, 160), (40, 160, 200), (60, 180, 60), (220, 210, 60), (220, 90, 40), (250, 250, 250)]

    def colour(h, dim=1.0):
        t = (h - lo) / max(hi - lo, 1e-6) * (len(ramp) - 1)
        k = min(int(t), len(ramp) - 2)
        f = t - k
        return tuple(int((ramp[k][c] + (ramp[k + 1][c] - ramp[k][c]) * f) * dim) for c in range(3))
    s = max(1, int(scale))
    im = Image.new("RGB", (nx * s, nz * s), (0, 0, 0))
    d = ImageDraw.Draw(im)
    px = lambda x: (nx - 1 - math.floor(x - x0)) * s
    pz = lambda z: (nz - 1 - math.floor(z - z0)) * s
    for (ix, iz), h in H.items():
        if h is not None:
            d.rectangle([(nx - 1 - ix) * s, (nz - 1 - iz) * s, (nx - ix) * s - 1, (nz - iz) * s - 1], fill=colour(h, 0.45))
    for n in nodes:
        cx, cz = W.centre(n[0], n[1])
        d.rectangle([px(cx), pz(cz), px(cx) + s - 1, pz(cz) + s - 1], fill=colour(W.levels(n[0], n[1])[n[2]]))
    pts = [(px(w["x"]) + s // 2, pz(w["z"]) + s // 2) for w in P["waypoints"]]
    d.line(pts, fill=(255, 255, 255), width=1)
    for k, (w, (cx, cy)) in enumerate(zip(P["waypoints"], pts)):
        c = {"drop": (255, 40, 40), "jump": (255, 0, 255), "start": (0, 255, 0)}.get(w["kind"], (255, 255, 255))
        rr = max(3, s)
        d.ellipse([cx - rr, cy - rr, cx + rr, cy + rr], outline=c, width=2)
        d.text((cx + rr + 1, cy - rr), f"{k} {w['y']:.0f}", fill=c)
    d.text((4, 4), f"map {P['map']} plan: {len(P['waypoints']) - 1} wp, ~{P['cost']:.0f} ticks; floor {lo:.0f} blue .. {hi:.0f} white; "
           f"+x left, +z up", fill=(255, 255, 255))
    im.save(path)
    print(f"wrote {path} ({im.size[0]}x{im.size[1]}): x {x1} (left) .. {x0}, z {z1} (top) .. {z0}; route cells in their level's "
          f"colour over the dimmed highest floor; rings: green start, white walk, red drop landing, magenta jump landing")


def cmd_nav(a):
    """rd nav R X Z: route to (X, Z) around walls (A* on savestates, nav_to)"""
    if a.learn:
        nav_learn(a.learn, a.cs, a.lo, a.hi)
        return
    r = Run(a.run)
    if a.show:
        m = int(r.ev("map")[0]); px, pz = r.ev("px", "pz")
        nav_show(m, a.cs, (px, pz), (a.x, a.z) if a.x is not None else None)
        r.close()
        return
    if a.x is None or a.z is None:
        raise SystemExit("nav takes X Z (or --show)")
    if a.plan_only:
        P = mesh_plan(r, a.x, a.z, a.y, tol=max(a.tol, 0.75), ytol=a.ytol, jump=True, time_limit=a.plan_time or 60.0)
        r.close()
        if P is None:
            raise SystemExit(3)
        print(f"map {P['map']} " + "\n".join(mesh_mod().plan_lines(P)))
        if a.png:
            plan_png(P, a.png, a.scale)
        if not P["ok"]:
            raise SystemExit(3)
        return
    f0 = r.movie.frame
    ok, msg = nav_to(r, a.x, a.z, tol=a.tol, cs=a.cs, step=a.step, avoid=a.avoid, time_limit=a.time_limit, weight=a.weight,
                     jump=a.jump, best=not a.no_best, patience=a.patience, hp_cost=a.hp_cost, Y=a.y, ytol=a.ytol,
                     grounded=a.grounded, leave=a.leave, leave_to=a.leave_to, mesh=not a.no_mesh, plan_time=a.plan_time)
    px, py, pz = r.ev("px", "py", "pz")
    print(f"nav → ({a.x:g}, {a.z:g}{'' if a.y is None else f', y {a.y:g}'}): {msg}; f{f0} → f{r.movie.frame}, "
          f"at ({px:.2f}, {pz:.2f}) height {py:.2f}  " + r.status_line())
    r.close()
    if not ok:
        raise SystemExit(3)


# [RD leg16] charge (player tick, cast branch): the 1st stone loads on the first held tick, each next one after 35 / 40 / 45 more
# (15 with dword_9C48F14), up to stone_cap: 1 = C*1..34, 2 = C*35..73, 3 = C*74..117, 4 = C*118+; release casts
CAST_HOLD = {1: 14, 2: 50, 3: 90, 4: 125}
MAGIC_ACTIONS = ["X . C*14 .*12", "C*14 .*12", "X .*3", "U*6", "D*6", "L*6", "R*6", "UB*8", "DB*8", "LB*8", "RB*8", ".*6"]
# [RD leg06] lock on (X) + a 1-stone cast (C held 14, released) + walking: the driver's loop, ~3x a sword-only fight
FIGHT_ACTIONS = ["A .*5", "(A .*6)x3", "U*6", "D*6", "L*6", "R*6", "B .*8", ".*6", "UB*8", "DB*8", "LB*8", "RB*8",
                 "B .*3 A .*12", "UB .*3 A .*12"]


def cmd_fight(a):
    """kill the live actors matching COND without losing hp ([RD leg03] loop, ~25-40 s wall per kill): chase the nearest
    (stall → that slot is skipped as unreachable), then `rd search` for "one fewer, or >= --chunk damage dealt" under
    --avoid "hp < hp0" with --hold, --apply-best --settle; a failed search rewinds 60 frames per failure (never below the
    start frame) and retries with a new seed; after --tries failures the best path is kept. Bounded by --time (wall s:
    keep it under the call budget, loop the command)."""
    import random
    import subprocess
    rdp = os.path.join(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))), "rd")

    def rd(*x):
        ts = time.time()
        p = subprocess.run([rdp, *x], capture_output=True, text=True)
        steps.append((x[0], time.time() - ts))                 # [RD leg05b] --time 120 ran 291 s: say where the wall went
        return p.stdout + p.stderr

    steps = []
    if a.keep_away > 0 and a.magic is None:
        raise SystemExit("fight: --keep-away needs --magic [KIND ..] (it never uses the sword)")
    r = Run(a.run)
    skip = set()
    avx = f" or ({a.avoid})" if a.avoid else ""                  # [RD leg04] e.g. --avoid "py < 15": stay on a ledge
    def sel():
        c = " and ".join([f"({a.cond})"] * bool(a.cond) + [f"slot != {0x57fd30 + 2848 * i}" for i in sorted(skip)])
        return c
    def ev(*e):
        return r.ev(*e)
    t0, f_start, fails, kills, fetch_fails = time.time(), r.movie.frame, 0, 0, 0
    f_floor = f_start
    over = [12.0]                                              # [RD leg05] --time 140 ran 265 s: a search's wall = its
    def margin():                                              # --time-limit + refine (6) + replay / apply / settle: measured
        return 6.0 + over[0]
    def tl_left():                                             # [RD leg03b] --time overran to ~290 s: cap each search
        return f"{max(3.0, min(a.tl, a.time - (time.time() - t0) - margin())):.0f}"   # by what is left of it
    broken = [0, 0]                                            # [RD leg16] pool exhausted: ~300 zero-second searches, no word why
    def timed_search(*x):
        tl = float(x[x.index("--time-limit") + 1]); ts = time.time()
        out = rd("search", *x)
        wall = time.time() - ts
        over[0] = max(over[0], wall - tl - 6.0)
        bad = ("the pool is full" in out or "pool exhausted" in out or "search: err" in out
               or ("found: true" not in out and wall < 1.0))
        broken[0] = broken[0] + 1 if bad else 0
        if broken[0] >= 3:
            if broken[1]:
                raise SystemExit(f"fight: searches keep failing at once even after a session restart (last output: "
                                 f"{out.strip()[-300:]!r}); stopped")
            broken[0], broken[1] = 0, 1
            print("fight: 3 searches failed at once (savestate pool full / server error): `rd stop` and rebuild the session, "
                  "then go on", flush=True)
            rd("stop", a.run)
        return out
    c0 = sel()
    n_start = int(ev(f"count(actor, {c0})" if c0 else "count(actor)")[0])
    r.close()
    why = "time"
    while time.time() - t0 < a.time:
        r = Run(a.run)
        c = sel()
        cnt, tot = (f"count(actor, {c})", f"total(actor, a_hp, {c})") if c else ("count(actor)", "total(actor, a_hp)")
        nd = f"nearest_dist(actor, {c})" if c else "nearest_dist(actor)"
        n0, hp0, d, tv, f0, na0, ta0 = r.ev(cnt, "hp", nd, tot, "frame", "count(actor)", "total(actor, a_hp)")
        # [RD leg14] --spare EXPR: no damage to (or death of) the actors matching EXPR on any chase / search tick (sword the
        # horns, not the Wyvern body: --spare "a_type == 47"); the start value is re-read per step (a cast in between is fine)
        spx = ""
        if a.spare:
            sp0 = r.ev(f"total(actor, a_hp, {a.spare})")[0]
            spx = f" or (total(actor, a_hp, {a.spare}) < {sp0 - 0.5:g})"
        avx = (f" or ({a.avoid})" if a.avoid else "") + spx
        avoid_x = " or ".join(f"({x})" for x in (a.avoid, spx[4:]) if x)
        # [RD leg12] search / fetch paths also walked off ledges to a lower floor (no hp lost, ~3k f): the same --max-drop floor
        # (below both Elise and the nearest target) prunes them on any tick
        ny = r.ev("py", f"at(actor, {'nearest(actor, ' + c + ')' if c else 'nearest(actor)'}, a_y)") if n0 > 0 else (0, 0)
        r.close()
        dropx = f" or (py < {min(ny) - a.max_drop:.2f})" if a.max_drop > 0 and n0 > 0 else ""
        kax = f" or ({nd} < {a.keep_away:g})" if a.keep_away > 0 else ""   # [RD leg16] bombs: blast 30-45 on any kill within ~6
        reach = max(a.reach, a.keep_away + 6) if a.keep_away > 0 else a.reach
        # [RD leg07] progress = a death / damage over ALL actors: with a height COND an enemy sinking out of the band counted as a kill
        goal = f"count(actor) < {int(na0)} or total(actor, a_hp) <= {ta0 - a.chunk}"
        if n0 == 0:
            why = "none left" + (f" (skipped unreachable slots {sorted(skip)})" if skip else "")
            break
        left = a.time - (time.time() - t0)
        if a.hp_floor and hp0 < a.hp_floor:               # [RD leg09] per-search budgets added up: 52 -> 4 hp; [RD leg18] at N is fine (stopped at once)
            why = f"hp {hp0:g} at the --hp-floor {a.hp_floor:g}"
            break
        if left < margin() + 5:                                # [RD leg04b] --time overran ~100 s: no new step it can't finish
            why = "time"
            break
        if d > reach:
            r = Run(a.run); i0, py0 = r.ev(f"nearest(actor, {c})" if c else "nearest(actor)", "py"); i0 = int(i0)
            ty0 = r.ev(f"at(actor, {i0}, a_y)")[0]; r.close()
            # [RD leg11] the chase walked off ledges into void pits (-3 hp, respawn at the start): stop on a drop below both
            # the start and the target's height, undo, skip the slot (a target further down is still reachable by stairs)
            py0 = min(py0, ty0)
            drop = f"py < {py0 - a.max_drop:.2f}" if a.max_drop > 0 else ""
            out = rd("chase", a.run, *([c] if c else []), "--within", str(reach), "--max", "400",
                     "--avoid", f"hp < {hp0}" + avx + (f" or ({drop})" if drop else ""),
                     "--nav-time", f"{max(3.0, min(40.0, left - margin())):.0f}", "--time", f"{max(5.0, left - margin()):.0f}",
                     "--look", str(a.look), "--max-drop", str(a.max_drop))
            m = re.search(r"(?:stalled on|unreachable) slot (\d+)", out)
            if "look-ahead:" in out and ("backed off" in out or "back at the start" in out):
                # [RD leg14] the chase ended on a hit on its way / on --avoid and went back to a safe point: walking in
                # straight gets hit there, so approach by search (it dodges), else skip the slot
                out2 = timed_search(a.run, "--goal", f"{nd} <= {reach}", "--avoid", f"hp < {hp0}" + avx + dropx,
                         "--cell", f"(int(px//3), int(pz//3), {cnt})", "--score", f"-{nd}",
                         "--actions", "U*6", "D*6", "L*6", "R*6", "UB*8", "DB*8", "LB*8", "RB*8", ".*6",
                         "--seed", str(random.randint(1, 10 ** 6)), "--time-limit", tl_left(), "--look", str(a.look), "--apply")
                if "found: true" not in out2:
                    skip.add(i0)
                print(f"f{int(f0)} chasing slot {i0}: " + re.search(r"look-ahead: (.*?)  ", out + "  ").group(1)
                      + "; approach by search " + ("found" if "found: true" in out2 else "failed: slot skipped"), flush=True)
                continue
            if m:
                skip.add(int(m.group(1)))
                lvl = re.search(r"no route to its level[^(]*\(([^;]*)", out)
                print(f"f{int(f0)} slot {m.group(1)} unreachable by walking" + (f" (mesh: no route to its level: {lvl.group(1)})" if lvl else "")
                      + ": skipped (lock on + magic, or walk around)", flush=True)
            if avoid_x or drop:                                # [RD leg04] the chase ran into --avoid (fell off a ledge): undo, skip the slot
                r = Run(a.run); bad = r.ev(" or ".join(f"({x})" for x in (avoid_x, drop) if x))[0]; r.close()
                if bad:
                    rd("undo", a.run); skip.add(i0)
                    print(f"f{int(f0)} chasing slot {i0} hit --avoid" + (f" / dropped > {a.max_drop:g} below py {py0:.1f}" if drop else "")
                          + ": undone, slot skipped", flush=True)
                    continue
            r = Run(a.run); hp1 = r.ev("hp")[0]; r.close()
            if hp1 < hp0:                                      # [RD leg03b] was undo + an unguarded ".*10": hp ratcheted to 0
                rd("undo", a.run)                              # approach by search instead (dodges), else skip the slot
                out = timed_search(a.run, "--goal", f"{nd} <= {reach}", "--avoid", f"hp < {hp0}" + avx + dropx,
                         "--cell", f"(int(px//3), int(pz//3), {cnt})", "--score", f"-{nd}",
                         "--actions", "U*6", "D*6", "L*6", "R*6", "UB*8", "DB*8", "LB*8", "RB*8", ".*6",
                         "--seed", str(random.randint(1, 10 ** 6)), "--time-limit", tl_left(), "--look", str(a.look), "--apply")
                if "found: true" not in out:
                    skip.add(i0)
                print(f"f{int(f0)} chasing slot {i0} cost hp {hp0:g} -> {hp1:g}: undone; approach by search "
                      + ("found" if "found: true" in out else "failed: slot skipped"), flush=True)
            continue
        if a.magic is not None:                        # [RD leg06] sword-only fights were ~3x slower: a castable stone on top → cast
            kinds = ", ".join(map(str, a.magic or [0, 1, 2, 3])) + ("," if len(a.magic or [0, 1, 2, 3]) == 1 else "")  # one kind: (2,) is a tuple, (2) is not
            good = f"o_kind in ({kinds}) and o_y > deathh"
            ready = f"stone0 in ({kinds}) and stones >= {a.stones}"   # [RD leg16] --stones N: an N-stone cast needs N held
            r = Run(a.run); top, ns, sd = r.ev(ready, f"count(obj, {good})", f"nearest_dist(obj, {good})"); r.close()
            if not top and ns > 0 and sd < a.stone_range and fetch_fails < 2:
                out = rd("chase", a.run, good, "--pool", "obj", "--avoid", f"hp < {max(hp0 - a.hp_budget, a.hp_floor)}" + avx + dropx,
                         "--time", f"{max(5.0, min(30.0, left - margin())):.0f}", "--look", str(a.look), "--max-drop", str(a.max_drop))
                r = Run(a.run); top, hp1 = r.ev(ready, "hp"); r.close()
                if hp1 < max(hp0 - a.hp_budget, a.hp_floor):
                    rd("undo", a.run); top = 0
                r = Run(a.run); got = r.ev(f"stone0 in ({kinds})")[0]; r.close()
                fetch_fails = 0 if got else fetch_fails + 1
                print(f"f{int(f0)} stone fetch ({good}, {sd:.0f} away): " + ("ready" if top else "on top, more needed" if got else "missed"), flush=True)
                continue
            if top and a.keep_away > 0 and d < a.keep_away:    # already too near: back off first (the cast search's avoid holds)
                out = timed_search(a.run, "--goal", f"{nd} >= {a.keep_away + 2:g}", "--avoid", f"hp < {hp0}" + avx + dropx,
                                   "--cell", "(int(px//2), int(pz//2))", "--score", nd,
                                   "--actions", "U*6", "D*6", "L*6", "R*6", "UB*8", "DB*8", "LB*8", "RB*8",
                                   "--seed", str(random.randint(1, 10 ** 6)), "--time-limit", tl_left(), "--look", str(a.look), "--apply")
                print(f"f{int(f0)} {d:.1f} from the target, --keep-away {a.keep_away:g}: back off "
                      + ("done" if "found: true" in out else "failed"), flush=True)
                continue
            if top:
                acts = [x.replace("C*14", f"C*{CAST_HOLD[a.stones]}") for x in MAGIC_ACTIONS]
                # [RD leg16] X locks the NEAREST actor (a grey shield mushroom, not the bomb): the cell keeps the locked slot so
                # X taps (cycle) are explored, and the score prefers a lock on a COND target
                lk = f" + 40*(lock >= 0 and at(actor, lock, {c}))" if c else ""
                out = timed_search(a.run, "--goal", goal, "--avoid", f"hp < {max(hp0 - a.hp_budget, a.hp_floor)}" + avx + dropx + kax,
                                   "--cell", f"(int(px//3), int(pz//3), stones, lock)", "--score", f"-{tot} - 3*{nd}{lk}",
                                   "--actions", *acts, "--seed", str(random.randint(1, 10 ** 6)), "--hold", str(min(a.hold, 25)),
                                   "--time-limit", tl_left(), "--look", str(a.look), "--apply")
                r = Run(a.run); n1, hp1, f1, ta1 = r.ev(cnt, "hp", "frame", "total(actor, a_hp)"); r.close()
                kills += max(0, int(n0 - n1))                  # [RD leg17] count target kills only ("4 killed of 1")
                print(f"f{int(f1)} cast: {int(n0)} -> {int(n1)} left, hp {hp0:g} -> {hp1:g}, damage {ta0 - ta1:g}: "
                      f"{'found' if 'found: true' in out else 'fail'}", flush=True)
                if "found: true" in out:
                    f_floor = int(f1)
                continue
            if a.keep_away > 0:                                # [RD leg16] death-blast enemies: never sword them
                if ns == 0 or sd >= a.stone_range or fetch_fails >= 2:
                    why = f"no castable stone ({a.stones} of kinds {kinds}) for a kill from >= {a.keep_away:g}"
                    break
                continue
        best = fails >= a.tries
        out = timed_search(a.run, "--goal", goal, "--avoid", f"hp < {max(hp0 - a.hp_budget, a.hp_floor)}" + avx + dropx,
                 "--cell", f"(int(px//3), int(pz//3), {cnt}, int({tot})//5)", "--score", f"-{tot} - 3*{nd}",
                 "--actions", *(a.actions or FIGHT_ACTIONS), "--seed", str(random.randint(1, 10 ** 6)), "--hold", str(a.hold),
                 "--time-limit", tl_left(), "--settle", str(a.hold), "--look", str(a.look), "--apply-best" if best else "--apply")
        r = Run(a.run); n1, hp1, f1, na1, ta1 = r.ev(cnt, "hp", "frame", "count(actor)", "total(actor, a_hp)"); r.close()
        ok = "found: true" in out
        kills += max(0, int(n0 - n1))
        # [RD leg11] "found" = a death OR >= --chunk damage (the goal), not a kill: say which
        print(f"f{int(f1)} {int(n0)} -> {int(n1)} left, hp {hp0:g} -> {hp1:g}, damage {ta0 - ta1:g}"
              + (f" ({int(na0 - na1)} died)" if na1 < na0 else "") + f": {'found' if ok else 'best kept' if best else 'fail'}", flush=True)
        if ok or best:
            fails = 0
            f_floor = int(f1)                                  # [RD leg04] never rewind past a kept success (it undid kills)
        else:
            fails += 1
            back = max(f_start, f_floor, int(f0) - 60 * fails)
            if back < int(f0):
                rd("rewind", a.run, "--to", str(back))
    r = Run(a.run)
    print(f"fight: {why}; {kills} killed of {n_start} in {time.time() - t0:.0f}s, f{f_start} -> f{r.movie.frame}  " + r.status_line())
    sub = sum(t for _, t in steps)
    print(f"  wall: {sub:.0f}s in {len(steps)} rd calls (" + ", ".join(f"{k} {t:.0f}s" for k, t in steps) + f"), {time.time() - t0 - sub:.0f}s own")
    r.close()


EXITS = os.path.join(os.path.dirname(os.path.abspath(__file__)), "exits.json")


def cmd_exits(a):
    """the current map's exits / interact points (tools/drive/exits.json, read from the map scripts): open or locked now,
    distance, where to walk; plus a pending map change / world-map exit"""
    r = Run(a.run)
    tab = json.load(open(EXITS))
    mp, ms, px, pz, py, wp, wt, lv = r.ev("map", "mapscript", "px", "pz", "py", "warp", "warp_to", "leaving")
    m = tab.get(str(int(mp)))
    print(f"map {int(mp)} (script key {int(ms)}): {m['name'] + ' — script ' + m['script'] if m else 'not in exits.json yet'}; "
          f"player ({px:.2f}, {pz:.2f}), height {py:.2f}")
    if wp:
        print(f"  map change pending → map {int(wt)}")
    if lv:
        print("  world-map exit armed (fading out → scene 8)")
    for e in (m or {}).get("exits", []):
        ok = r.ev(e["open"])[0] if e.get("open") else 1
        state = "OPEN  " if ok else "locked"
        if e["kind"] == "point":
            X, Z = e["at"]
            d = math.hypot(px - X, pz - Z)
            where = f"point ({X}, {Z}) r {e['r']} + {e.get('press', 'A')} press; distance {d:.2f}"
        else:
            hit = ""
            try:
                hit = " (holds now)" if r.ev(e["when"])[0] else ""
            except Exception:
                pass
            where = f"edge {e['when']}{hit}" + (f"; walk toward {tuple(e['walk'])}" if e.get("walk") else "")
        print(f"  {state} {where} → {e['to']}" + (f"  [{e['note']}]" if e.get("note") else "")
              + (f"  {e['rd']}" if e.get("rd") else "  (code-read)"))
        if a.verbose:
            print(f"         open = {e.get('open')}")
    r.close()


# ------------------------------------------------------------------ floors from the map mesh [owner 2026-12-08] (tools/drive/mesh.py)
WALLFLOOR = "u32(0x9b27418)"    # script flag: attr-7 faces (toumei / kabe materials) count as floor while set (FUN_0042ebd0)


def mesh_mod():
    sys.path.insert(0, HERE)
    import mesh
    return mesh


def pool_slots(r, lv, pool):
    """[(slot, {field: value})] of POOL's live slots, one memory read (cmd_pool's fields)"""
    import struct
    P = r.vars.defs[pool]["pool"]
    base, stride, n = int(P["base"], 16), int(P["stride"]), int(P["n"])
    F = POOL_FIELDS[pool] + ([("_live", 0x424, "i")] if pool == "actor" else [])
    lo = min(0, min(o for _, o, _ in F))
    hi = max(o for _, o, _ in F) + 4
    h = bytes.fromhex(lv.cmd(f"r {base + lo:x} {stride * (n - 1) + hi - lo}").split()[1])
    out = []
    for i in range(n):
        v = {k: struct.unpack("<i" if t == "i" else "<f", h[i * stride + o - lo:i * stride + o - lo + 4])[0] for k, o, t in F}
        if POOL_LIVE[pool](v):
            out.append((i, v))
    return out


def cmd_floor(a):
    """floor heights over Elise's x / z (or X Z) from the map's collision mesh, retail's floor query marked"""
    M = mesh_mod()
    r = Run(a.run)
    mp, px, py, pz, vy, dh, wf = r.ev("map", "px", "py", "pz", "vy", "deathh", WALLFLOOR)
    r.close()
    me = M.load(int(mp))
    X, Z = (a.x, a.z) if a.x is not None else (px, pz)
    fl = me.floors_at(X, Z, walls=bool(wf), detail=True)
    hq, iq = me.floor(X, py, Z, walls=bool(wf))
    here = a.x is None
    print(f"map {int(mp)} ({', '.join(os.path.basename(f) for f in me.files)}): floors at ({X:.2f}, {Z:.2f})"
          + ("" if here else f"; you ({px:.2f}, {py:.2f}, {pz:.2f})") + f"  deathh {dh}"
          + ("  [wall faces count as floor now]" if wf else ""))
    if not fl:
        print("  none: outside the mesh (a wall / void column)")
    stand = here and vy == 0 and any(abs(h - py) <= 0.05 for h, _, _ in fl)
    for h, at, ti in reversed(fl):
        tag = []
        if stand and abs(h - py) <= 0.05:
            tag.append("◀ standing on it")
        elif not stand and hq is not None and abs(h - hq) < 1e-3:
            tag.append(f"◀ under you (dy {py - h:+.2f}, vy {vy:+.3f})" if here else f"◀ retail's floor from your height {py:.2f}")
        if h <= dh:
            tag.append("below deathh (void)")
        n = me.tris[ti]["n"]
        if n[1] / math.sqrt(n[0] ** 2 + n[1] ** 2 + n[2] ** 2) < 0.5 or at in (1, 2, 7):
            tag.append("slides")                       # FUN_00440890: normal y < 0.5 or attr gake / dame / wall
        if M.ATTR_NAME.get(at):
            tag.append(M.ATTR_NAME[at])
        print(f"  {h:9.3f}  {'  '.join(tag)}")
    if hq is None and fl:
        print(f"  (retail's query from height {py:.2f} finds nothing: no surface here between ~28 below and 1.5 above it)")


def parse_level(s):
    m = re.fullmatch(r"\s*(-?[\d.]+)\s*(?:±|\+-|\+/-|:)\s*([\d.]+)\s*", s or "")
    if not m:
        raise SystemExit(f"--level {s!r}: Y±T (e.g. 12±3, or 12:3)")
    return float(m.group(1)), float(m.group(2))


def cmd_heightmap(a):
    """top-down floor map of the current map: colour = highest floor (or the floor near --level), Elise + live actors"""
    M = mesh_mod()
    r = Run(a.run)
    lv = r.attach()
    mp, px, py, pz, dh, wf = r.ev("map", "px", "py", "pz", "deathh", WALLFLOOR)
    actors = [(i, v) for i, v in pool_slots(r, lv, "actor")]
    r.close()
    me = M.load(int(mp))
    bx0, bx1, _, _, bz0, bz1 = me.bounds
    x0 = bx0 if a.x0 is None else a.x0
    x1 = bx1 if a.x1 is None else a.x1
    z0 = bz0 if a.z0 is None else a.z0
    z1 = bz1 if a.z1 is None else a.z1
    lvl = parse_level(a.level) if a.level else None
    nx, nz, R = me.raster(x0, x1, z0, z1, a.cell, walls=bool(wf))

    def pick(fl):
        fl = [h for h in fl if h > dh]                      # the void floor below the death height: never stood on
        if lvl:
            fl = [h for h in fl if abs(h - lvl[0]) <= lvl[1]]
        return max(fl) if fl else None

    H = {k: pick(v) for k, v in R.items()}
    hs = [h for h in H.values() if h is not None]
    lo_h, hi_h = (min(hs), max(hs)) if hs else (0.0, 1.0)
    span = max(hi_h - lo_h, 1e-6)
    # columns: +x on the LEFT (default camera: L = +x, as `rd nav --show`); rows: +z on top
    col = lambda x: nx - 1 - math.floor((x - x0) / a.cell)
    row = lambda z: nz - 1 - math.floor((z - z0) / a.cell)
    nlev = sum(1 for k, v in R.items() if len([h for h in v if h > dh]) > 1)
    print(f"map {int(mp)}: x {x1:.0f} (left) .. {x0:.0f} (right), z {z1:.0f} (top) .. {z0:.0f}; cell {a.cell:g}; {nx}x{nz} cells; "
          f"floor {lo_h:.1f} .. {hi_h:.1f}" + (f" (only {lvl[0]:g}±{lvl[1]:g})" if lvl else "") + f"; {nlev} cells with 2+ levels; "
          f"deathh {dh}; you ({px:.1f}, {py:.1f}, {pz:.1f}); {len(actors)} live actors")
    try:
        from PIL import Image, ImageDraw
    except ImportError:
        Image = None
    if a.png and Image is None:
        print("[PIL missing: text grid instead]")
    if a.png and Image is not None:
        s = max(1, int(a.scale))
        im = Image.new("RGB", (nx * s, nz * s), (0, 0, 0))
        d = ImageDraw.Draw(im)
        ramp = [(40, 40, 160), (40, 160, 200), (60, 180, 60), (220, 210, 60), (220, 90, 40), (250, 250, 250)]

        def colour(h):
            t = (h - lo_h) / span * (len(ramp) - 1)
            k = min(int(t), len(ramp) - 2)
            f = t - k
            return tuple(int(ramp[k][c] + (ramp[k + 1][c] - ramp[k][c]) * f) for c in range(3))
        for (ix, iz), h in H.items():
            if h is not None:
                cx, cy = (nx - 1 - ix) * s, (nz - 1 - iz) * s
                d.rectangle([cx, cy, cx + s - 1, cy + s - 1], fill=colour(h))
        rad = max(2, s)
        for i, v in actors:
            cx, cy = col(v["x"]) * s + s // 2, row(v["z"]) * s + s // 2
            d.ellipse([cx - rad, cy - rad, cx + rad, cy + rad], outline=(255, 0, 255), fill=(120, 0, 120))
        cx, cy = col(px) * s + s // 2, row(pz) * s + s // 2
        d.ellipse([cx - rad - 2, cy - rad - 2, cx + rad + 2, cy + rad + 2], outline=(0, 0, 0), fill=(255, 255, 255))
        d.text((4, 4), f"map {int(mp)}  {lo_h:.0f} blue .. {hi_h:.0f} white  +x left, +z up  cell {a.cell:g}"
               + (f"  level {lvl[0]:g}±{lvl[1]:g}" if lvl else ""), fill=(255, 255, 255))
        im.save(a.png)
        print(f"wrote {a.png} ({im.size[0]}x{im.size[1]}): colour = floor height (blue {lo_h:.1f} → green → yellow → red → white "
              f"{hi_h:.1f}), black = no floor{' in the level band' if lvl else ''}; white dot = you, magenta = actors")
        return
    marks = {(col(v["x"]), row(v["z"])): "a" for _, v in actors}
    marks[(col(px), row(pz))] = "@"
    glyph = "0123456789"
    print(f"digits = floor height bins of {span / 10:.1f} from {lo_h:.1f} ('0') to {hi_h:.1f} ('9'); '.' no floor; @ you, a actor")
    for iz in range(nz - 1, -1, -1):
        rr = nz - 1 - iz
        line = ""
        for ix in range(nx - 1, -1, -1):
            cc = nx - 1 - ix
            h = H[(ix, iz)]
            line += marks.get((cc, rr)) or ("." if h is None else glyph[min(9, int((h - lo_h) / span * 10))])
        print(f"{z0 + (iz + 0.5) * a.cell:7.1f} {line}")


def cmd_tap(a):
    r = Run(a.run)
    if not a.text:
        r.play(f"({a.spec} .*{a.gap})x{a.n}", until=a.until, avoid=a.avoid)
        r.close()
        return
    # a transcript: the text on screen just before each press, rows new since the previous press only
    lv = r.attach()
    r.push_undo()
    f0, seen, why, held = r.movie.frame, set(), "spec ended", None

    def flush(now=()):
        """print the held sample, minus the rows that were still being typed (a prefix of the row now at that spot)"""
        nonlocal held
        if held:
            at = {(x, y): t for x, y, t in now}
            keep = [(x, y, t) for x, y, t in held[1] if not (at.get((x, y), "") != t and at.get((x, y), "").startswith(t))]
            if keep:
                print(f"f{held[0]}:")
                for x, y, t in keep:
                    print(f"  {x:5d} {y:4d}  {t}")
        held = None

    def show():
        nonlocal held
        rows = [(x, y, t if bud < 0 else t[:bud]) for x, y, col, bud, t in screen_text(lv) if t.strip()]
        rows += [(p[2], p[3], f"[picture {p[0]}]") for p in screen_pics(lv) if (p[4] - p[2]) * (p[5] - p[3]) >= 640 * 480 // 4]
        flush(rows)
        new = [w for w in rows if w not in seen]
        if new:
            held = (r.movie.frame, new)
        seen.clear(); seen.update(rows)
    for _ in range(a.n):
        show()
        o = r.play(f"{a.spec} .*{a.gap}", until=a.until, avoid=a.avoid, quiet=True, undo=False)
        if o["stop"] != "end":
            why = o["stop"]
            break
    show()
    flush()
    print(f"ran {r.movie.frame - f0} ticks ({why})  " + r.status_line())
    r.close()


def screen_text(lv):
    """the strings the last tick drew → [(x, y, color, budget, text)]; a dialogue row's budget = characters revealed"""
    k = Live.kv(lv.cmd("text"))
    rows = []
    for t in filter(None, k.get("rows", "").split(";")):
        x, y, col, bud, hx = t.split(":")
        rows.append((int(x), int(y), int(col, 16), int(bud), bytes.fromhex(hx).decode("cp932", errors="replace")))
    return rows


def screen_pics(lv, k=None):
    """the file-backed 2D quads the last tick drew, grouped by file → [(name, n, x0, y0, x1, y1, argb of the first)]
    (640×480 units; the chapter card, event pictures, HUD panels)"""
    k = k or Live.kv(lv.cmd("text"))
    by = {}
    for t in filter(None, k.get("pics", "").split(";")):
        x, y, w, h, col, name = t.split(":", 5)
        x, y, w, h = int(x), int(y), int(w), int(h)
        g = by.get(name)
        by[name] = [name, 1, x, y, x + w, y + h, int(col, 16)] if not g else \
            [name, g[1] + 1, min(g[2], x), min(g[3], y), max(g[4], x + w), max(g[5], y + h), g[6]]
    return [tuple(v) for v in by.values()]


def show_pics(pics, indent="  "):
    if pics:
        print(f"{indent}pictures (file-backed quads: file ×n, bbox x0,y0–x1,y1 in 640×480, argb):")
        for name, n, x0, y0, x1, y1, col in sorted(pics, key=lambda p: -(p[4] - p[2]) * (p[5] - p[3])):
            print(f"{indent}  {name}" + (f" ×{n}" if n > 1 else "") + f"  {x0},{y0}–{x1},{y1}  {col:08x}")


def cmd_text(a):
    r = Run(a.run)
    if a.at_frame is not None:
        # an earlier frame: a fresh side session replays the run's movie to it (the run does not move); ~30 s on Windows
        fr = a.at_frame
        if not 0 <= fr <= r.movie.frame:
            raise SystemExit(f"frame {fr} is outside the movie (0..{r.movie.frame})")
        h = spawn_live(f"{r.name}-text", r.movie.truncated(fr), upto=fr, idle=300)
        try:
            lv = Live(h["port"])
            try:
                lv.cmd("ping")                          # answers once the replay to FR is done
                rows = screen_text(lv)
                pics = screen_pics(lv)
            finally:
                lv.close()
        finally:
            kill_session(h)
        print(f"(a side session at frame {fr} on {h['host']}; the run stays at frame {r.movie.frame})")
        shown_frame = fr
    else:
        rows, pics = screen_text(r.attach()), screen_pics(r.attach())
        shown_frame = r.movie.frame
    print(f"frame {shown_frame}: {len(rows)} text draws (x, y: 640x480 px, the frame is 1024x768 = x1.6; draw order)" + ("" if rows else " — none this tick (step a tick: rd play R .)"))
    for x, y, col, bud, txt in rows:
        shown = txt if bud < 0 else txt[:bud] + ("▏" + txt[bud:] if bud < len(txt) else "")
        print(f"  {x:5d} {y:4d}  {col:08x}  '{shown}'")
    show_pics(pics)
    r.close()


def cmd_status(a):
    r = Run(a.run)
    print(r.status_line())
    cks = r.meta.get("checkpoints", {})
    if cks:
        print("checkpoints: " + "  ".join(f"{n}@{c['frame']}" for n, c in sorted(cks.items(), key=lambda kv: kv[1]["frame"])))
    r.close()


def cmd_eval(a):
    r = Run(a.run)
    if a.at or a.at_frame is not None:
        # peek at an earlier frame: the nearest checkpoint savestate of the live session (restored, then the head again),
        # else a fresh side session replaying the movie — the run itself does not move
        cks = r.meta.get("checkpoints", {})
        if a.at and a.at not in cks:
            raise SystemExit(f"no checkpoint {a.at!r} ({', '.join(cks) or 'none'})")
        fr = cks[a.at]["frame"] if a.at else a.at_frame
        if not 0 <= fr <= r.movie.frame:
            raise SystemExit(f"frame {fr} is outside the movie (0..{r.movie.frame})")
        rows, info = scan_frames(r.movie, r.vars, fr, fr, a.exprs, live_run=r, tag=f"{r.name}-at")
        vals = rows[0][1]
        print(f"at {'checkpoint ' + a.at + ', ' if a.at else ''}frame {fr} ({info['how']}, {info['host']}, {info['wall']:.1f}s); "
              f"the run stays at frame {r.movie.frame}")
    else:
        vals = r.ev(*a.exprs)
    for e, v in zip(a.exprs, vals):
        print(f"{e} = {repr(v) if a.raw else fmt(v)}" + (f"  (0x{int(v) & 0xffffffff:x})" if isinstance(v, int) and abs(v) > 9 else ""))
    r.close()


def scan_filter(rows, lo, nw, every=0, changes=False, where=False):
    """rows [(f, [watch values.., where value])] → the rows to print: every N-th tick from LO, only those whose watched
    values differ from the previous printed row (--changes), only where the last column holds (--where)"""
    out, prev = [], None
    for f, v in rows:
        if every and (f - lo) % every:
            continue
        if where and not v[nw]:
            continue
        if changes and prev is not None and v[:nw] == prev:
            continue
        out.append((f, v[:nw]))
        prev = v[:nw]
    return out


def cmd_scan(a):
    exprs = split_top(a.watch)
    if not exprs:
        raise SystemExit("--watch EXPR,EXPR..: what to read at each frame")
    view = Run(a.run, lock=False)                      # the names (and, without --at-run, the movie): read only
    src = Run(a.at_run, lock=False) if a.at_run else view
    V = Vars(view.dir, also=[src.dir] if a.at_run else ())
    live_run = None
    if not a.fresh and not a.at_run and os.path.exists(view.sess_p):
        try:                                           # its live session's checkpoints are a head start
            live_run = Run(a.run)
        except SystemExit:
            live_run = None
    try:
        movie = (live_run or src).movie
        lo, hi = a.frm, movie.frame if a.to is None else a.to
        if not 0 <= lo <= hi <= movie.frame:
            raise SystemExit(f"--from {lo} --to {hi}: the movie of {src.name} is 0..{movie.frame}")
        cols = exprs + ([a.where] if a.where else [])
        rows, info = scan_frames(movie, V, lo, hi, cols, live_run=live_run, tag=f"{a.run}-scan")
    finally:
        if live_run:
            live_run.close()
    shown = scan_filter(rows, lo, len(exprs), a.every, a.changes, bool(a.where))
    sampled = hi - lo + 1
    print(f"scan {src.name} f{lo}..f{hi}: {sampled} frames in {info['wall']:.1f}s — {info['how']} on {info['host']}, "
          f"{info['reach']} ticks to f{lo}" + (f" (spawn + replay {info['spawn']:.1f}s, sampling {info['sample']:.2f}s = "
                                              f"{sampled / max(info['sample'], 1e-3):.0f} frames/s)" if "spawn" in info else "")
          + (f"; {len(shown)} rows shown" if len(shown) != len(rows) else ""))
    print("  frame  " + "  ".join(exprs))
    show = (lambda x: repr(x)) if a.raw else fmt
    for f, v in shown:
        print(f"  {f:6d} " + "  ".join(show(x) for x in v))


def ram_va(t):
    """a VA for rd ram: hex (0x optional; a decimal number is read as hex, so give hex). Rejects what can't be a 32-bit
    user address: a bad read faults the live session (leg03: a decimal VA parsed as hex killed it, c0000005)"""
    try:
        va = int(t, 16)
    except ValueError:
        raise SystemExit(f"rd ram: VA {t!r} is not hex")
    if not 0x10000 <= va < 0x80000000:
        raise SystemExit(f"rd ram: VA {t!r} = 0x{va:x} is outside 0x10000..0x7fffffff (give hex, e.g. 0x9c48dc4)")
    return va


def cmd_ram(a):
    r = Run(a.run)
    if a.op == "list":
        for n, d in sorted(r.vars.defs.items()):
            P = d.get("pool")
            what = (f"pool {P['base']} + {P['stride']}·i, i < {P['n']}" if P else None) or d.get("expr") or f"{d.get('type', 's32')} @ {d['addr']}"
            flags = "".join(f" [{f}]" for f in ("status", "event") if d.get(f))
            print(f"{n:16s} {what:44s}{flags}  {d.get('note', '')}")
    elif a.op == "status":
        print(r.status_line())
    elif a.op == "read":
        va, n = ram_va(a.args[0]), int(a.args[1], 0) if len(a.args) > 1 else 64
        h = bytes.fromhex(r.attach().cmd(f"r {va:x} {n}").split()[1])
        for i in range(0, len(h), 16):
            row = h[i:i + 16]
            dw = " ".join(f"{int.from_bytes(row[j:j + 4], 'little'):08x}" for j in range(0, len(row) - 3, 4))
            print(f"{va + i:08x}  {dw}  {''.join(chr(b) if 32 <= b < 127 else '.' for b in row)}")
    elif a.op == "dwords":                     # N dwords from VA: hex, signed, float
        import struct
        va, n = ram_va(a.args[0]), int(a.args[1], 0) if len(a.args) > 1 else 16
        h = bytes.fromhex(r.attach().cmd(f"r {va:x} {n * 4}").split()[1])
        for i in range(n):
            u = int.from_bytes(h[i * 4:i * 4 + 4], "little")
            f = struct.unpack("<f", h[i * 4:i * 4 + 4])[0]
            print(f"{va + i * 4:08x}  [{i:3d}]  {u:08x}  {s32(u):>11d}" + (f"  {f:.6g}" if u and 1e-6 < abs(f) < 1e9 else ""))
    elif a.op == "str":                        # the C string at VA (cp932), up to N bytes
        va, n = ram_va(a.args[0]), int(a.args[1], 0) if len(a.args) > 1 else 128
        h = bytes.fromhex(r.attach().cmd(f"r {va:x} {n}").split()[1])
        print(repr(h.split(b"\0")[0].decode("cp932", errors="replace")))
    elif a.op == "define":
        if not a.args:
            raise SystemExit("rd ram R define NAME --addr HEX [--type u8|s8|u16|s16|u32|s32|f32|f64] | --expr EXPR [--status] [--event] [--note ..]")
        d = {}
        if a.expr:
            d["expr"] = a.expr
        elif a.addr:
            d.update(addr=f"0x{int(a.addr, 16):x}", type=a.type)
            if a.type not in TYPES:
                raise SystemExit(f"--type: one of {' '.join(TYPES)}")
        else:
            raise SystemExit("define needs --addr or --expr")
        for f in ("status", "event"):
            if getattr(a, f):
                d[f] = True
        if a.note:
            d["note"] = a.note
        r.vars.define(a.args[0], d, shared=a.shared)
        v = r.ev(a.args[0])[0]
        print(f"{a.args[0]} = {fmt(v)}  ({'tools/drive/vars.json' if a.shared else 'this run'})")
    elif a.op == "mark":
        lv = r.attach()
        r.sess["mark"] = r.snap()
        r.save_sess()
        print(f"marked frame {r.movie.frame}: now act (rd play ..), then `rd ram {a.run} diff`")
    elif a.op == "diff":
        lv = r.attach()
        if not r.sess.get("mark"):
            raise SystemExit("no mark (rd ram R mark) — or a search / anchor since dropped it")
        cmd = f"diff {r.sess['mark']} max={a.max}"
        if a.lo:
            cmd += f" lo={int(a.lo, 16):x}"
        if a.hi:
            cmd += f" hi={int(a.hi, 16):x}"
        k = Live.kv(lv.cmd(cmd))
        rows = [tuple(int(x, 16) for x in t.split(":")) for t in filter(None, k.get("d", "").split(","))]
        minus = set()
        if a.minus:
            minus = {int(l.split()[0], 16) for l in open(os.path.join(r.dir, a.minus + ".diff")) if l.strip()}
        rows = [x for x in rows if x[0] not in minus]
        if a.save:
            with open(os.path.join(r.dir, a.save + ".diff"), "w") as f:
                for va, was, now in rows:
                    f.write(f"{va:08x} {was:08x} {now:08x}\n")
        import struct
        print(f"{k['n']} dwords differ from the mark" + (f" ({len(rows)} after --minus {a.minus})" if a.minus else "") +
              (f" → saved as {a.save}" if a.save else ""))
        for va, was, now in rows[:a.show]:
            fw, fn = struct.unpack("<f", struct.pack("<I", was))[0], struct.unpack("<f", struct.pack("<I", now))[0]
            fl = f"  f32 {fw:.4g} → {fn:.4g}" if all(1e-6 < abs(x) < 1e7 or x == 0 for x in (fw, fn)) else ""
            print(f"  {va:08x}  {was:08x} → {now:08x}  ({s32(was)} → {s32(now)}){fl}")
        if len(rows) > a.show:
            print(f"  … {len(rows) - a.show} more (--show N, --lo/--hi VA to narrow, --minus NAME to drop a noise set)")
    else:
        raise SystemExit("rd ram R list | status | read VA [NBYTES] | dwords VA [N] | str VA [N] | define NAME .. | mark | diff")
    r.close()


def s32(v):
    return v - (1 << 32) if v & 0x80000000 else v


def cmd_ck(a):
    r = Run(a.run)
    cks = r.meta.setdefault("checkpoints", {})
    if a.op == "list":
        for n, c in sorted(cks.items(), key=lambda kv: kv[1]["frame"]):
            print(f"{n:20s} frame {c['frame']:>7d}  {c.get('note', '')}")
    elif a.op == "save":
        r.attach()
        sid = r.snap()
        r.free_ck_snaps([a.name])                      # an overwritten name's old savestate
        cks[a.name] = {"frame": r.movie.frame, "note": " ".join(a.note)}
        r.sess["snaps"][a.name] = [sid, r.movie.frame]
        r.free_ck_snaps()                              # cap
        r.save_meta(); r.save_sess()
        print(f"checkpoint {a.name} at frame {r.movie.frame}")
    elif a.op == "load":
        if a.name not in cks:
            raise SystemExit(f"no checkpoint {a.name!r} ({', '.join(cks) or 'none'})")
        fr = cks[a.name]["frame"]
        was = r.movie.frame
        r.attach(cached_only=True)                     # no session: straight to the prefix replay
        r.push_undo(tail=True)
        how = r.load_frame(fr, (r.sess["snaps"].get(a.name) or [None])[0] if r.sess else None)
        dropped = [n for n, c in cks.items() if c["frame"] > fr]
        for n in dropped:
            del cks[n]                                 # checkpoints of the abandoned future
        r.free_ck_snaps(dropped)
        r.save_meta(); r.save_sess()
        print(f"loaded {a.name} ({how})  " + r.status_line())
        if was > fr:
            print(f"  the movie now ends at f{fr} (was f{was})" + (f"; checkpoints dropped: {' '.join(dropped)}" if dropped else "") +
                  f" — `rd undo {a.run}` brings it all back. To only LOOK at an earlier state: rd eval {a.run} EXPR --at {a.name}")
    r.close()


def cmd_undo(a):
    r = Run(a.run)
    stack = r.meta.get("undo", [])
    if not stack:
        raise SystemExit("nothing to undo (rd rewind R --to F replays a prefix)")
    u = stack.pop()
    tail = os.path.join(r.dir, u["tail"]) if u.get("tail") else None
    movie = Movie.load(tail) if tail and os.path.exists(tail) else None
    if u["frame"] > r.movie.frame and not movie:
        raise SystemExit(f"the undo copy of the movie is gone ({u.get('tail')}): cannot return to f{u['frame']}")
    r.attach(cached_only=True)
    how = r.load_frame(u["frame"], u["sid"] if r.sid_ok(u) else None, movie=movie)
    r.meta["checkpoints"] = {n: c for n, c in u["cks"].items() if c["frame"] <= u["frame"]}
    if tail and os.path.exists(tail):
        os.remove(tail)
    r.save_meta(); r.save_sess()
    print(f"undone ({how})  " + r.status_line())
    r.close()


def cmd_rewind(a):
    r = Run(a.run)
    fr = a.to if a.to is not None else r.movie.frame - a.frames
    if fr < 0 or fr > r.movie.frame:
        raise SystemExit(f"frame {fr} is outside the movie (0..{r.movie.frame})")
    r.attach(cached_only=True)
    r.push_undo(tail=True)                             # `rd undo` brings the tail back (by savestate, or by replay)
    # a live checkpoint exactly there = this movie's own savestate: no replay
    sid = next((r.sess["snaps"][n][0] for n, c in r.meta.get("checkpoints", {}).items()
                if r.sess and c["frame"] == fr and r.sess["snaps"].get(n, [None, -1])[1] == fr), None)
    how = None
    if sid is None and r.live:                         # [RD leg06] a `fight` rewind replayed ~220k frames from boot (~4 min):
        full = r.movie                                 # restore the nearest earlier savestate of this movie (a checkpoint or an
        cks = r.meta.get("checkpoints", {})            # undo entry) and play the movie's own inputs on to FR
        cands = [(s[1], s[0]) for n, s in (r.sess.get("snaps") or {}).items() if n in cks and cks[n]["frame"] == s[1] <= fr]
        cands += [(u["frame"], u["sid"]) for u in r.meta.get("undo", [])[:-1] if r.sid_ok(u) and u["frame"] <= fr]
        for sf, s in sorted(set(cands), reverse=True):
            rr = r.live.cmd(f"restore {s}", check=False)
            if rr.startswith("ok") and int(Live.kv(rr)["frame"]) == sf and \
                    Movie.from_server(r.live.cmd("movie"), None).ops == full.truncated(sf).ops:
                replay_window(r.live, full, sf, fr, fr, r.vars, ["frame"])
                r.sync_movie()
                if r.movie.frame == fr and r.movie.ops == full.truncated(fr).ops:
                    how = f"savestate f{sf} + {fr - sf} frames"
                    break
        if how is None and r.live:                     # nothing usable (or a mismatch): back to the head is not needed —
            r.movie = full                             # load_frame replays from boot as before
    if how is None:
        r.load_frame(fr, sid)
    cks = r.meta.get("checkpoints", {})
    gone = [n for n, c in cks.items() if c["frame"] > fr]
    for n in gone:
        del cks[n]
    r.free_ck_snaps(gone)
    r.save_meta(); r.save_sess()
    print("rewound  " + r.status_line())
    r.close()


# ------------------------------------------------------------------ search
DEFAULT_ACTIONS = ["R*8", "L*8", "U*8", "D*8", "UR*8", "UL*8", "DR*8", "DL*8", "R*2", "L*2", "U*2", "D*2", "A .*7", "B .*7", ".*8"]
# (the walking set is openrecet's; Chantelise movement is not RE'd yet: give --actions for the sub-goal)
HOLD_ACTIONS = ["."]                                    # --hold's default tail: stand still (each hold action is cycled to N ticks)


def action_arg(specs, prog=None):
    acts = []
    for s in specs:
        seg, escs, total = spec_to_run(parse_spec(s), prog)
        if escs:
            raise SystemExit(f"action {s!r}: ESC (~) cannot be part of a search action — play it yourself")
        if not total:
            raise SystemExit(f"empty action {s!r}")
        acts.append(seg.replace(",", "+"))
    return "|".join(acts)


def search_progs(V, a):
    """every program a search sends, compiled and checked against the server's limits HERE, before any session moves:
    a bad / over-long expression is its own message (with -j N it used to die inside a worker thread: a traceback)"""
    P = {"goal": V.program(a.goal, f"--goal {a.goal!r}"),
         "cell": [prog_check(t, f"--cell {a.cell!r}") for t in V.compile_tuple(a.cell)],
         "avoid": a.avoid and V.program(a.avoid, f"--avoid {a.avoid!r}"),
         "score": a.score and V.program(a.score, f"--score {a.score!r}")}
    check = lambda e: (V.program(e, f"action mask {{{e}}}"), 0)[1]     # noqa: E731 — {EXPR} masks inside action specs
    action_arg(a.actions or DEFAULT_ACTIONS, check)
    if getattr(a, "hold", 0):
        if a.hold < 0:
            raise SystemExit("--hold N: N ≥ 0 ticks")
        action_arg(a.hold_actions or HOLD_ACTIONS, check)
    return P


def explore_cmd(lv, V, a, seed, apply, P=None):
    P = P or search_progs(V, a)
    g = lv.prog(P["goal"])
    cells = [lv.prog(t) for t in P["cell"]]
    cmd = f"explore g={g} c={','.join(map(str, cells))} acts={action_arg(a.actions or DEFAULT_ACTIONS, lambda e: lv.prog(V.compile(e)))}"
    if P["avoid"]:
        cmd += f" a={lv.prog(P['avoid'])}"
    if P["score"]:
        cmd += f" score={lv.prog(P['score'])} greed={a.greed}"
    if getattr(a, "hold", 0):
        cmd += f" hold={a.hold} hacts={action_arg(a.hold_actions or HOLD_ACTIONS, lambda e: lv.prog(V.compile(e)))}"
        if a.hold_no_goal:
            cmd += " hgoal=0"
    if getattr(a, "look", 0) and P["avoid"]:
        cmd += f" look={int(a.look)}"
    cmd += f" t={int(a.time_limit * 1000)} refine={int(a.refine * 1000)} seed={seed} maxlen={a.max_len} sticky={a.sticky} apply={1 if apply else 0}"
    return cmd


def hold_report(results, a):
    """--hold: how many goal arrivals the hold turned away, over every session (and --look: the look-ahead)"""
    lr = sum(int(k.get("lookrej", 0)) for k, _ in results)
    if lr:
        print(f"  look {a.look}: {lr} goal arrival(s) rejected: --avoid turned true within {a.look} neutral ticks of the path's end "
              f"(a hit on its way)")
    if not getattr(a, "hold", 0):
        return
    rej = sum(int(k.get("rejected", 0)) for k, _ in results) - lr
    held = sum(int(k.get("held", 0)) for k, _ in results)
    print(f"  hold {a.hold}: {rej} goal arrival(s) rejected (an --avoid hit or the goal lost within {a.hold} ticks on every hold action), "
          f"{held} survived")


def cmd_search(a):
    if a.apply_best:
        a.apply = True                                 # --apply-best keeps a found path too, not only the best cell's
    r = Run(a.run)
    if not a.cell:
        a.cell = r.vars.defs.get("_cell", {}).get("expr")
        if not a.cell:
            raise SystemExit("--cell TUPLE: what counts as a different situation, e.g. \"(scene, tsub, tcur, tfade)\" on the title "
                             "(no default cell for Chantelise yet: define `_cell` in the run's vars.json to set one)")
    if not a.leave and not re.search(r"\b(map|scene)\b", a.goal):
        # a goal that says nothing about map / scene must be reached HERE: leaving and coming back (a stage's back exit →
        # world map → town respawn) "reaches" kill / position goals by reloading the map [RD leg02]
        m0, s0 = r.ev("map", "scene")
        guard = f"map != {int(m0)} or scene != {int(s0)}"
        a.avoid = f"({a.avoid}) or {guard}" if a.avoid else guard
        print(f"(search stays on map {int(m0)} / scene {int(s0)}: --leave lifts it, or name map / scene in the goal)")
    P = search_progs(r.vars, a)                        # before anything moves: a bad expression is just its message
    lv = r.attach()
    if a.avoid and r.ev(a.avoid)[0]:                   # [RD leg05c] hp 4 under --avoid "hp < 9": every path is pruned at once
        fr = r.movie.frame
        r.close()
        raise SystemExit(f"--avoid already holds at the start (f{fr}): no path can avoid it — undo / rewind to before it, "
                         f"or loosen --avoid")
    if r.ev(a.goal)[0]:
        print("the goal already holds here — nothing to search")
        r.close()
        return
    r.push_undo()
    st = {"applied": False}
    try:
        return search_body(r, lv, a, P, st)
    finally:
        if not st["applied"]:                          # nothing played: the undo entry would be a no-op step
            try:
                r.drop_undo()
            except (OSError, SessionEnded):
                pass
        r.save_sess()
        r.close()
        if st.get("revert"):                           # --settle rejected the applied best path
            cmd_undo(argparse.Namespace(run=a.run))


def search_body(r, lv, a, P, st):
    t0 = time.time()
    results = []
    if a.jobs <= 1:
        res = lv.cmd(explore_cmd(lv, r.vars, a, a.seed, a.apply, P), check=False)
        if not res.startswith("ok"):
            raise SystemExit("search: " + res)
        r.epoch_check(res)
        results.append((Live.kv(res), "main"))
        if Live.kv(res).get("applied") == "1":
            st["applied"] = True
    else:
        # extra live sessions at the same frame (each replays the movie), one exploration per session with its own seed
        workers, errs = [], []
        main = r.sess.get("host", "wine")
        # the main session's host first; under RD_HOST=auto a worker it does not admit goes to the next host of the order
        # (each worker replays the movie: its savestates are its own anyway)
        order = [main]

        passed = {}                         # host → why it did not take a worker (the first reason)

        def boot(i):
            last = None
            for h in order:
                try:
                    hs = spawn_live(f"{r.name}-w{i}", r.movie, idle=600, wait=0, host=h)   # optional: no slot → fewer workers
                    workers.append((i, hs))
                    return
                except BaseException as e:      # noqa: B902 — SystemExit / NotAdmitted from spawn_live
                    last = e
                    passed.setdefault(h, str(e).split(" — ", 1)[-1][:160])
            errs.append(str(last))
        ts = [threading.Thread(target=boot, args=(i,)) for i in range(1, a.jobs)]
        [t.start() for t in ts]

        def one(lvx, seed, apply, tag):
            try:
                res = lvx.cmd(explore_cmd(lvx, r.vars, a, seed, apply, P), check=False)
            except BaseException as e:          # noqa: B902 — a thread's SystemExit / socket error: keep the message
                res = f"err {type(e).__name__}: {e}"
            results.append((Live.kv(res) if res.startswith("ok") else {"found": "0", "err": res}, tag))
        try:
            [t.join() for t in ts]
            if errs:
                print(f"[{len(errs)} worker(s) did not start: {errs[0][:120]}]")
            workers.sort()
            by = {}
            for tag, h in [("main", main)] + [(f"w{i}", hs["host"]) for i, hs in workers]:
                by.setdefault(h, []).append(tag)
            print(f"[{len(workers) + 1} sessions at frame {r.movie.frame}, {time.time() - t0:.1f}s to start the extra ones; "
                  + ", ".join(f"{h}: {' '.join(t)}" for h, t in by.items()) + "]")
            for h, why in passed.items():
                print(f"  [{h} took no more: {why}]")
            ths = [threading.Thread(target=one, args=(lv, a.seed, False, f"main@{main}"))]
            lvs = []
            for i, h in workers:
                lx = Live(h["port"]); lvs.append(lx)
                ths.append(threading.Thread(target=one, args=(lx, a.seed + i * 7919, False, f"w{i}@{h['host']}")))
            [t.start() for t in ths]
            [t.join() for t in ths]
            [lx.close() for lx in lvs]
        finally:
            ks = [threading.Thread(target=kill_session, args=(h,)) for i, h in workers]
            [t.start() for t in ks]
            [t.join() for t in ks]
        r.sess.update(snaps={}, mark=None)            # the main session's explore re-anchored
        r.sess["epoch"] = int(Live.kv(lv.cmd("ping"))["epoch"])
    errs = [(k["err"], tag) for k, tag in results if "err" in k]
    if errs and len(errs) == len(results):
        raise SystemExit(f"search: {errs[0][0]}  [{errs[0][1]}]")
    for e, tag in errs:
        print(f"[session {tag} failed: {e[:300]}]")
    results = [(k, tag) for k, tag in results if "err" not in k]
    for k, tag in results:              # 2026-11-16: ~35 checkpoints on a 28k-frame movie held the pool; every search
        if int(k.get("nosnap", 0)):     # then found nothing with no word why
            print(f"[WARNING session {tag}: {k['nosnap']} cells got no savestate — the pool is full ({k.get('pool_mb', '?')} / "
                  f"{k.get('pool_cap_mb', '?')} MB, {k.get('pool_snaps', '?')} savestates live); the search is crippled. Free checkpoints "
                  f"(`rd ck R load` / `rewind` drop later ones) or `rd stop R` (the next command rebuilds the session)]")
    found = [(int(k["frames"]), k, tag) for k, tag in results if k.get("found") == "1"]
    ticks = sum(int(k.get("ticks", 0)) for k, _ in results)
    if len(results) > 1:
        per = {}
        for k, tag in results:
            h = tag.split("@")[-1]
            per.setdefault(h, [0, 0])
            per[h][0] += 1
            per[h][1] += int(k.get("ticks", 0))
        # explore's clock starts after a worker's replay: ticks / --time-limit = the searching rate
        print("  per host: " + ", ".join(f"{h} {n} session(s) {t} ticks = {t / a.time_limit:.0f}/s ({t / a.time_limit / n:.0f} each)"
                                         for h, (n, t) in per.items()))
    cells = max(int(k.get("cells", 0)) for k, _ in results)
    wall = time.time() - t0
    if not found:
        k = results[0][0]
        print(f"found: false   {cells} cells, {ticks} ticks searched in {wall:.1f}s ({ticks / max(wall, 0.01):.0f} ticks/s)")
        print(f"  newest cells (frames@{a.cell}): " + "  ".join(k.get("newest", "").split(";")))
        if cells <= 1 and a.avoid:                     # [RD leg05b] three 45 s rounds lost to this before the driver saw it
            print("  ⚠ 1 cell with --avoid: most likely EVERY first action hit --avoid — the start state cannot avoid it (a hit "
                  "already on its way, a fall started): `rd undo` / `rd rewind` to before it, or loosen --avoid")
        if cells <= 1:                                 # [RD leg08] printed after hundreds of cells too
            print("  one cell only = your actions change nothing the cell sees; split the goal at where it got to, add the missing action, "
                  "or put the mechanic's state in --cell")
        hold_report(results, a)
        if a.score:                                    # progress to keep: the best-scored cell any session reached
            cands = [(float(k["bscore"]), -int(k["bframes"]), i) for i, (k, _) in enumerate(results) if k.get("bpath")]
            if not cands:
                print(f"  score: nothing scored above the start ({results[0][0].get('score0', '?')})")
            else:
                bs, _, i = max(cands)
                k = results[i][0]
                spec = segs_to_spec(k["bpath"])
                print(f"  best score {fmt(bs)} (start {fmt(float(k['score0']))}) after {k['bframes']} frames")
                if a.save:
                    open(a.save, "w").write(spec + "\n")
                if a.apply_best:
                    lv.cmd("run " + k["bpath"])
                    st["applied"] = True
                    r.sync_movie()
                    if a.settle and a.avoid:
                        # [RD leg03] a best cell can end with a hit already on its way (the cell saw no hp loss yet): stand
                        # still --settle ticks under --avoid; it fires → drop the path (undo to before the search)
                        o = r.play(f".*{a.settle}", avoid=a.avoid, quiet=True, undo=False)
                        if o["stop"] == "avoid":
                            st["revert"] = True
                            print(f"  best path dropped: --avoid fired within --settle {a.settle} ticks after it (a hit on its way); "
                                  f"undone to before the search")
                            return 1
                        print(f"  (--settle: stood {a.settle} ticks after it, --avoid stayed false: kept)")
                    if a.look and a.avoid:
                        h = peek(lv, r.vars, a.avoid, a.look)
                        if h:
                            st["revert"] = True
                            print(f"  best path dropped: --avoid turns true {h} ticks into standing still after it (a hit on its "
                                  f"way, --look {a.look}); undone to before the search")
                            return 1
                    print(f"  applied the path to that cell (--apply-best): score now {fmt(r.ev(a.score)[0])}  " + r.status_line())
                    held_warn(r)
                    print(f"  search again from here; `rd undo {a.run}` drops it")
                    return 1
                print(f"  path to it: {spec if len(spec) < 600 else spec[:600] + ' …'}\n  (--apply-best plays it, so the next search starts there)")
        r.sync_movie()
        return 1
    frames, k, tag = min(found, key=lambda x: x[0])
    spec = segs_to_spec(k["path"])
    print(f"found: true   {frames} frames  ({cells} cells, {ticks} ticks in {wall:.1f}s = {ticks / max(wall, 0.01):.0f} ticks/s"
          + (f", best of {len(found)}/{len(results)} sessions [{tag}]" if len(results) > 1 else "") + ")")
    if k.get("arrive"):
        hs = (a.hold_actions or HOLD_ACTIONS)[int(k.get("tail", 0))]
        print(f"  goal reached at +{k['arrive']}, then held {a.hold} ticks on hold action {hs!r} (the path includes them)")
    hold_report(results, a)
    print(f"  path: {spec if len(spec) < 900 else spec[:900] + ' …'}")
    if a.save:
        open(a.save, "w").write(spec + "\n")
    if a.apply:
        if a.jobs > 1 or k.get("applied") != "1":
            lv.cmd("run " + k["path"])
        st["applied"] = True
        holds, *av = r.ev(a.goal, *([a.avoid] if a.avoid else []))
        r.sync_movie()
        print(f"  applied: goal {'holds' if holds else 'DOES NOT HOLD'}" + (f", avoid {'TRUE' if av[0] else 'clear'}" if av else "")
              + "  " + r.status_line())
        if av and av[0]:                               # [RD leg05] a path ending past the back exit (map 11) was kept
            st["revert"] = True
            print("  path dropped: --avoid holds at its end (left the map / a hit landed); undone to before the search")
            return 1
        held_warn(r)
    else:
        r.sync_movie()
        print("  not applied (--apply plays it; --save FILE keeps it: rd play R \"$(cat FILE)\")")
    return 0


def held_warn(r):
    """[RD leg05] a path can end mid-action (a lone `C`): the next input that releases it acts (a held C casts a stone)"""
    m = r.movie.mask_at(r.movie.frame)
    if m:
        print(f"  ⚠ the path ends with buttons held (mask 0x{m:x}): the next input that releases them acts "
              f"(a held C casts on release); release on purpose (`rd play R .`) or keep holding")


# ------------------------------------------------------------------ pictures: a real-device replay with shots
def shots(r, frames, target=None, tag="look"):
    """replay the movie on REAL Direct3D (wine + Xvfb by default; RD_LOOK_TARGET=win / --target win: the Windows runner)
    → {frame: png path}"""
    frames = sorted(set(f for f in frames if 0 < f <= r.movie.frame))
    if not frames:
        raise SystemExit("no frames to shoot (1..movie length)")
    # default: the Windows runner when it answers (real GPU: 18k frames ≈ 25 s) — wine + Xvfb renders in software (~90 f/s,
    # 199 s for the same replay, 2026-12-06 leg-02 tool gaps); RD_LOOK_TARGET / --target pins one
    target = target or os.environ.get("RD_LOOK_TARGET") or ("win" if win_up() else "wine")
    tr = os.path.join(r.dir, "look.trace.jsonl")
    r.movie.truncated(max(frames)).write(tr, comment=r.name, rel_to=r.dir)
    a = RH.replay_args(shot_at=",".join(map(str, frames)), frames=max(frames) + 1, target=target)
    a.jobs, a.wine_timeout, a.headless = 1, 3600, False
    t0 = time.time()
    bd, res = RH.run_batch(a, [(tag, tr, r.movie.save)], "rd-" + tag, fetch=("rhost.log", "shot_*.png"))
    vd = os.path.join(r.dir, "view")
    os.makedirs(vd, exist_ok=True)
    got = {}
    for f in frames:
        src = os.path.join(bd, tag, f"shot_f{f:06d}.png")
        if os.path.exists(src):
            dst = os.path.join(vd, f"f{f:06d}.png")
            shutil.copy(src, dst)
            got[f] = dst
    shutil.rmtree(bd, ignore_errors=True)
    print(f"[{len(got)}/{len(frames)} pictures from a real-device replay on {target} in {time.time() - t0:.0f}s]")
    return got


def _ssh_ok(alias, timeout):
    try:
        return subprocess.run(["ssh", "-o", "BatchMode=yes", "-o", f"ConnectTimeout={timeout}", alias, "echo ok"], capture_output=True,
                              text=True, timeout=timeout + 8).stdout.strip().endswith("ok")
    except (subprocess.TimeoutExpired, OSError):
        return False


def win_up(timeout=4):
    """does the Windows box answer? Without RHOST_WIN set, a dead default alias falls back to RHOST_WIN_FALLBACK (default
    win-wifi: the box on wifi) — that alias is then used for the rest of this process and its children (a missing export
    sent rd look / strip to wine on maximus: bossrush-jade-amber)"""
    if _ssh_ok(RH.WIN, timeout):
        return True
    if "RHOST_WIN" in os.environ:
        return False
    for alt in os.environ.get("RHOST_WIN_FALLBACK", "win-wifi").split(","):
        alt = alt.strip()
        if alt and alt != RH.WIN and _ssh_ok(alt, timeout):
            print(f"[the Windows box answers as {alt!r}, not {RH.WIN!r}: using it (export RHOST_WIN={alt} to skip this probe)]",
                  file=sys.stderr)
            RH.WIN = os.environ["RHOST_WIN"] = alt
            return True
    return False


def sheet(paths, out, cols=4, scale=0.375, labels=None):
    from PIL import Image, ImageDraw
    ims = [Image.open(p).convert("RGB") for p in paths]
    w, h = int(ims[0].width * scale), int(ims[0].height * scale)
    rows = -(-len(ims) // cols)
    sh = Image.new("RGB", (cols * w, rows * h), (20, 20, 20))
    d = ImageDraw.Draw(sh)
    for i, im in enumerate(ims):
        x, y = (i % cols) * w, (i // cols) * h
        sh.paste(im.resize((w, h), Image.LANCZOS), (x, y))
        if labels:
            d.rectangle([x, y, x + 8 + 7 * len(labels[i]), y + 14], fill=(0, 0, 0))
            d.text((x + 3, y + 1), labels[i], fill=(255, 255, 0))
    sh.save(out)
    return out


def cmd_look(a):
    r = Run(a.run)
    frames = [int(x) for x in a.at.split(",")] if a.at else [r.movie.frame]
    got = shots(r, frames, a.target)
    for f, p in got.items():
        if a.scale != 1.0:
            from PIL import Image
            im = Image.open(p)
            im.resize((int(im.width * a.scale), int(im.height * a.scale)), Image.LANCZOS).save(p)
        print(f"frame {f}: {p}")
    r.close()


def cmd_strip(a):
    r = Run(a.run)
    lo, hi = a.frm, a.to if a.to is not None else r.movie.frame
    every = a.every or max(1, (hi - lo) // 11)
    frames = list(range(max(1, lo), hi + 1, every))[:48]
    got = shots(r, frames, a.target, tag="strip")
    if got:
        out = os.path.join(r.dir, "view", f"strip_{lo}_{hi}.png")
        fs = sorted(got)
        sheet([got[f] for f in fs], out, cols=a.cols, labels=[f"f{f}" for f in fs])
        print(f"strip {lo}..{hi} every {every}: {out}")
    r.close()


# ------------------------------------------------------------------ verify / check / lint
def cmd_verify(a):
    """the movie replayed in a FRESH process reaches the live session's state (hashes), and — --real — the real game's"""
    r = Run(a.run)
    lv = r.attach()
    live = Live.kv(lv.cmd("hash"))
    tr = os.path.join(r.dir, "verify.trace.jsonl")
    r.movie.write(tr, comment=r.name, rel_to=r.dir)
    host = (r.sess or {}).get("host", "wine")      # the session's host: hashes compare like for like
    if host == "win":
        RH.WIN = r.sess.get("ssh", RH.WIN)
    b = RH.replay_args(frames=r.movie.frame, target=host)
    b.jobs, b.wine_timeout, b.headless = 1, 3600, True
    bd, res = RH.run_batch(b, [("verify", tr, r.movie.save)], "rd-verify", fetch=("rhost.log",))
    v = res.get("verify") or {}
    shutil.rmtree(bd, ignore_errors=True)
    keys = (("frame", "frame"), ("rng", "rng"), ("scene", "scene"), ("state_sem", "sem"), ("state_dev", "dev"))
    same = all(v.get(x) is not None and v.get(x) == live.get(y) for x, y in keys)
    print(f"fresh headless replay: frame {v.get('frame')} rng {v.get('rng')} scene {v.get('scene')} sem {v.get('state_sem')} dev {v.get('state_dev')}  [{host}]")
    print(f"live session:          frame {live['frame']} rng {live['rng']} scene {live['scene']} sem {live['sem']} dev {live['dev']}  [{host}]")
    if not same and v.get("frame") == live.get("frame") and v.get("rng") == live.get("rng") and v.get("state_sem") != live.get("sem"):
        # same frame + RNG, another game-state hash: write-tracking residue of the live session (a write fault's exception
        # frame on the game stack, read back by retail as an uninitialised local — openrecet headless-savestates.md §3)? A
        # session rebuilt by a clean replay has taken no savestate yet, so nothing is tracked: it must hash like the fresh replay.
        r.live.close(); r.live = None
        r.stop()
        lv = r.attach()
        again = Live.kv(lv.cmd("hash"))
        print(f"clean session (replay): frame {again['frame']} rng {again['rng']} scene {again['scene']} sem {again['sem']} dev {again['dev']}  [{r.sess.get('host', 'wine')}]")
        if all(v.get(x) == again.get(y) for x, y in keys):
            print("the first session's state differed from the movie's only by write-tracking residue (frame and RNG agreed): "
                  "its savestates are gone, the run continues on the clean session")
            same, live = True, again
    ok = same
    if r.meta.get("poked"):
        print("note: this run was POKED (rd ram w / live `w`): the movie cannot reproduce hand-written memory")
    if a.real:
        if not win_up():
            raise SystemExit(f"--real needs the Windows box (ssh {RH.WIN}); the headless verdict above is {'MATCH' if same else 'MISMATCH'}")
        c = RH.replay_args(frames=r.movie.frame, target="win")
        c.jobs, c.headless = 1, False
        bd, res = RH.run_batch(c, [("verify", tr, r.movie.save)], "rd-verify-real", fetch=("rhost.log",))
        w = res.get("verify") or {}
        shutil.rmtree(bd, ignore_errors=True)
        real = w.get("frame") == live["frame"] and w.get("rng") == live["rng"] and w.get("scene") == live["scene"] \
            and w.get("state_sem") == live["sem"]
        print(f"real-device replay:    frame {w.get('frame')} rng {w.get('rng')} scene {w.get('scene')} sem {w.get('state_sem')}  "
              "(Windows, Direct3D 8; headless-check: = headless)")
        ok = ok and real
    print("MATCH" if ok else "MISMATCH")
    r.close()
    return 0 if ok else 1


def load_task(path):
    txt = open(path).read()
    m = re.match(r"---\n(.*?)\n---\n?(.*)", txt, re.S)
    if not m:
        raise SystemExit(f"{path}: needs a --- header ---")
    t = {"name": os.path.splitext(os.path.basename(path))[0], "start": "fresh", "steps": [], "forbid": [], "text": m.group(2).strip()}
    in_list = None
    for line in m.group(1).splitlines():
        if not line.strip() or line.lstrip().startswith("#"):
            continue
        s = re.match(r"\s+-\s*(.+)$", line)
        if in_list and s:
            item, hit = s.group(1), None
            for c in re.finditer(r":\s+", item):
                try:
                    ast.parse(item[c.end():].strip(), mode="eval")      # Python drops a trailing "# comment" itself
                except SyntaxError:
                    continue
                hit = (item[:c.start()].strip(), item[c.end():].split("#")[0].strip())
                break
            if not hit:
                raise SystemExit(f"{path}: cannot read step {line.strip()!r} (\"- label: EXPRESSION\")")
            t[in_list].append(hit)
            continue
        k = re.match(r"(\w+):\s*(.*?)\s*(?:#.*)?$", line)
        if not k:
            raise SystemExit(f"{path}: cannot read header line {line!r}")
        in_list = k.group(1) if k.group(1) in ("steps", "forbid") else None
        if not in_list:
            t[k.group(1)] = k.group(2)
    if not t["steps"]:
        raise SystemExit(f"{path}: no steps")
    return t


def start_frame(task, run=None):
    """steps are judged only after the task's start prefix (a step that already held inside it proves nothing)"""
    mv, trace, limit = resolve_start(task["start"])
    if trace:
        if limit is not None:
            return limit, True
        # a bare SCENARIO start: its prefix length is known only after the replay resolved its waits
        if run is not None and run.meta.get("start") == task["start"] and "start_frame" in run.meta:
            return run.meta["start_frame"], True
        raise SystemExit(f"task start {task['start']!r}: a scenario start needs @FRAME (its resolved end frame; "
                         f"`rd new` prints it), or a run created from it by this rd (meta start_frame)")
    return mv.frame, False


def walk_movie(movie, V, preds, after=0, stop_when=None):
    """a fresh live session fed the movie tick by tick → for each predicate the frames where it holds (first, count),
    evaluated in order: `preds` = [(name, expr)]; returns per-frame truth via sampling in chunks"""
    h = spawn_live("check", movie, upto=0, idle=300)
    try:
        lv = Live(h["port"])
        ids = [lv.prog(V.compile(e)) for _, e in preds]
        truth = [[] for _ in preds]
        for at, hi in movie.chunks(0, movie.frame):
            k = Live.kv(lv.cmd(f"run {movie.run_args(at, hi)} s={','.join(map(str, ids))} e=1"))
            for row in filter(None, k.get("samples", "").split(";")):
                p = row.split(":")
                f = int(p[0])
                for i, x in enumerate(p[1:]):
                    if float(x) != 0:
                        truth[i].append(f)
        end = Live.kv(lv.cmd("hash"))
        lv.close()
        return truth, end
    finally:
        kill_session(h)


def cmd_check(a):
    r = Run(a.run)
    t = load_task(a.task)
    after, _ = start_frame(t, r)
    preds = t["steps"] + t["forbid"]
    truth, end = walk_movie(r.movie, r.vars, preds, after)
    ns, at, ok, first_step = len(t["steps"]), after, True, None
    print(f"task {t['name']}: {ns} steps, {len(t['forbid'])} forbids; movie {r.movie.frame} frames; steps judged after frame {after}")
    for i, (name, expr) in enumerate(t["steps"]):
        hit = next((f for f in truth[i] if f > at), None)
        if hit is None:
            ok = False
            print(f"  step {i + 1} NOT REACHED: {name}: {expr}")
            break
        if first_step is None:
            first_step = hit
        print(f"  step {i + 1} at frame {hit}: {name}")
        at = hit
    for j, (name, expr) in enumerate(t["forbid"]):
        bad = [f for f in truth[ns + j] if first_step is not None and f >= first_step]
        if bad:
            ok = False
            print(f"  FORBIDDEN at frame {bad[0]} ({len(bad)} frames): {name}: {expr}")
    print("PASS" if ok else "FAIL")
    r.close()
    return 0 if ok else 1


def cmd_lint(a):
    t = load_task(a.task)
    for name in a.on:
        r = Run(name)
        after, _ = start_frame(t, r)
        truth, _ = walk_movie(r.movie, r.vars, t["steps"] + t["forbid"])
        print(f"{name} ({r.movie.frame} frames; the task's start prefix ends at {after}):")
        for (label, expr), fs in zip(t["steps"] + t["forbid"], truth):
            if not fs:
                print(f"  never      {label}: {expr}")
            else:
                pre = sum(1 for f in fs if f <= after)
                print(f"  {len(fs):6d} f  first {fs[0]:>7d} last {fs[-1]:>7d}" + (f"  [{pre} inside the start prefix]" if pre else "") + f"  {label}")
        r.close()


# ------------------------------------------------------------------ filing + the port
def file_scenario(r, name, note=""):
    d = os.path.join(RH.SCEN, name)
    os.makedirs(d, exist_ok=True)
    save = r.movie.save
    if save and not os.path.realpath(save).startswith(os.path.realpath(RH.ROOT) + os.sep) \
            and os.path.dirname(os.path.realpath(save)) != os.path.realpath(RH.SAVES):
        raise SystemExit(f"the start save {save} is outside the repo")
    p = os.path.join(d, "trace.jsonl")
    r.movie.write(p, comment=f"{name}, authored with rd from {r.meta.get('start', '?')}" + (f"; {note}" if note else ""))
    return p


def cmd_save(a):
    """keep the live session's save.dat (what the game's last in-game save wrote) as $CHF_EPHE/saves/DIGEST.dat → save:DIGEST,
    the start of the next chained leg (`rd new R2 --from save:DIGEST`: title → Load, ~1k frames instead of the whole prefix)"""
    import hashlib
    r = Run(a.run)
    r.attach()
    h = r.sess
    if h.get("host", "wine") != "wine":
        raise SystemExit(f"rd save: the session runs on {h.get('host')} — wine sessions only for now (RD_HOST unset)")
    src = os.path.join(h["rundir"], "save.dat")
    if not os.path.exists(src):
        raise SystemExit(f"no save.dat in {h['rundir']} (has the game saved this session? pause > Save)")
    b = open(src, "rb").read()
    dg = hashlib.sha256(b).hexdigest()[:16]
    if r.movie.save and RH.save_bytes(r.movie.save) == b:   # [leg10] pause > Save commits ~15 ticks after 'Game Saved' (save_step)
        raise SystemExit(f"save.dat is still the run's START save (save:{dg}): the in-game save has not been written yet — "
                         "'Game Saved' commits the file ~15 ticks later (save_step 0x9e88770 → 15): play on, then rd save again")
    os.makedirs(RH.SAVES, exist_ok=True)
    dst = os.path.join(RH.SAVES, dg + ".dat")
    if not os.path.exists(dst):
        open(dst, "wb").write(b)
    print(f"save:{dg}  ({len(b)} bytes, f{r.movie.frame}; {dst}) — start the next leg: rd new R2 --from save:{dg}")
    r.close()


def cmd_file(a):
    r = Run(a.run)
    if r.meta.get("poked"):
        raise SystemExit("this run was POKED: its movie does not reproduce its state — not filed")
    p = file_scenario(r, a.name, " ".join(a.note))
    print(f"filed {os.path.relpath(p, ROOT)} ({r.movie.frame} frames). Check it: python3 tools/rhost/rhost.py det {a.name} --target wine --headless")
    r.close()


def cmd_stop(a):
    if a.all:
        n = 0
        for name in sorted(os.listdir(RUNS)) if os.path.isdir(RUNS) else []:
            if os.path.exists(os.path.join(RUNS, name, "session.json")):
                r = Run(name)
                r.stop()
                r.close()
                n += 1
                print(f"stopped {name}")
        print(f"{n} session(s) stopped")
        return
    if not a.run:
        raise SystemExit("rd stop R | rd stop --all")
    r = Run(a.run)
    r.stop()
    print(f"stopped the live session of {a.run} (the run and its movie stay; the next command replays)")
    r.close()


def cmd_ls(a):
    if not os.path.isdir(RUNS):
        return
    for n in sorted(os.listdir(RUNS)):
        mp = os.path.join(RUNS, n, "meta.json")
        if not os.path.exists(mp):
            continue
        m = json.load(open(mp))
        sp = os.path.join(RUNS, n, "session.json")
        s = json.load(open(sp)) if os.path.exists(sp) else None
        live = sess_alive(s)
        print(f"{n:28s} frame {m.get('frame', 0):>7d}  from {m.get('start', '?'):28s} {(s.get('host', 'wine') if live else '-'):6s} "
              f"{' '.join(sorted(m.get('checkpoints', {})))}")


COORD_CMDS = ("walk", "nav", "floor")


def coords_last(argv, sub):
    """[RD leg14] walk / nav / floor coordinates: `rd walk R -51.3 3` needed `--` (a coordinate argparse takes for an option:
    an expression "-(x)" / "-at(..)", a unicode minus "−51.3", a split before / after options). Rebuild the line as CMD RUN OPTIONS --
    COORDS (every positional after the run keeps its order; − → -). A line with its own `--` or an option this does not know
    the arity of is left as it is."""
    opts = sub._option_string_actions
    head, rest, pos, i = argv[:1], [], [], 1
    run = None
    while i < len(argv):
        t = argv[i]
        if t == "--":
            return argv
        name = t.split("=", 1)[0]
        if (t.startswith("--") and len(t) > 2) or name in opts:     # an option; "-5", "-(x)", "-at(..)", "−5": coordinates
            act = opts.get(name) or (lambda m: m[0] if len(m) == 1 else None)([v for k, v in opts.items() if k.startswith(name) and name.startswith("--")])
            if act is None:
                return argv                                    # unknown: argparse's own message
            n = act.nargs
            if "=" in t or n == 0:
                rest.append(t); i += 1
            elif n is None:
                rest += argv[i:i + 2]; i += 2
            else:
                return argv
            continue
        if run is None:
            run = t
        else:
            pos.append(t.replace("−", "-"))
        i += 1
    return head + ([run] if run is not None else []) + rest + (["--"] + pos if pos else [])


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sp = ap.add_subparsers(dest="cmd", required=True)
    p = sp.add_parser("new"); p.add_argument("run"); p.add_argument("--from", dest="src", required=True); p.add_argument("--force", action="store_true")
    p.add_argument("--ini", help="chante.ini overrides section.key=value[,..] (e.g. setup.fontmode2=1); kept in the movie as its {\"ini\"} op")
    p.set_defaults(fn=cmd_new)
    p = sp.add_parser("play"); p.add_argument("run"); p.add_argument("spec"); p.add_argument("--until"); p.add_argument("--avoid")
    p.add_argument("--watch", help="EXPR,EXPR..: print these per sampled tick"); p.add_argument("--every", type=int, default=0)
    p.add_argument("--rows", type=int, default=40, help="watch rows shown (the last N)")
    p.add_argument("--changes", action="store_true", help="--watch rows only where a watched value changed")
    p.set_defaults(fn=cmd_play)
    p = sp.add_parser("walk", help="steer the player to (X, Z) camera-relative; stops on arrival, a stall, a map change or an event")
    p.add_argument("run"); p.add_argument("points", nargs="+", help="X Z [X Z ..]: waypoints"); p.add_argument("--tol", type=float, default=1.0)
    p.add_argument("--max", type=int, default=1800); p.add_argument("--stall", type=float, default=0.5); p.add_argument("--until")
    p.add_argument("--avoid"); p.add_argument("--add", help="mask OR-ed in every tick (e.g. B to jump while walking)")
    p.add_argument("--no-nav", action="store_true", help="on a stall just stop (default: `rd nav` around it)")
    p.add_argument("--nav-time", type=float, default=60, help="the nav fallback's time limit (s)")
    p.add_argument("--look", type=int, default=LOOK, help="end check: N neutral ticks from the end must keep --avoid false, else back off "
                   "to the last safe point (0 = off; no --avoid: only a warning when standing still gets hit)"); p.set_defaults(fn=cmd_walk)
    p = sp.add_parser("chase", help="steer to the nearest live actor (matching COND), re-targeted every --every ticks")
    p.add_argument("run"); p.add_argument("cond", nargs="?", help="pool condition, e.g. 'a_type in (1, 2)'")
    p.add_argument("--within", type=float, default=2.5); p.add_argument("--every", type=int, default=10); p.add_argument("--max", type=int, default=1200)
    p.add_argument("--stall", type=float, default=1.0, help="min distance gained on one target per --stall-ticks, else stop (exit 3)")
    p.add_argument("--stall-ticks", type=int, default=120)
    p.add_argument("--until"); p.add_argument("--avoid"); p.add_argument("--add", help="mask OR-ed in every tick")
    p.add_argument("--pool", choices=("actor", "obj"), default="actor", help="obj = field objects (o_kind: stones 0-3, heal 87)")
    p.add_argument("--no-nav", action="store_true", help="on a stall just stop (default: `rd nav` to the target once per slot)")
    p.add_argument("--no-pick", action="store_true", help="--pool obj: don't press A on arrival (default: A .*8 picks a stone up)")
    p.add_argument("--nav-time", type=float, default=40, help="the nav fallback's time limit (s)")
    p.add_argument("--time", type=float, help="wall seconds for the whole chase (nav fallbacks shrink to fit; exit 3 at the cap)")
    p.add_argument("--look", type=int, default=LOOK, help="end check: N neutral ticks from the end (or the stop on --avoid) must keep "
                   "--avoid false, else back off to the last safe point (exit 4); 0 = off")
    p.add_argument("--max-drop", type=float, default=0, help="the mesh planner's drop cap (units; 0 = its default 60): a target "
                   "only reachable by a bigger drop is unreachable")
    p.set_defaults(fn=cmd_chase)
    p = sp.add_parser("nav", help="route to (X, Z) around walls: A* on savestates over a learned cell graph (per map)")
    p.add_argument("run"); p.add_argument("x", type=float, nargs="?"); p.add_argument("z", type=float, nargs="?")
    p.add_argument("--tol", type=float, default=1.5); p.add_argument("--cs", type=float, default=4.0, help="cell size (x / z units)")
    p.add_argument("--step", type=int, default=14, help="ticks per move"); p.add_argument("--patience", type=int, default=60)
    p.add_argument("--hp-cost", type=float, default=30, help="ticks a lost hp costs the route (0 = ignore hits)")
    p.add_argument("--learn", metavar="SRC", help="add the cells SRC's player walked (a run or a filed scenario; --lo / --hi frames) "
                   "to the maps' graphs (RUN is then ignored: pass any name)")
    p.add_argument("--lo", type=int); p.add_argument("--hi", type=int)
    p.add_argument("--show", action="store_true", help="print the cells learned on this map (ASCII), with you and X Z"); p.add_argument("--avoid", help="prune moves where this turns true (e.g. 'hp < 25')")
    p.add_argument("--time-limit", type=float, default=60); p.add_argument("--weight", type=float, default=3.0, help="A* heuristic weight (1 = shortest)")
    p.add_argument("--jump", action="store_true", help="also try each direction with a jump (ledges, gaps)")
    p.add_argument("--y", type=float, help="arrive at this height too (|py - Y| < --ytol): a ledge / upper floor")
    p.add_argument("--ytol", type=float, default=1.0); p.add_argument("--grounded", action="store_true", help="arrive standing (vy == 0)")
    p.add_argument("--leave", action="store_true", help="a map change counts as arrival (goal past an exit) instead of a pruned move")
    p.add_argument("--leave-to", metavar="EXPR", help="only a map / scene change where EXPR holds arrives (e.g. 'scene == 8' = the world map, "
                   "'map == 23'); any other change is pruned [RD leg10]")
    p.add_argument("--no-best", action="store_true", help="on failure stay put (default: go to the node nearest the goal)")
    p.add_argument("--no-mesh", action="store_true", help="plain savestate search only (no walk-graph plan from the map mesh)")
    p.add_argument("--plan-only", action="store_true", help="print the mesh plan (waypoints, levels, drops / jumps) without playing")
    p.add_argument("--plan-time", type=float, help="planner wall cap (default 30%% of --time-limit, 3..15 s; --plan-only 60)")
    p.add_argument("--png", help="with --plan-only: draw the route over the heightmap to this PNG")
    p.add_argument("--scale", type=int, default=4)
    p.set_defaults(fn=cmd_nav)
    p = sp.add_parser("fight", help="kill live actors (COND) without losing hp: chase + search loop, bounded by --time")
    p.add_argument("run"); p.add_argument("cond", nargs="?", help="pool condition, e.g. 'a_type in (1, 2)'")
    p.add_argument("--time", type=float, default=140, help="wall seconds (call budget: loop the command)")
    p.add_argument("--reach", type=float, default=6.0); p.add_argument("--chunk", type=float, default=12, help="damage that counts as progress")
    p.add_argument("--hold", type=int, default=50, help="[RD leg05] 10-30 kept states with a hit already on its way")
    p.add_argument("--look", type=int, default=LOOK, help="[RD leg14] every search / chase end must survive N more neutral ticks "
                   "(a hit on its way = rejected; chase backs off, then approaches by search); 0 = off")
    p.add_argument("--tl", type=float, default=30, help="search --time-limit")
    p.add_argument("--tries", type=int, default=4); p.add_argument("--actions", nargs="+")
    p.add_argument("--avoid", help="extra BAD condition for every chase / search (or-ed with hp loss), e.g. 'py < 15' [RD leg04]")
    p.add_argument("--stones", type=int, default=1, choices=(1, 2, 3, 4), help="--magic: cast with N stones (charge C*14 / 50 / 90 / 125; "
                   "needs N held, the top one of KIND): e.g. 3 yellow = Meteor Impact")
    p.add_argument("--keep-away", type=float, default=0, help="--magic only: every cast search avoids being nearer than R to the target, "
                   "the sword is never used ([RD leg16] bombs: death blast 30-45 within ~6 on any kill); 0 = off")
    p.add_argument("--magic", type=int, nargs="*", metavar="KIND", help="finish by 1-stone casts: keep a stone of these kinds "
                   "(0 green 1 yellow 2 red 3 blue; e.g. --magic 0 2) on top — fetch one within --stone-range, then lock-on + cast searches")
    p.add_argument("--stone-range", type=float, default=60)
    p.add_argument("--spare", metavar="EXPR", help="[RD leg14] actors matching EXPR must not lose hp: every chase / search avoids "
                   "total(actor, a_hp, EXPR) dropping below its value at the step's start (e.g. horns only: --spare 'a_type == 47')")
    p.add_argument("--max-drop", type=float, default=6, help="chase: stop when Elise drops more than this below where the chase began "
                   "(undo, slot skipped; [RD leg11] void pits); 0 = off")
    p.add_argument("--hp-floor", type=float, default=0, help="never go below this hp over the whole call (every search's avoid; "
                   "stops when reached) — --hp-budget alone is per search and adds up [RD leg09: 52 -> 4]")
    p.add_argument("--hp-budget", type=float, default=0, help="hp each kill search may lose (default 0); [RD leg04b] 2-3 got "
                   "2-3 kills per 10-30 s where 0 got 0-1 per 90 s")
    p.set_defaults(fn=cmd_fight)
    p = sp.add_parser("save", help="keep the session's save.dat (the last in-game save) by digest → save:DIGEST (the next leg's start)")
    p.add_argument("run"); p.set_defaults(fn=cmd_save)
    p = sp.add_parser("pool", help="list every live slot of a pool (actor / obj / prop / haz): fields + distance, nearest first")
    p.add_argument("run"); p.add_argument("pool", nargs="?", default="actor", choices=tuple(POOL_FIELDS))
    p.add_argument("--kind", type=int, nargs="+", help="only these types / kinds"); p.add_argument("--max", type=int, default=200)
    p.set_defaults(fn=cmd_pool)
    p = sp.add_parser("typestat", help="decode actor types' stat rows (dword_524A00): hp Atk Def Magic M-Def element stone%% drop")
    p.add_argument("run"); p.add_argument("types", type=int, nargs="+"); p.set_defaults(fn=cmd_typestat)
    p = sp.add_parser("floor", help="floor heights at Elise's x / z (or X Z) from the map's collision mesh; the one retail stands her on marked")
    p.add_argument("run"); p.add_argument("x", type=float, nargs="?"); p.add_argument("z", type=float, nargs="?"); p.set_defaults(fn=cmd_floor)
    p = sp.add_parser("heightmap", help="top-down floor map (colour = highest floor height) with Elise + live actors: PNG or text grid")
    p.add_argument("run"); p.add_argument("--x0", type=float); p.add_argument("--x1", type=float); p.add_argument("--z0", type=float)
    p.add_argument("--z1", type=float); p.add_argument("--cell", type=float, default=2.0); p.add_argument("--png")
    p.add_argument("--scale", type=int, default=4, help="PNG pixels per cell"); p.add_argument("--level", help="Y±T: only floors within T of Y")
    p.set_defaults(fn=cmd_heightmap)
    p = sp.add_parser("exits", help="the current map's exits / doors (open or locked, distance, where to walk)"); p.add_argument("run")
    p.add_argument("-v", "--verbose", action="store_true"); p.set_defaults(fn=cmd_exits)
    p = sp.add_parser("tap"); p.add_argument("run"); p.add_argument("spec"); p.add_argument("--n", type=int, default=40); p.add_argument("--gap", type=int, default=8)
    p.add_argument("--until"); p.add_argument("--avoid")
    p.add_argument("--text", action="store_true", help="a transcript: print the text on screen before each press (rows new since the last one)")
    p.set_defaults(fn=cmd_tap)
    p = sp.add_parser("status"); p.add_argument("run"); p.set_defaults(fn=cmd_status)
    p = sp.add_parser("text"); p.add_argument("run")
    p.add_argument("--at-frame", type=int, help="the text at an earlier frame of the movie (a fresh side session; the run stays)")
    p.set_defaults(fn=cmd_text)
    p = sp.add_parser("eval"); p.add_argument("run"); p.add_argument("exprs", nargs="+")
    p.add_argument("--at", help="evaluate at this checkpoint's state; the run does not move (no savestate: by replay)")
    p.add_argument("--at-frame", type=int, help="evaluate at frame F of the run's movie (a replay; the run does not move)")
    p.add_argument("--raw", action="store_true", help="full precision values (default: 4 decimals)")
    p.set_defaults(fn=cmd_eval)
    p = sp.add_parser("scan", help="rows of state at earlier frames: the movie replayed in a side session")
    p.add_argument("run"); p.add_argument("--from", dest="frm", type=int, required=True); p.add_argument("--to", type=int)
    p.add_argument("--watch", required=True, help="EXPR,EXPR..: the columns (commas inside brackets do not split)")
    p.add_argument("--every", type=int, default=0, help="every N-th frame from --from")
    p.add_argument("--changes", action="store_true", help="only rows where a watched value changed")
    p.add_argument("--where", help="only rows where EXPR holds")
    p.add_argument("--at-run", help="replay this run's movie instead (read only); names: R's, then RUN's")
    p.add_argument("--fresh", action="store_true", help="always a fresh side session (not the run's checkpoint savestates)")
    p.add_argument("--raw", action="store_true", help="full precision values (default: 4 decimals)")
    p.set_defaults(fn=cmd_scan)
    p = sp.add_parser("ram"); p.add_argument("run"); p.add_argument("op"); p.add_argument("args", nargs="*")
    p.add_argument("--addr"); p.add_argument("--type", default="s32"); p.add_argument("--expr"); p.add_argument("--status", action="store_true")
    p.add_argument("--event", action="store_true"); p.add_argument("--note"); p.add_argument("--shared", action="store_true", help="define in tools/drive/vars.json (all runs)")
    p.add_argument("--max", type=int, default=4000); p.add_argument("--show", type=int, default=60); p.add_argument("--lo"); p.add_argument("--hi")
    p.add_argument("--minus", help="drop the addresses of a saved diff (a noise set)"); p.add_argument("--save", help="save this diff's addresses under a name")
    p.set_defaults(fn=cmd_ram)
    p = sp.add_parser("ck"); p.add_argument("run"); p.add_argument("op", choices=("save", "load", "list")); p.add_argument("name", nargs="?"); p.add_argument("note", nargs="*"); p.set_defaults(fn=cmd_ck)
    p = sp.add_parser("undo"); p.add_argument("run"); p.set_defaults(fn=cmd_undo)
    p = sp.add_parser("rewind"); p.add_argument("run"); p.add_argument("--to", type=int); p.add_argument("--frames", type=int, default=0); p.set_defaults(fn=cmd_rewind)
    p = sp.add_parser("search"); p.add_argument("run"); p.add_argument("--goal", required=True); p.add_argument("--avoid"); p.add_argument("--cell")
    p.add_argument("--leave", action="store_true", help="allow paths that change map / scene (default: avoided unless the goal names map / scene)")
    p.add_argument("--actions", nargs="+"); p.add_argument("--time-limit", type=float, default=60); p.add_argument("--refine", type=float, default=6)
    p.add_argument("--apply", action="store_true"); p.add_argument("--save"); p.add_argument("--seed", type=int, default=1); p.add_argument("--max-len", type=int, default=8)
    p.add_argument("--sticky", type=int, default=60); p.add_argument("-j", "--jobs", type=int, default=1, help="parallel sessions, one exploration each")
    p.add_argument("--score", help="EXPR, higher = closer: cells are expanded in proportion to it (direction), and the best one is reported")
    p.add_argument("--greed", type=float, default=3.0, help="--score: the best cell is picked e^GREED times as often as the worst (default 3)")
    p.add_argument("--apply-best", action="store_true", help="--apply, and with --score: goal not reached in time → keep the path to the best-scored cell")
    p.add_argument("--settle", type=int, default=0, help="--apply-best: stand still N ticks after the best path under --avoid; it fires → undo the path (a hit on its way)")
    p.add_argument("--hold", type=int, default=0, help="a goal arrival counts only if some hold action then survives N ticks: --avoid never true, "
                   "the goal still true at the end; the path includes that tail (any fight search: an attack already committed lands after)")
    p.add_argument("--hold-actions", nargs="+", help="the tails tried in order, each cycled to N ticks (default: \".\" = stand still); "
                   "e.g. . R L U D UR UL DR DL")
    p.add_argument("--hold-no-goal", action="store_true", help="--hold: only --avoid must stay false, the goal need not hold at the end")
    p.add_argument("--look", type=int, default=LOOK, help="[RD leg14] a path's end (after --hold) counts only if N neutral ticks from it keep "
                   "--avoid false (a hit on its way = treated as avoid; not part of the path); --apply-best: the best path too; 0 = off")
    p.set_defaults(fn=cmd_search)
    p = sp.add_parser("look"); p.add_argument("run"); p.add_argument("--at"); p.add_argument("--target", choices=("win", "wine")); p.add_argument("--scale", type=float, default=1.0); p.set_defaults(fn=cmd_look)
    p = sp.add_parser("strip"); p.add_argument("run"); p.add_argument("--from", dest="frm", type=int, required=True); p.add_argument("--to", type=int)
    p.add_argument("--every", type=int); p.add_argument("--cols", type=int, default=4); p.add_argument("--target", choices=("win", "wine")); p.set_defaults(fn=cmd_strip)
    p = sp.add_parser("verify"); p.add_argument("run"); p.add_argument("--real", action="store_true", help="also replay on the real device (Windows)"); p.set_defaults(fn=cmd_verify)
    p = sp.add_parser("check"); p.add_argument("run"); p.add_argument("task"); p.set_defaults(fn=cmd_check)
    p = sp.add_parser("lint"); p.add_argument("task"); p.add_argument("--on", nargs="+", required=True); p.set_defaults(fn=cmd_lint)
    p = sp.add_parser("file"); p.add_argument("run"); p.add_argument("name"); p.add_argument("note", nargs="*"); p.set_defaults(fn=cmd_file)
    p = sp.add_parser("stop"); p.add_argument("run", nargs="?"); p.add_argument("--all", action="store_true", help="every run's live session")
    p.set_defaults(fn=cmd_stop)
    sp.add_parser("ls").set_defaults(fn=cmd_ls)
    # an expression may start with "-" (--score "-exitd"): hand it to argparse as --flag=VALUE
    argv, i = [], 1
    while i < len(sys.argv):
        t = sys.argv[i]
        if t in ("--goal", "--avoid", "--until", "--score", "--cell", "--watch", "--expr", "--where", "--level") and i + 1 < len(sys.argv) and sys.argv[i + 1].startswith("-") \
                and not sys.argv[i + 1].startswith("--"):
            argv.append(f"{t}={sys.argv[i + 1]}"); i += 2
        else:
            argv.append(t); i += 1
    if argv and argv[0] in COORD_CMDS:
        argv = coords_last(argv, sp.choices[argv[0]])
    a = ap.parse_args(argv)
    try:
        sys.exit(a.fn(a) or 0)
    except SessionEnded:
        rd = os.path.join(RUNS, getattr(a, "run", "") or "", "session.json")
        log, why = "", ""
        if os.path.exists(rd):
            s = json.load(open(rd))
            log = os.path.join(os.path.dirname(rd), ".ended.log")
            if sess_file(s, "rhost.log", log):
                tail = open(log, errors="replace").read()[-1500:]
                os.remove(log)
                why = " | ".join(l[:160] for l in tail.splitlines() if l.startswith(("game:", "exception", "FATAL", "RESULT")))
            log = f"{s.get('rundir')}\\rhost.log ({s.get('host', 'wine')})" if s.get("host") == "win" else os.path.join(s.get("rundir", ""), "rhost.log")
        print(f"the live session ended during this command: the game exited (Quit Game on the title) or crashed.\n  {why or log}\n"
              "  The run is unchanged (its movie ends before this command); the next rd command replays it.", file=sys.stderr)
        sys.exit(3)


if __name__ == "__main__":
    main()
