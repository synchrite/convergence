#!/usr/bin/env python3
"""Write dos/src/song.h: the music and the drum sounds of the DOS edition.

The tune is the electro groove of the earlier browser game (archive/inside-the-tube), note for note, in E minor:
chords Em7 Em7 C D, two bass lines, a sparse melody with an echo that comes in four bars out of sixteen, and an
arpeggio. The four songs are arrangements of it. Voices there were pairs of sine waves, which is what an AdLib
channel is, so their settings are converted, not imitated (see fm() below). The drums are the same recipes, worked
out here as 8-bit samples for the Sound Blaster.

Sixteen steps to the bar, four bars to a section. A section is nine track numbers and a kit.
Tracks: 0 bass, 1 2 6 chord, 3 melody, 4 arpeggio, 5 drums, 7 sub bass, 8 echo of the melody.
Note step: 0 hold, 1 off, else MIDI note, +128 accent. Drum step: 16 kick, 8 snare, 4 tom, 1 hat (+32 soft, +64 open), 128 soft snare."""
import math, pathlib
import numpy as np
ROOTS = [40, 40, 36, 38]
_ = None
BASS_A = [0,_,_,0,_,12,_,0,_,10,_,0,_,_,7,10]
BASS_B = [0,_,12,_,0,_,10,12,_,0,_,7,_,10,12,_]
CH = [[52,55,59,62],[52,55,59,62],[52,55,60,64],[54,57,62,66]]
STAB = [0,0,1,0,0,1,0,0,0,0,1,0,0,1,0,1]
MEL = [[(0,71,4),(6,76,2),(8,75,6)],[(0,76,3),(4,79,2),(8,78,6)],[(0,76,4),(6,72,2),(8,71,6)],[(0,69,4),(6,66,2),(10,72,5)]]
ARP = [0,1,2,3,4,3,2,1,0,1,2,4,5,4,2,1]
KICK, SNARE, TOM, HAT, SOFT, OPEN, GHOST = 16, 8, 4, 1, 32, 64, 128

def empty(): return [0] * 64
def put(t, at, n, ln):
    """note n at step at for ln steps, stopping before the next one"""
    if at < 64:
        t[at] = n
        e = at + ln
        if e < 64 and t[e] == 0: t[e] = 1
def quiet():
    t = empty(); t[0] = 1; return t
def bass(line, up=0, only=None):
    t = quiet()
    for b in range(4):
        for s in range(16):
            if line[s] is not None and (only is None or s in only): t[b*16+s] = ROOTS[b] + line[s] + up + (128 if s == 0 else 0)
    return t
def sub(line):
    t = quiet()
    for b in range(4):
        for s in range(16):
            if s % 8 == 0: t[b*16+s] = max(28, ROOTS[b] - 12) + 128
            elif line[s] is not None and s % 2: t[b*16+s] = max(28, ROOTS[b] + line[s] - 12)
    return t
def held_bass(o=0):
    t = quiet()
    for b in range(4):
        r = ROOTS[b] + o
        t[b*16] = r + 128; t[b*16+7] = r; t[b*16+10] = r + 7; t[b*16+14] = r + (10 if b != 2 else 12)
    return t
def chords(hits, frm=0, up=12, ln=1):
    out = [quiet(), quiet(), quiet()]
    for b in range(4):
        for s in range(16):
            if b >= frm and hits[s]:
                for v in range(3): put(out[v], b*16+s, CH[b][v+1] + up, ln)
    return out
def melody(up=0, bars=(0,1,2,3)):
    m, e = quiet(), quiet()
    for b in bars:
        for at, n, ln in MEL[b]: put(m, b*16+at, n + up, ln)
        for at, n, ln in MEL[b]: put(e, b*16+at+3, n + up, max(1, ln*4//5))
    return m, e
def arp(shift=0, every=1, up=12):
    t = quiet()
    for b in range(4):
        tn = CH[b] + [x + 12 for x in CH[b]]
        for s in range(0, 16, every): t[b*16+s] = tn[ARP[(s + shift) & 15]] + up
    return t
def drums(kind, fill=False):
    t = empty()
    for b in range(4):
        for s in range(16):
            v = 0
            if kind == 'full':
                if s % 4 == 0 or (b == 3 and s == 14): v |= KICK
                if s in (4, 12): v |= SNARE
                v |= HAT | (OPEN if s % 4 == 2 else SOFT if s & 1 else 0)
            elif kind == 'light':
                if s in (0, 10) or (b == 3 and s == 7): v |= KICK
                if s in (4, 12): v |= SNARE | GHOST
                if s % 2 == 0: v |= HAT | SOFT
            elif kind == 'night':
                if s == 0 or (s == 10 and b & 1): v |= KICK
                if s == 8: v |= SNARE | GHOST
                if s in (0, 4, 6, 8, 12, 14): v |= HAT | SOFT
            elif kind == 'ticks':
                if s % 4 == 0: v |= HAT
                elif s % 4 == 2: v |= HAT | SOFT
            elif kind == 'pulse':
                if s in (0, 3, 8): v |= KICK
                if s == 12: v |= SNARE | GHOST
                if s % 2 == 0: v |= HAT | (SOFT if s % 4 else 0)
            if fill and b == 3 and s >= 12: v = (v & ~HAT) | SNARE | (TOM if s & 1 else 0) | (KICK if s == 12 else 0)
            t[b*16+s] = v
    return t

POOL, SECT, KITS, KN = [], [], [], {}
def tr(t):
    t = tuple(t)
    if t not in POOL: POOL.append(t)
    return POOL.index(t)
def sec(kit, b, s, c=None, m=None, a=None, d='full', fill=False):
    c = c or [quiet()] * 3; m = m or (quiet(), quiet())
    SECT.append([tr(b), tr(c[0]), tr(c[1]), tr(m[0]), tr(a or quiet()), tr(drums(d, fill)), tr(c[2]), tr(s), tr(m[1]), KN[kit]])
    return len(SECT) - 1

# ---------- instruments: ratio, modulation index, how far it closes, level in the mix, length ----------
INS, IN = [], {}
def rate(db_s):
    """AdLib decay setting for so many dB a second: setting 1 takes 39.3 s over 96 dB, each step halves it."""
    return max(1, min(13, round(1 + math.log2(39.28 * db_s / 96))))
def fm(name, cr, mr, index, idec, dur, fall=58, att=13, fb=0, hold=0, trem=0):
    """cr, mr: carrier and modulator multiples (0 = a half). Index is in radians: full modulator output is 4 pi."""
    tl = max(0, min(63, round(20 * math.log10(4 * math.pi / index) / 0.75)))
    dm, dc = rate(-20 * math.log10(idec) / dur), rate(fall / dur)
    if hold: v = [0x20 | mr, 0x20 | trem | cr, tl, att << 4 | dm, att << 4 | 2, 0x24, 0x26]
    else: v = [mr, trem | cr, tl, 15 << 4 | dm, att << 4 | dc, 0xF0 | dm, 0xF0 | dc]
    IN[name] = len(INS); INS.append(v + [fb << 1])
fm('bass', 1, 1, 4.2, .08, .255)
fm('sub', 1, 0, .6, .5, .42)
fm('mel', 1, 2, 1.1, .35, .8, 43, 11, trem=0x40)
fm('stab', 1, 2, 2.4, .25, .20, 45)
fm('lead', 1, 3, 1.6, .2, .20, 44)
fm('pad', 1, 1, 1.0, .5, 2.0, hold=1, att=6)
fm('ep', 1, 1, 1.5, .2, 1.4, 40, trem=0x80)
fm('mute', 1, 1, 2.2, .06, .20)
def db(v): return max(0, min(63, 4 + round(-20 * math.log10(v / .5) / .75)))
def kit(name, dr, *v):
    """voices in channel order 0 1 2 3 4 6 7 8: name and level (0.7 = as loud as the chip goes)"""
    KN[name] = len(KITS); KITS.append(([IN[x[0]] for x in v], [db(x[1]) for x in v], dr))
kit('title', 185, ('bass',.46), ('stab',.12), ('stab',.12), ('mel',.17), ('lead',.09), ('stab',.12), ('sub',.42), ('mel',.07))
kit('bench', 115, ('bass',.26), ('stab',.055), ('stab',.055), ('mel',.10), ('lead',.04), ('stab',.055), ('sub',.26), ('mel',.04))
kit('night', 100, ('sub',.34), ('pad',.055), ('pad',.055), ('mel',.17), ('ep',.05), ('pad',.055), ('sub',.22), ('mel',.08))
kit('hunt', 130, ('mute',.36), ('stab',.07), ('stab',.07), ('mel',.13), ('lead',.05), ('stab',.07), ('sub',.30), ('mel',.06))

T0 = sec('title', bass(BASS_A), sub(BASS_A), chords(STAB, 2))
T1 = sec('title', bass(BASS_A), sub(BASS_A), chords(STAB), fill=True)
T2 = sec('title', bass(BASS_B), sub(BASS_B), chords(STAB), melody())
T3 = sec('title', bass(BASS_B), sub(BASS_B), chords(STAB), None, arp(4), fill=True)
T4 = sec('title', bass(BASS_A), sub(BASS_A), chords(STAB), None, arp())
T5 = sec('title', bass(BASS_A), sub(BASS_A), chords(STAB), melody(), arp(), fill=True)
T6 = sec('title', held_bass(), sub([0]+[_]*15), chords([1]+[0]*7+[1]+[0]*7, 0, 12, 7), melody(), None, 'light')
T7 = sec('title', bass(BASS_B), sub(BASS_B), chords(STAB), melody(), arp(4), fill=True)
B0 = sec('bench', bass(BASS_A), sub(BASS_A), None, None, None, 'light')
B1 = sec('bench', bass(BASS_A), sub(BASS_A), chords(STAB), None, None, 'light')
B2 = sec('bench', bass(BASS_B), sub(BASS_B), chords(STAB), melody(), None, 'light')
B3 = sec('bench', bass(BASS_B), sub(BASS_B), chords(STAB), None, arp(4, 2), 'light')
W8 = [1]+[0]*15
N0 = sec('night', held_bass(), quiet(), chords(W8, 0, 0, 15), None, None, 'night')
N1 = sec('night', held_bass(), quiet(), chords(W8, 0, 0, 15), melody(), None, 'night')
N2 = sec('night', held_bass(), quiet(), chords(W8, 0, 0, 15), None, arp(0, 2, 12), 'night')
N3 = sec('night', held_bass(), quiet(), chords(W8, 0, 0, 15), melody(-12), arp(4, 4, 12), 'night')
H0 = sec('hunt', bass(BASS_A), quiet(), None, None, None, 'ticks')
H1 = sec('hunt', bass(BASS_A), sub(BASS_A), None, melody(-12), None, 'ticks')
H2 = sec('hunt', bass(BASS_B), sub(BASS_B), chords([0,0,1,0,0,0,0,0,0,0,1,0,0,0,0,0]), None, None, 'pulse')
H3 = sec('hunt', bass(BASS_B), sub(BASS_B), chords([0,0,1,0,0,0,0,0,0,0,1,0,0,0,0,0]), melody(), None, 'pulse')
H4 = sec('hunt', bass(BASS_A), sub(BASS_A), None, None, arp(0, 2, 0), 'pulse')
ORDER = {'title': ([T0,T1,T2,T3,T4,T5,T6,T7], 1), 'bench': ([B0,B1,B1,B2,B1,B3,B0,B1,B2,B3], 1),
         'shop': ([N0,N1,N2,N0,N3,N2], 1), 'fault': ([H0,H1,H2,H3,H4,H2,H0,H3], 1)}

# ---------- drums, 22222 samples a second, signed ----------
SR = 22222
rng = np.random.default_rng(7)
def tone(f0, f1, ratio, index, idec, vol, dur):
    n = int(dur * SR); t = np.arange(n) / SR; f = f0 * (f1 / f0) ** (t / dur)
    ph = 2 * np.pi * np.cumsum(f) / SR
    return vol * (.0006 / vol) ** (t / dur) * np.sin(ph + index * idec ** (t / dur) * np.sin(ph * ratio))
def hiss(dur, vol, hp):
    n = int(dur * SR); x = rng.uniform(-1, 1, n); f = np.fft.rfftfreq(n, 1 / SR); X = np.fft.rfft(x)
    return np.fft.irfft(X * (f**2 / (f**2 + hp**2)), n) * vol * (.0006 / vol) ** (np.arange(n) / n)
def mixd(*xs):
    n = max(map(len, xs)); o = np.zeros(n)
    for x in xs: o[:len(x)] += x
    return o
DR = {'kick': tone(150, 42, .5, 2.5, .02, .75, .20), 'snare': mixd(hiss(.16, .32, 1500), tone(190, 90, 1.4, 3, .05, .30, .09)),
      'hat': hiss(.035, .09, 6000), 'open': hiss(.09, .14, 6000), 'tom': tone(150, 80, 1.4, 3, .05, .30, .12)}

out = ['/* Generated by tools/gen_song.py. Do not edit. */', '#define SONG_STEPS 64', '#define NVOICE 8', '#define NINS %d' % len(INS),
       'static const u8 mus_inst[NINS][8] = {   /* mc cc ml mad cad msr csr fb */']
out += [' {' + ','.join('0x%02X' % v for v in i) + '},' for i in INS] + ['};', 'typedef struct { u8 in[NVOICE], att[NVOICE]; short dr; } Kit;', 'static const Kit song_kit[] = {']
out += [' {{%s},{%s},%d},' % (','.join(map(str, a)), ','.join(map(str, b)), d) for a, b, d in KITS] + ['};', 'static const u8 song_trk[%d][SONG_STEPS] = {' % len(POOL)]
out += [' {' + ','.join(map(str, t)) + '},' for t in POOL] + ['};', 'static const u8 song_sect[%d][10] = {' % len(SECT)]
out += [' {' + ','.join(map(str, s)) + '},' for s in SECT] + ['};']
for k, (o, l) in ORDER.items(): out += ['#define LOOP_%s %d' % (k.upper(), l), 'static const u8 order_%s[] = {%s};' % (k, ','.join(map(str, o)))]
tot = 0
for k, x in DR.items():
    v = np.clip(np.round(x * 127), -127, 127).astype(int); tot += len(v)
    out.append('static const signed char dr_%s[%d] = {' % (k, len(v))); out += ['  ' + ','.join(map(str, v[i:i+40])) + ',' for i in range(0, len(v), 40)]; out.append('};')
root = pathlib.Path(__file__).resolve().parent.parent
(root / 'dos/src/song.h').write_text('\n'.join(out) + '\n')
print('sections', len(SECT), 'tracks', len(POOL), 'drum bytes', tot, 'instruments', {k: ['%02X' % v for v in INS[i]] for k, i in IN.items()})
