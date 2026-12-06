# Game knowledge for drivers

Human-level knowledge for agents driving retail `chantelise.exe` (Carpe Fulgur EN, Steam) under rhost with
keyboard / pad bits only. Goal: new game → full playthrough + every system exercised. NOT engine RE (that =
`docs/findings/`). Written BEFORE the first leg (OSS/DE lesson) from community guides, the game's own manual
and data, then corrected by every leg.

Every fact carries a source tag; untagged facts are not allowed; a guide fact is a lead until `[RD legNN]`
(confirmed in retail state by a driver; cite the leg). `UNVERIFIED` = single weak source; `CONFLICT` = sources
disagree (both given).

## Files
| file | what |
|---|---|
| `walkthrough.md` | route spine: Plains → Terran → Ignan → Aquan (as Elma) → Zephyran Ruins → Sealed Palace (3-wave finale) → ending → post-game; per-stage notes, town events per chapter, shop stock; **source table** |
| `bosses.md` | 7 bosses + Survival Dungeon bosses: where, weakness, attacks, strategy, hidden chest |
| `mechanics.md` | controls + harness bits, the sisters, combat, magic stones → 16 spells, HP / stats, items (`item.txt`), money, menus, modes; facts to verify |
| `side-content.md` | 40 secret treasures (per area, trigger + reward), fishing (fish per stage), collectibles, hidden stages, Survival Dungeon rewards |
| `exercise-checklist.md` | every system / screen / branch a leg campaign should hit, and where it first becomes reachable |

## Sources (full table: `walkthrough.md` §Sources, `side-content.md` header)
- Local ground truth: `[MAN]` the game's HTML manual (`$CHF_EPHE/game/chan_manual/`), `[DATA]` `extract/item.txt`,
  `fish.txt`, `chante.ini`, `[EXE]` strings of the unpacked exe, `[REPO]` our findings.
- Guides: `[LYNX]` lynx10 GameFAQs #62794 v0.7 (Wayback 2013; Plains..Zephyran), `[DEV]` Devastator's JP-v1 site
  (Wayback 2010; the only complete route; fan-translated names), Steam guides (`[NEO]` `[WUR]` `[C71]` `[FISH]`
  `[JILL]` `[CLAY]`), fandom wiki `[FAN]`.
- GameFAQs (2026-12-06): no live copy needed — the 2018 index lists lynx10 v0.7 and Lucy_Caboosey v2.0 as newest; both read
  from Wayback (`[LYNX]`, `[GUIDE:LUCY]` in side-content.md §1.9).
  *Hidden Treasure Guide* #62755 and vern.zimm *Zephyran Ruins Hidden Area* (laptop timeouts: retry); GamerFuzion
  (videos only), HG101 (maintenance).

## Conventions
- Names in EN as the Steam exe spells them (`[EXE]` stage names); [DEV]'s JP-translation names in brackets.
- Rhost state names for these facts: `tools/drive/vars.json`, `docs/findings/field-state.md`.
