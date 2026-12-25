#!/usr/bin/env python3
"""Write dos/src/song.h: the music for the DOS edition, as tables the timer interrupt can play.

Sixteen steps to the bar, four bars to a section. A section names six tracks from a pool (equal tracks are
stored once) and a kit: the instrument and the level of each voice.
Tracks: 0 bass, 1 chord (upper), 2 chord (lower), 3 melody, 4 arpeggio, 5 drums (OPL2 rhythm voices).
A note step is 0 = hold, 1 = note off, else a MIDI note number; add 128 for an accent.
A drum step is a bit mask: BD 16, SD 8, TOM 4, CYM 2, HH 1; 32 and 64 choose the hi-hat (0 closed, 32 soft,
64 open, 96 brush), 128 makes the snare a soft ghost stroke.
Tempo and swing are in the songs table in snd.c. Check the result with tools/host/t_music.py."""
import pathlib
SEM = {'C': 0, 'D': 2, 'E': 4, 'F': 5, 'G': 7, 'A': 9, 'B': 11}
ACC = 128
def N(t):
    n = SEM[t[0]]; i = 1
    while t[i] in '#b': n += 1 if t[i] == '#' else -1; i += 1
    return n + (int(t[i:]) + 1) * 12
def tok(t):
    if t == '.': return 0
    if t == '-': return 1
    return N(t[:-1]) | ACC if t[-1] == '!' else N(t)
def bar(s, up=0):
    """A bar written as note names: '.' holds, '-' stops, '!' accents. up transposes it."""
    v = [tok(t) for t in s.split()]; assert len(v) == 16, (s, len(v))
    return [x + up if x > 1 else x for x in v]
def pat(p, m):
    """A bar written as sixteen characters: m gives the note for each letter, '=' holds, '.' is silence."""
    assert len(p) == 16, (p, len(p))
    out = []; on = True
    for ch in p:
        if ch == '.': out.append(1 if on else 0); on = False
        elif ch == '=': out.append(0)
        else: out.append(m[ch]); on = True
    return out
def bs(p, r, nx=None, q=3):
    """Bass bar on root r going to root nx. R r root, O o octave, digits are scale steps, a z b lead into nx."""
    nx = r if nx is None else nx
    low = lambda n: n + 12 if n < 35 else n          # nothing under B1: it would only be rumble
    return pat(p, {'R': r | ACC, 'r': r, 'O': r + 12 | ACC, 'o': r + 12, '2': r + 2, '3': r + q, '4': r + 5, '5': r + 7,
                   'd': r + 6, '6': r + 9, '7': r + 10, 'M': r + 11, 'a': low(nx - 1), 'z': low(nx - 2), 'b': nx + 1, 'n': nx})
def ch(p, c):
    """Chord bar: the same rhythm on both chord voices."""
    return [pat(p, {'x': n, 'X': n | ACC}) for n in c]
def ch2(p, c, d):
    """A bar with two chords: c for the first eight steps, d for the rest."""
    return [pat(p[:8] + p[8:].translate({120: 'y', 88: 'Y'}), {'x': m, 'X': m | ACC, 'y': n, 'Y': n | ACC}) for m, n in zip(c, d)]
def arp(p, ns):
    """Digits pick notes from the list."""
    return pat(p, {str(i): n for i, n in enumerate(ns)})
def dr(k, s, h, c='.' * 16, t='.' * 16):
    """Drum bar. Snare: x loud, g ghost. Hat: x closed, s soft, o open, b brush."""
    for q in (k, s, h, c, t): assert len(q) == 16, (q, len(q))
    return [(16 if k[i] == 'x' else 0) | {'x': 8, 'g': 136, '.': 0}[s[i]] | {'x': 1, 's': 33, 'o': 65, 'b': 97, '.': 0}[h[i]]
            | (2 if c[i] == 'x' else 0) | (4 if t[i] == 'x' else 0) for i in range(16)]
def ns(s): return [N(t) for t in s.split()]
O = '.' * 16
REST = bar('- . . . . . . . . . . . . . . .')
R4 = [REST] * 4

POOL = []; SECT = []; NAMES = []; KITS = []; KNAME = {}
def track(bars):
    t = tuple(x for b in bars for x in (bar(b) if isinstance(b, str) else b)); assert len(t) == 64
    if t not in POOL: POOL.append(t)
    return POOL.index(t)
def kit(name, ins, att, drum):
    KNAME[name] = len(KITS); KITS.append((ins, att, drum))
def sec(name, k, bass, chords, mel, ar, drums):
    """chords is a list of four (lower, upper) pairs of bars, or None."""
    lo = [c[0] for c in chords] if chords else R4; hi = [c[1] for c in chords] if chords else R4
    SECT.append([track(t) for t in (bass, hi, lo, mel or R4, ar or R4, drums)] + [KNAME[k]]); NAMES.append(name)
    return len(SECT) - 1

# ============================================================ TITLE: E minor, 112 bpm, electro groove
E2, F2, Fs2, G2, Ab2, A2, Bb2, B2 = 40, 41, 42, 43, 44, 45, 46, 47
B1, C2, Cs2, D2, Eb2 = 35, 36, 37, 38, 39
kit('groove', ['I_FATB', 'I_BRASS', 'I_BRASS', 'I_HOOK', 'I_PLUCK'], [3, 9, 10, 9, 11], 1)
kit('hook',   ['I_FATB', 'I_BRASS', 'I_BRASS', 'I_HOOK', 'I_PLUCK'], [2, 9, 10, 7, 10], 0)
kit('break',  ['I_ROUND', 'I_PAD', 'I_PAD', 'I_MEL', 'I_PLUCK'], [3, 3, 4, 4, 7], 5)
Em, A9, C7, B7, G6, CM, Am = [ns(s) for s in ('G3 D4', 'G3 C#4', 'Bb3 E4', 'A3 D#4', 'B3 E4', 'B3 E4', 'G3 C4')]
up = lambda c, n: [x + n for x in c]
K1, K2, K3, K4 = 'x..x......x.....', 'x.....x...x..x..', 'x..x..x...x.....', 'x...x...x...x...'
S1, S2, S3 = '....x.......x...', '....x..g.g..x...', '....x..g....x..g'
H1, H2, H3, H4 = 's.x.s.x.s.x.s.x.', 's.xss.xss.xss.os', 's.o.s.o.s.o.s.o.', 'xsosxsosxsosxsos'
CR = 'x...............'
FILL = dr('x..x..x.........', '....x..g..x.xxxx', 's.x.s.x.s.......', O, '.........x.x....')
FILL2 = dr('x.....x...x.....', '....x....g..x.xx', 's.o.s.o.s.s.....', O, '.............x..')
t_intro = sec('intro', 'groove',
    [bs('R==.......r=....', E2), bs('R==...r=......7.', E2), bs('R=.r......R=....', E2), bs('R=.r..O...R=.57.', E2)], None, None,
    [REST, arp('..........0...1.', ns('B4 D5')), REST, arp('..........0.1.2.', ns('B4 D5 F#5'))],
    [dr(K1, O, 's...s...s...s...'), dr(K1, O, 's.s.s.s.s.s.s.s.'), dr(K1, '............g...', 's.s.s.o.s.s.s.o.'), FILL2])
t_groove = sec('groove', 'groove',
    [bs('R=.r..O...R=.r7.', E2), bs('R=.r..O.7.R=.5.a', A2, E2), bs('R=.r.rO...Rr..o7', E2),
     'C2! . - C2 - . C3 - B1! . - B1 - B2 - D#3'], None, None, None,
    [dr(K1, S1, H1, CR), dr(K2, S1, H2), dr(K1, S3, H1), dr(K3, S2, H2)])
VB = [bs('R=.r..O...Rr.r7.', E2), bs('R=.r..O.7.R=.5za', A2, E2), bs('R=.rr.O...R=.7o.', E2),
      'C2! . - C2 - . C3! - B1! . - B1 A2 - B2 D#3']
t_verse = sec('verse', 'groove', VB,
    [ch('......X...x.....', Em), ch('..x...X......x..', A9), ch('......X...x..x..', Em),
     ch2('..x...X...X..x..', C7, B7)], None,
    [REST, REST, REST, arp('............3210', ns('B4 D#5 F#5 A5'))],
    [dr(K1, S1, H1, CR), dr(K2, S3, H2), dr(K1, S2, H1), FILL])
M_A = ['E5! . . G5 . . F#5 . D5 . E5 . . . . -', '- . . . B4 . D5 . E5! . . . D5 . B4 -',
       'E5! . . G5 . . A5 . B5! . . . A5 . G5 .', 'F#5! . . . . . - . D#5 . . . . . - .']
M_B = ['E5! . . G5 . . F#5 . D5 . E5 . . . B5 .', 'B5! . . A5 . . G5 . D5 . E5 . . - . .',
       'C6! . . B5 . . G5 . A5 . . . G5 . E5 .', 'F#5! . . . D#5 . . . E5! . . . . . - .']
M_C = ['E5! . . G5 . . F#5 . D5 . E5 . . . . -', '- . . . B4 . D5 . E5! . G5 . . . E5 -',
       'E5! . . G5 . . A5 . B5! . . . D6 . B5 .', 'A5! . . F#5 . . D#5 . F#5 . . . . . - .']
HP1, HP2 = '..x..x....X..x..', '..x..X....x.x...'
def hook_chords(u=0): return [ch(HP1, up(Em, u)), ch(HP2, up(G6, u)), ch(HP1, up(CM, u)), ch(HP2, up(B7, u))]
def hook_bass(u=0): return [bs('R=.rr.O.R=.r.r7.', E2 + u, G2 + u), bs('R=.r..O.R=.r.4za', G2 + u, C2 + 12 + u, 4)[:14] + [C2 + 2 + u, B1 + u],
                            bs('R=.rr.O.R=.r.5o.', C2 + u), bs('R=.r..O.R=.r.o3a', B1 + u, E2 + u, 4)]
HB = hook_bass()
t_hookA = sec('hook A', 'hook', HB, hook_chords(), M_A, None, [dr(K1, S1, H1, CR), dr(K2, S1, H2), dr(K1, S3, H1), dr(K3, S2, H2)])
HB2 = [bs('R=.rr.O.R=.r.r7.', E2, G2), bs('R=.r..O.R=.r.2.z', G2, A2, 4), bs('R=.rr.O.R=.r.o7.', A2),
       'B1! . - B1 - . B2 - E2! . - E2 - G2 - D3']
t_hookB = sec('hook B', 'hook', HB2,
    [ch(HP1, Em), ch(HP2, G6), ch(HP1, Am), ch2('..x..x....X.x...', B7, Em)], M_B, None,
    [dr(K1, S1, H2), dr(K2, S3, H1), dr(K1, S1, H2), FILL])
t_verse2 = sec('verse 2', 'groove',
    [bs('R=.r..O.o.R=.r7.', E2), bs('Rr...rO...R=.5.a', A2, E2), bs('R=.r.rO...R=.r.o', E2), 'C2! . - C2 C2 - G2 - B1! . - B1 - F#2 A2 D#3'],
    [ch('......X.........', Em), ch('..x...X.........', A9), ch('......X...x.....', Em),
     ch2('......X...X.....', C7, B7)], None,
    [arp('........0.1..2..', ns('B4 D5 F#5')), arp('....2..1..0.....', ns('E5 G5 B5')), arp('........0.1..3..', ns('B4 D5 F#5 G5')),
     arp('....0..1....2.3.', ns('G4 E5 F#5 A5'))],
    [dr(K3, S1, H3, CR), dr(K1, S2, H2), dr(K3, S1, H3), dr(K2, S3, H2)])
AH = [arp('0.2.1..2..1.0.2.', ns('G4 B4 D5')), arp('0..1..2...1.2.1.', ns('G4 B4 D5')), arp('0.2.1..2..1.0.2.', ns('G4 B4 E5')), arp('0..1..2...1.2.1.', ns('F#4 A4 B4'))]
t_hookC = sec('hook A, varied', 'hook', [HB[0], HB[1], bs('R=.r..O.R=.rr.5o', C2), HB[3]], hook_chords(), [REST, M_C[1], REST, M_C[3]], AH,
    [dr(K1, S1, H2, CR), dr(K2, S3, H2), dr(K1, S2, H2), FILL2])
Kp = [ns(s) for s in ('C4 G4', 'D4 A4', 'E4 B4', 'F#4 B4')]
HOLD = 'x=============..'
t_break1 = sec('break: arpeggio', 'break',
    [bs('R======.....r=..', A2), bs('R======...r=..5.', B1), bs('R======.....r=..', C2), bs('R======...r=5.o.', D2)],
    [ch(HOLD, c) for c in Kp], None,
    [arp('0123432101234321', ns('A4 C5 E5 G5 B5')), arp('0123432101234321', ns('B4 D5 F#5 A5 D6')),
     arp('0123432101234321', ns('E5 G5 B5 D6 E6')), arp('0123432103432343', ns('D5 F#5 A5 B5 E6'))],
    [dr('x.........x.....', '........x.......', 's...s...s...s...', CR), dr('x.........x.....', '........x.......', 's...s...s...s.s.'),
     dr('x.........x..x..', '........x.......', 's...s...s...s...'), dr('x.........x.....', '........x....g..', 's...s.s.s.s.s.s.')])
t_break2 = sec('break: melody', 'break',
    [bs('R==========.....', C2), bs('R==========...a.', B1, A2), bs('R==========.....', A2), bs('R======...r=..o.', B1)],
    [ch(HOLD, Kp[2]), ch(HOLD, Kp[1]), ch(HOLD, Kp[0]), ch(HOLD, ns('E4 A4'))],
    ['E5 . . . . . G5 . . . . . F#5 . . .', 'D5 . . . . . . . . . - . . . B4 .', 'C5 . . . . . E5 . . . . . B5 . . .', 'A5 . . . . . F#5 . E5 . . . . . - .'],
    [REST, arp('............0.1.', ns('F#5 A5')), REST, REST],
    [dr('x...............', O, 's.......s.......', CR), dr('x...............', O, 's.......s...s...'),
     dr('x.........x.....', '............g...', 's...s...s...s...'), dr('x.........x.....', '........g...g.g.', 's...s...s...s...')])
t_build = sec('build: snare roll', 'groove',
    [bs('R.r.r.r.R.r.r.r.', B1), bs('R.r.r.r.R.r.r.o.', B1), bs('RrorRrorRrorRror', B1), bs('RrorRrorRror....', B1)],
    [ch('x=======x=======', ns('A3 E4')), ch('x=======x=======', ns('A3 D#4')), ch('x===x===x===x===', ns('A3 G4')), ch('x=x=x=x=X=X=....', ns('A3 D#4'))], None,
    [arp('0...1...2...3...', ns('B4 E5 F#5 A5')), arp('0.1.2.3.0.1.2.3.', ns('B4 D#5 F#5 A5')),
     arp('0123012301230123', ns('E5 G5 A5 C6')), arp('0123123423453...', ns('D#5 F#5 A5 B5 D#6 F#6'))],
    [dr(K4, 'g...g...g...g...', 's...s...s...s...'), dr(K4, 'g.g.g.g.g.g.g.g.', 's.s.s.s.s.s.s.s.'),
     dr(K4, 'g.g.g.g.gxgxgxgx', 's.s.s.s.s.s.s.s.'), dr('x...x...x.......', 'xxxxxxxxxxxx....', O, O, '............x.x.')])
t_hookD = sec('hook A, full', 'hook', HB, hook_chords(), M_A, [arp('.0.2.1.2.0.2.1.2', [x for x in ns(s)]) for s in ('G4 B4 D5', 'G4 B4 D5', 'G4 B4 E5', 'F#4 A4 B4')],
    [dr(K4, S1, H4, CR), dr('x...x...x...x..x', S1, H4), dr(K4, S3, H4), dr('x...x...x...x...', S2, H4)])
UP = 2
t_liftA = sec('hook, lifted a tone', 'hook', hook_bass(UP), hook_chords(UP), [bar(m, UP) for m in M_C],
    [arp('0.2.1..2..1.0.2.', up(ns('G4 B4 D5'), UP)), arp('0..1..2...1.2.1.', up(ns('G4 B4 D5'), UP)),
     arp('0.2.1..2..1.0.2.', up(ns('G4 B4 E5'), UP)), arp('0..1..2...1.2.1.', up(ns('F#4 A4 B4'), UP))],
    [dr(K4, S1, H4, CR), dr('x...x..xx...x...', S1, H4), dr(K4, S1, H4), dr('x...x...x.x.x...', S3, H4)])
t_liftB = sec('hook B, lifted, turns home', 'hook',
    [bs('R=.rr.O.R=.r.r7.', Fs2, A2), bs('R=.r..O.R=.r.2.z', A2, B2, 4), bs('R=.rr.O.R=.r.o7.', B1),
     'C2! . - C2 - . C3! - B1! . - B1 - F#2 A2 D#3'],
    [ch(HP1, up(Em, UP)), ch(HP2, up(G6, UP)), ch(HP1, up(Am, UP)),
     ch2('..x..x....X.x...', C7, B7)],
    [bar(M_B[0], UP), bar(M_B[1], UP), bar(M_B[2], UP), 'G5! . . . E5 . . . F#5! . D#5 . . . - .'], None,
    [dr(K4, S1, H4), dr('x...x...x...x..x', S3, H4), dr(K4, S1, H4), FILL])
t_drop = sec('drop: bass and drums', 'groove',
    [bs('R=.r..O...R=....', E2), bs('R=.r..O...R=..7a', E2), bs('R=.r.rO...R=.r7.', E2), bs('R=.r..O.7.R=.5zO', E2)],
    [ch('......X.........', Em), [REST] * 2, ch('......X.........', Em), [REST] * 2], None, None,
    [dr(K1, S1, 's...s...s...s...', CR), dr(K1, S1, H1), dr(K1, S3, H1), dr(K2, S2, H2)])
ORDER = {'title': ([t_intro, t_groove, t_verse, t_hookA, t_hookB, t_verse2, t_drop, t_hookC, t_break1, t_break2, t_build, t_hookD, t_liftA, t_liftB, t_drop], 1)}

# ============================================================ BENCH: E minor, 99 bpm, low and easy, for minutes at a time
kit('bench',  ['I_ROUND', 'I_EPNO', 'I_EPNO', 'I_MEL', 'I_PLUCK'], [7, 8, 9, 10, 13], 9)
kit('bench2', ['I_ROUND', 'I_PAD', 'I_PAD', 'I_MEL', 'I_PLUCK'], [7, 9, 10, 10, 12], 11)
BEm, BA9, BC, BBm, BAm, BB = [ns(s) for s in ('G3 D4', 'G3 C#4', 'B3 E4', 'A3 D4', 'G3 B3', 'A3 E4')]
b1, b2, b3, b4 = 'R==...r...r=....', 'R==...r.....r.o.', 'R==......rr=....', 'R==...r...r=.5..'
h1, h2, h3 = 's...s...s...s...', 's.s.s.s.s.s.s.s.', 's...s.s.s...s.s.'
k1, k2, k3 = 'x.........x.....', 'x.....x...x.....', 'x..........x....'
g1, g2 = '....x.......x...', '....x..g....x...'
n_a = sec('bass and drums', 'bench', [bs(b1, E2), bs(b2, E2), bs(b3, A2), bs(b4, A2, E2)], None, None, None,
    [dr(k1, g1, h1), dr(k2, g1, h2), dr(k1, g1, h1), dr(k1, g2, h2)])
n_b = sec('two chords', 'bench', [bs(b1, E2), bs(b3, E2), bs(b2, A2), bs('R==...r...r=..a.', A2, E2)],
    [ch('x======.........', BEm), ch('..........x===..', BEm), ch('x======.........', BA9), ch('......x===......', BA9)], None, None,
    [dr(k1, g1, h1), dr(k1, g2, h2), dr(k2, g1, h1), dr(k1, g1, h3)])
n_c = sec('turn: C, Bm, Am, B', 'bench', [bs(b1, C2), bs(b3, B1), bs(b2, A2), bs('R==...r...R=..a.', B1, E2)],
    [ch('x==========.....', BC), ch('x======...x==...', BBm), ch('x==========.....', BAm), ch('x======...x=....', BB)], None, None,
    [dr(k1, g1, h3), dr(k3, g1, h1), dr(k1, g1, h3), dr(k2, g2, h2)])
n_d = sec('a few notes', 'bench', [bs(b2, E2), bs(b1, E2), bs(b4, A2), bs(b3, A2)],
    [ch('..x====.........', BEm), ch('..........x=....', BEm), ch('..x====.........', BA9), ch('..........x=....', BA9)], None,
    [arp('..........0..1..', ns('B4 D5')), REST, arp('..........0..1..', ns('E5 B4')), REST],
    [dr(k1, g1, h2), dr(k2, g1, h1), dr(k1, g2, h2), dr(k3, g1, h1)])
n_e = sec('the hook, far off', 'bench', [bs(b1, E2), bs(b2, E2), bs(b1, A2), bs('R==...r...r=..a.', A2, E2)],
    [ch('x======.........', BEm), ch('x===............', BEm), ch('x======.........', BA9), ch('x===............', BA9)],
    ['E5 . . G5 . . F#5 . D5 . E5 . . . . .', '. . . . - . . . . . . . . . . .', '- . . . . . . . B4 . D5 . E5 . . .', '. . . . . . - . . . . . . . . .'], None,
    [dr(k1, g1, h1), dr(k1, g1, h3), dr(k2, g1, h1), dr(k1, g2, h3)])
n_f = sec('quiet: pads', 'bench2', [bs('R=======........', C2), bs('R=======....r=..', D2), bs('R=======........', E2), bs('R=======..r=..7.', E2)],
    [ch('x==============.', ns('B3 E4')), ch('x==============.', ns('A3 F#4')), ch('x===============', ns('G3 D4')), ch('==============..', ns('G3 D4'))], None,
    [REST, REST, arp('....0...1...2...', ns('B4 D5 F#5')), REST],
    [dr(CR, O, h1), dr(CR, '............g...', h1), dr(k1, O, h1), dr(k1, '....g.......g...', h2)])
n_g = sec('turn, with an answer', 'bench', [bs(b2, C2), bs(b1, B1), bs(b3, A2), bs('R==...r...R=.a..', B1, E2)],
    [ch('x======.........', BC), ch('..x=====........', BBm), ch('x======.........', BAm), ch('..x=====........', BB)],
    [REST, '- . . . . . . . . . . . B4 . D5 .', 'E5 . . . . . . . B4 . . . . . . -', REST], None,
    [dr(k1, g1, h1), dr(k2, g1, h3), dr(k1, g1, h1), dr(k3, g2, h2)])
n_h = sec('bass alone with the hat', 'bench', [bs('R==...r.......o.', E2), bs(b1, E2), bs('R==...r.......5.', E2), bs(b2, E2)], None, None,
    [REST, arp('....0...........', ns('F#5')), REST, arp('....0.......1...', ns('D5 B4'))],
    [dr(CR, O, h2), dr(k1, O, h2), dr(k1, '............g...', h2), dr(k1, g1, h2)])
ORDER['bench'] = ([n_a, n_b, n_d, n_c, n_b, n_e, n_f, n_h, n_a, n_d, n_g, n_b, n_f, n_c], 0)

# ============================================================ SHOP: C minor, 78 bpm, swung. The shop at night, rain outside
kit('shop',  ['I_UPRT', 'I_EPNO', 'I_EPNO', 'I_HORN', 'I_EPNO'], [3, 7, 8, 7, 8], 5)
kit('rain',  ['I_UPRT', 'I_EPNO', 'I_EPNO', 'I_HORN', 'I_CHIME'], [3, 5, 6, 7, 17], 6)
S = {'Cm9': 'Eb3 Bb3 D4', 'Fm9': 'Ab3 Eb4 G4', 'Ab': 'G3 C4 Eb4', 'Gm': 'F3 Bb3 D4', 'D0': 'F3 C4 Ab4', 'G+': 'F3 B3 Eb4', 'Eb': 'G3 D4 F4', 'Bb13': 'Ab3 D4 G4', 'Cm6': 'Eb3 A3 D4'}
S = {k: ns(v) for k, v in S.items()}
def comp(*bars):
    """Each bar: (rhythm, chord) or (rhythm, chord, chord for the second half). The third note goes to the arpeggio voice."""
    pair, third = [], []
    for b in bars:
        vs = ch2(b[0], S[b[1]], S[b[-1]])
        pair.append(vs[:2]); third.append(vs[2])
    return pair, third
br1 = dr('x...............', '....g.......g...', 's...b.s.s...b.s.'); br2 = dr('x.........x.....', '....g.......g...', 's...b.s.s...b.ss')
br3 = dr('x...............', '....g.......g.g.', 's...b...s...b.s.'); br4 = dr('x.....x.........', '....g.....g.g...', 's...b.s.s.s.b.s.', '........x.......')
br0 = dr(O, O, 'b.......b.......'); br00 = dr(O, O, 'b.......b...s.s.')
two = lambda r, n, f='5': bs('R=======%s=====a=' % f, r, n)
W1 = [two(C2, F2), two(F2, C2), bs('R=======5===3===', C2), 'D2 . . . . . F2 . G2 . . . . . B2 .']
W2 = [bs('R===3===5=====a=', Ab2, G2, 4), bs('R===3===7=====a=', G2, F2), bs('R===3===5=====a=', F2, G2), 'G2! . . . F2 . . . Eb2 . . . B1 . . .']
W3 = [bs('R===5===3===a===', C2, F2), bs('R===5===3===a===', F2, C2), bs('R===3===5===7===', C2), 'D2! . . . Ab2 . . . G2! . . . B2 . D2 .']
W4 = [bs('R===5===6===a===', Eb2, Ab2, 4), bs('R===3===5===a===', Ab2, F2, 4), bs('R===3===5===a===', F2, Bb2), bs('R===3===5===a===', Bb2, C2 + 12, 4)]
c1, a1 = comp(('x=============..', 'Cm9'), ('x=============..', 'Fm9'), ('x=============..', 'Cm9'), ('x=======x=====..', 'D0', 'G+'))
c2, a2 = comp(('x=======..x===..', 'Ab'), ('x=============..', 'Gm'), ('x=======..x===..', 'Fm9'), ('x=============..', 'G+'))
c3, a3 = comp(('..x=========....', 'Cm9'), ('..x=====..x==...', 'Fm9'), ('..x=========....', 'Cm9'), ('..x=====..x===..', 'D0', 'G+'))
c4, a4 = comp(('x=============..', 'Eb'), ('x=======..x===..', 'Ab'), ('x=============..', 'Fm9'), ('x=======..x===..', 'Bb13'))
c5, a5 = comp(('x===============', 'Cm9'), ('==============..', 'Cm9'), ('x===============', 'Cm6'), ('==============..', 'Cm6'))
P1 = ['- . . . G5 . . . . . . . . . F5 .', 'Eb5 . . . . . . . C5 . . . . . . -', '- . . . D5 . . . . . . . F5 . D5 .', 'C5 . . . . . Ab4 . B4 . . . . . . -']
P2 = ['C5 . . . . . Eb5 . G5 . . . . . . .', 'F5 . . . . . D5 . . . . . . . - .', 'Eb5 . . . . . C5 . G4 . . . . . Ab4 .', 'B4 . . . . . . . . . . . . . - .']
P3 = ['- . . . . . . . G5 . . . . . Bb5 .', 'C6 . . . . . . . G5 . . . . . . .', 'F5 . . . . . Eb5 . C5 . . . . . Eb5 .', 'D5 . . . . . . . . . . . - . . .']
q_rain = sec('rain on the window', 'rain', [bs('R===============', C2), bs('==========..5=..', C2), bs('R===============', C2), bs('==========..a=..', C2)], c5, None,
    [arp('......0=......1=', ns('G6 D6')), arp('..0=......1=....', ns('Bb6 G6')), arp('....0=........1=', ns('D6 A6')), arp('......0=..1=....', ns('G6 D6'))],
    [br0, br00, br0, dr(O, '............g...', 'b.......b...s.s.')])
q_a = sec('two-note bass, chords', 'shop', W1, c1, None, a1, [br1, br3, br1, br2])
q_b = sec('melody', 'shop', [two(C2, F2), two(F2, C2), bs('R=======5=====3=', C2), W1[3]], c1, P1, a1, [br1, br2, br1, br4])
q_c = sec('walking, chords behind the beat', 'shop', W3, c3, None, a3, [br2, br1, br2, br3])
q_d = sec('melody, second half', 'shop', W2, c2, P2, a2, [br1, br3, br1, br2])
q_e = sec('brighter: E flat', 'shop', W4, c4, P3, a4, [br2, br1, br2, br4])
q_f = sec('melody, last phrase', 'shop', [W3[0], W3[1], two(C2, D2), W1[3]], c3,
    ['- . . . G5 . . . . . . . Bb5 . G5 .', 'F5 . . . . . . . Eb5 . . . F5 . G5 .', 'D5 . . . . . . . . . . . . . . .', '- . . . . . . . . . . . . . . .'], a3, [br1, br2, br3, br1])
q_g = sec('drops', 'rain', [two(Ab2, G2), two(G2, F2), two(F2, G2), 'G2 . . . . . . . . . . . . - B1 .'],
    comp(('x=============..', 'Ab'), ('x=============..', 'Gm'), ('x=============..', 'Fm9'), ('x=============..', 'G+'))[0], None,
    [arp('....0=......1=..', ns('Eb6 C6')), arp('..0=........1=..', ns('D6 Bb5')), arp('......0=......1=', ns('G6 Eb6')), arp('....0=..1=......', ns('D6 F6'))],
    [br1, br0, br1, br00])
ORDER['shop'] = ([q_rain, q_a, q_b, q_c, q_d, q_a, q_e, q_f, q_g, q_c, q_d], 0)

# ============================================================ FAULT: D minor, 96 bpm. Listening for what is wrong
kit('fault',  ['I_ROUND', 'I_EPNO', 'I_EPNO', 'I_REED', 'I_TOCK'], [3, 8, 9, 8, 4], 6)
kit('open',   ['I_ROUND', 'I_PAD', 'I_PAD', 'I_REED', 'I_CHIME'], [3, 6, 7, 7, 10], 6)
Dm, A7, Gd, Dj = [ns(s) for s in ('F4 A4', 'G4 C#5', 'F4 B4', 'F#4 C#5')]
f1 = [bs('R=....r.....r=..', D2), bs('R=....r.....r=..', Cs2), bs('R=....r.....r=..', C2), bs('R=....r...r.4.5.', B1, None)]
f2 = [bs('R=....r.....r=..', Bb2), bs('R=....r.....r=..', A2), bs('R=....r...r.r=..', Ab2), 'A2! . . . . . D3 . . . . . F#3 . E3 -']
f3 = [bs('R=..r.....r=..a.', D2, Cs2 + 12), bs('R=..r.....r=..a.', Cs2, C2 + 12), bs('R=..r.....r=..a.', C2, B1 + 12), bs('R=..r.....r.d.a.', B1, Bb2)]
f4 = [bs('R=..r.....r=..a.', Bb2, A2), bs('R=..r.....r=..a.', A2, Ab2), bs('R=..r.....r.r.r.', Ab2), 'D2! . . . . . A2 . D3 . . . F#3 . A3 -']
tick = lambda p, a='A5', b='E5': arp(p, ns(a + ' ' + b))
T1, T2, T3 = '0...1...0...1...', '0...1...0..01...', '0...1.0.0...1...'
d1 = dr('x...............', O, 's...s...s...s...'); d2 = dr('x.........x.....', '............g...', 's...s...s...s...')
d3 = dr('x.....x.........', '............x...', 's...s.s.s...s...'); d4 = dr('x.........x.....', '....g.......x..g', 's.s.s.s.s.s.s.s.')
dB = dr('x.......x.......', '............x...', 'o...o...o...o...', CR); d0 = dr(O, O, 's.......s.......')
c_f = [ch('......x=........', Dm), ch('......x=....x...', Dm), ch('......x=........', Dm), ch('......x===......', Dm)]
c_g = [ch('......x=........', Dm), ch('......x=....x...', A7), ch('......x=..x=....', Gd), ch('x=============..', Dj)]
BR1 = [REST, REST, REST, 'A4 . B4 . C#5 . E5 . F#5! . . . A5 . . -']
BA1 = [tick(T1), tick(T2, 'A5', 'E5'), tick(T3, 'B5', 'F5'), arp('0.1.2.3.0.1.2.3.', ns('E5 F#5 A5 B5'))]
u_a = sec('ticking, chromatic bass', 'fault', f1, None, None, [tick(T1), tick(T1), tick(T1), tick(T2)], [d1, d1, d1, d2])
u_b = sec('answer, opens in bar 8', 'fault', f2, [[REST] * 2, [REST] * 2, [REST] * 2, ch('x=============..', Dj)], BR1, BA1, [d1, d2, d2, dB])
u_c = sec('question', 'fault', f1, c_f, ['- . . . . . A4 . D5 . . E5 . . F5 .', 'E5 . . . . . . . - . . . C#5 . . .', 'D5 . . . . . A4 . C5 . . D5 . . E5 .', 'D5 . . . . . . . - . . . . . . .'],
    [tick(T1), tick(T2), tick(T1), tick(T3)], [d2, d3, d2, d4])
M_u = ['- . . . . . D5 . F5 . . . E5 . D5 .', 'C#5 . . . . . . . . . - . E5 . G5 .', 'F5 . . . . . D5 . B4 . . . . . - .', 'A4 . D5 . E5 . F#5 . A5! . . . F#5 . E5 -']
u_d = sec('question, opens in bar 8', 'fault', f2, c_g, M_u, BA1, [d2, d3, d2, dB])
u_e = sec('hush', 'open', [bs('R=======........', D2), bs('R=======........', Cs2), bs('R=======........', C2), bs('R=======....r.r.', B1)],
    [ch('x==============.', Dm), ch('x==============.', Dm), ch('x==============.', Dm), ch('x==============.', Dm)], None,
    [arp('....0=......1=..', ns('E6 A5')), arp('....0=..........', ns('E6')), arp('....0=......1=..', ns('D6 A5')), arp('....0=....1=....', ns('D6 A5'))], [d0, d0, d0, d1])
u_f = sec('hush, opens in bar 8', 'open', [bs('R=======........', Bb2), bs('R=======........', A2), bs('R=======..r.r.r.', Ab2), f4[3]],
    [ch('x==============.', Dm), ch('x==============.', A7), ch('x==============.', Gd), ch('x=============..', Dj)],
    [REST, REST, REST, 'F#5! . . . . . E5 . F#5 . E5 . A5 . . -'],
    [arp('....0=......1=..', ns('D6 A5')), arp('....0=..........', ns('E6')), arp('....0=......1=..', ns('D6 B5')), arp('0.1.2.3.2.3.4.3.', ns('E5 F#5 A5 C#6 E6'))], [d0, d0, d2, dB])
u_g = sec('up a fourth', 'fault', [[x + 5 if x > 1 else x for x in b] for b in f3], [ch('..x...x=........', up(Dm, 5)), ch('......x=....x...', up(Dm, 5)), ch('..x...x=........', up(Dm, 5)), ch('......x===......', up(Dm, 5))],
    [bar('- . . . . . G5 . . A5 . . Bb5 . . .'), bar('A5 . . . . . F#5 . . . . . - . . .'), REST, bar('- . . . . . G5 . . A5 . . Bb5 . G5 -')],
    [tick(T1, 'D6', 'G5'), tick(T2, 'D6', 'A5'), tick(T1, 'D6', 'G5'), tick(T3, 'D6', 'G5')], [d3, d4, d3, d4])
u_h = sec('up a fourth, opens in bar 8', 'fault', [[x - 7 if x > 1 and (x & 127) > 47 else x + 5 if x > 1 else x for x in b] for b in (bs('R=..r.....r=..a.', Bb2, A2), bs('R=..r.....r=..a.', A2, Ab2), bs('R=..r.....r.r.r.', Ab2))] + ['D2! . . . . . G2 . B2 . . . D3 . F#3 -'],
    [ch('..x...x=........', up(Dm, 5)), ch('......x=....x...', up(A7, 5)), ch('..x...x=..x=....', up(Gd, 5)), ch('x=============..', ns('F#4 B4'))],
    [REST, REST, REST, 'D5 . E5 . F#5 . A5 . B5! . . . D6 . . -'],
    [tick(T1, 'D6', 'G5'), tick(T2, 'D6', 'A5'), tick(T3, 'E6', 'Bb5'), arp('0.1.2.3.0.1.2.3.', ns('A4 B4 D5 E5'))], [d3, d4, d3, dB])
u_i = sec('bass moves', 'fault', f3, c_f, None, [tick(T1), tick(T3), tick(T1), tick(T2)], [d3, d2, d3, d4])
u_j = sec('bass moves, opens in bar 8', 'fault', f4, c_g, [REST, REST, REST, BR1[3]], BA1, [d3, d4, d3, dB])
ORDER['fault'] = ([u_a, u_b, u_c, u_d, u_e, u_f, u_i, u_j, u_g, u_h, u_c, u_d], 0)

assert len(POOL) < 256 and len(SECT) < 256
for t in range(len(SECT)):
    for c in range(5):
        for x in POOL[SECT[t][c]]: assert x < 2 or 12 <= (x & 127) <= 107, (NAMES[t], c, x)
if __name__ == '__main__':
    out = ['/* Generated by tools/gen_song.py. Do not edit. */', '#define SONG_STEPS 64',
           'static const u8 song_trk[%d][SONG_STEPS] = {' % len(POOL)]
    out += ['  {' + ','.join(str(v) for v in t) + '},' for t in POOL]
    out += ['};', '/* bass, chord upper, chord lower, melody, arpeggio, drums, kit */', 'static const u8 song_sect[%d][7] = {' % len(SECT)]
    out += ['  {' + ','.join('%d' % v for v in s) + '},  /* %d %s */' % (i, NAMES[i]) for i, s in enumerate(SECT)]
    out += ['};', '/* instrument and extra attenuation of the five voices, extra attenuation of the drums */', 'static const Kit song_kit[] = {']
    out += ['  { { %s }, { %s }, %d },  /* %s */' % (', '.join(i), ', '.join(map(str, a)), d, n) for n, (i, a, d) in zip(KNAME, KITS)]
    out += ['};']
    for n, (o, loop) in ORDER.items():
        out += ['static const u8 order_%s[] = { %s };' % (n, ', '.join(map(str, o))), '#define LOOP_%s %d' % (n.upper(), loop)]
    (pathlib.Path(__file__).resolve().parent.parent / 'dos' / 'src' / 'song.h').write_text('\n'.join(out) + '\n')
    print('wrote song.h: %d sections, %d tracks, %d kits, %d bytes of tables' % (len(SECT), len(POOL), len(KITS), len(POOL) * 64 + len(SECT) * 7))
