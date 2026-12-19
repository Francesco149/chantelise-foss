# Exercise checklist — every system a leg campaign should hit

For the leg planner: tick a row when a filed `rd` trace (scenario / leg) exercises it; cite the leg. Where = the
first place it is reachable (sources: `walkthrough.md`, `mechanics.md`, `side-content.md`, `bosses.md`; tags there).
Coverage side trips belong in the leg where they first become reachable, not in a separate campaign.

## Title / system
| # | system | where | leg |
|---|---|---|---|
| T1 | title menu, slot picker, new game, prologue crawl (skip + full) | title | `title-newgame` |
| T2 | Options page (music / sfx / every value), commit save | title › Options | |
| T3 | Delete Saved Game yes / no | title, a used slot | |
| T4 | continue an existing save (slot byte paths 1 / 2 / other) | title, after the first save | |
| T5 | opening movie `chan_op.wmv` (title idle 3960 ticks) | title | |
| T6 | extras lists: staff roll, gallery, Jukebox / Sound Test (Music Box), Event Player | title, clear data / items | lists opened and scrolled, options, the delete question: `title-pages`; playing a track / an event, the credits: open |
| T7 | pause menu (every page: items, equip, status, story vs practice menu), Return to Title | field, `P` | every story-menu page: `pause-pages` (equipment, items + sort, the fish grid to its last row, spell list, options); Save: `leg-01-plains`; the practice menu and Return to Title: open |
| T8 | window menu (File › Return to Title / Exit; Display) | Win32 menu (posted command) | |

## Field / combat
| # | system | where | leg |
|---|---|---|---|
| F1 | move / camera-relative steering, jump, dash (move + attack + jump) | Plains Tutorial 1 | `leg-01-plains` |
| F2 | lock-on: tap, cycle targets, hold = camera behind; camera rotation buttons (0x200 / 0x400?) | Tutorial 1 | |
| F3 | sword combo, jump attack, power attack (charged, with a Crystal) | Tutorial 1; Crystal from Ch2 shop | |
| F4 | stone pickup (attack near a stone), stone bar order (last picked casts first), max stones held | Tutorial 2 | `leg-01-plains` (max held: open) |
| F5 | spells: 1/2/3/4 stones of each element (16), mixed modifiers, cancel by holding too long | Tutorial 2 → Ch3 (3) → 4 stones | 1- and 2-stone Fire: `leg-01-plains` |
| F6 | status effects: paralysis (bees, jellyfish), poison (green slime mist), knockdown | Ignan 1, Aquan 4, Zephyran 1 | |
| F7 | taking damage, HP bar, healing items, Heal spell (3 blue) | Plains → Ch3 | |
| F8 | death → game over → town respawn (ruin restarts at stage 1); money penalty? | any ruin | |
| F9 | stage clear rule (kill all → exit), stage transitions, ruin clear → town | Terran 1 | |
| F10 | hidden-chest triggers (each kind: break all torches, first kill, timed exit, lap, step platforms) | every ruin | |
| F11 | hidden 7th stage unlock + entry (Speed mode?) | after a ruin's 6 hidden chests | |
| F12 | boss part-breaking (arms, horns), boss stage hidden chest | every boss | |
| F13 | Winged Boots air-dash, Eskimo Shoes ice, Speedboots | Ignan 5, Zephyran 5, Terran 5 | |

## Town / economy
| # | system | where | leg |
|---|---|---|---|
| E1 | town free roam, NPC talk, story events per chapter | Ch1 town | arrival + meal event: `leg-01-plains` |
| E2 | Aira's shop: buy, sell, equip slots 2 → 3 → 4, multi-equip rules | Ch1 town; slots after bosses 1 / Ch4 | |
| E3 | Ferromin (max HP up), max-HP upgrade grid (`MAXHP%3d`, `field-state.md`) | Ch1 shop | |
| E4 | church priest hints (cost) | Ch2 | |
| E5 | Familiar Forest merchant | Ch2 map | |
| E6 | world map: every node, locked nodes | Ch1 → Ch5 | |
| E7 | saving (where / when allowed; Ch5 lock then unlock) | town | pause › Save in town: `leg-01-plains` |
| E8 | playing as Elma (3-stone cap, missable Aira / church scenes) | Ch3 | |
| E9 | fishing: rod from Plains fisherman, each water body, fish trade | Ch4+ | |

## Modes / end
| # | system | where | leg |
|---|---|---|---|
| M1 | Practice Mode per area (no plot advance), Full Tutorial / Tutorial 1–3 replays | map | |
| M2 | final 3-wave battle + scripted Attack prompt, ending, epilogue, staff roll | Sealed Palace | |
| M3 | post-clear save: shop reset, ending replay | after the ending | |
| M4 | Survival Dungeon 60 floors, boss floors, merchant | Ch5+ | |
| M5 | Familiar Forest stages + Reginald Drisby (all hidden chests) | post-game | |
| M6 | Speed mode / time trial, NG+ (if they exist: `side-content.md` UNVERIFIED) | post-game | |
