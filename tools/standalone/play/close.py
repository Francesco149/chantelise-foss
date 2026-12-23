# keys.py close.py MOMENT [ANSWER_AFTER_SECONDS] [no]: press the window's close button at MOMENT, answer the game's box (no: go on playing, then quit).
# MOMENT: boot | escape | slotfade | load | fadein | field | pauseblur | pausepage | pause | worldload | shopload | totitle | menuexit
# (needs a save of a town in game/save.dat). Prints what was running at the close and at the answer; what of the game is left afterwards.
import os, subprocess, time

moment = args[0]
delay = float(args[1]) if len(args) > 1 else 0.4
no = len(args) > 2 and args[2] == "no"


def state():
    try:
        return (f"scene={g.scene} map={g.map} hold={g.hold1},{g.hold2},{g.sign} fade={g.fade} pausec={g.pausec} tstart={g.tstart} movie={int(g.graph != 0)}"
                if g.alive() else "gone")
    except OSError:
        return "gone"


def until(cond, what, timeout=60):
    """poll fast: the moment is short"""
    end = time.time() + timeout
    while not cond():
        if time.time() > end or not g.alive():
            raise Fail(f"close: no {what}: {state()}")
        time.sleep(0.002)


def choose_slot():
    g.title()
    g.press("Up", lambda: g.tcur == 0, 15, what="Start Game")
    g.press("Return", lambda: g.tsub == 1, what="slots")
    g.wait(lambda: g.tfade == 10, 20, "slots")
    g.ticks(5)
    g.down("Return")
    until(lambda: g.tstart > 0 or g.scene != 0, "choice", 10)
    g.up("Return")


def in_town():
    g.load(0)
    g.events()
    g.ticks(60)


def to_world():
    in_town()
    g.down("Down")
    until(lambda: g.scene == 8 or g.warp or g.fade == 1, "the town's south edge", 20)
    g.up("Down")
    g.wait(lambda: g.scene == 8 and g.settled() and g.wt > 15, 60, "the world map")


if moment == "boot":
    pass
elif moment == "escape":
    g.title()
elif moment == "slotfade":
    choose_slot()
elif moment == "load":
    choose_slot()
    until(lambda: g.scene != 0 and g.loading(), "load")
elif moment == "fadein":
    choose_slot()
    until(lambda: g.scene != 0 and g.fade == -1 and not g.loading(), "fade in")
elif moment == "field":
    in_town()
elif moment == "pauseblur":
    in_town()
    g.down("Escape")
    until(lambda: g.pausec > 0, "blur")
    g.up("Escape")
elif moment in ("pause", "pausepage"):
    in_town()
    g.press("Escape", lambda: g.scene == 9, 30, every=1.0, what="pause")
    g.wait(lambda: g.pausec >= 12 and g.settled() and g.pcount > 0, 60, "menu")
    g.ticks(30)
    if moment == "pausepage":
        g.press("Down", lambda: g.prow == 1, what="row 1")
        g.ticks(10)
        g.press("Return", lambda: g.ppage > 0, every=1.0, what="page")
elif moment == "worldload":
    to_world()
    g.press("Up", lambda: g.wplace == 1, 10, what="the plains")
    g.ticks(8)
    g.press("Return", lambda: g.wwin == 1, 10, every=1.0, what="list")
    g.wait(lambda: g.wwint == 8, 10, "list")
    g.ticks(5)
    g.down("Return")
    until(lambda: g.scene == 1 and g.loading(), "the dungeon's load", 30)
    g.up("Return")
elif moment == "shopload":
    in_town()
    g.walk(-27, -40, tol=1.0)
    g.walk(-27, -15, tol=1.0)
    g.walk(-31.5, -15, tol=1.5)
    g.down("z")
    until(lambda: g.scene == 6 or g.shop, "the shop", 15)
    g.up("z")
elif moment == "totitle":
    in_town()
    g.press("Escape", lambda: g.scene == 9, 30, every=1.0, what="pause")
    g.wait(lambda: g.pausec >= 12 and g.settled() and g.pcount > 0, 60, "menu")
    g.ticks(30)
    g.press("Down", lambda: g.read(0x9e88740 + 4 * g.prow) == 5, every=0.15, what="Return to Title")
    g.ticks(10)
    g.press("Return", lambda: g.pbox == 8, every=1.0, what="the box")
    g.press("Up", lambda: g.pboxno == 0, every=0.3, what="yes")
    g.ticks(5)
    g.down("Return")
    until(lambda: g.scene != 9 or g.fade == 1, "leaving", 15)
    g.up("Return")
elif moment == "menuexit":
    in_town()
else:
    raise Fail(f"close: no such moment {moment}")

print(f"close: {moment}: closing at {state()} frames={g.frames}", flush=True)
g.shot("at-close")
if moment == "escape":
    g.x("key", "Escape")
elif moment == "menuexit":
    geo = dict(l.split("=") for l in g.x("getwindowgeometry", "--shell", g.win).split())
    g.x("mousemove", int(geo["X"]) + 22, int(geo["Y"]) + 10, "click", 1)
    time.sleep(0.6)
    g.shot("menu-open")
    g.x("key", "Up")
    time.sleep(0.2)
    g.x("key", "Return")
else:
    g.close()
end = time.time() + 15
while g.alive() and not g.x("search", "--onlyvisible", "--name", r"^\[?EXIT"):
    if time.time() > end:
        g.shot("no-box")
        break
    time.sleep(0.02)
box = bool(g.alive() and g.x("search", "--onlyvisible", "--name", r"^\[?EXIT"))
print(f"close: {moment}: box={box} {state()}", flush=True)
if box:
    time.sleep(delay)
    print(f"close: {moment}: answering {'no' if no else 'yes'} at {state()}", flush=True)
    g.shot("box")
    g.x("key", "n" if no else "Return")
    if no:
        time.sleep(1.0)
        f = g.frames
        g.sleep(8)
        g.events()
        print(f"close: {moment}: went on: {g.frames - f} frames in 8 s, {state()}", flush=True)
        g.shot("after-no")
        g.quit()
t = time.time() + 30
while g.alive() and time.time() < t:
    time.sleep(0.1)
print(f"close: {moment}: the program {'still runs' if g.alive() else 'ended, exit %s' % g.code}", flush=True)
time.sleep(2)
left = []
for p in g._descendants():
    try:
        c = open(f"/proc/{p}/cmdline").read().replace("\0", " ")
        if "chantelise" in c and "keys.py" not in c and "xvfb" not in c and "Z (zombie)" not in open(f"/proc/{p}/status").read():
            left.append((p, c[:80]))
    except OSError:
        pass
print(f"close: {moment}: left of the game: {left or 'nothing'}", flush=True)
if g.alive():
    g.dump("noexit")
    g.kill()
    raise Fail("close: the program did not end")
