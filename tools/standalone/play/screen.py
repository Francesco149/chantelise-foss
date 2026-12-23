# keys.py screen.py SAVEKIND: title -> slot 1 -> walk -> (minimise, back) -> (Alt+Tab away and back) -> walk -> pause menu -> title -> load again. Shots along.
import subprocess, sys, time


def geom(tag):
    print(f"screen: {tag}: window {g.x('getwindowgeometry', g.win).split(chr(10), 1)[-1].split()} winmode={g.winmode} ready={g.ready} fps={g.fps} "
          f"frames={g.frames} lost_polls={g.lost}", flush=True)


def walk(tag):
    a = (g.px, g.pz)
    g.down("Up"); g.sleep(0.7); g.up("Up"); b = (g.px, g.pz); g.down("Down"); g.sleep(0.5); g.up("Down")   # south of -50 is the world map
    g.sleep(1.0)
    print(f"screen: {tag}: walked {a[0]:.1f},{a[1]:.1f} -> {b[0]:.1f},{b[1]:.1f} -> {g.px:.1f},{g.pz:.1f} scene={g.scene}", flush=True)
    g.shot(tag)
    geom(tag)


def away(tag, leave, back):
    g.lost = 0
    f = g.frames
    leave()
    time.sleep(3)
    print(f"screen: {tag}: away: ready={g.ready} frames drawn {g.frames - f} active_is_game={g.x('getactivewindow') == g.win}", flush=True)
    g.shot(f"{tag}-away")
    time.sleep(2)
    back()
    time.sleep(1)
    f = g.frames
    g.sleep(2)
    print(f"screen: {tag}: back: ready={g.ready} frames in 2 s {g.frames - f} active_is_game={g.x('getactivewindow') == g.win} lost_polls={g.lost}", flush=True)
    walk(f"{tag}-back")


g.title()
g.shot("title")
geom("title")
g.load(0)
g.events()
g.ticks(60)
walk("field")
other = subprocess.Popen([sys.executable, "-c", "import tkinter as t; r=t.Tk(); r.title('other'); r.geometry('300x200+900+700'); r.mainloop()"])
time.sleep(1)
g.x("windowactivate", g.win)
time.sleep(1)
away("min", g.minimise, g.restore)


def alt_tab():
    g.x("keydown", "Alt_L"); time.sleep(0.2); g.x("key", "Tab"); time.sleep(0.2); g.x("keyup", "Alt_L"); time.sleep(0.5)


away("alttab", alt_tab, alt_tab)
g.lost = 0
g.press("Escape", lambda: g.scene == 9, 30, every=1.0, what="the pause menu")
g.wait(lambda: g.pausec >= 12 and g.settled() and g.pcount > 0, 60, "the menu")
g.ticks(40)
g.shot("menu")
g.lost = 0
g.minimise(); time.sleep(3); g.restore(); time.sleep(1); g.ticks(30)
g.shot("menu-back")
geom("menu after minimise")
g.resume()
g.ticks(30)
g.shot("resumed")
g.pause("title")
g.title()
g.shot("title-again")
g.load(0)
g.events()
g.ticks(60)
walk("reloaded")
other.kill()
g.quit()
