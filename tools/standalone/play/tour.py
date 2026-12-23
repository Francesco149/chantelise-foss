# keys.py tour.py MINUTES [handles.exe]: one long session that keeps moving: every stage the save in game/save.dat lists (Practice Mode), the town and
# Aira's shop, the forest, the pause menu's pages, and now and then the title and a load again. In each map: run about, swing, jump, dodge, cast, lock on.
# Memory, threads, frame rate: minutes.tsv (keys.py Watch); Windows handle and object counts: handles.txt (handles.c), if its exe is given.
import random, subprocess, time

minutes = float(args[0])
rng = random.Random(1)
counter = subprocess.Popen(["wine", args[1], "60"], stdout=open(f"{g.out}/handles.txt", "w"), stderr=subprocess.DEVNULL) if len(args) > 1 else None
PLACE = 0x52d4a4   # src/worldmap.c s_place: 34 words a place


def rows(place):
    """how many rows the place's list has (worldmap_door_input())"""
    word = lambda i: g.read(PLACE + 4 * (34 * place + i))
    every = word(35)
    n = 2 + sum(g.read(0x9c3c368 + 17068 * g.slot + 0x3a70 + word(4 + 4 * i), "B") != 0 for i in range(every - 1))
    return min(n, every)


def places():
    return [g.read(0x9e887ac + 4 * i) for i in range(g.read(0x52d3d0))]


def wander(seconds):
    end = time.time() + seconds
    while time.time() < end and g.scene == 1 and g.hp > 0 and not g.loading():
        act = rng.choice(["run"] * 6 + ["swing"] * 3 + ["jump", "dodge", "cast", "lock", "turn"])
        if act == "run":
            k = rng.choice(["Up", "Down", "Left", "Right", "Up"])
            g.down(k)
            g.sleep(rng.uniform(0.3, 1.5))
            if rng.random() < 0.3:
                g.tap("x")
            g.up(k)
        elif act == "swing":
            for _ in range(rng.randint(1, 4)):
                g.tap("z")
        elif act == "jump":
            g.tap("x")
            g.tap("z")
        elif act == "dodge":
            g.down("Left")
            g.down("z")
            g.down("x")
            g.ticks(5)
            g.up()
        elif act == "cast":
            g.down("c")
            g.sleep(rng.uniform(0.3, 1.5))
            g.up("c")
        elif act == "lock":
            g.tap("v")
        else:
            g.down("q" if rng.random() < 0.5 else "e")
            g.sleep(0.4)
            g.up()
        g.events()


def title_and_load():
    g.pause("title")
    g.title()
    print(f"tour: from the title again: {g.load(0)}", flush=True)
    g.ticks(30)
    g.events()


def to_world():
    """from wherever she is in the field"""
    g.events()
    if g.scene == 8:
        return
    if g.hp <= 0:
        print("tour: she fell", flush=True)
        g.press("Return", lambda: g.scene == 8, 40, every=1.0, what="after the fall")
    elif g.map == 0:
        g.town_south()
    elif g.read(0x9b272b0) != 0:
        g.pause("world")
        if g.scene == 1:   # the forest's kinds go to its rest area
            title_and_load()
            return to_world()
    else:
        title_and_load()
        return to_world()
    g.wait(lambda: g.scene == 8 and g.settled(), 90, "the world map")


def pages():
    """open the pause menu, walk its pages, close it"""
    g.press("Escape", lambda: g.scene == 9, 30, every=1.0, what="the pause menu")
    g.wait(lambda: g.scene == 9 and g.pausec >= 12 and g.settled() and g.pcount > 0, 60, "the menu")
    g.ticks(30)
    items = [g.read(0x9e88740 + 4 * i) for i in range(g.pcount)]
    for want in (1, 6, 7, 3):
        if want not in items or g.scene != 9:
            continue
        g.press("Down", lambda: g.read(0x9e88740 + 4 * g.prow) == want, 20, every=0.15, what="a row")
        g.ticks(10)
        g.press("Return", lambda: g.ppage > 0, 10, every=0.8, what="the page")
        g.ticks(20)
        for k in ("Down", "Down", "Right", "Down", "Left", "Up"):
            g.tap(k)
            g.ticks(5)
        g.press("x", lambda: g.ppage == 0, 10, every=0.8, what="closing the page")
        g.ticks(10)
    g.resume()


g.load(0)
g.ticks(30)
g.events()
start, stage, visited, fails = time.time(), 0, {}, 0
to_world()
todo = [(p, r) for p in places() if 1 <= p <= 6 for r in range(1, rows(p))]
print(f"tour: places {places()}, {len(todo)} stages in Practice Mode", flush=True)
while time.time() - start < minutes * 60:
    place, row = todo[stage % len(todo)]
    stage += 1
    to_world()
    g.world(place, row)
    g.events()
    g.ticks(30)
    visited[g.map] = visited.get(g.map, 0) + 1
    print(f"tour: {time.time() - start:.0f} s: place {place} row {row} -> map {g.map} hp {g.hp:.0f} {g.status()}", flush=True)
    wander(rng.uniform(10, 35))
    g.events()
    if stage % 4 == 0:
        g.shot(f"tour-{stage:03d}-map{g.map}")
    if stage % 5 == 0 and g.scene == 1 and g.hp > 0:
        pages()
    if stage % 7 == 0:           # town, shop, and back
        to_world()
        g.world(0)
        g.ticks(30)
        g.events()
        g.visit_shop()
    if stage % 13 == 0 and 7 in places():   # the forest, then out by the title
        to_world()
        g.world(7)
        g.events()
        g.ticks(30)
        visited[g.map] = visited.get(g.map, 0) + 1
        wander(15)
        g.events()
        if g.scene == 1:
            title_and_load()
    if stage % 11 == 0 and g.scene != 0:
        to_world()
        g.world(0)
        g.ticks(30)
        g.events()
        title_and_load()
print(f"tour: {stage} stages, maps {sorted(visited)} ({len(visited)}), {len(g.watch.loads)} loads in {(time.time() - start) / 60:.1f} min", flush=True)
g.shot("end")
g.quit()
if counter:
    counter.wait(20)
