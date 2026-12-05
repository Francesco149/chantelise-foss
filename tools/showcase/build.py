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
  legs.json        [{"leg", "title", "frames", "date", "img"?}] — the agent campaign (empty until leg 1)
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


def render():
    ov = load("overlap.json", None)
    ms = load("milestones.json", [])
    legs = load("legs.json", [])
    e = html.escape
    parts = []
    if ov:
        pct = lambda a, b: 100.0 * a / max(b, 1)
        parts.append("""<section><h2>One engine, two games</h2>
<p>Chantelise (2009) is built on the same EasyGameStation engine as Recettear (2007). Both exes were
exported by the same IDA pipeline and matched function by function. <b>%d</b> of Chantelise's functions
have a Recettear twin (%.0f %% of all code bytes). The statically linked libraries match almost
completely; in the game code, <b>%.1f %%</b> of the bytes are byte-identical and <b>%.1f %%</b> have a
twin once codegen differences are allowed for. The rest is Chantelise's own action-RPG half.</p>
%s
<p class="legend"><span class="ex"></span> identical code &nbsp; <span class="fz"></span> same function, different codegen
&nbsp; <span class="bg"></span> no Recettear twin</p></section>""" % (
            ov["matched_functions"], pct(ov["matched_bytes"], ov["all_bytes"]),
            pct(ov["game_exact_bytes"], ov["game_bytes"]),
            pct(ov["game_exact_bytes"] + ov["game_fuzzy_bytes"], ov["game_bytes"]),
            bar_svg(ov["buckets"])))
    parts.append("<section><h2>The agent campaign</h2>")
    if legs:
        parts.append("<ol class='legs'>" + "".join(
            "<li><b>%s</b> %s <span class='dim'>(%s frames, %s)</span>%s</li>" % (
                e(str(l["leg"])), e(l["title"]), e(str(l.get("frames", "?"))), e(l.get("date", "")),
                ("<br><img src='%s' alt='%s'>" % (e(l["img"]), e(l["title"]))) if l.get("img") else "")
            for l in legs) + "</ol>")
    else:
        parts.append("<p>Not started. Agents will play the game from a fresh save inside the verification "
                     "host, leg by leg; every leg becomes a test the port must pass frame for frame.</p>")
    parts.append("</section><section><h2>Timeline</h2><ul class='tl'>" + "".join(
        "<li><span class='dim'>%s</span> <b>%s</b> — %s</li>" % (e(m["date"]), e(m["title"]), e(m["text"]))
        for m in reversed(ms)) + "</ul></section>")
    page = """<!doctype html><html lang="en"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>chantelise-foss — a frame-accurate Chantelise engine</title>
<style>
body{font:16px/1.55 system-ui,sans-serif;max-width:860px;margin:2em auto;padding:0 1em;color:#1d1d24;background:#fbfaf7}
h1{font-size:1.9em;margin-bottom:.2em}h2{margin-top:2em;border-bottom:2px solid #e3dccb}
.dim{color:#777}.chart{width:100%%;height:auto}.chart .bg{fill:#ece7da}.chart .ex{fill:#3d7a3a}.chart .fz{fill:#9ccf6a}
.chart .lab{font-size:10px;text-anchor:middle;fill:#555}.chart .lab.l{text-anchor:start}.chart .cut{stroke:#b33;stroke-dasharray:4 3}
.legend span{display:inline-block;width:12px;height:12px;vertical-align:middle}.legend .ex{background:#3d7a3a}
.legend .fz{background:#9ccf6a}.legend .bg{background:#ece7da}img{max-width:100%%;border-radius:4px}
.tl li,.legs li{margin:.4em 0}code{background:#eee;padding:0 .2em}
</style></head><body>
<h1>chantelise-foss</h1>
<p class="dim">An open-source, frame-accurate, documented drop-in replacement for <i>Chantelise — A Tale of
Two Sisters</i> (EasyGameStation / Carpe Fulgur). You bring your own copy of the game; we ship no game
data. Every function will be verified against the original running inside our host on identical input.</p>
%s
<footer class="dim"><p>Sibling projects: <a href="https://github.com/Francesco149/openrecet">openrecet</a>
(Recettear, same engine), <a href="https://github.com/Francesco149/DioramaEngine">DioramaEngine</a>,
<a href="https://github.com/Francesco149/OpenSummoners">OpenSummoners</a>. MIT licensed (our code only).</p></footer>
</body></html>
""" % "\n".join(parts)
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
