#!/usr/bin/env python3
"""build.py — render the GitHub Pages showcase (site/index.html) from committed data.

  python3 tools/showcase/build.py                    # render from site/data/*.json
  python3 tools/showcase/build.py --refresh-overlap  # first re-aggregate site/data/overlap.json from
                                                     # $CHF_EPHE (crosswalk TSVs + fingerprints)

site/data holds AGGREGATES ONLY (counts, byte totals, per-64 KB buckets, VAs): nothing copied from the
game. Frames (small JPEGs under site/img/) and clips follow the owner's showcase rule (FRONT human
queue). Deployed by .github/workflows/pages.yml on push to master (paths: site/**).
Data files:
  overlap.json     engine overlap with Recettear (tools/xgame/)
  milestones.json  [{"date", "title", "text"}], newest last — the project timeline
  legs.json        [{"leg", "scenario", "title", "from", "start", "end", "steps", "date"}] — the agent campaign
  shots.json       [[file under site/img, title, caption]] — small JPEG frames from agent runs
  status.json      [[component, state, note]]
"""
import argparse
import collections
import html
import json
import os

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
SITE = os.path.join(ROOT, "site")
DATA = os.path.join(SITE, "data")
EPHE = os.environ.get("CHF_EPHE", "/mnt/ephemeral/chantelise-foss")
GAME_HI = 0x478C50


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
    gx = pad + bw * (ks.index("470000") + 0.8) if "470000" in ks else None
    if gx:
        out.append('<line x1="%.1f" x2="%.1f" y1="10" y2="%d" class="cut"/>' % (gx, gx, h))
        out.append('<text x="%.1f" y="14" class="lab l">game code ←  → static libs (D3DX8, libpng, zlib, CRT)</text>' % gx)
    out.append('<text x="%d" y="%d" class="lab">VA (×64 KB)</text></svg>' % (w // 2, h + 36))
    return "\n".join(out)


REPO = "https://github.com/Francesco149/chantelise-foss"
CSS = """
body{margin:0;background:#d4d0c8;font:12px/1.45 Verdana,Tahoma,Geneva,sans-serif;color:#000}
#wrap{width:1200px;margin:10px auto;background:#fff;border:1px solid #808080}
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
table.shots{border-collapse:collapse}table.shots td{border:1px solid #a0a0a0;padding:3px;width:320px;vertical-align:top;font-size:10px}
table.shots img{display:block;width:320px;height:240px;border:0}
.dim{color:#666}.small{font-size:10px}code,tt{font:11px 'Courier New',monospace;background:#f2f2f2}
ul{margin:4px 0 4px 18px;padding:0}li{margin:1px 0}
.chart{width:100%;max-height:300px;border:1px solid #a0a0a0;background:#fafafa}.chart .bg{fill:#e0e0e0}.chart .ex{fill:#006000}
.chart .fz{fill:#80c040}.chart .lab{font:9px Verdana,sans-serif;text-anchor:middle;fill:#333}.chart .lab.l{text-anchor:start}
.chart .cut{stroke:#c00000;stroke-dasharray:3 2}
.legend span{display:inline-block;width:10px;height:10px;border:1px solid #666;vertical-align:middle}
.legend .ex{background:#006000}.legend .fz{background:#80c040}.legend .bg{background:#e0e0e0}
#foot{border-top:1px solid #808080;background:#eeeee6;padding:4px 10px;font-size:10px;color:#444}
"""


def render():
    ov = load("overlap.json", None)
    ms = load("milestones.json", [])
    legs = load("legs.json", [])
    shots = load("shots.json", [])
    status = load("status.json", [])
    e = html.escape
    doc = lambda path, label=None: '<a href="%s/blob/master/%s">%s</a>' % (REPO, path, e(label or path))
    updated = max([m["date"] for m in ms] + [l["date"] for l in legs] or ["?"])
    total = legs[-1]["end"] if legs else 0
    P = []
    P.append("""<h2><a name="what"></a>What is this?</h2>
<p><b>chantelise-foss</b> is an open-source C reimplementation, in progress, of the engine of <i>Chantelise &mdash; A Tale
of Two Sisters</i> (EasyGameStation 2009; English release by Carpe Fulgur 2011, Steam). The goal is a drop-in
replacement for <tt>chantelise.exe</tt> that behaves like the original <b>frame for frame</b>, reads the game data from
your own copy, and is fully documented. It is a preservation and reverse-engineering project. It ships no game assets
and no decompiled code. Chantelise runs on the same engine as <i>Recettear</i>, so it builds on the sibling project
<a href="https://github.com/Francesco149/openrecet">openrecet</a>.</p>
<div class="warn"><b class="t">EARLY STATE &mdash; NOTHING PLAYABLE.</b> As of %s the project is in <b>Phase 0</b> (the verification
foundation). <b>None of the game is reimplemented yet.</b> There is nothing to download or run as a player. So far
the work is (1) a harness that runs the <i>original</i> exe deterministically inside our own process, (2) tools that let AI
agents play the original inside that harness, and (3) recorded, re-verified playthroughs that the port will have to
reproduce exactly. Everything shown on this page is the <i>original game</i> running under our harness, not our code.</div>
""" % e(updated))
    P.append("<h2><a name=\"status\"></a>Status by component</h2><table class=\"d\"><tr><th>component</th><th>state</th><th>notes</th></tr>")
    for name, st, note in status:
        cls = "ok" if st in ("done", "working", "Chapter 1") else "no" if st in ("no", "not started", "0 functions") else "mid"
        P.append("<tr><td>%s</td><td class=\"%s\"><b>%s</b></td><td>%s</td></tr>" % (e(name), cls, e(st), e(note)))
    P.append("</table>")
    P.append("""<h2><a name="shots"></a>Screenshots (original game, agent-driven, inside rhost)</h2>
<p class="small dim">Frames rendered from the recorded agent runs (real Direct3D 8 on the reference Windows machine),
downscaled to 320&times;240 JPEG for documentation. The game and its art &copy; EasyGameStation / Carpe Fulgur.</p>
<table class="shots">""")
    for k in range(0, len(shots), 3):
        P.append("<tr>" + "".join("<td><img src=\"img/%s\" alt=\"%s\"><b>%s</b> &mdash; %s</td>" % (e(f), e(c), e(t), e(c))
                                   for f, t, c in shots[k:k + 3]) + "</tr>")
    P.append("</table>")
    P.append("""<h2><a name="legs"></a>The agent campaign</h2>
<p>Agents (Claude Code subagents) play the original game through <tt>rd</tt>, following routes taken from the guides.
Each <b>leg</b> starts from the previous leg's end state and has a task file of ordered goals written over named game state
(e.g. <tt>map == 7 and boss_live == 2</tt>). A leg is accepted when <tt>rd check</tt> passes and a fresh replay of the
inputs ends in the same state hash as the live session. It is then filed as a regression scenario that the port must
reproduce. Total so far: <b>%s frames</b> (&asymp; %.0f min at 60 fps).</p>
<table class="d"><tr><th>leg</th><th>route</th><th>frames</th><th>goals</th><th>scenario</th><th>date</th></tr>""" % (f"{total:,}", total / 3600))
    for l in legs:
        P.append("<tr><td>%s</td><td>%s</td><td>%s&ndash;%s</td><td>%d</td><td>%s</td><td>%s</td></tr>" % (
            e(l["leg"]), e(l["title"]), f"{l['start']:,}", f"{l['end']:,}", l["steps"],
            doc("tests/scenarios/%s/trace.jsonl" % l["scenario"], l["scenario"]), e(l["date"])))
    P.append("</table><p class=\"small\">Next: fix navigation on winding maps in the driver, then leg 4 (Chapter 2 town &rarr; Ignan Ruins).</p>")
    P.append("""<h2><a name="how"></a>How verification works</h2>
<ul>
<li><b>rhost</b>: the user's own <tt>chantelise.exe</tt> (unpacked) is loaded and run <b>inside our process</b>. One virtual
clock tick per Present, scripted DirectInput 8, silent DirectSound, fixed heap / handles / stack, hermetic files, pinned CPUID
and display modes. Same save + same input &rArr; same game-state hash.</li>
<li><b>Headless devices</b>: fake D3D8 / DSound that answer like the reference adapter. Windows real devices, Windows
headless and wine headless all end in the same state hash on every scenario.</li>
<li><b>Corpus gate</b>: for every scenario, on 4 host/device kinds, the end state plus a series of state hashes and framebuffer
hashes every 600 frames. Any change to the harness or (later) the port has to keep them.</li>
<li><b>Porting loop</b> (from Phase 0.9): read the function, write the C port with retail data layouts, run it <i>beside</i>
the original on every call (shadow) and <i>instead of</i> it (replace: same end state, same pixels). Each port commit
carries an evidence line.</li>
<li><b>Standalone</b> (the product): the exe's <tt>.text</tt> replaced by INT3, only the data sections of your copy used,
every executed instruction ours, gated by the same corpus.</li>
</ul>""")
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
    if ov:
        pct = lambda a, b: 100.0 * a / max(b, 1)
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
    P.append("""<h2><a name="road"></a>Roadmap (Phase 0)</h2>
<table class="d"><tr><th>#</th><th>item</th><th>state</th></tr>
<tr><td>0.1&ndash;0.3</td><td>repo, exe identity + unpack, IDA export + crosswalk</td><td class="ok">done</td></tr>
<tr><td>0.4</td><td>archive reader verified against the exe's</td><td class="mid">extractor reads all 952 entries; port reader pending</td></tr>
<tr><td>0.5&ndash;0.7</td><td>knowledge pack, rhost fork, headless devices, savestates, rd</td><td class="ok">done</td></tr>
<tr><td>0.8</td><td>gates: state-hash series, fb-hash, per-scenario volatile, corpus bless/check</td><td class="mid">corpus works; hookbisect, undef record/feed pending</td></tr>
<tr><td>0.9</td><td>retail data bindings, sysapi, call gates, first replace hook</td><td class="no">next after the driver work</td></tr>
<tr><td>0.10</td><td>standalone skeleton, survey, prover</td><td class="no">not started</td></tr>
<tr><td>0.11</td><td>game knowledge base + agent legs</td><td class="ok">Chapter 1 done</td></tr>
<tr><td>0.12</td><td>CI, this page</td><td class="mid">page live; CI pending</td></tr>
</table>""")
    P.append("<h2><a name=\"log\"></a>Timeline</h2><table class=\"d\"><tr><th>date</th><th>what</th></tr>" + "".join(
        "<tr><td>%s</td><td><b>%s</b> &mdash; %s</td></tr>" % (e(m["date"]), e(m["title"]), e(m["text"])) for m in reversed(ms)) + "</table>")
    P.append("""<h2><a name="legal"></a>Legal / FAQ</h2>
<ul>
<li><b>Can I play Chantelise with this?</b> No, not yet (see status). When it exists, you will need your own copy of the game.</li>
<li><b>What is in the repo?</b> Our code (MIT), docs, and input recordings (button masks per frame) of the agent runs. No
game assets, no decompiled code, no saves, no crosswalk tables derived from the binaries.</li>
<li><b>Who writes it?</b> AI agents (Claude) under the owner's direction, with the methodology carried over from
openrecet, OpenSummoners and DioramaEngine. Commits carry the model name.</li>
<li>Chantelise &copy; EasyGameStation; English release &copy; Carpe Fulgur. Not affiliated with either.</li>
</ul>""")
    nav = "".join('<a href="#%s">%s</a>' % (a, t) for a, t in (
        ("what", "What is this?"), ("status", "Status"), ("shots", "Screenshots"), ("legs", "Agent campaign"),
        ("how", "Verification"), ("found", "Findings"), ("overlap", "Engine overlap"), ("road", "Roadmap"),
        ("log", "Timeline"), ("legal", "Legal / FAQ")))
    docs = "".join("<a href=\"%s/blob/master/%s\">%s</a>" % (REPO, f, t) for f, t in (
        ("README.md", "README"), ("docs/FRONT.md", "FRONT (open work)"), ("docs/PROGRESS.md", "PROGRESS"),
        ("docs/plans/phase0-foundation.md", "Phase 0 plan"), ("docs/findings/engine-overlap.md", "Engine overlap"),
        ("docs/game/walkthrough.md", "Walkthrough (agents)"), ("tools/drive/DRIVER.md", "rd driver card"),
        ("tools/rhost/README.md", "rhost")))
    page = """<!DOCTYPE html>
<html lang="en"><head><meta charset="utf-8"><title>chantelise-foss :: frame-accurate Chantelise engine reimplementation</title>
<style>%s</style></head><body><div id="wrap">
<div id="top"><h1>chantelise-foss</h1><span class="sub">an open-source, frame-accurate reimplementation of the
<i>Chantelise &mdash; A Tale of Two Sisters</i> engine &nbsp;::&nbsp; preservation / reverse engineering</span></div>
<div id="bar">last updated %s &nbsp;|&nbsp; phase 0 (foundation) &nbsp;|&nbsp; <b>not playable</b> &nbsp;|&nbsp;
<a href="%s">source on GitHub</a> &nbsp;|&nbsp; MIT (our code only)</div>
<table cellspacing="0" cellpadding="0" width="100%%"><tr><td class="nav"><b>this page</b>%s<b>docs</b>%s
<b>siblings</b><a href="https://github.com/Francesco149/openrecet">openrecet</a><a href="https://github.com/Francesco149/OpenSummoners">OpenSummoners</a><a href="https://github.com/Francesco149/DioramaEngine">DioramaEngine</a>
<b>numbers</b>functions: %s<br>Recettear twins: %s<br>ported: 0<br>scenarios: %d<br>agent frames: %s</td>
<td class="main">%s</td></tr></table>
<div id="foot">Generated by <tt>tools/showcase/build.py</tt> from committed data. No game data is hosted here apart from
small documentation screenshots of the original game.</div>
</div></body></html>
""" % (CSS, e(updated), REPO, nav, docs, f"{ov['chan_functions']:,}" if ov else "?", f"{ov['matched_functions']:,}" if ov else "?",
       len([d for d in os.listdir(os.path.join(ROOT, "tests", "scenarios")) if os.path.isdir(os.path.join(ROOT, "tests", "scenarios", d))]),
       f"{total:,}", "\n".join(P))
    open(os.path.join(SITE, "index.html"), "w").write(page)
    print("site/index.html: %d bytes" % len(page))


if __name__ == "__main__":
    ap = argparse.ArgumentParser()
    ap.add_argument("--refresh-overlap", action="store_true")
    a = ap.parse_args()
    os.makedirs(DATA, exist_ok=True)
    if a.refresh_overlap:
        refresh_overlap()
    render()
