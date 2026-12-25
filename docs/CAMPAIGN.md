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
2. **Chapters** inside the year: each chapter is one skill, taught by a manual
   page, practised on several sets, then checked by a mixed exam set.
3. **Open shop** after the last chapter: sets arrive at random, you choose
   which to take and buy tools and parts with what you earn.

| Chapter | Steps | Skill | Science and technique it must get right |
|---|---|---|---|
| 1 Geometry | 4 | Centre, tilt, pincushion, width, height | Centre before size; yoke rotation |
| 2 Picture | 2 | Focus, black level | Focus at normal brightness; PLUGE |
| 3 Purity | 3 | Degauss, purity rings | Degauss first; judge on a red field; only sideways landing matters with stripes |
| 4 Static convergence | 3 | 4-pole, 6-pole | Centre only; green fixed; red and blue together, then magenta on green |
| 5 Dynamic convergence | 2 | Strips | Edges after centre; one strip at the nearest place |
| 6 Faults | 6 | Meter and oscilloscope | Look, power, halve it; loads; safety and discharge |
| The exam | 2 | Everything | The order of work |

## Where each part is

| Part | Source | What it does |
|---|---|---|
| The year | `dos/src/game.c` | 22 tickets on a pegboard; each small screen shows the complaint, then colour bars once it is mended |
| People | `dos/src/people.c` | Customers, Ed, and what they say before and after each step; the end of the year |
| Service manual | `dos/src/shop.c` | Ed's page at the start of each chapter |
| Service bench | `dos/src/game.c`, `crt.c` | The alignment jobs. B goes behind the set, Z puts a loupe on the glass, X is the microscope |
| Workbench close-up | `dos/src/closeup.c` | The set from behind with the right tool on the right part; the phosphor stripes and where the beams land |
| Fault finding | `dos/src/faults.c` | Six sick sets, a meter, a scope, a service sheet |
| Open shop | `dos/src/openshop.c` | Days, customers, tools, takings, after the year |
| Pictures | `dos/src/scenes.c`, `tools/render_scenes.py` | Ray-traced backgrounds with their own palettes |
| Music | `dos/src/snd.c`, `tools/gen_song.py` | A song for the title, the bench, the shop and the faults |

## Checking it without DOS

`tools/host/run.sh OUTDIR "KEYS" -- FILES` compiles the game's own C with gcc
behind a thin layer with no hardware, runs a key script with the address
sanitiser on, and saves screens as PNG. It checks screens and logic, not speed
or sound. Speed is checked with `CONVERGE /BENCH` in a DOS emulator.
