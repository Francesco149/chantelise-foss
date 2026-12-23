# keys.py loads.py FIRST CYCLES SAVE..: CYCLES rounds of real play, the save of round i = SAVE[(FIRST + i) % n] (written to game/save.dat before the title
# reads it): title -> slot 1 -> the town: Aira's shop and out (every 2nd) -> the south edge -> world map -> a stage in Practice Mode (place and stage go
# round) -> walk, swing, jump, cast -> pause: World Map -> the town -> pause: Return to Title. Loads: loads.tsv (keys.py Watch); one line per round here.
import shutil, time

first, cycles, saves = int(args[0]), int(args[1]), args[2:]


def put(i):
    shutil.copyfile(saves[i % len(saves)], "save.dat")   # the game's folder is the current one


def play():
    for k, t in (("Up", 1.2), ("Left", 0.5), ("Right", 0.5)):
        g.down(k)
        g.sleep(t)
        g.up(k)
    for k in ("z", "z", "z", "x", "z"):
        g.tap(k)
        g.sleep(0.15)
    g.down("c")
    g.sleep(0.4)
    g.up("c")
    g.sleep(0.8)


def to_world():
    """from the town: its south edge"""
    g.walk(0, -40, tol=2.0)
    g.walk(0, -60, leave=True)
    g.wait(lambda: g.scene == 8 and g.settled(), 90, "the world map")


def places():
    return [g.read(0x9e887ac + 4 * i) for i in range(g.read(0x52d3d0))]


def stage(i):
    """on the world map: the i-th ruin or plains stage of those listed"""
    ruins = [p for p in places() if 1 <= p <= 6]
    place = ruins[i % len(ruins)]
    g.world(place, row=1 + (i // len(ruins)) % 6)


i = first
for n in range(cycles):
    t, before = time.time(), len(g.watch.loads)
    put(i)
    g.title()
    where = g.load(0)
    g.ticks(30)
    g.events()
    if where == "field" and g.map == 0:
        if i % 2 == 0:
            g.visit_shop()
        to_world()
    stage(i + first)
    g.events()
    g.ticks(30)
    visited = g.map
    if i % 4 == 0:
        g.shot(f"stage-{n:02d}-map{visited}")
    play()
    g.events()
    if g.hp <= 0:
        print("loads: she fell", flush=True)
        g.press("Return", lambda: g.scene == 8, 30, every=1.0, what="after the fall")
    else:
        g.pause("world")
    g.world(0)
    g.ticks(30)
    g.events()
    put(i + 1)
    g.pause("title")
    g.title()
    print(f"loads: round {n} save {saves[i % len(saves)].rsplit('/', 1)[-1][:8]} stage map {visited}: {time.time() - t:.1f} s, "
          f"{len(g.watch.loads) - before} loads, {g.status()}", flush=True)
    i += 1
g.shot("end")
g.quit()
