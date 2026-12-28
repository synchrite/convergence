# Charge! Convergence

A game and learning tool about aligning a colour CRT. **Inspired by the original
*Charge!* by C. Anthony Ray**, published in BYTE magazine in December 1982 as the
second-place winner of the BYTE Game Contest. In his game you steered one
electron past charged ions onto a target. Here there are three beams, the ions
have become magnets, and the target is a white dot on a phosphor screen.

This is a different game from the original, not a new version of it. The
original has its own repository and site; nothing here replaces it.

## What is in this repository

| Path | What it is | Runs on |
|---|---|---|
| `dos/CONVERGE.EXE` | **DOS edition.** A year as the apprentice in a TV repair shop in 1982: alignment jobs, repairs on the parts of the chassis, short games about the principles, and a shop of your own; plus a test-pattern generator for a real monitor | DOS, 486 class PC, SVGA, AdLib / Sound Blaster |
| `index.html` | **Main page.** The DOS edition running in a DOS emulator (js-dos), with links to the rest | Browser, served over http |
| `play/` | The emulator and the bundle it loads; see `play/README.md` | |
| `archive/` | Shelved games: the Convergence Bench and Inside the tube. Not linked from the site; see `archive/README.md` | Browser |
| `v2/index.html` | Physics lab: a beam steered by real electric and magnetic deflection, with lessons | Browser |
| `classic/index.html` | Charge! Phosphor: land 16 shots evenly on a phosphor wall | Browser |
| `original/` | The 1982 Applesoft BASIC listing running in an emulator, kept for reference | Browser |

## Documentation

| File | Covers |
|---|---|
| [`docs/INSTALL.md`](docs/INSTALL.md) | Requirements, installing, writing the DOS edition to a disk for a real PC, running in DOSBox, playing in a browser |
| [`docs/DEVELOPMENT.md`](docs/DEVELOPMENT.md) | How the games work, source layout, building, testing, design notes, known limits |
| [`CHANGELOG.md`](CHANGELOG.md) | Every change, in order |
| [`docs/REAL-CRT.md`](docs/REAL-CRT.md) | How the flat game maps to a real, three-dimensional tube |
| [`ROADMAP.md`](ROADMAP.md) | Where the project is going: CRT repair, electronics, fault tracing |
| [`docs/DESIGN.md`](docs/DESIGN.md) | Design specification: goals, core loop, curriculum, engagement, build order, open decisions |
| [`dos/README.md`](dos/README.md) | DOS edition: features, switches, what was tested |
| [`original/README.md`](original/README.md) | The 1982 listing: transcription notes and credit |

## Quick start

- **Browser:** open the site's main page; the DOS edition starts in an emulator. From a local copy, serve the folder over http (for example `python3 -m http.server`), since the emulator does not load from a `file://` address. The other pages open directly.
- **DOS:** copy `dos/CONVERGE.EXE` to the PC and run `CONVERGE`. See `docs/INSTALL.md`.

## Status

The DOS edition has been tested in the DOSBox-X emulator set up as a 486 with
an S3 SVGA card, AdLib and a Sound Blaster 16. It has not yet been run on a
real 486. Details are in `dos/README.md`.

## Credit and rights

- *Charge!* is by C. Anthony Ray, copyright 1982, published by BYTE Publications
  Inc. His listing in `original/` remains his work; no licence to it is granted
  here, and it will be removed if he or the publisher asks.
- Everything else in this repository is new work inspired by his game.
- DOS edition: built with Open Watcom v2; the CauseWay DOS extender (public
  domain) is bound into the EXE.

## Safety

A CRT monitor holds lethal voltages, even unplugged. The only things this
project asks you to do to a real monitor are done from outside the case. The
rings, yoke and strips are taught on a simulated set.
