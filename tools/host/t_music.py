#!/usr/bin/env python3
"""Check the DOS music without hearing it.

    python3 tools/host/t_music.py [OUTDIR]

1. Reads dos/src/song.h and checks the notes: range, clashes between voices on strong beats, repeats, bars used.
2. Compiles the real dos/src/snd.c with a stand-in for the OPL2 chip (below, in C), calls snd_tick() as the timer
   interrupt does, and renders what the chip would play. So the sequencer, the swing, the accents, the kits and the
   instruments are the ones in the game. The chip model is a sketch: two operators, feedback, waveforms, envelopes
   and rhythm voices follow the data sheet, in floating point.
3. Measures the balance: energy by band, by voice and by section. Writes one WAV a song to OUTDIR.
Needs gcc and numpy. Exit status 1 if a check fails."""
import collections, pathlib, re, subprocess, sys, tempfile, wave
import numpy as np
HERE = pathlib.Path(__file__).resolve().parent; ROOT = HERE.parent.parent; SRC = ROOT / 'dos' / 'src'
OUT = pathlib.Path(sys.argv[1] if len(sys.argv) > 1 else tempfile.gettempdir() + '/music'); OUT.mkdir(parents=True, exist_ok=True)
RATE = 49716; TICK = 8192 / 1193182.0
NAMES = 'C C# D Eb E F F# G Ab A Bb B'.split()
name = lambda n: NAMES[n % 12] + str(n // 12 - 1)
fails = []
def check(ok, msg):
    print(('  ok    ' if ok else '  FAIL  ') + msg)
    if not ok: fails.append(msg)

# ---------------------------------------------------------------- the tables
h = (SRC / 'song.h').read_text(); c_src = (SRC / 'snd.c').read_text()
def table(n):
    body = re.search(r'%s\[\d*\]\[?\w*\]? = \{\n(.*?)\n\};' % n, h, re.S).group(1)
    return [[int(v) for v in r.split(',')] for r in re.findall(r'\{([\d,]+)\}', body)]
trk, sect = table('song_trk'), table('song_sect')
sname = re.findall(r'/\* \d+ (.*?) \*/', h)
songs = []
for lens, nm in re.findall(r'\{ \{ ([\d, ]+) \}, sizeof order_(\w+)', c_src):
    songs.append((nm, [int(x) for x in lens.split(',')], [int(x) for x in re.search(r'order_%s\[\] = \{ (.*?) \}' % nm, h).group(1).split(',')],
                  int(re.search(r'LOOP_%s (\d+)' % nm.upper(), h).group(1))))
VOICE = ['bass', 'chord hi', 'chord lo', 'melody', 'arpeggio']
def held(tr, start=0):
    """The note that is sounding at each step (0 if none)."""
    out, n = [], start
    for v in tr:
        if v == 1: n = 0
        elif v > 1: n = v & 127
        out.append(n)
    return out

# ---------------------------------------------------------------- the chip
CHIP = r'''
#define FAKE_I86_H
#include <string.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
union REGS { struct { unsigned eax, ebx, ecx, edx, esi, edi, cflag; } x; struct { unsigned short ax, _1, bx, _2, cx, _3, dx, _4, si, _5, di, _6; unsigned cflag; } w;
    struct { unsigned char al, ah, _1[2], bl, bh, _2[2], cl, ch, _3[2], dl, dh, _4[2]; } h; };
static int int386(int n, union REGS *i, union REGS *o) { return 0; }
static void wr(int r, int v); static int creg; long nwr;
static int inp(int p) { static int t; return t ^= 0xFF; }
static int outp(int p, int v) { if (p == 0x388) creg = v; else if (p == 0x389) wr(creg, v); return v; }
#define _disable()
#define _enable()
#include "snd.c"
const signed char sintab[256];
static unsigned char R[256];
typedef struct { double ph, env, o1, o2; int st; } Op;
static Op op[18];                       /* by channel: modulator 2n, carrier 2n + 1 */
static int off[18];
static void key(int o, int on) { if (on) { op[o].st = 1; op[o].ph = 0; } else if (op[o].st) op[o].st = 4; }
static void wr(int r, int v)
{
    int old = R[r]; R[r] = v; nwr++;
    if (r >= 0xB0 && r <= 0xB8 && ((old ^ v) & 32)) { key((r - 0xB0) * 2, v & 32); key((r - 0xB0) * 2 + 1, v & 32); }
    if (r == 0xBD) { int d = old ^ v;
        if (d & 16) { key(12, v & 16); key(13, v & 16); }
        if (d & 1) key(14, v & 1);
        if (d & 8) key(15, v & 8);
        if (d & 4) key(16, v & 4);
        if (d & 2) key(17, v & 2); }
}
static double wavef(int w, double ph)
{
    double s; ph -= floor(ph); s = sin(6.283185307179586 * ph);
    if (w == 1) return s > 0 ? s : 0;
    if (w == 2) return fabs(s);
    if (w == 3) return fmod(ph, 0.5) < 0.25 ? fabs(s) : 0;
    return s;
}
static double lfo_t;
static double envstep(int o, int ch)
{
    Op *p = &op[o]; int f = off[o], blk = (R[0xB0 + ch] >> 2) & 7, fn = R[0xA0 + ch] | (R[0xB0 + ch] & 3) << 8;
    int kc = blk << 1 | (fn >> 9 & 1), rof = R[0x20 + f] & 16 ? kc : kc >> 2, r = 0, rate; double sl;
    static const int kslrom[16] = { 0, 32, 40, 45, 48, 51, 53, 55, 56, 58, 59, 60, 61, 62, 63, 64 }, sh[4] = { 8, 1, 2, 0 };
    int ksl = (kslrom[fn >> 6] << 2) - ((8 - blk) << 5);
    sl = (R[0x80 + f] >> 4) * 3.0; if (sl > 44) sl = 93;
    if (p->st == 1) r = R[0x60 + f] >> 4; else if (p->st == 2) r = R[0x60 + f] & 15;
    else if (p->st == 3) r = R[0x20 + f] & 32 ? 0 : R[0x80 + f] & 15; else if (p->st == 4) r = R[0x80 + f] & 15;
    rate = r ? r * 4 + rof : 0; if (rate > 63) rate = 63;
    if (rate) {
        double k = (4 + (rate & 3)) * (double)(1 << (rate >> 2)) / 8;
        if (p->st == 1) { if (rate >= 60) p->env = 0; else p->env -= (p->env + 0.19) * (1 - exp(-6.24 * k / (2.82624 * 49716))); if (p->env <= 0.05) { p->env = 0; p->st = 2; } }
        else p->env += 96 * k / (39.28 * 49716);
    }
    if (p->st == 2 && p->env >= sl) p->st = 3;
    if (p->env > 96) { p->env = 96; if (p->st == 4) p->st = 0; }
    if (ksl < 0) ksl = 0;
    return p->env + (R[0x40 + f] & 63) * 0.75 + (ksl >> sh[R[0x40 + f] >> 6]) * 0.1875 + (R[0x20 + f] & 128 ? 0.5 + 0.5 * sin(6.2832 * 3.7 * lfo_t) : 0);
}
static double amp(double db) { return db > 90 ? 0 : pow(10, -db / 20); }
static double inc(int o, int ch)
{
    static const double ml[16] = { 0.5, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 10, 12, 12, 15, 15 };
    int f = off[o], fn = R[0xA0 + ch] | (R[0xB0 + ch] & 3) << 8; double v = fn * ldexp(1, (R[0xB0 + ch] >> 2 & 7) - 20) * ml[R[0x20 + f] & 15];
    return R[0x20 + f] & 64 ? v * (1 + 0.004 * sin(6.2832 * 6.1 * lfo_t)) : v;
}
/* Do the first nch channels hold the instruments of the kit that is playing? */
static int kit_ok(int nch)
{
    int c, bad = 0;
    for (c = 0; c < nch; c++) {
        const Ins *p = &ins[mus.k->in[c]]; int m = opoff[c], l = R[0x43 + m];
        if (R[0x20 + m] != p->mc || R[0x23 + m] != p->cc || R[0x40 + m] != p->ml || R[0x60 + m] != p->mad || R[0x63 + m] != p->cad ||
            R[0x80 + m] != p->msr || R[0x83 + m] != p->csr || R[0xE0 + m] != p->mw || R[0xC0 + c] != p->fb || (l != mus.lev[c] && l != mus.acc[c])) bad++;
    }
    return bad;
}
/* Play each jingle across every section change and see that the music gets its channels back. */
static int jingles(int n, int per)
{
    int j, k, t, bad = 0;
    for (j = 0; j < 3; j++) {
        snd_song(0); snd_song(n);
        for (k = 0; k < mus.s->norder; k++) {
            for (t = 0; t < per - 40; t++) snd_tick();
            snd_jingle(j);
            for (t = 0; t < 40; t++) snd_tick();
            while (jin.on) { bad += kit_ok(3); snd_tick(); t++; }
            bad += kit_ok(5);
            for (; t < per; t++) snd_tick();
        }
    }
    return bad;
}
int main(int argc, char **argv)
{
    static const int so[9] = { 0, 1, 2, 8, 9, 10, 16, 17, 18 };
    int n = atoi(argv[1]), ticks = atoi(argv[2]), t, i, ch; double due = 0, done = 0; long most = 0, tot = 0; FILE *fo = fopen(argv[3], "wb");
    for (i = 0; i < 9; i++) { off[2 * i] = so[i]; off[2 * i + 1] = so[i] + 3; }
    for (i = 0; i < 18; i++) op[i].env = 96;
    snd_adlib = 1; opl_reset();
    if (argc > 4) { printf("%d\n", jingles(n, atoi(argv[4]))); return 0; }
    snd_song(n);
    for (t = 0; t < ticks; t++) {
        nwr = 0; snd_tick(); tot += nwr; if (nwr > most) most = nwr;
        for (due += 49716 * 8192 / 1193182.0; done < due; done++) {
            float out[6] = { 0 }; int rhy = R[0xBD] & 32;
            lfo_t = done / 49716;
            for (ch = 0; ch < (rhy ? 7 : 9); ch++) {
                Op *m = &op[2 * ch], *c = m + 1; int fb = R[0xC0 + ch] >> 1 & 7; double am, ac, x, y, s;
                if (!m->st && !c->st) continue;
                am = amp(envstep(2 * ch, ch)); ac = amp(envstep(2 * ch + 1, ch));
                x = am * wavef(R[0xE0 + off[2 * ch]] & 3, m->ph + (fb ? (m->o1 + m->o2) * 4084 / (1 << (9 - fb)) / 1024 : 0));
                m->o2 = m->o1; m->o1 = x;
                if (R[0xC0 + ch] & 1) y = ac * wavef(R[0xE0 + off[2 * ch + 1]] & 3, c->ph) + (ch == 6 ? 0 : x);
                else y = ac * wavef(R[0xE0 + off[2 * ch + 1]] & 3, c->ph + x * 4084 / 1024);
                m->ph += inc(2 * ch, ch); c->ph += inc(2 * ch + 1, ch);
                out[ch == 0 ? 0 : ch < 3 ? 1 : ch == 3 ? 2 : ch == 4 ? 3 : ch == 6 ? 4 : 5] += ch == 6 ? 2 * y : y;
            }
            if (rhy) {
                static unsigned lf = 1; int hp, tp, nz, xr, p; double s = 0;
                lf = lf & 1 ? (lf ^ 0x800302) >> 1 : lf >> 1; nz = lf & 1;
                hp = (int)(op[14].ph * 1024) & 1023; tp = (int)(op[17].ph * 1024) & 1023;
                xr = ((hp >> 2 ^ hp >> 7) | (hp >> 3 ^ tp >> 5) | (tp >> 3 ^ tp >> 5)) & 1;
                if (op[14].st) { p = xr << 9 | (xr ^ nz ? 0xD0 : 0x34); s += amp(envstep(14, 7)) * wavef(0, p / 1024.0); }
                if (op[15].st) { p = (hp >> 8 & 1) << 9 | ((hp >> 8 ^ nz) & 1) << 8; s += amp(envstep(15, 7)) * wavef(0, p / 1024.0); }
                if (op[16].st) s += amp(envstep(16, 8)) * wavef(0, op[16].ph);
                if (op[17].st) s += amp(envstep(17, 8)) * wavef(0, (xr << 9 | 0x80) / 1024.0);
                for (i = 14; i < 18; i++) { op[i].ph += inc(i, i < 16 ? 7 : 8); }
                out[5] += 2 * s;
            }
            for (i = 0; i < 6; i++) out[i] *= 4084 / 32768.0;
            fwrite(out, 4, 6, fo);
        }
    }
    fclose(fo); printf("%ld %ld\n", most, tot);
    return 0;
}
'''
STEM = ['bass', 'chords', 'melody', 'arpeggio', 'kick', 'drums']
BANDS = [(0, 60), (60, 120), (120, 250), (250, 500), (500, 1000), (1000, 2000), (2000, 5000), (5000, 25000)]
def bands(x):
    n = 1 << 15; w = np.hanning(n); f = np.fft.rfftfreq(n, 1 / RATE); p = np.zeros(len(f))
    for i in range(0, len(x) - n, n // 2): p += np.abs(np.fft.rfft(x[i:i + n] * w)) ** 2
    t = p.sum() or 1
    return [100 * p[(f >= a) & (f < b)].sum() / t for a, b in BANDS], p, f
def aweight(f):
    f2 = np.maximum(f, 1.0) ** 2
    return (12194.0 ** 2 * f2 ** 2 / ((f2 + 20.6 ** 2) * np.sqrt((f2 + 107.7 ** 2) * (f2 + 737.9 ** 2)) * (f2 + 12194.0 ** 2)) * 1.2589) ** 2
db = lambda r: 20 * np.log10(max(r, 1e-6))

tmp = pathlib.Path(tempfile.mkdtemp()); (tmp / 'chip.c').write_text(CHIP)
subprocess.run(['gcc', '-O2', '-w', '-I' + str(HERE / 'fake'), '-I' + str(SRC), '-o', str(tmp / 'chip'), str(tmp / 'chip.c'), '-lm'], check=True)

for si, (nm, lens, order, loop) in enumerate(songs):
    secs = sum(lens) * 16 * TICK
    print('\n=== %s: %.1f bpm, swing %d%%, %d sections of %.1f s, %d different, %.0f s%s' % (nm.upper(), 60 / (sum(lens) * TICK),
          round(100 * (lens[0] + (lens[1] if lens[0] == lens[1] else 0)) / (sum(lens) if lens[0] == lens[1] else lens[0] + lens[1])),
          len(order), secs, len(set(order)), secs * len(order), ', loops to %d' % loop if loop else ''))
    # ---- structure
    bars = [tuple(tuple(trk[sect[o][c]][b * 16:b * 16 + 16]) for c in range(6)) for o in order for b in range(4)]
    seen = {}; first = len(bars)
    for i, b in enumerate(bars):
        if b in seen: first = i; break
        seen[b] = i
    check(first >= 16, '%d different bars before one comes back; %d different of %d in all' % (first, len(set(bars)), len(bars)))
    walk = order + [order[loop]]
    check(all(a != b and sect[a][:6] != sect[b][:6] for a, b in zip(walk, walk[1:])), 'no section is the same as the one before it, also over the loop')
    # ---- notes
    lohi = {c: [x & 127 for o in order for x in trk[sect[o][c]] if x > 1] for c in range(5)}
    print('  range ' + ', '.join('%s %s-%s' % (VOICE[c], name(min(v)), name(max(v))) for c, v in lohi.items() if v))
    check(all(12 <= x <= 107 for v in lohi.values() for x in v), 'every note is one opl_on can play')
    check(min(lohi[0]) >= 35 and max(lohi[0]) <= 64, 'bass from B1 (62 Hz) to E4'); check(59 <= min(lohi[3]) and max(lohi[3]) <= 88, 'melody from B3 to E6')
    share = [100 * np.mean([x > 0 for o in order for x in held(trk[sect[o][3]])])]
    leaps = [abs(b - a) for o in order for t in [[x & 127 for x in trk[sect[o][3]] if x > 1]] for a, b in zip(t, t[1:])]
    print('  melody sounds %d%% of the time; %d%% of its steps are thirds or less, largest leap %d semitones' % (share[0], 100 * np.mean([l <= 4 for l in leaps]), max(leaps)))
    clash = collections.OrderedDict(); carry = [0] * 5
    for o in order:
        hs = [held(trk[sect[o][c]], carry[c]) for c in range(5)]; carry = [x[-1] for x in hs]
        for p in range(0, 64, 4):
            on = [(hs[c][p], c) for c in range(5) if hs[c][p]]
            for i in range(len(on)):
                for j in range(i + 1, len(on)):
                    (lo, a), (hi, b) = sorted((on[i], on[j]))
                    if (hi - lo) % 12 == 1: clash.setdefault((o, p // 16 + 1, p // 4 % 4 + 1, VOICE[a] + ' ' + name(lo), VOICE[b] + ' ' + name(hi)), 0)
    check(not clash, 'no semitone or minor ninth between voices on a beat' + (': %d' % len(clash) if clash else ''))
    for (o, b, q, x, y) in list(clash)[:12]: print('          %s, bar %d beat %d: %s against %s' % (sname[o], b, q, x, y))
    # ---- sound
    ticks = int(sum(lens) * 16 * len(order)) + 60
    r = subprocess.run([str(tmp / 'chip'), str(si + 1), str(ticks), str(tmp / 'raw')], check=True, capture_output=True, text=True).stdout.split()
    x = np.fromfile(tmp / 'raw', np.float32).reshape(-1, 6).astype(np.float64); mix = x.sum(1)
    pk = np.abs(mix).max(); pct, p, f = bands(mix)
    with wave.open(str(OUT / (nm + '.wav')), 'wb') as w:
        y = (mix[:len(mix) // 2 * 2].reshape(-1, 2).mean(1) * 32000 * min(2.0, 0.95 / pk)).astype('<i2')
        w.setnchannels(1); w.setsampwidth(2); w.setframerate(RATE // 2); w.writeframes(y.tobytes())
    print('  energy ' + '  '.join('%s %.0f%%' % (('<%d' % b) if a == 0 else ('%d-%d' % (a, b)) if b < 25000 else ('>%d' % a), v) for (a, b), v in zip(BANDS, pct)))
    pa = p * aweight(f); pa /= pa.sum()
    print('  as heard (A weighted) ' + '  '.join('%d-%d %.0f%%' % (a, b, 100 * pa[(f >= a) & (f < b)].sum()) for a, b in BANDS[1:]))
    check(pct[0] < 20, 'under 20%% of the energy is below 60 Hz: %.1f%%' % pct[0])
    check(pk < 1.0, 'no clipping: peak %.2f of full scale' % pk)
    bt = np.cumsum([0] + lens * 16)[:64]; bite = []                    # the bass: is it bright at the start of a note and round after?
    for i, o in enumerate(order):
        b = trk[sect[o][0]]
        for p1 in range(63):
            if b[p1] > 127 and b[p1 + 1] == 0:
                a = int((i * sum(lens) * 16 + bt[p1]) * TICK * RATE); cen = []
                for t0 in (0.0, 0.12):
                    z = x[a + int(t0 * RATE):a + int((t0 + 0.06) * RATE), 0]; q = np.abs(np.fft.rfft(z * np.hanning(len(z)), 8192)) ** 2
                    cen.append((q * np.fft.rfftfreq(8192, 1 / RATE)).sum() / (q.sum() + 1e-12))
                bite.append(cen)
    bite = np.mean(bite, 0)
    check(bite[0] > 1.15 * bite[1], 'the bass closes from bright to round: centre of energy %d Hz at the start of a note, %d Hz after 0.12 s' % tuple(bite))
    rms = [db(np.sqrt((x[:, i] ** 2).mean())) for i in range(6)]
    print('  voices, dB ' + '  '.join('%s %.1f' % (STEM[i], rms[i]) for i in range(6)))
    L = secs * RATE; lev = []
    for i, o in enumerate(order):
        s = x[int(i * L):int((i + 1) * L)]; m = s.sum(1); q, sp, sf = bands(m); e = (sp * aweight(sf)).sum() / len(m)
        lev.append(10 * np.log10(e + 1e-12))
    ref = max(lev); lev = [v - ref for v in lev]
    print('  loudness by section (A weighted, dB under the loudest)'); print('    ' + '\n    '.join('%2d %-32s %5.1f %s' % (i, sname[o], v, '#' * max(0, int(30 + 2 * v))) for i, (o, v) in enumerate(zip(order, lev))))
    check(max(lev) - min(lev) >= 3, 'sections differ in loudness by %.1f dB' % (max(lev) - min(lev)))
    bad = int(subprocess.run([str(tmp / 'chip'), str(si + 1), '0', str(tmp / 'raw'), str(sum(lens) * 16)], check=True, capture_output=True, text=True).stdout)
    check(bad == 0, 'jingles over every section change give the channels back' + (': %d wrong' % bad if bad else ''))
    print('  chip writes: %s in the busiest tick (about %.1f ms on the real card), %.1f a tick on average' % (r[0], int(r[0]) * 0.045, int(r[1]) / ticks))
print('\n%s' % ('FAILED: %d' % len(fails) if fails else 'all checks passed'), '- WAV files in', OUT)
sys.exit(1 if fails else 0)
