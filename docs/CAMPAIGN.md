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
| 5 Dynamic convergence | 3 | Strips; yoke and wedges once | Edges after centre; one strip at the nearest place; the yoke only if a wedge is loose |
| 6 The chassis | 6 | One bad part each: look, measure, replace or resolder, then trim | Look, power, halve it; safety and discharge; polarity, ratings, mica washer |
| 7 Hard cases | 4 | Faults that show as several symptoms, or several aged parts | B+ first; a victim may take a neighbour with it |
| The exam | 5 | Several faults and the settings they knocked out | The order of work; find the cause, not only the victim |

## Where each part is

| Part | Source | What it does |
|---|---|---|
| The year | `dos/src/game.c` | 30 tickets on a pegboard; each small screen shows the complaint, then colour bars once it is mended |
| People | `dos/src/people.c` | Customers, Ed, and what they say before and after each step; the end of the year |
| Small games | `dos/src/mini.c` | One principle each, about twenty seconds, before a job |
| Service manual | `dos/src/shop.c` | Ed's six pages, now read from the Handbook menu |
| Service bench | `dos/src/game.c`, `crt.c` | The alignment jobs. B goes behind the set, Z puts a loupe on the glass, X is the microscope |
| Workbench close-up | `dos/src/closeup.c` | The set from behind with the right tool on the right part; the phosphor stripes and where the beams land |
| The chassis | `dos/src/chassis.c` | Thirteen sets repaired on the parts of the board |
| Open shop | `dos/src/openshop.c` | Days, customers, tools, takings, after the year |
| Pictures | `dos/src/scenes.c`, `tools/render_scenes.py` | Ray-traced backgrounds with their own palettes |
| Music | `dos/src/snd.c`, `tools/gen_song.py` | A song for the title, the bench, the shop and the faults |

## The board: where the layout comes from

The Chargemaster chassis is invented and has its own part numbers. Its parts sit
where the Electrohome G07 has them. Source: *Service and Operation Manual, G07
R.G.B. Colour Monitor, 13" and 19" versions*, May 1982
([PDF](https://www.thegeekpub.com/wp-content/uploads/2023/02/Electrohome-G07-13in-and-19in-Service-Manual.pdf)):
component layouts 00-18025-05 (main board) and 00-18025-06 (19 inch neck board),
the 19 inch schematic, and the parts list. Looking closely at a part in the game
names the G07 part it stands for. The table is `nd[]` in `dos/src/chassis.c`.

| Game | G07 | Game | G07 |
|---|---|---|---|
| F1, F2 | F902 (3 A), F901 (1.25 A) | R12 | FR401, 68 ohm fusible |
| BR1 | D901 to D904 | C10, C12, C13 | C412, C408, C411 |
| C1 | C904, 600 uF 200 V | Q5 | X401 and X402 |
| Q1, R2 | X04, R01 (220 ohm 25 W) | IC1 | IC501 |
| VR1 | R909 (B+ 120 V) | VR2, VR3, VR4 | R422, R408, R504 |
| Q3, T2, Q4 | X501, T501, X01 | Q9, Q8, Q7 | X101 blue, X103 green, X102 red |
| C8 | C512 to C514, C531, C532 | R9, R8, R7 | R116, R118, R117 |
| T3, L1 | T502, L503 | VR7, VR8, VR9 | R114, R115, R113 |

The symptoms and first checks were compared with the
[G07 repair flowchart](https://www.thegeekpub.com/wp-content/uploads/2023/02/G07-Flowchart.pdf)
(The Geek Pub): F901 blown and a shorted X01, F902 blown and shorted rectifiers,
FR401 open and no vertical scan, T501 and dry joints when there is B+ but no
horizontal output, the colour transistors on the neck board.

Differences and open points:

- Parts bolted to the frame (Q1, R2, Q4, focus) are not on the layout drawings.
  Which side they are on follows the photograph and repair threads; how far
  along the frame is a guess.
- The solder side shows simplified tracks, not the real ones.
- The G07 sets horizontal and vertical centring with three-position tabs. The
  game uses presets there. V. linearity and the red and green drives are left
  out of the jobs.
- Resistances, waveforms and most voltages are typical values. From the manual:
  B+ 120 V, 160 V on the main filter is from the flowchart, 180 V for the neck
  board, part values as listed.
- Edge convergence: the manual tilts the yoke and fixes it with three rubber
  wedges. The game uses strips for this, except in one job (see below).

## Rule: repairs as they can be done in the field

Owner's direction, 2026-12-29. A job in the game asks only for what a technician
can reasonably do at a bench or in a customer's home. Factory set-up steps are
taught only where a real fault calls for them.

- **Edges: strips are the normal cure.** On a sound set the wedges are glued, and
  moving the yoke disturbs purity and the centre as well.
- **The yoke is tilted in one job only**, "The Loose Wedge", where a wedge has
  dropped out and the yoke has sagged. The effect on the picture follows figures
  8 and 9 of the [Wells-Gardner K4900 manual](https://www.thegeekpub.com/wp-content/uploads/2023/02/Wells-Gardner-K4900-Service-Manual.pdf)
  and 9 and 10 of the G07 manual: up or down makes red and blue cross, sideways
  makes one picture larger than the other. The job is simplified: it does not
  ask for purity and the centre to be checked again afterwards, which a
  technician would do.
- That strips are preferred in the field is general trade practice. The two
  manuals describe wedges only and do not mention strips.
- The flyback is never replaced: the game says it costs more than the set.

## Checking it without DOS

`tools/host/run.sh OUTDIR "KEYS" -- FILES` compiles the game's own C with gcc
behind a thin layer with no hardware, runs a key script with the address
sanitiser on, and saves screens as PNG. It checks screens and logic, not speed
or sound. Speed is checked with `CONVERGE /BENCH` in a DOS emulator.

`tools/host/t_solve.c` solves all thirteen chassis jobs by walking to each bad
part with the arrow keys, and checks that every part can be reached from every
other. `tools/host/t_mini.c` runs the small games.
