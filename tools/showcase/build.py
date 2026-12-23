#!/usr/bin/env python3
"""build.py — render the GitHub Pages showcase (site/index.html) from committed data.

  python3 tools/showcase/build.py                    # render from site/data/*.json
  python3 tools/showcase/build.py --refresh-overlap  # first re-aggregate site/data/overlap.json from
                                                     # $CHF_EPHE (crosswalk TSVs + fingerprints)
  python3 tools/showcase/build.py --refresh-port     # first re-count site/data/port.json: src/ + fingerprints

site/data holds AGGREGATES ONLY (counts, byte totals, per-64 KB buckets, VAs): nothing copied from the
game. Frames (small JPEGs under site/img/) and clips follow the owner's showcase rule (FRONT human
queue). Deployed by .github/workflows/pages.yml on push to master (paths: site/**).
Data files:
  overlap.json     engine overlap with Recettear (tools/xgame/)
  port.json        functions / code bytes ported against the total (how they are counted: refresh_port)
  milestones.json  [{"date", "title", "text"}], newest last — the project timeline
  legs.json        [{"leg", "scenario", "title", "from", "start", "end", "steps", "date"}] — the agent campaign
  shots.json       [[file under site/img, title, caption]] — small JPEG frames from agent runs
  status.json      [[component, state, note]]
  clips.json       the video clips (tools/showcase/clips.py renders and publishes them; the files are in the release `clips`, not in git)
  quirks.json      [{"group", "items": [{"title", "text", "how", "ref"}]}]: ref = a number of docs/findings/engine-quirks.md, or a file
  cut.json         [{"title", "text", "how", "img"?}]: cut and unused content (docs/findings/cut-content.md)
"""
import argparse
import collections
import html
import json
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
SITE = os.path.join(ROOT, "site")
DATA = os.path.join(SITE, "data")
EPHE = os.environ.get("CHF_EPHE", "/mnt/ephemeral/chantelise-foss")
GAME_HI = 0x47F000   # the game's own code is below, the statically linked libraries from here (docs/plans/libraries.md)


def refresh_overlap():
    fp = {}
    for ed in ("steam", "recet"):
        fp[ed] = {}
        for line in open(os.path.join(EPHE, "decompiled-ida", ed, "fingerprints.jsonl"), encoding="utf-8"):
            r = json.loads(line)
            fp[ed][r["va"]] = r
    tier = {}
    for name in ("crosswalk.tsv", "crosswalk_fuzzy.tsv"):
        for line in open(os.path.join(EPHE, "xgame", name)).readlines()[1:]:
            f = line.split("\t")
            tier.setdefault(int(f[0], 16), f[2])
    buckets = collections.OrderedDict()
    for va, r in sorted(fp["steam"].items()):
        if r["size"] < 8 or r["thunk"]:
            continue
        k = "%x" % (va >> 16 << 16)
        b = buckets.setdefault(k, {"fns": 0, "bytes": 0, "exact": 0, "fuzzy": 0})
        b["fns"] += 1
        b["bytes"] += r["size"]
        t = tier.get(va)
        if t in ("B", "M", "S", "P"):
            b["exact"] += r["size"]
        elif t in ("F", "G"):
            b["fuzzy"] += r["size"]
    game = [r for va, r in fp["steam"].items() if va < GAME_HI and r["size"] >= 8 and not r["thunk"]]
    gb = sum(r["size"] for r in game)
    ge = sum(r["size"] for r in game if tier.get(r["va"]) in ("B", "M", "S", "P"))
    gf = sum(r["size"] for r in game if tier.get(r["va"]) in ("F", "G"))
    allf = [r for r in fp["steam"].values() if r["size"] >= 8 and not r["thunk"]]
    out = {
        "measured": "see docs/findings/engine-overlap.md",
        "chan_functions": len(fp["steam"]), "recet_functions": len(fp["recet"]),
        "matched_functions": len(tier),
        "all_bytes": sum(r["size"] for r in allf),
        "matched_bytes": sum(r["size"] for r in allf if r["va"] in tier),
        "game_hi": "%#x" % GAME_HI, "game_functions": len(game), "game_bytes": gb,
        "game_exact_bytes": ge, "game_fuzzy_bytes": gf,
        "tiers": dict(collections.Counter(tier.values())),
        "buckets": buckets,
    }
    json.dump(out, open(os.path.join(DATA, "overlap.json"), "w"), indent=1)
    print("overlap.json: %d matched fns" % len(tier))


def refresh_port():
    """The ledger is the source: a port function cites the retail function it replaces as FUN_00xxxxxx, and a callee that
    is not ported is written as a bare VA (CLAUDE.md "Provenance"). So "ported" = the functions of the exe's export whose
    start address some file in src/ cites that way (IDA's functions and the ones it missed: tools/ida/funcs.py). Counted like overlap.json: thunks and functions under 8 bytes are left
    out of both sides; game code is below GAME_HI, libraries from it (all that is linked in, whether the game calls it or
    not). A citation says a port exists, not that a test run reached it."""
    cited = set()
    src = os.path.join(ROOT, "src")
    for d, _, files in os.walk(src):
        for f in files:
            if f.endswith((".c", ".h")):
                text = open(os.path.join(d, f), encoding="utf-8", errors="replace").read()
                cited.update(int(m, 16) for m in re.findall(r"FUN_(00[0-9a-fA-F]{6})", text))
    out = {k: {"functions": 0, "ported": 0, "bytes": 0, "ported_bytes": 0} for k in ("game", "library")}
    rows = [json.loads(l) for l in open(os.path.join(EPHE, "decompiled-ida", "steam", "fingerprints.jsonl"), encoding="utf-8")]
    sys.path.insert(0, os.path.join(ROOT, "tools", "ida"))
    import funcs                                            # what IDA missed, or cut the head off
    known, more = {r["va"] for r in rows}, funcs.missed()
    more = [(va, size, cut) for va, size, _, cut in more if va not in known]
    rows = [r for r in rows if r["va"] not in {cut for _, _, cut in more}] + [{"va": va, "size": size, "thunk": 0} for va, size, _ in more]
    for r in rows:
        if r["size"] < 8 or r["thunk"]:
            continue
        b = out["game" if r["va"] < GAME_HI else "library"]
        b["functions"] += 1
        b["bytes"] += r["size"]
        if r["va"] in cited:
            b["ported"] += 1
            b["ported_bytes"] += r["size"]
    json.dump(out, open(os.path.join(DATA, "port.json"), "w"), indent=1)
    print("port.json: %s" % out)


def load(name, default):
    p = os.path.join(DATA, name)
    return json.load(open(p)) if os.path.exists(p) else default


def bar_svg(buckets):
    w, h, pad = 760, 220, 30
    ks = list(buckets)
    bw = (w - 2 * pad) / max(len(ks), 1)
    out = ['<svg viewBox="0 0 %d %d" class="chart" role="img" aria-label="overlap per 64 KB of code">' % (w, h + 40)]
    for i, k in enumerate(ks):
        b = buckets[k]
        tot = max(b["bytes"], 1)
        x = pad + i * bw
        he = (h - 20) * b["exact"] / tot
        hf = (h - 20) * b["fuzzy"] / tot
        out.append('<rect x="%.1f" y="20" width="%.1f" height="%d" class="bg"><title>0x%s: %d fns, %d B</title></rect>'
                   % (x + 2, bw - 4, h - 20, k, b["fns"], b["bytes"]))
        out.append('<rect x="%.1f" y="%.1f" width="%.1f" height="%.1f" class="ex"/>' % (x + 2, h - he, bw - 4, he))
        out.append('<rect x="%.1f" y="%.1f" width="%.1f" height="%.1f" class="fz"/>' % (x + 2, h - he - hf, bw - 4, hf))
        out.append('<text x="%.1f" y="%d" class="lab">%s</text>' % (x + bw / 2, h + 16, k[:3]))
    gx = pad + bw * (ks.index("470000") + (GAME_HI - 0x470000) / 0x10000) if "470000" in ks else None
    if gx:
        out.append('<line x1="%.1f" x2="%.1f" y1="10" y2="%d" class="cut"/>' % (gx, gx, h))
        out.append('<text x="%.1f" y="14" class="lab l">game code ←  → static libs (D3DX8, libpng, zlib, CRT)</text>' % gx)
    out.append('<text x="%d" y="%d" class="lab">VA (×64 KB)</text></svg>' % (w // 2, h + 36))
    return "\n".join(out)


REPO = "https://github.com/Francesco149/chantelise-foss"
CSS = """
body{margin:0;background:#d4d0c8;font:12px/1.45 Verdana,Tahoma,Geneva,sans-serif;color:#000}
#wrap{max-width:1200px;margin:10px auto;background:#fff;border:1px solid #808080}
#top{background:#000080;color:#fff;padding:6px 10px;border-bottom:3px solid #c0c0c0}
#top h1{font:bold 20px Georgia,'Times New Roman',serif;margin:0}#top .sub{font-size:11px;color:#c0c8ff}
#bar{background:#c0c0c0;border-bottom:1px solid #808080;padding:2px 10px;font-size:11px}
td.nav{width:170px;vertical-align:top;background:#eeeee6;border-right:1px solid #a0a0a0;padding:8px;font-size:11px}
td.nav b{display:block;margin-top:8px;color:#000080}td.nav a{display:block}
td.main{vertical-align:top;padding:8px 12px}p{margin:4px 0 6px}
h2{font:bold 13px Verdana,sans-serif;background:#dcdcf0;border:1px solid #9999bb;padding:2px 6px;margin:16px 0 6px;color:#000080}
h2:first-child{margin-top:0}
a{color:#0000cc}a:visited{color:#551a8b}
table.d{border-collapse:collapse;width:100%;margin:4px 0}
table.d th,table.d td{border:1px solid #a0a0a0;padding:2px 5px;vertical-align:top;font-size:11px;text-align:left}
table.d th{background:#e8e8e8}table.d td:first-child{white-space:nowrap}td.ok{background:#d8f0d0}td.mid{background:#fff4c0}td.no{background:#f4d4d4}
.warn{border:2px solid #b00000;background:#fff0f0;padding:6px 8px;margin:6px 0}
.warn b.t{color:#b00000}
table.shots{border-collapse:collapse}table.shots td{border:1px solid #a0a0a0;padding:3px;width:33%;vertical-align:top;font-size:10px}
table.shots img{display:block;width:100%;max-width:320px;height:auto;border:0}
table.shots video{display:block;width:100%;max-width:320px;height:auto;background:#000}
table.d td.w{white-space:normal;width:22%}img.cut{display:block;max-width:320px;width:100%;height:auto;margin:4px 0}
.dim{color:#666}.small{font-size:10px}code,tt{font:11px 'Courier New',monospace;background:#f2f2f2}
ul{margin:4px 0 4px 18px;padding:0}li{margin:1px 0}
.chart{width:100%;max-height:300px;border:1px solid #a0a0a0;background:#fafafa}.chart .bg{fill:#e0e0e0}.chart .ex{fill:#006000}
.chart .fz{fill:#80c040}.chart .lab{font:9px Verdana,sans-serif;text-anchor:middle;fill:#333}.chart .lab.l{text-anchor:start}
.chart .cut{stroke:#c00000;stroke-dasharray:3 2}
.legend span{display:inline-block;width:10px;height:10px;border:1px solid #666;vertical-align:middle}
.legend .ex{background:#006000}.legend .fz{background:#80c040}.legend .bg{background:#e0e0e0}
#foot{border-top:1px solid #808080;background:#eeeee6;padding:4px 10px;font-size:10px;color:#444}
@media (max-width:760px){
body{-webkit-text-size-adjust:100%}#wrap{width:auto;margin:0;border:0;overflow-wrap:anywhere}
#wrap>table,#wrap>table>tbody,#wrap>table>tbody>tr{display:block;width:100%}
td.nav,td.main{display:block;width:auto;border-right:0}td.nav{border-bottom:1px solid #a0a0a0}
td.nav a{display:inline-block;margin-right:10px}
table.d td:first-child{white-space:normal}table.d{display:block;overflow-x:auto;overflow-wrap:normal}
table.shots,table.shots tbody{display:flex;flex-wrap:wrap}table.shots tbody{width:100%}table.shots tr{display:contents}
table.shots td{box-sizing:border-box;width:50%}table.shots img{width:100%;height:auto}
}
"""


def render():
    ov = load("overlap.json", None)
    ms = load("milestones.json", [])
    legs = load("legs.json", [])
    shots = load("shots.json", [])
    status = load("status.json", [])
    port = load("port.json", None)
    clips = load("clips.json", [])
    quirks = load("quirks.json", [])
    cut = load("cut.json", [])
    scen = os.path.join(ROOT, "tests", "scenarios")
    nscen = len([d for d in os.listdir(scen) if os.path.isdir(os.path.join(scen, d))])
    e = html.escape
    doc = lambda path, label=None: '<a href="%s/blob/master/%s">%s</a>' % (REPO, path, e(label or path))
    updated = max([m["date"] for m in ms] + [l["date"] for l in legs] or ["?"])
    total = sum(l["end"] - l["start"] for l in legs)   # frame numbers restart where a leg begins from a save
    pct = lambda a, b: 100.0 * a / max(b, 1)
    P = []
    P.append("""<h2><a name="what"></a>What is this?</h2>
<p><b>chantelise-foss</b> is an open-source C reimplementation, in progress, of the engine of <i>Chantelise &mdash; A Tale
of Two Sisters</i> (EasyGameStation 2009; English release by Carpe Fulgur 2011, Steam). The goal is a drop-in
replacement for <tt>chantelise.exe</tt> that behaves like the original <b>frame for frame</b>, reads the game data from
your own copy, and is fully documented. It is a preservation and reverse-engineering project. It ships no game assets
and no decompiled code. Chantelise runs on the same engine as <i>Recettear</i>, so it builds on the sibling project
<a href="https://github.com/Francesco149/openrecet">openrecet</a>.</p>
<div class="warn"><b class="t">FIRST TEST BUILD: <a href="https://github.com/Francesco149/chantelise-foss/releases/tag/nightly">DOWNLOAD</a>.</b> As of %s everything the game runs is rewritten in
C: its own code and the libraries built into the original exe. The recorded playthrough runs with none of the original&rsquo;s
code in memory. The program for players needs your own copy of the Steam release. It was tested on Windows 11 and on Linux under Wine, in a window and in full screen;
not yet with a pad, and on one Windows PC only. Keep a copy of your save. The screenshots on this page are the <i>original game</i> running in our test
harness, not a build of ours.</div>
""" % e(updated))
    P.append("<h2><a name=\"status\"></a>Status by component</h2><table class=\"d\"><tr><th>component</th><th>state</th><th>notes</th></tr>")
    for name, st, note in status:
        cls = "ok" if st in ("done", "working", "ported", "to the credits") else "no" if st in ("no", "not ported") else "mid"
        P.append("<tr><td>%s</td><td class=\"%s\"><b>%s</b></td><td>%s</td></tr>" % (e(name), cls, e(st), e(note)))
    P.append("</table>")
    if port:
        rows = (("game code (engine and game logic)", port["game"]), ("built-in libraries (C runtime, D3DX8, libpng, zlib)", port["library"]))
        P.append("""<h2><a name="port"></a>Port progress</h2>
<table class="d"><tr><th>part of the original exe</th><th>functions ported</th><th>code bytes ported</th></tr>""")
        for name, b in rows:
            P.append("<tr><td>%s</td><td>%s of %s (%.1f%%)</td><td>%s of %s (%.1f%%)</td></tr>" % (
                e(name), f"{b['ported']:,}", f"{b['functions']:,}", pct(b["ported"], b["functions"]),
                f"{b['ported_bytes']:,}", f"{b['bytes']:,}", pct(b["ported_bytes"], b["bytes"])))
        g = port["game"]
        P.append("""</table><p class="small dim">A function counts as ported when our source cites it as its original
(counted by %s; thunks and functions under 8 bytes left out). The %d game functions not counted take %s bytes: compiler
leftovers (halves of static constructors and destructors).
The library total is everything linked into the exe. What is left of it the game never calls, or it is a variant for newer
processors. Ported is not the same as verified: see the status table.</p>""" % (doc("tools/showcase/build.py"), g["functions"] - g["ported"], f"{g['bytes'] - g['ported_bytes']:,}"))
    P.append("""<h2><a name="shots"></a>Screenshots (original game, played by AI agents in the test harness)</h2>
<p class="small dim">Frames rendered from the recorded playthroughs (&ldquo;leg&rdquo; and frame number under each),
downscaled to 320&times;240 JPEG for documentation. The game and its art &copy; EasyGameStation / Carpe Fulgur.</p>
<table class="shots">""")
    for k in range(0, len(shots), 3):
        P.append("<tr>" + "".join("<td><img src=\"img/%s\" alt=\"%s\"><b>%s</b> &mdash; %s</td>" % (e(f), e(c), e(t), e(c))
                                   for f, t, c in shots[k:k + 3]) + "</tr>")
    P.append("</table>")
    if clips:
        P.append("""<h2><a name="clips"></a>Clips: AI agents playing</h2>
<p class="small dim">Moments of the recorded playthrough, silent. Nobody filmed them: the recorded button presses are replayed in the test harness, which gives
the same frames every time. This is the <i>original game</i>, played by AI agents. The game and its art &copy; EasyGameStation / Carpe Fulgur.</p>
<table class="shots">""")
        for k in range(0, len(clips), 3):
            P.append("<tr>" + "".join('<td><video src="clips/%s.mp4" poster="img/clip-%s.jpg" controls muted loop playsinline preload="none" width="320" height="240"></video>'
                                      "<b>%s</b> <span class=\"dim\">(leg %s, f%s)</span> &mdash; %s</td>" % (
                                          e(c["name"]), e(c["name"]), e(c["title"]), e(c["leg"]), f"{c['from']:,}", e(c["text"])) for c in clips[k:k + 3]) + "</tr>")
        P.append("</table>")
    P.append("""<h2><a name="legs"></a>The playthrough</h2>
<p>AI agents (Claude Code) played the original game from the first tutorial to the credits, following routes taken from
player guides, through a driver tool of ours (<tt>rd</tt>: save and load anywhere, read the game&rsquo;s memory, search for
inputs). Each <b>leg</b> starts where an earlier one ended and has ordered goals written over the game&rsquo;s state. It is
accepted when the goals pass and a fresh replay of the recorded button presses ends in the same state as the live session.
The recordings are now tests the port has to reproduce. Total: <b>%s frames</b> (&asymp; %.1f hours at 60 fps). Some
later legs start from an in-game save made by an earlier one, so their frame numbers restart. Side content (hidden chests,
optional dungeons, fishing) has not been played.</p>
<table class="d"><tr><th>leg</th><th>route</th><th>frames</th><th>goals</th><th>recording</th><th>date</th></tr>""" % (f"{total:,}", total / 216000))
    for l in legs:
        P.append("<tr><td>%s</td><td>%s</td><td>%s&ndash;%s</td><td>%d</td><td>%s</td><td>%s</td></tr>" % (
            e(l["leg"]), e(l["title"]), f"{l['start']:,}", f"{l['end']:,}", l["steps"],
            doc("tests/scenarios/%s/trace.jsonl" % l["scenario"], l["scenario"]), e(l["date"])))
    P.append("</table>")
    P.append("""<h2><a name="how"></a>How verification works</h2>
<ul>
<li><b>Test harness</b> (<tt>rhost</tt>): the user&rsquo;s own <tt>chantelise.exe</tt> (unpacked) is loaded and run
<b>inside our process</b>. One virtual clock tick per drawn frame, scripted input, silent sound, fixed memory layout and
files, fixed processor and display identity. Same save + same input &rArr; same game-state hash (a fingerprint of the
game&rsquo;s memory).</li>
<li><b>Headless devices</b>: stand-ins for Direct3D 8 and DirectSound that answer like the reference graphics card, so
tests run without a screen, on Windows or under Wine.</li>
<li><b>Regression gate</b>: %d recorded scenarios, each with a reference end state, a series of state hashes and, with real
devices, picture hashes every 600 frames. Changes to the harness or the port have to keep them.</li>
<li><b>Porting loop</b>: read the function, write it in C with the original data layouts, run it <i>beside</i> the original
on each call and compare (where a second run is possible), then <i>instead of</i> it: same end state, same drawing
commands. Each port commit states its evidence.</li>
<li><b>Standalone</b>: only the data of your copy is loaded, none of its code; every executed instruction is ours, and all
scenarios have to end as they do with the original. A separate tool checks our program file and each run&rsquo;s own account for
anything taken from the original (%s).</li>
</ul>""" % (nscen, doc("tools/standalone/README.md")))
    P.append("""<h2><a name="found"></a>Selected findings so far</h2>
<ul>
<li>Engine: same EGS engine as Recettear; D3DX8, libpng, zlib and the MSVC6 CRT statically linked (%s).</li>
<li>Exits are hard-coded per map in a script switch (coordinate thresholds / door points), not a table (%s).</li>
<li>Magic stones: kinds 0 green / 1 yellow / 2 red / 3 blue; the <i>first</i> stone loaded sets the element. Green then
red did 475&ndash;508 on the Terran Golem, red then green 82 (%s).</li>
<li>Skeletons: a sword kill on actor types 3 / 38 sets a downed flag, refills HP and stands back up after 100 ticks. Only a
magic killing blow is final (%s).</li>
<li>Terran Golem: body 1500 HP, arms 350 each; its defeat kills every other actor 60 ticks later (%s).</li>
<li>Harness quirks fixed on the way: CRT command-line pointer and exception filter leaking the host build into game
memory; D3D object pointers in game memory classified by type (%s).</li>
</ul>""" % (doc("docs/findings/engine-overlap.md", "engine-overlap"), doc("docs/findings/map-exits.md", "map-exits"),
             doc("docs/game/mechanics.md", "mechanics"), doc("docs/findings/field-state.md", "field-state"),
             doc("docs/game/bosses.md", "bosses"), doc("docs/findings/rhost-boot.md", "rhost-boot")))
    if quirks:
        P.append("""<h2><a name="quirks"></a>Quirks and bugs of the original</h2>
<p>Found while rewriting it function by function. The port keeps them: it has to behave like the original. The last column says how sure each one is:
<b>seen in play</b>, or <b>read in the code</b> and not yet looked for in play. All of them, with addresses: %s.</p>
<table class="d"><tr><th>what</th><th>how it comes about</th><th>known from</th></tr>""" % doc("docs/findings/engine-quirks.md", "engine-quirks"))
        for g in quirks:
            P.append('<tr><th colspan="3">%s</th></tr>' % e(g["group"]))
            for q in g["items"]:
                ref = doc("docs/findings/engine-quirks.md", "no. " + q["ref"]) if q["ref"].isdigit() else doc(q["ref"], os.path.basename(q["ref"])[:-3])
                P.append('<tr><td class="w"><b>%s</b></td><td>%s</td><td class="%s">%s, %s</td></tr>' % (
                    e(q["title"]), e(q["text"]), "ok" if q["how"] == "seen in play" else "mid", e(q["how"]), ref))
        P.append("</table>")
    if cut:
        P.append("""<h2><a name="cut"></a>Cut and unused content</h2>
<p>In the game's files or code, but never shown by it. Evidence for each: %s. We found none of it described
elsewhere (looked at on 2026-12-23: The Cutting Room Floor, the page list of the fan wiki, a few searches); if you know better, tell us. All of it was read from the files and the code, not seen in a running game.</p>
<table class="d"><tr><th>what</th><th>what is there</th><th>how sure</th></tr>""" % doc("docs/findings/cut-content.md", "cut-content"))
        for c in cut:
            img = '<br><img class="cut" src="img/%s" alt="%s">' % (e(c["img"]), e(c["title"])) if c.get("img") else ""
            P.append('<tr><td class="w"><b>%s</b></td><td>%s%s</td><td>%s</td></tr>' % (e(c["title"]), e(c["text"]), img, e(c["how"])))
        P.append("</table>")
    if ov:
        P.append("""<h2><a name="overlap"></a>One engine, two games</h2>
<p>Both exes were exported by the same IDA pipeline and matched function by function. <b>%d</b> of Chantelise's
%d functions have a Recettear twin (%.0f%% of code bytes). The static libraries match almost completely. In the game code,
<b>%.1f%%</b> of the bytes are identical and <b>%.1f%%</b> have a twin once codegen differences are allowed for. The rest is
Chantelise's own action-RPG half.</p>
%s
<p class="legend small"><span class="ex"></span> identical code &nbsp; <span class="fz"></span> same function, different codegen
&nbsp; <span class="bg"></span> no Recettear twin</p>""" % (
            ov["matched_functions"], ov["chan_functions"], pct(ov["matched_bytes"], ov["all_bytes"]),
            pct(ov["game_exact_bytes"], ov["game_bytes"]),
            pct(ov["game_exact_bytes"] + ov["game_fuzzy_bytes"], ov["game_bytes"]),
            bar_svg(ov["buckets"])))
    P.append("""<h2><a name="road"></a>Roadmap</h2>
<table class="d"><tr><th>step</th><th>what</th><th>state</th></tr>
<tr><td>foundation</td><td>exe identity and unpacking, code export, comparison with Recettear</td><td class="ok">done</td></tr>
<tr><td>foundation</td><td>deterministic test harness, headless devices, savestates, agent driver</td><td class="ok">done</td></tr>
<tr><td>playthrough</td><td>the game played to the credits and recorded</td><td class="ok">done (side content not played)</td></tr>
<tr><td>port 1</td><td>the game&rsquo;s own code</td><td class="ok">done; some functions unverified</td></tr>
<tr><td>port 2</td><td>the C runtime (memory, text, numbers, files, start-up)</td><td class="ok">done</td></tr>
<tr><td>port 3</td><td>D3DX8 textures, fonts, models; libpng, zlib</td><td class="ok">done but for the variants for newer processors</td></tr>
<tr><td>standalone</td><td>first frame with no original code, the gate on it, the proof that none runs</td><td class="ok">done</td></tr>
<tr><td>release</td><td>a program for players: long sessions, saves, Windows and full screen are tested, a test build can be downloaded; left: pads, sound by ear, more PCs</td><td class="mid">in test</td></tr>
<tr><td>tooling</td><td>finer divergence finding, continuous integration</td><td class="mid">this page builds automatically; the rest pending</td></tr>
</table>""")
    P.append("<h2><a name=\"log\"></a>Timeline</h2><table class=\"d\"><tr><th>date</th><th>what</th></tr>" + "".join(
        "<tr><td>%s</td><td><b>%s</b> &mdash; %s</td></tr>" % (e(m["date"]), e(m["title"]), e(m["text"])) for m in reversed(ms)) + "</table>")
    P.append("""<h2><a name="legal"></a>Legal / FAQ</h2>
<ul>
<li><b>Can I play Chantelise with this?</b> Yes, as a <a href="https://github.com/Francesco149/chantelise-foss/releases/tag/nightly">test build</a> (see status for what is not tried yet). You need your own copy of the game.</li>
<li><b>What is in the repo?</b> Our code (MIT), docs, and input recordings (which buttons were held on each frame) of the playthroughs. No
game assets, no decompiled code, no saves, no crosswalk tables derived from the binaries.</li>
<li><b>Who writes it?</b> AI agents (Claude) under the owner's direction, with the methodology carried over from
openrecet, OpenSummoners and DioramaEngine. Commits carry the model name.</li>
<li>Chantelise &copy; EasyGameStation; English release &copy; Carpe Fulgur. Not affiliated with either.</li>
</ul>""")
    nav = "".join('<a href="#%s">%s</a>' % (a, t) for a, t in (
        ("what", "What is this?"), ("status", "Status"), ("port", "Port progress"), ("shots", "Screenshots"), *([("clips", "Clips")] if clips else []), ("legs", "The playthrough"),
        ("how", "Verification"), ("found", "Findings"), *([("quirks", "Quirks and bugs")] if quirks else []), *([("cut", "Cut content")] if cut else []), ("overlap", "Engine overlap"), ("road", "Roadmap"),
        ("log", "Timeline"), ("legal", "Legal / FAQ")))
    docs = "".join("<a href=\"%s/blob/master/%s\">%s</a>" % (REPO, f, t) for f, t in (
        ("README.md", "README"), ("docs/FRONT.md", "FRONT (open work)"), ("docs/PROGRESS.md", "PROGRESS"),
        ("docs/engine/README.md", "How the engine works"), ("docs/formats/README.md", "File formats"), ("docs/findings/engine-quirks.md", "Quirks of the original"), ("docs/plans/phase0-foundation.md", "Foundation plan"), ("docs/plans/libraries.md", "Library stage"), ("docs/findings/engine-overlap.md", "Engine overlap"),
        ("docs/game/walkthrough.md", "Walkthrough (agents)"), ("tools/drive/DRIVER.md", "rd driver card"),
        ("tools/rhost/README.md", "rhost")))
    page = """<!DOCTYPE html>
<html lang="en"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width, initial-scale=1"><title>chantelise-foss :: frame-accurate Chantelise engine reimplementation</title>
<style>%s</style></head><body><div id="wrap">
<div id="top"><h1>chantelise-foss</h1><span class="sub">an open-source, frame-accurate reimplementation of the
<i>Chantelise &mdash; A Tale of Two Sisters</i> engine &nbsp;::&nbsp; preservation / reverse engineering</span></div>
<div id="bar">last updated %s &nbsp;|&nbsp; ported &nbsp;|&nbsp; <b><a href="https://github.com/Francesco149/chantelise-foss/releases/tag/nightly">test build</a></b> &nbsp;|&nbsp;
<a href="%s">source on GitHub</a> &nbsp;|&nbsp; MIT (our code only)</div>
<table cellspacing="0" cellpadding="0" width="100%%"><tr><td class="nav"><b>this page</b>%s<b>docs</b>%s
<b>siblings</b><a href="https://github.com/Francesco149/openrecet">openrecet</a><a href="https://github.com/Francesco149/OpenSummoners">OpenSummoners</a><a href="https://github.com/Francesco149/DioramaEngine">DioramaEngine</a>
<b>numbers</b>functions: %s<br>Recettear twins: %s<br>ported: %s<br>scenarios: %d<br>recorded frames: %s</td>
<td class="main">%s</td></tr></table>
<div id="foot">Generated by <tt>tools/showcase/build.py</tt> from committed data. No game data is hosted here apart from
small documentation screenshots and short silent clips of the original game.</div>
</div></body></html>
""" % (CSS, e(updated), REPO, nav, docs, f"{ov['chan_functions']:,}" if ov else "?", f"{ov['matched_functions']:,}" if ov else "?",
       f"{port['game']['ported'] + port['library']['ported']:,}" if port else "?", nscen,
       f"{total:,}", "\n".join(P))
    open(os.path.join(SITE, "index.html"), "w").write(page)
    print("site/index.html: %d bytes" % len(page))


if __name__ == "__main__":
    ap = argparse.ArgumentParser()
    ap.add_argument("--refresh-overlap", action="store_true")
    ap.add_argument("--refresh-port", action="store_true")
    a = ap.parse_args()
    os.makedirs(DATA, exist_ok=True)
    if a.refresh_overlap:
        refresh_overlap()
    if a.refresh_port:
        refresh_port()
    render()
