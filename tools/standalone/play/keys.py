#!/usr/bin/env python3
"""keys.py [--out DIR] [--wm PATH] SCRIPT [ARG..] -- CMD..: run CMD (a game, ours or the original) and play it with real key presses (XTEST). Start it
with run.sh, which gives it the X server. SCRIPT: a .py file (run with `g` = the Game below, `args`), or commands joined by ';':
title | load SLOT | tap KEY [HOLD] | hold KEY SEC | sleep S | wait EXPR [S] | walk X Z | pause save|title|world|restart|resume | shot NAME | close |
events | info. EXPR is Python over the names in Game.V (scene, map, tsub, px, ..).
Both programs map the game's data at the same addresses, so what is on screen is read from the process' memory: no guessed delays."""
import argparse, ctypes, math, os, re, select, shlex, signal, struct, subprocess, sys, time

# name: (address, struct code). docs/engine/ui.md, tools/drive/vars.json, src/{scene,fade,worldmap,movie,framedraw}.c
V = {n: (a, c) for n, a, c in (
    ("scene", 0x9b27284, "i"), ("map", 0x9b272dc, "i"), ("slot", 0x9b272ac, "i"), ("opening", 0x9b2741c, "i"),
    ("tsub", 0x9e9f208, "i"), ("tfade", 0x9e9f204, "i"), ("tcur", 0x9e9f218, "i"), ("tcount", 0x9e9f1f4, "i"), ("tslot", 0x9e9f210, "i"),
    ("tidle", 0x9e9f1fc, "i"), ("tstart", 0x9e9f200, "i"), ("tbox", 0x9e9f220, "i"), ("tboxno", 0x9e9f228, "i"),
    ("hold1", 0x9dc0fdc, "i"), ("hold2", 0x9dc0fe0, "i"), ("sign", 0x9dc0fe8, "i"), ("fade", 0x9b27434, "i"), ("fadecount", 0x9b27430, "i"),
    ("event", 0x9b2728c, "i"), ("shop", 0x9b27290, "i"), ("gate", 0x9b2729c, "i"), ("warp", 0x9dc0fec, "i"),
    ("pausec", 0x9dc1014, "i"), ("prow", 0x9e88778, "i"), ("pcount", 0x9e6f6f8, "i"), ("pbox", 0x9e8872c, "i"), ("pboxno", 0x9e88718, "i"),
    ("ppage", 0x9e8877c, "i"), ("pchosen", 0x9e88770, "i"), ("saved", 0x9e7bf14, "i"),
    ("wplace", 0x9e88928, "i"), ("wrow", 0x9e8892c, "i"), ("wwin", 0x9e88930, "i"), ("wwint", 0x9e88934, "i"), ("wt", 0x9e8891c, "f"), ("wgo", 0x9e88920, "i"),
    ("shoptab", 0x9e9e680, "i"), ("graph", 0x57cf20, "I"), ("ismovie", 0x57cf34, "i"), ("fps", 0x9e6e01c, "I"), ("frames", 0x9e6e024, "I"),
    ("ready", 0x52a168, "I"), ("winmode", 0x9b2724c, "i"),
    ("px", 0x9c48d90, "f"), ("py", 0x9c48d94, "f"), ("pz", 0x9c48d98, "f"), ("hp", 0x9c48f44, "f"), ("hwnd", 0x9e6f65c, "I"))}
PAUSE_ITEM = {"resume": 0, "equip": 1, "restart": 2, "options": 3, "save": 4, "title": 5, "items": 6, "spells": 7, "world": 8}
WINDOW = "^Chantelise ver"
BOXES = ("chantelise-foss", "Program Error", "EXIT?", "chantelise.unpacked.exe", "chantelise.exe", "Wine Debugger")


class Fail(Exception):
    pass


class Game:
    V = V

    def __init__(self, cmd, out, wm=None):
        self.out, self.cmd = out, cmd
        os.makedirs(out, exist_ok=True)
        # wine hands the game's process to nobody (start.exe, double fork): take the orphans, so they stay descendants (yama lets us read only those)
        ctypes.CDLL(None).prctl(36, 1, 0, 0, 0)   # PR_SET_CHILD_SUBREAPER
        self.wm = None
        if wm:
            self.wm = subprocess.Popen([wm, "--sm-disable"], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
            time.sleep(0.7)
        self.err = open(os.path.join(out, "stderr.txt"), "ab")
        self.proc = subprocess.Popen(cmd, stdout=self.err, stderr=self.err)
        self.mem, self.pid, self.win, self.t0, self.code, self.pidfd = None, None, None, time.time(), None, None
        self.gap, self._frame, self._at, self.down_keys = 0.0, None, time.time(), set()
        self.lost = 0   # polls that found the Direct3D device lost

    # ---- the process and its memory ----
    def _descendants(self):
        kids = {}
        for d in os.listdir("/proc"):
            if d.isdigit():
                try:
                    s = open(f"/proc/{d}/stat").read()
                except OSError:
                    continue
                kids.setdefault(int(s.rsplit(")", 1)[1].split()[1]), []).append(int(d))
        todo, out = [os.getpid()], []
        while todo:
            p = todo.pop()
            out.append(p)
            todo += kids.get(p, [])
        skip = {os.getpid(), self.wm.pid if self.wm else 0}
        return [p for p in out if p not in skip]

    def attach(self, timeout=90):
        """the process that has the game's data mapped, and its window"""
        end = time.time() + timeout
        while time.time() < end:
            if not self.alive():
                raise Fail(f"the program ended before its window: exit {self.code}")
            ids = self.x("search", "--name", WINDOW).split()
            if ids:
                for p in self._descendants():
                    try:
                        m = os.open(f"/proc/{p}/mem", os.O_RDONLY)
                        os.pread(m, 4, V["frames"][0])
                        if os.pread(m, 4, V["hwnd"][0]) != b"\0\0\0\0":
                            self.pid, self.mem, self.win = p, m, ids[-1]
                            self.t0 = time.time()
                            self.pidfd = os.pidfd_open(p)
                            self.x("windowactivate" if self.wm else "windowfocus", self.win)
                            return self
                        os.close(m)
                    except OSError:
                        pass
            self.check_boxes()
            time.sleep(0.1)
        raise Fail("no game window within %d s" % timeout)

    def read(self, addr, code="i"):
        return struct.unpack("<" + code, os.pread(self.mem, struct.calcsize(code), addr))[0]

    def __getattr__(self, name):
        if name in V:
            return self.read(*V[name])
        raise AttributeError(name)

    def alive(self):
        """the game's process, once found (it is not the one that was started)"""
        if self.pid is None:
            return self.proc.poll() is None or len(self._descendants()) > 0 and time.time() - self.t0 < 8
        if self.code is None:
            try:
                got, st = os.waitpid(self.pid, os.WNOHANG)
                if got:
                    self.code = os.waitstatus_to_exitcode(st)
            except ChildProcessError:
                if select.select([self.pidfd], [], [], 0)[0]:
                    self.code = -999   # ended, and somebody else reaped it
        return self.code is None

    def status(self):
        d = dict(l.split(":", 1) for l in open(f"/proc/{self.pid}/status").read().splitlines() if ":" in l)
        return {"rss_mb": int(d["VmRSS"].split()[0]) // 1024, "vsz_mb": int(d["VmSize"].split()[0]) // 1024, "threads": int(d["Threads"]),
                "fds": len(os.listdir(f"/proc/{self.pid}/fd"))}

    def info(self):
        try:
            return " ".join(f"{n}={getattr(self, n):.6g}" if V[n][1] == "f" else f"{n}={getattr(self, n)}" for n in
                            ("scene", "map", "tsub", "hold1", "hold2", "sign", "fade", "event", "pausec", "frames", "fps", "px", "pz", "hp"))
        except (OSError, struct.error):
            return "(no memory to read)"

    # ---- waiting; the longest time without a new frame is kept ----
    def tick(self):
        f, now = self.frames, time.time()
        if f != self._frame:
            if self._frame is not None:
                self.gap = max(self.gap, now - self._at)
            self._frame, self._at = f, now
        if not self.ready:
            self.lost += 1
        return now - self._at

    def check_boxes(self):
        for n in BOXES:
            r = subprocess.run(["xdotool", "search", "--onlyvisible", "--name", "^" + re.escape(n) + ("" if n != "chantelise-foss" else "$")],
                               capture_output=True, text=True).stdout.split()
            r = [w for w in r if w != self.win]
            if r:
                self.shot("box-%d" % int(time.time() - self.t0))
                raise Fail(f"a box is up: {n!r} ({self.info() if self.mem else ''})")

    def wait(self, cond, timeout=30.0, what="", hang=20.0):
        end, boxes = time.time() + timeout, time.time() + 1.0
        while True:
            if not self.alive():
                raise Fail(f"the program ended while waiting for {what}: exit {self.code}")
            try:
                still = self.tick()
                if cond():
                    return True
            except (OSError, struct.error):
                time.sleep(0.3)
                if not self.alive():
                    continue
                raise Fail(f"memory gone while waiting for {what}")
            if time.time() > boxes:
                self.check_boxes()
                boxes = time.time() + 1.0
            if still > hang and not self.graph:
                self.dump("hang")
                raise Fail(f"HANG: no new frame for {still:.0f} s while waiting for {what} ({self.info()})")
            if time.time() > end:
                raise Fail(f"timeout ({timeout:.0f} s) waiting for {what} ({self.info()})")
            time.sleep(0.008)

    def sleep(self, s):
        end = time.time() + s
        self.wait(lambda: time.time() >= end, s + 30, "sleep")

    def ticks(self, n):
        """n frames drawn (a movie draws none of the game's: the time they would take)"""
        if self.graph:
            return self.sleep(n / 60)
        f = self.frames
        self.wait(lambda: self.frames - f >= n, 60, f"{n} frames")

    def dump(self, tag):
        """where every thread is: pc, sp and the words on its stack that point into our code (resolve with nm)"""
        with open(os.path.join(self.out, f"{tag}-threads.txt"), "w") as out:
            out.write(self.info() + "\n")
            for t in sorted(os.listdir(f"/proc/{self.pid}/task"), key=int):
                try:
                    sc = open(f"/proc/{self.pid}/task/{t}/syscall").read().split()
                    st = open(f"/proc/{self.pid}/task/{t}/stat").read().rsplit(")", 1)[1].split()
                    out.write(f"tid {t} state {st[0]} cpu {st[11]}+{st[12]} syscall {' '.join(sc[:1])} sp {sc[-2] if len(sc) > 2 else '?'} pc {sc[-1]}\n")
                    if len(sc) > 2:
                        sp = int(sc[-2], 16)
                        words = struct.unpack("<2048I", os.pread(self.mem, 8192, sp).ljust(8192, b"\0"))
                        out.write("   ours on the stack: " + " ".join(f"{w:x}" for w in words if 0x101000 <= w < 0x400000) + "\n")
                except (OSError, ValueError) as e:
                    out.write(f"tid {t}: {e}\n")
        self.shot(tag)

    # ---- the keyboard and the window ----
    def x(self, *a):
        return subprocess.run(["xdotool", *map(str, a)], capture_output=True, text=True).stdout.strip()

    def down(self, key):
        if key not in self.down_keys:
            self.x("keydown", key)
            self.down_keys.add(key)

    def up(self, key=None):
        for k in ([key] if key else list(self.down_keys)):
            self.x("keyup", k)
            self.down_keys.discard(k)

    def tap(self, key, hold=None):
        """down for some frames: DirectInput is polled once a frame"""
        self.down(key)
        if hold is None:
            self.ticks(4)
        else:
            self.sleep(hold)
        self.up(key)
        self.ticks(3)

    def press(self, key, until, timeout=30.0, every=0.4, what=""):
        """tap KEY again and again until UNTIL holds"""
        end = time.time() + timeout
        while not until():
            if time.time() > end:
                raise Fail(f"timeout pressing {key} for {what} ({self.info()})")
            self.tap(key)
            t = time.time() + every
            self.wait(lambda: until() or time.time() > t, 60, what)

    def shot(self, name):
        p = os.path.join(self.out, name + ".png")
        subprocess.run(["import", "-window", "root", p], capture_output=True)
        return p

    def close(self):
        self.x("windowquit" if self.wm else "windowclose", self.win)

    def minimise(self):
        self.x("windowminimize", self.win)

    def restore(self):
        self.x("windowactivate" if self.wm else "windowmap", self.win)

    # ---- the game ----
    def loading(self):
        return self.hold1 or self.hold2 or self.sign

    def settled(self):
        return not self.loading() and self.fade == 0 and not self.warp

    def title_ready(self):
        return self.scene == 0 and self.tsub == 0 and self.tfade == 0 and self.tcount > 0 and not self.tstart and not self.tbox and self.settled()

    def title(self, timeout=90):
        self.wait(self.title_ready, timeout, "the title menu")
        self.ticks(10)

    def field(self):
        return self.scene == 1 and self.settled() and not self.event and self.pausec == 0

    def load(self, slot=0):
        """title -> Start Game -> the slot; -> where it went on: 'town', 'world', 'field'"""
        self.title()
        self.press("Up", lambda: self.tcur == 0, 15, what="the row Start Game")
        self.press("Return", lambda: self.tsub == 1, what="the slot page")
        self.wait(lambda: self.tsub == 1 and self.tfade == 10, 20, "the slots")
        self.press("Down", lambda: self.tslot == slot, what=f"slot {slot}")
        self.ticks(3)
        self.press("Return", lambda: self.tstart > 0 or self.scene != 0, what="the choice")
        self.wait(lambda: self.scene != 0, 30, "leaving the title")
        self.wait(self.settled, 120, "the load")
        return {1: "field", 8: "world"}.get(self.scene, f"scene{self.scene}")

    def events(self, timeout=240):
        """confirm through whatever is being said"""
        end = time.time() + timeout
        while self.event or self.shop or (self.scene == 1 and not self.settled()):
            if time.time() > end:
                raise Fail(f"an event does not end ({self.info()})")
            if self.event == 1:
                self.tap("Return")
            self.sleep(0.15)

    def walk(self, x, z, tol=1.5, timeout=25.0, leave=False):
        """steer with the arrows (the default camera: Left = +x, Up = +z); leave: a map or scene change counts as there"""
        where, end = (self.scene, self.map), time.time() + timeout
        last, seen = (self.px, self.pz), time.time()
        try:
            while True:
                if (self.scene, self.map) != where or self.warp or self.event:
                    if leave or self.event:
                        return True
                    raise Fail(f"left while walking ({self.info()})")
                dx, dz = x - self.px, z - self.pz
                if math.hypot(dx, dz) <= tol:
                    return True
                for k, on in (("Left", dx > tol * 0.6), ("Right", dx < -tol * 0.6), ("Up", dz > tol * 0.6), ("Down", dz < -tol * 0.6)):
                    self.down(k) if on else self.up(k)
                self.wait(lambda: True, 1, "walking")
                time.sleep(0.02)
                if time.time() - seen > 1.5:
                    if math.hypot(self.px - last[0], self.pz - last[1]) < 0.4:
                        raise Fail(f"stuck on the way to {x},{z} ({self.info()})")
                    last, seen = (self.px, self.pz), time.time()
                if time.time() > end:
                    raise Fail(f"walk to {x},{z} timed out ({self.info()})")
        finally:
            self.up()

    def pause(self, what):
        """open the pause menu, choose a row, answer its box with yes"""
        want = PAUSE_ITEM[what]
        self.wait(lambda: self.settled(), 60, "quiet before the pause")
        if self.scene != 9:
            self.press("Escape", lambda: self.scene == 9, 20, every=0.8, what="the pause menu")
        self.wait(lambda: self.scene == 9 and self.pausec >= 12 and self.settled() and self.pcount > 0, 60, "the pause menu")
        self.ticks(25)
        item = lambda: self.read(0x9e88740 + 4 * self.prow)
        items = [self.read(0x9e88740 + 4 * i) for i in range(self.pcount)]
        if want not in items:
            raise Fail(f"no row {what} in {items}")
        self.press("Down", lambda: item() == want, 20, every=0.15, what=f"the row {what}")
        self.ticks(12)
        if what == "save":
            self.press("Return", lambda: self.saved > 0, 15, every=1.0, what="'Game Saved'")
            self.wait(lambda: self.saved == 0, 20, "the end of 'Game Saved'")
            return
        if what in ("title", "restart", "world"):
            self.press("Return", lambda: self.pbox > 0, 15, every=0.6, what="the yes / no box")
            self.wait(lambda: self.pbox == 8, 10, "the box")
            self.press("Up", lambda: self.pboxno == 0, 10, every=0.3, what="yes")
            self.ticks(5)
            self.press("Return", lambda: self.scene != 9 or self.pbox == 0, 15, every=1.5, what="the answer")
            self.wait(lambda: self.scene != 9, 30, "leaving the menu")
            self.wait(self.settled, 120, "after the menu")
            return
        self.press("Return", lambda: self.scene != 9, 15, every=1.0, what=what)

    def resume(self):
        self.press("Escape", lambda: self.scene != 9, 20, every=1.0, what="closing the menu")
        self.wait(lambda: self.pausec == 0, 20, "the blur")

    def world(self, place, row=0):
        """on the world map: go to PLACE (0 town, 1 plains, 2.. ruins) and take row ROW of its list (0: story)"""
        self.wait(lambda: self.scene == 8 and self.settled() and self.wt > 12, 90, "the world map")
        for k in ["Up", "Up", "Up", "Up", "Up", "Right", "Up", "Up", "Up", "Up", "Up", "Right", "Up", "Up", "Up", "Up", "Up", "Left", "Down", "Down", "Down"] * 2:
            if self.wplace == place:
                break
            self.tap(k)
            self.ticks(12)
        if self.wplace != place:
            raise Fail(f"place {place} not reached on the world map ({self.wplace})")
        self.ticks(8)
        self.press("Return", lambda: self.wgo or self.wwin == 1 or self.scene != 8, 15, every=0.8, what=f"place {place}")
        if self.wwin == 1 and not self.wgo:
            self.wait(lambda: self.wwint == 8, 10, "the list")
            if row:
                for _ in range(16):
                    if self.wrow == row:
                        break
                    self.tap("Down")
                    self.ticks(6)
                if self.wrow != row:
                    self.press("Return", lambda: self.wgo, 10, what="row 0")
                    return False
            self.press("Return", lambda: self.wgo or self.scene != 8, 15, every=0.8, what=f"row {row}")
        self.wait(lambda: self.scene != 8, 30, "leaving the world map")
        self.wait(self.settled, 120, "the map's load")
        return True

    def end(self, timeout=30):
        """-> exit code; the program is killed (by its pid) if it does not end"""
        self.up()
        t = time.time() + timeout
        while self.alive() and time.time() < t:
            time.sleep(0.05)
        if self.alive():
            if self.mem is not None:
                self.dump("noexit")
            self.kill()
            print("keys: had to kill the program", flush=True)
        if self.wm:
            self.wm.terminate()
        return self.code if self.pid else self.proc.returncode

    def kill(self):
        for p in reversed(self._descendants()):
            try:
                os.kill(p, signal.SIGKILL)
            except OSError:
                pass
        t = time.time() + 10
        while self.alive() and time.time() < t:
            time.sleep(0.05)

    def quit(self):
        """the window's close button, then yes in the game's box"""
        self.close()
        t = time.time() + 15
        while self.alive() and time.time() < t:
            if self.x("search", "--onlyvisible", "--name", r"^\[?EXIT"):
                time.sleep(0.4)
                self.x("key", "Return")
            time.sleep(0.3)
        return self.end(10)


def command(g, line):
    w = shlex.split(line)
    op, a = w[0], w[1:]
    if op == "title":
        g.title()
    elif op == "load":
        print("load ->", g.load(int(a[0])), flush=True)
    elif op == "tap":
        g.tap(a[0], float(a[1]) if len(a) > 1 else None)
    elif op == "hold":
        g.down(a[0]); g.sleep(float(a[1])); g.up(a[0])
    elif op == "sleep":
        g.sleep(float(a[0]))
    elif op == "wait":
        g.wait(lambda: eval(a[0], {}, Names(g)), float(a[1]) if len(a) > 1 else 60, a[0])
    elif op == "walk":
        g.walk(float(a[0]), float(a[1]), leave=True)
    elif op == "pause":
        g.pause(a[0])
    elif op == "resume":
        g.resume()
    elif op == "world":
        g.world(int(a[0]), int(a[1]) if len(a) > 1 else 0)
    elif op == "events":
        g.events()
    elif op == "shot":
        g.shot(a[0])
    elif op == "close":
        g.close()
    elif op == "quit":
        g.quit()
    elif op == "info":
        print(f"info t={time.time() - g.t0:.1f} {g.info()}", flush=True)
    else:
        raise SystemExit(f"keys: unknown command {op}")


class Names(dict):
    def __init__(self, g):
        self.g = g

    def __missing__(self, k):
        if k in V:
            return getattr(self.g, k)
        raise KeyError(k)


def main():
    if "--" not in sys.argv or len(sys.argv) < 4:
        sys.exit(__doc__)
    cut = sys.argv.index("--")
    ap = argparse.ArgumentParser(usage=__doc__)
    ap.add_argument("--out", default=".")
    ap.add_argument("--wm")
    ap.add_argument("script")
    ap.add_argument("args", nargs="*")
    o = ap.parse_intermixed_args(sys.argv[1:cut])
    g = Game(sys.argv[cut + 1:], o.out, o.wm)
    status = 0
    try:
        g.attach()
        if o.script.endswith(".py"):
            sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
            exec(compile(open(o.script).read(), o.script, "exec"), {"g": g, "args": o.args, "Fail": Fail, "__name__": "__play__"})
        else:
            for line in filter(str.strip, o.script.split(";")):
                command(g, line.strip())
    except Fail as e:
        print(f"keys: FAIL {e}", flush=True)
        status = 1
        if g.alive() and g.mem is not None:
            g.dump("fail")
    finally:
        if g.alive() and status == 0:
            print("keys: the script is over and the program still runs: closing it", flush=True)
            g.quit()
        elif g.alive():
            g.kill()
        code = g.end()
        print(f"keys: exit code {code} after {time.time() - g.t0:.1f} s", flush=True)
    sys.exit(status)


if __name__ == "__main__":
    main()
