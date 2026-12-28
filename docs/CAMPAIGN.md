# Campaign and look: plan (2026-11-26)

Owner's choice: all three looks and all three campaign shapes, combined. The
game is a DOS program for a 486 (640x480, 256 colours, VESA).

## The three looks, each with its own job

| Look | Where it is used |
|---|---|
| Night shop diorama | Between jobs: the shop at night, rain on the window, the set on the bench the only light. The week, the customer and what they say. |
| Service manual | Every new technique arrives as a mentor's page in the style of a 1980s service manual: blueprint ground, linework diagram, numbered steps. |
| Workbench close-up | The job itself: the set from behind, tools picked up, a zoom on the phosphor that shows real dot or stripe structure. |

## The three campaign shapes, combined

1. **A year in the shop**, from 1982: the spine. Weeks run in order, faults
   arrive in the order a trainee meets them.
2. **Chapters** inside the year: each chapter is one skill, taught by short
   games about its principles, practised on several sets, then checked by a mixed exam set.
3. **Open shop** after the last chapter: sets arrive at random, you choose
   which to take and buy tools and parts with what you earn.

| Chapter | Steps | Skill | Science and technique it must get right |
|---|---|---|---|
| 1 Geometry | 4 | Centre, tilt, pincushion, width, height | Centre before size; yoke rotation |
| 2 Picture | 2 | Focus, black level | Focus at normal brightness; PLUGE |
| 3 Purity | 3 | Degauss, purity rings | Degauss first; judge on a red field; only sideways landing matters with stripes |
| 4 Static convergence | 3 | 4-pole, 6-pole | Centre only; green fixed; red and blue together, then magenta on green |
| 5 Dynamic convergence | 2 | Strips | Edges after centre; one strip at the nearest place |
| 6 The chassis | 6 | One bad part each: look, measure, replace or resolder, then trim | Look, power, halve it; safety and discharge; polarity, ratings, mica washer |
| 7 Hard cases | 4 | Faults that show as several symptoms, or several aged parts | B+ first; a victim may take a neighbour with it |
| The exam | 5 | Several faults and the settings they knocked out | The order of work; find the cause, not only the victim |

## Where each part is

| Part | Source | What it does |
|---|---|---|
| The year | `dos/src/game.c` | 29 tickets on a pegboard; each small screen shows the complaint, then colour bars once it is mended |
| People | `dos/src/people.c` | Customers, Ed, and what they say before and after each step; the end of the year |
| Small games | `dos/src/mini.c` | One principle each, about twenty seconds, before a job |
| Service manual | `dos/src/shop.c` | Ed's six pages, now read from the Handbook menu |
| Service bench | `dos/src/game.c`, `crt.c` | The alignment jobs. B goes behind the set, Z puts a loupe on the glass, X is the microscope |
| Workbench close-up | `dos/src/closeup.c` | The set from behind with the right tool on the right part; the phosphor stripes and where the beams land |
| The chassis | `dos/src/chassis.c` | Thirteen sets repaired on the parts of the board |
| Open shop | `dos/src/openshop.c` | Days, customers, tools, takings, after the year |
| Pictures | `dos/src/scenes.c`, `tools/render_scenes.py` | Ray-traced backgrounds with their own palettes |
| Music | `dos/src/snd.c`, `tools/gen_song.py` | A song for the title, the bench, the shop and the faults |

## The board: what is known and what is not

The chassis is invented (its part numbers belong to no real set). Its
arrangement follows open-frame colour monitors of about 1981. All positions are
in the table `nd[]` in `dos/src/chassis.c`.

| Placement | Basis |
|---|---|
| Output transistor bolted to the metal frame beside the flyback | Reported for the Electrohome G07 ([forum thread](https://forums.arcade-museum.com/threads/need-help-identifying-a-part-on-a-monitor-chassis.84628/) and related search results) |
| B+ regulator transistor bolted to the other side of the frame | The same |
| Width coil toward the front, in front of the flyback; brittle | The same |
| B+ of about 120 V, set with a preset | Listed for the G07; other models of the period use 123 to 130 V ([list](https://www.arcadepartsandrepair.com/tech-help/monitor-b-settings/)) |
| Red, green and blue drives and cutoffs on the neck board; focus on the flyback | General practice; not checked against a manual |
| Everything else: vertical stage, filter, bridge and fuse, sync chip, presets along the rear edge | Plausible, **not confirmed**. Real models differ from each other here |

The first three rows come from search results that quote service manuals and
repair threads. The manuals themselves have not been read. Voltages, resistances
and failure patterns are typical values, not those of one model.

## Checking it without DOS

`tools/host/run.sh OUTDIR "KEYS" -- FILES` compiles the game's own C with gcc
behind a thin layer with no hardware, runs a key script with the address
sanitiser on, and saves screens as PNG. It checks screens and logic, not speed
or sound. Speed is checked with `CONVERGE /BENCH` in a DOS emulator.

`tools/host/t_solve.c` solves all thirteen chassis jobs by walking to each bad
part with the arrow keys, and checks that every part can be reached from every
other. `tools/host/t_mini.c` runs the small games.
