# Charge! Convergence, DOS edition

`CONVERGE.EXE` is a real-mode-launched, 32-bit protected-mode DOS program for a
486-class PC. It is both a game and a tool for learning to calibrate a CRT.

| Needs | Detail |
|---|---|
| CPU | 386 or better; written for a 486. Integer math only, so a 486SX works |
| Memory | 4 MB |
| Video | SVGA card with a VESA BIOS, 640x480 in 256 colours (VBE 1.2 bank switching or VBE 2.0 linear frame buffer) |
| Sound | AdLib (OPL2) music and effects; Sound Blaster digitised effects; PC speaker if neither |
| DOS | MS-DOS 5 or later, or compatible. One file: the CauseWay DOS extender is bound into the EXE |

Set `BLASTER` (for example `SET BLASTER=A220 I5 D1`) for Sound Blaster effects;
the card is not touched without it. Cards with no VESA BIOS need their VESA
driver (or UNIVBE) loaded first.

Switches: `/BANK` (force bank switching), `/NOSOUND`, `/NOSB`, `/NOADLIB`,
`/BENCH` (print how long each screen takes to draw, then exit).

## What is in it

**The year 1982.** You are the apprentice in Ed's repair shop. Twenty-nine
tickets hang on a pegboard, in eight chapters: geometry, picture, purity,
static convergence, dynamic convergence, the chassis, hard cases, and the exam. The small screen
on each ticket shows the complaint; once the set is mended it shows colour
bars. A customer brings each set in, Ed says what to look for, and most jobs
open with a short game about the one principle they stand on. ESC skips it.

**The service bench** (sixteen alignment jobs). The customer's monitor, with
only the controls the job needs. Four ways to look at it:

| Key | View |
|---|---|
| (start) | The face, with a crosshatch, dots, red field, white field or PLUGE pattern (F1 to F5) |
| B | Behind the set: the right tool on the part you are turning, the picture in a mirror |
| Z | A loupe on the glass, moved with 8 2 4 6 |
| X | That place under a microscope: the phosphor stripes, the slots of the mask, and where each beam lands |

Up and Down choose a control, Left and Right turn it, D degausses, H hints,
Enter ships the set.

**The chassis** (thirteen sets). The repair is done on the parts themselves, on
a board seen from above, with the picture live in a small mirror. Arrow keys
move from part to part.

| Key | What it does |
|---|---|
| Enter | Look at the part close up, or put the trimmer in an adjustment and turn it with Left and Right |
| M, O | Measure the part: volts with the power on, ohms with it off; O swaps meter and oscilloscope |
| R | Replace it: unsolder each leg, choose the right spare, fit it the right way round, solder it in |
| S | Resolder its joints |
| F | Turn the board over and look at the solder side (left and right change places) |
| Tab | Main board, neck board, and on some sets the yoke and rings |
| P, C | Mains switch; discharge the tube |
| Space | Lean round and look at the whole screen, with the hand still on the control |
| H, D | A hint from Ed; degauss |

The later sets have up to four bad parts and the adjustments that go with them.
The order matters: parts, B+, size and centre, purity, convergence.

**The small games** (eighteen). Under Handbook in the main menu, together with
Ed's notes.

**The open shop.** After the year the shop is yours: sets come in at random,
and what you earn buys tools, parts and help.

Three levels, set in Setup: Apprentice (pass lamps), Journeyman (press I to
inspect, at a cost), Master (no lamps). Progress is saved in `CONVERGE.SAV`;
saves from older versions are carried over.

**Free bench.** A random set of alignment faults.

**Test patterns for your monitor.** Twelve full-screen patterns for the real CRT
attached to the PC, at 640x480, 800x600 or 1024x768 where the card offers
them: crosshatch, dots, red, green, blue, white, black, colour bars, PLUGE and
grey steps, focus, geometry, high-voltage regulation. R, G and B switch each
gun. F1 shows what to look for and which control to use.

**Handbook.** Safety, the order of adjustment, purity and convergence, how to use
the patterns.

## Safety

The only things this program asks you to do to a real monitor are done from
outside the case. The rings, yoke and strips are inside, next to lethal
voltages; the game teaches what they do on a simulated set.

## What has been tested, and what has not

Tested in DOSBox-X 2024.03.01 (S3 SVGA, 486 core):

- Linear frame buffer and `/BANK` bank switching (the bank-switched picture was
  checked in the emulator window, `screens/banked_emulator_window.png`).
- No coprocessor (`fpu=false`), 4 MB, and a slow CPU setting.
- AdLib and Sound Blaster 16: a recording of the emulated card shows the music
  at the right pitches and the 60 Hz degauss sample playing through the DSP.
- A scripted run through the menus, a job, the report, the patterns and the handbook.

Not tested: a real 486, real SVGA cards, real sound cards. Things that most often
differ on real hardware: VESA BIOS quirks (try `/BANK`), a Sound Blaster on
DMA 3 or a high IRQ, and speed on an ISA video card (only changed parts of
the screen are redrawn, but a full-screen pattern change is a full copy).
There is no mouse support; the keyboard does everything.

## Building

Open Watcom v2 on any host:

    WATCOM=/path/to/openwatcom ./build.sh

`/AUTO:file` runs a key script and writes BMP screenshots (used for testing).
F12 saves a screenshot in most screens.

Sources: `src/vid.c` (VESA, palette, drawing, ROM font), `src/snd.c` (OPL2
sequencer, Sound Blaster, speaker), `src/crt.c` (the monitor model),
`src/game.c`, `src/patterns.c`, `src/text.c`, `src/sys.c`.

## Credit

Descended from *Charge!* by C. Anthony Ray, BYTE, December 1982.
