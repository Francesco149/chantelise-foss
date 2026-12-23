# keys.py movie.py end|confirm|jump|escape|close: idle at the title until the opening movie, then let it end, or press a key 6 s in, or close the window.
import time
mode = args[0]
g.title()
t = time.time()
g.wait(lambda: g.graph != 0 and g.ismovie != 0, 120, "the movie")
print(f"movie: starts {time.time() - t:.1f} s after the title was ready, tidle={g.tidle}", flush=True)
start = time.time()


def shots(*at):
    for s in at:
        g.sleep(max(0, start + s - time.time()))
        g.shot(f"movie-{s:02d}s")
        print(f"movie: {s} s: playing={g.graph != 0} frames={g.frames} tidle={g.tidle}", flush=True)


if mode == "end":
    shots(3, 10, 30, 60)
    g.wait(lambda: g.graph == 0, 300, "the movie's end")
elif mode == "escape":   # Escape asks to quit, as at the title: answer no, the movie should be there still
    shots(3, 6)
    g.x("key", "Escape")
    time.sleep(2)
    box = g.x("search", "--onlyvisible", "--name", r"^\[?EXIT")
    g.shot("escape-box")
    print(f"movie: after Escape: box={bool(box)} playing={g.graph != 0}", flush=True)
    if box:
        g.x("key", "n")
        time.sleep(3)
        g.shot("after-no")
        print(f"movie: after no: playing={g.graph != 0} frames={g.frames}", flush=True)
        if g.graph:
            g.tap("z", 0.15)
            g.wait(lambda: g.graph == 0, 20, "z")
            print("movie: z ended it", flush=True)
else:
    shots(3, 6)
    if mode == "close":
        g.quit()
    else:
        key = {"confirm": "Return", "jump": "x"}[mode]
        g.tap(key, 0.15)
        t = time.time() + 5
        g.wait(lambda: g.graph == 0 or time.time() > t, 30, "the key")
        g.sleep(1)
        g.shot("after-key")
        print(f"movie: after {key}: playing={g.graph != 0}", flush=True)
        if g.graph:
            g.tap("z", 0.15)
            g.wait(lambda: g.graph == 0, 20, "z")
            print("movie: z ended it", flush=True)
if g.alive():
    print(f"movie: over after {time.time() - start:.1f} s", flush=True)
    g.title()
    g.sleep(2)
    g.shot("title-after")
    print(f"movie: title again, tidle={g.tidle}", flush=True)
    g.press("Down", lambda: g.tcur == 1, 15, what="the cursor")
    print("movie: the menu answers", flush=True)
    g.quit()
