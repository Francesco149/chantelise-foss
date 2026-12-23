# keys.py heavy.py ROUNDS: the longest loads alone: the last stage of each ruin (Practice Mode), world map and back, ROUNDS times. Needs a save with all
# of them in game/save.dat (after the credits). loads.tsv; a line per load of a stage here.
rounds = int(args[0])
g.load(0)
g.ticks(30)
g.events()
g.town_south()
for n in range(rounds):
    for place, row in ((2, 6), (3, 6), (4, 6), (5, 6), (6, 6)):
        g.wait(lambda: g.scene == 8 and g.settled() and g.wt > 12, 90, "the world map")
        before = len(g.watch.loads)
        g.world(place, row)
        g.ticks(90)
        g.events()
        l = g.watch.loads[before]
        print(f"heavy: map {g.map}: load {l['done'] * 1000:.0f} ms, longest frame {l['gap'] * 1000:.0f} ms", flush=True)
        g.pause("world")
g.quit()
