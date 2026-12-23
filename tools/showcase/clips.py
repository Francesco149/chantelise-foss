#!/usr/bin/env python3
"""clips.py: the showcase's video clips, rendered from the committed recordings (tests/scenarios): the same frames every time, no screen recording.

  clips.py strip SCENARIO LO-HI/STEP[,..] [--out PNG]   contact sheets to choose moments from (frame number under each picture)
  clips.py render [NAME ..]                             site/data/clips.json → $CHF_EPHE/clips/NAME.mp4, and the poster site/img/clip-NAME.jpg
  clips.py publish                                      uploads the clips to the GitHub release `clips` (owner, 2026-12-05: clips are release assets, never in git)
  clips.py fetch                                        the release's clips → site/clips/ (git-ignored): what .github/workflows/pages.yml runs before it deploys

clips.json: [{"name", "scenario", "from", "to", "leg", "title", "text", "speed"?}]; frames as in the recording (60 a second; every 2nd is taken, speed 2: every 4th).
One replay serves every clip of its scenario. Needs the game and wine (strip, render); silent: the harness has no sound."""
import argparse
import glob
import json
import os
import re
import shutil
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
EPHE = os.environ.get("CHF_EPHE", "/mnt/ephemeral/chantelise-foss")
DATA, OUT = os.path.join(ROOT, "site", "data", "clips.json"), os.path.join(EPHE, "clips")
CAP = "/opt/src/nix-lab/utils/cap-run.sh"
SIZE, MAX_MB = "480:360", 2.5        # a page of a dozen clips stays light


def replay(scenario, shots, last):
    """→ {frame: png}: one run of the original in rhost, on the real (wine) device"""
    n = sum((int(h) - int(l)) // int(s or 1) + 1 for l, h, s in re.findall(r"(\d+)-(\d+)(?:/(\d+))?", shots))
    if n > 4000:
        sys.exit(f"clips: {n} pictures, rhost takes 4096 a run")
    p = subprocess.run([CAP, "-m", "3000", sys.executable, os.path.join(ROOT, "tools/rhost/rhost.py"), "run", scenario, "--target", "wine", "--frames", str(last + 60),
                        "--shot-at", shots, "--wine-timeout", "7200"], cwd=ROOT, capture_output=True, text=True)
    runs = sorted(glob.glob(os.path.join(EPHE, "rhost-runs", "*", scenario)), key=os.path.getmtime)
    pngs = {int(re.search(r"_f(\d+)", f)[1]): f for f in glob.glob(os.path.join(runs[-1], "shot_f*.png"))} if runs else {}
    if len(pngs) < n:
        sys.exit(f"clips: {len(pngs)} of {n} pictures\n{(p.stdout + p.stderr)[-1500:]}")
    return pngs, runs[-1]


def strip(a):
    last = max(int(x) for x in re.findall(r"-(\d+)", a.ranges))
    pngs, run = replay(a.scenario, a.ranges, last)
    out = a.out or os.path.join(EPHE, "tmp", f"strip-{a.scenario}.png")
    os.makedirs(os.path.dirname(out), exist_ok=True)
    subprocess.run(["montage", "-label", "%t", *[pngs[f] for f in sorted(pngs)], "-resize", "240x180", "-tile", "8x", "-geometry", "+2+2", out], check=True)
    shutil.rmtree(run)
    print(" ".join(sorted(glob.glob(out[:-4] + "*.png"))))


def render(a):
    clips = [c for c in json.load(open(DATA, encoding="utf-8")) if not a.names or c["name"] in a.names]
    os.makedirs(OUT, exist_ok=True)
    for scen in dict.fromkeys(c["scenario"] for c in clips):
        mine = [c for c in clips if c["scenario"] == scen]
        step = {c["name"]: 2 * c.get("speed", 1) for c in mine}
        pngs, run = replay(scen, ",".join(f"{c['from']}-{c['to']}/{step[c['name']]}" for c in mine), max(c["to"] for c in mine))
        for c in mine:
            frames = range(c["from"], c["to"] + 1, step[c["name"]])
            lst = os.path.join(run, c["name"] + ".txt")
            open(lst, "w").write("".join(f"file '{pngs[f]}'\nduration {1 / 30:.6f}\n" for f in frames))
            mp4 = os.path.join(OUT, c["name"] + ".mp4")
            subprocess.run(["ffmpeg", "-v", "error", "-y", "-f", "concat", "-safe", "0", "-i", lst, "-vf", f"scale={SIZE}:flags=lanczos", "-r", "30", "-c:v", "libx264", "-crf", "27",
                            "-preset", "veryslow", "-pix_fmt", "yuv420p", "-movflags", "+faststart", "-an", mp4], check=True)
            poster = pngs[frames[len(frames) * c.get("poster", 50) // 100]]
            subprocess.run(["ffmpeg", "-v", "error", "-y", "-i", poster, "-vf", "scale=320:240", "-q:v", "5", os.path.join(ROOT, "site", "img", f"clip-{c['name']}.jpg")], check=True)
            mb = os.path.getsize(mp4) / 1e6
            print(f"{c['name']}: {len(frames) / 30:.1f} s, {mb:.2f} MB" + (f"  OVER {MAX_MB} MB" if mb > MAX_MB else ""))
        shutil.rmtree(run)


def names():
    return [c["name"] + ".mp4" for c in json.load(open(DATA, encoding="utf-8"))]


def publish(a):
    files = [os.path.join(OUT, n) for n in names()]
    missing = [f for f in files if not os.path.exists(f)]
    if missing:
        sys.exit("clips: not rendered: " + " ".join(missing))
    gh = lambda *x, **k: subprocess.run(("gh",) + x, cwd=ROOT, **k)
    if gh("release", "view", "clips", capture_output=True).returncode:
        gh("release", "create", "clips", "--prerelease", "--latest=false", "--title", "Showcase clips", "--notes",
           "Short, silent clips of the original game, replayed in the test harness from the recorded playthrough, for https://francesco149.github.io/chantelise-foss/. "
           "The program to play is under `nightly`. The game and its art (c) EasyGameStation / Carpe Fulgur.", check=True)
    gh("release", "upload", "clips", "--clobber", *files, check=True)


def fetch(a):
    d = os.path.join(ROOT, "site", "clips")
    os.makedirs(d, exist_ok=True)
    for n in names():        # a clip the page names and the release lacks stops the deployment
        subprocess.run(["gh", "release", "download", "clips", "--clobber", "-D", d, "-p", n], cwd=ROOT, check=True)


ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
sp = ap.add_subparsers(dest="cmd", required=True)
p = sp.add_parser("strip"); p.add_argument("scenario"); p.add_argument("ranges"); p.add_argument("--out"); p.set_defaults(f=strip)
p = sp.add_parser("render"); p.add_argument("names", nargs="*"); p.set_defaults(f=render)
sp.add_parser("publish").set_defaults(f=publish)
sp.add_parser("fetch").set_defaults(f=fetch)
if __name__ == "__main__":
    a = ap.parse_args()
    a.f(a)
