# keys.py resave.py [save]: title -> slot 1 -> pause menu -> (Save) -> quit. Shots: loaded.png, menu.png. For saves.sh.
where = g.load(0)
g.ticks(90)
g.events()
g.shot("loaded")
g.press("Escape", lambda: g.scene == 9, 30, every=1.0, what="the pause menu")
g.wait(lambda: g.pausec >= 12 and g.settled() and g.pcount > 0, 60, "the menu")
g.ticks(40)
g.shot("menu")
print(f"resave: loaded into {where} map {g.map}", flush=True)
if args and args[0] == "save":
    g.pause("save")
g.quit()
