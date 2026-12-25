#!/usr/bin/env python3
"""Render the three background pictures of the DOS game, reduce them to 216 colours and pack them.

    python3 tools/render_scenes.py                     all three, full size, into dos/src/scn_*.h and art/scenes/*.png
    python3 tools/render_scenes.py title --draft       a quick small look: art/scenes is not touched, see --out
    python3 tools/render_scenes.py --requant           only the colours and the packing, from the saved light

A path tracer over boxes, cylinders, ellipsoids, cones, curved screens and a few distance fields, all in numpy:
area lights sampled by importance, one bounce of diffuse light, glossy reflections, an edge-stopping wavelet filter
for the noise, then bloom, a film curve and a vignette. The screens really light the room.
Needs numpy, Pillow and gcc (for the packer, a small C program at the end of this file).
"""
import os
for _v in ("OPENBLAS_NUM_THREADS", "OMP_NUM_THREADS", "MKL_NUM_THREADS"): os.environ.setdefault(_v, "1")
import argparse, math, pathlib, subprocess, sys, tempfile, time
from multiprocessing import Pool
import numpy as np
from PIL import Image, ImageDraw, ImageFilter, ImageFont

ROOT = pathlib.Path(__file__).resolve().parent.parent
F = np.float32
EPS, INF = 2e-3, 1e9
A3 = lambda *v: np.array(v, F).reshape(3, 1)
norm = lambda v: v / np.maximum(np.sqrt((v * v).sum(0)), 1e-9)
sstep = lambda a, b, x: (lambda t: t * t * (3 - 2 * t))(np.clip((x - a) / (b - a), 0, 1))
lum = lambda c: .25 * c[0] + .6 * c[1] + .15 * c[2]

# ------------------------------------------------------------------ noise
_NT = np.random.default_rng(7).random(64 ** 3).astype(F)
def vnoise(x, y, z):
    x, y, z = (np.asarray(v, F) for v in np.broadcast_arrays(x, y, z))
    i = [np.floor(v).astype(np.int32) for v in (x, y, z)]
    f = [v - k for v, k in zip((x, y, z), i)]; f = [v * v * (3 - 2 * v) for v in f]
    a = [k & 63 for k in i]; b = [(k + 1) & 63 for k in i]
    g = lambda p, q, r: _NT[(p << 12) | (q << 6) | r]
    m = lambda u, v, t: u + (v - u) * t
    return m(m(m(g(a[0], a[1], a[2]), g(b[0], a[1], a[2]), f[0]), m(g(a[0], b[1], a[2]), g(b[0], b[1], a[2]), f[0]), f[1]),
             m(m(g(a[0], a[1], b[2]), g(b[0], a[1], b[2]), f[0]), m(g(a[0], b[1], b[2]), g(b[0], b[1], b[2]), f[0]), f[1]), f[2])
def fbm(x, y, z, n=3):
    s = 0; w = .5
    for k in range(n): s = s + w * vnoise(x, y, z); x = x * 2.03 + 11; y = y * 2.03 + 5; z = z * 2.03 + 3; w *= .5
    return s / (1 - .5 ** n)

# ------------------------------------------------------------------ shapes. Local coordinates of their group; arrays are (3, n)
BOX, OTHER = 0, 1
def slab(c, h, o, inv):
    a = (c - h - o) * inv; b = (c + h - o) * inv
    return np.minimum(a, b), np.maximum(a, b)
def enter(tn, tf, ok):
    return np.where(ok & (tn < tf) & (tf > EPS), np.where(tn > EPS, tn, tf), INF)

class Cyl:                                   # capped cylinder along axis a
    def __init__(s, c, r, h, a): s.c, s.r, s.h, s.a = np.array(c, F), r, h, a; s.u, s.v = [(1, 2), (0, 2), (0, 1)][a]
    def bounds(s): e = np.full(3, s.r, F); e[s.a] = s.h; return s.c - e, s.c + e
    def hit(s, o, d, inv):
        u, v, a = s.u, s.v, s.a
        ou, ov, du, dv = o[u] - s.c[u], o[v] - s.c[v], d[u], d[v]
        A = du * du + dv * dv + 1e-12; B = ou * du + ov * dv; q = B * B - A * (ou * ou + ov * ov - s.r * s.r)
        r = np.sqrt(np.maximum(q, 0)); n, f = slab(s.c[a], s.h, o[a], inv[a])
        return enter(np.maximum((-B - r) / A, n), np.minimum((-B + r) / A, f), q > 0)
    def normal(s, p):
        q = p - s.c[:, None]; n = np.zeros_like(p); rr = np.hypot(q[s.u], q[s.v]); cap = (s.h - np.abs(q[s.a])) < (s.r - rr)
        n[s.a] = np.where(cap, np.sign(q[s.a]), 0); k = np.where(cap, 0, 1 / np.maximum(rr, 1e-6)); n[s.u] = q[s.u] * k; n[s.v] = q[s.v] * k
        # a small rounded rim catches the light
        e = np.clip(1 - np.maximum(s.h - np.abs(q[s.a]), s.r - rr) / (.16 * min(s.r, s.h) + 1e-6), 0, 1) * .8
        n[s.a] += np.where(cap, 0, np.sign(q[s.a]) * e); n[s.u] += np.where(cap, q[s.u] / s.r * e, 0); n[s.v] += np.where(cap, q[s.v] / s.r * e, 0)
        return norm(n)
class Ell:                                   # ellipsoid, cut by a range on y (fractions of its radius)
    def __init__(s, c, r, y0=-1, y1=1): s.c, s.r, s.y0, s.y1 = np.array(c, F), np.array(r, F), y0, y1
    def bounds(s): return np.array([s.c[0] - s.r[0], s.c[1] + s.y0 * s.r[1], s.c[2] - s.r[2]], F), np.array([s.c[0] + s.r[0], s.c[1] + s.y1 * s.r[1], s.c[2] + s.r[2]], F)
    def hit(s, o, d, inv):
        p = (o - s.c[:, None]) / s.r[:, None]; e = d / s.r[:, None]
        A = (e * e).sum(0); B = (p * e).sum(0); q = B * B - A * ((p * p).sum(0) - 1); r = np.sqrt(np.maximum(q, 0))
        iy = inv[1] * s.r[1]; a = (s.y0 - p[1]) * iy; b = (s.y1 - p[1]) * iy
        return enter(np.maximum((-B - r) / A, np.minimum(a, b)), np.minimum((-B + r) / A, np.maximum(a, b)), q > 0)
    def normal(s, p):
        q = (p - s.c[:, None]) / s.r[:, None]; n = norm(q / s.r[:, None]); y = q[1]; ins = (q * q).sum(0) < .985
        up = ins & (np.abs(y - s.y1) < .02); dn = ins & (np.abs(y - s.y0) < .02)
        n[:, up] = A3(0, 1, 0); n[:, dn] = A3(0, -1, 0); return n
class Cone:                                  # open shell, radius r0 at y0 to r1 at y1, around y
    def __init__(s, c, y0, y1, r0, r1): s.c, s.y0, s.y1, s.r0, s.k = np.array(c, F), y0, y1, r0, (r1 - r0) / (y1 - y0); s.r1 = r1
    def bounds(s): r = max(s.r0, s.r1); return s.c + np.array([-r, s.y0, -r], F), s.c + np.array([r, s.y1, r], F)
    def hit(s, o, d, inv):
        x, y, z = o - s.c[:, None]; w = s.r0 + s.k * (y - s.y0); kd = s.k * d[1]
        A = d[0] ** 2 + d[2] ** 2 - kd * kd; A = np.where(np.abs(A) < 1e-7, 1e-7, A); B = x * d[0] + z * d[2] - w * kd
        q = B * B - A * (x * x + z * z - w * w); r = np.sqrt(np.maximum(q, 0)); out = np.full(x.shape, INF, F)
        for t in ((-B - r) / A, (-B + r) / A):
            h = y + t * d[1]; out = np.where((q > 0) & (t > EPS) & (h >= s.y0) & (h <= s.y1) & (t < out), t, out)
        return out
    def normal(s, p):
        q = p - s.c[:, None]; r = np.maximum(np.hypot(q[0], q[2]), 1e-6); return norm(np.stack([q[0] / r, np.full(r.shape, -s.k, F), q[2] / r]))
class Glass:                                 # the face of a picture tube: part of a big sphere with a rounded outline, bulging to +z
    def __init__(s, c, a, b, R, n=5): s.c, s.a, s.b, s.R, s.n = np.array(c, F), a, b, R, n; s.o = np.array([c[0], c[1], c[2] - R], F)
    def bounds(s): dz = s.R - math.sqrt(max(s.R ** 2 - s.a ** 2 - s.b ** 2, 0)); return s.c - np.array([s.a, s.b, dz], F), s.c + np.array([s.a, s.b, .01], F)
    def hit(s, o, d, inv):
        p = o - s.o[:, None]; B = (p * d).sum(0); q = B * B - (p * p).sum(0) + s.R * s.R; t = -B - np.sqrt(np.maximum(q, 0))
        x = np.abs(p[0] + t * d[0]) / s.a; y = np.abs(p[1] + t * d[1]) / s.b
        return np.where((q > 0) & (t > EPS) & (d[2] < 0) & (np.minimum(x, 2) ** s.n + np.minimum(y, 2) ** s.n < 1), t, INF)
    def normal(s, p): return norm(p - s.o[:, None])
class Sdf:                                   # anything given by a distance function, stepped inside its bounds
    def __init__(s, fn, lo, hi, steps=48): s.fn, s.lo, s.hi, s.steps = fn, np.array(lo, F), np.array(hi, F), steps
    def bounds(s): return s.lo, s.hi
    def hit(s, o, d, inv):
        a = (s.lo[:, None] - o) * inv; b = (s.hi[:, None] - o) * inv; n = np.minimum(a, b).max(0); f = np.maximum(a, b).min(0)
        out = np.full(n.shape, INF, F); ix = np.nonzero((n < f) & (f > EPS))[0]
        if not ix.size: return out
        t = np.maximum(n[ix], EPS); f = f[ix]; oo = o[:, ix]; dd = d[:, ix]
        for k in range(s.steps):
            h = s.fn(oo + dd * t); t = t + h * .96; done = h < 2.5e-3
            if done.any(): out[ix[done]] = t[done]
            go = ~done & (t < f)
            if not go.any(): break
            if go.sum() < .8 * go.size: ix, t, f, oo, dd = ix[go], t[go], f[go], oo[:, go], dd[:, go]
            else: t = np.where(done, 1e6, t)
        return out
    def normal(s, p):
        e = 4e-3; n = np.empty_like(p)
        for k in range(3): v = np.zeros((3, 1), F); v[k] = e; n[k] = s.fn(p + v) - s.fn(p - v)
        return norm(n)
def torus(c, R, r, a=1, sq=(1, 1)):
    c = np.array(c, F); u, v = [(1, 2), (0, 2), (0, 1)][a]; e = np.full(3, R + r, F); e[a] = r
    def fn(p): q = p - c[:, None]; return np.hypot(np.hypot(q[u], q[v]) - R, q[a]) - r
    return Sdf(fn, c - e, c + e)
def tube(pts, r):                            # a cable or a neon tube along points
    P = np.array(pts, F); a = P[:-1]; b = P[1:] - a; bb = np.maximum((b * b).sum(1), 1e-9)
    def fn(p):
        best = None
        for i in range(len(a)):
            q = p - a[i][:, None]; h = np.clip((q * b[i][:, None]).sum(0) / bb[i], 0, 1); q = q - b[i][:, None] * h; d2 = (q * q).sum(0)
            best = d2 if best is None else np.minimum(best, d2)
        return np.sqrt(best) - r
    return Sdf(fn, P.min(0) - r, P.max(0) + r)
def rbox(c, h, r):
    c = np.array(c, F); h = np.array(h, F)
    def fn(p): q = np.abs(p - c[:, None]) - (h - r)[:, None]; return np.sqrt((np.maximum(q, 0) ** 2).sum(0)) + np.minimum(q.max(0), 0) - r
    return Sdf(fn, c - h, c + h)
def spline(pts, n=6):                        # Catmull-Rom through the points
    P = [np.array(p, float) for p in pts]; P = [2 * P[0] - P[1]] + P + [2 * P[-1] - P[-2]]; out = []
    for i in range(1, len(P) - 2):
        a, b, c, d = P[i - 1:i + 3]
        for k in range(n): t = k / n; out.append(.5 * (2 * b + (c - a) * t + (2 * a - 5 * b + 4 * c - d) * t * t + (3 * b - a - 3 * c + d) * t ** 3))
    return out + [P[-2]]

# ------------------------------------------------------------------ the scene
class Group:
    def __init__(s, S, pos, yaw=0, pitch=0, roll=0):
        s.S = S; s.c = np.array(pos, F).reshape(3, 1); y, p, r = (math.radians(v) for v in (yaw, pitch, roll))
        Y = np.array([[math.cos(y), 0, math.sin(y)], [0, 1, 0], [-math.sin(y), 0, math.cos(y)]])
        X = np.array([[1, 0, 0], [0, math.cos(p), -math.sin(p)], [0, math.sin(p), math.cos(p)]]); Z = np.array([[math.cos(r), -math.sin(r), 0], [math.sin(r), math.cos(r), 0], [0, 0, 1]])
        s.M = (Y @ X @ Z).astype(F); s.R = s.M.T.copy(); s.P = []; s.shadow = True
    def box(s, c, h, m, r=.04): s.P.append((BOX, np.array(c, F), np.array(h, F), r, m, None)); return s
    def add(s, shape, m): lo, hi = shape.bounds(); s.P.append((OTHER, (np.array(lo) + hi) / 2, (np.array(hi) - lo) / 2, 0, m, shape)); return s
    def world(s, p): return s.M @ np.array(p, F).reshape(3, 1) + s.c
    def way(s, d): return s.M @ np.array(d, F).reshape(3, 1)
class Scene:
    def __init__(s): s.G, s.M, s.L = [], [], []; s.amb = A3(.004, .006, .009); s.smoke = []; s.expo = 1
    def mat(s, alb=(.5, .5, .5), spec=0., rough=.5, metal=0, emit=(0, 0, 0), tex=None, nee=0): s.M.append((alb, spec, rough, metal, emit, tex, nee)); return len(s.M) - 1
    def group(s, pos=(0, 0, 0), yaw=0, pitch=0, roll=0): g = Group(s, pos, yaw, pitch, roll); s.G.append(g); return g
    def rect(s, g, c, u, v, n, rgb=None, img=None, gain=1.):          # an area light in a group's coordinates
        s.L.append(dict(k=0, ghost=0, c=g.world(c), u=g.way(u), v=g.way(v), n=norm(g.way(n)), rgb=None if rgb is None else A3(*rgb) * gain, img=None if img is None else small(img) * gain,
                        A=4 * float(np.linalg.norm(u)) * float(np.linalg.norm(v))))
    def ball(s, p, r, rgb, ghost=1): s.L.append(dict(k=1, ghost=ghost, c=np.array(p, F).reshape(3, 1), r=r, rgb=A3(*rgb), A=math.pi * r * r))
    def done(s):
        pr = []
        for gi, g in enumerate(s.G):
            b = [p for p in g.P if p[0] == BOX]; o = [p for p in g.P if p[0] != BOX]; g.bid = np.arange(len(pr), len(pr) + len(b)); g.oid = np.arange(len(pr) + len(b), len(pr) + len(b) + len(o))
            pr += [(gi,) + p for p in b + o]; g.nb = len(b); g.oth = [p[5] for p in o]; allp = b + o
            g.lo = np.min([p[1] - p[2] for p in allp], 0).reshape(3, 1) - 1e-3; g.hi = np.max([p[1] + p[2] for p in allp], 0).reshape(3, 1) + 1e-3
            if b: C = np.array([p[1] for p in b], F); H = np.array([p[2] for p in b], F); g.bl = [(C - H)[:, k:k + 1] for k in range(3)]; g.bh = [(C + H)[:, k:k + 1] for k in range(3)]
        s.PG = np.array([p[0] for p in pr]); s.PT = np.array([p[1] for p in pr]); s.PC = np.array([p[2] for p in pr], F).T; s.PH = np.array([p[3] for p in pr], F).T
        s.PB = np.array([p[4] for p in pr], F); s.PM = np.array([p[5] for p in pr]); s.PS = [p[6] for p in pr]; s.GR = np.array([g.R for g in s.G]); s.GC = np.array([g.c[:, 0] for g in s.G]).T
        g = lambda k: np.array([m[k] for m in s.M], F)
        s.MA, s.Ms, s.Mr, s.Mm, s.ME, s.Mn = g(0).T, g(1), g(2), g(3), g(4).T, g(6); s.MT = [(i, m[5]) for i, m in enumerate(s.M) if m[5]]
        return s

def small(img): h, w = img.shape[:2]; return img[:h // 12 * 12, :w // 16 * 16].reshape(12, h // 12, 16, w // 16, 3).mean((1, 3)).astype(F)
def look(img, u, v):                         # picture lookup, u v in 0..1, v down
    h, w = img.shape[:2]; x = np.clip(u, 0, 1) * (w - 1); y = np.clip(v, 0, 1) * (h - 1); i = np.minimum(x.astype(np.int32), w - 2); j = np.minimum(y.astype(np.int32), h - 2)
    a = (x - i)[:, None]; b = (y - j)[:, None]
    return ((img[j, i] * (1 - a) + img[j, i + 1] * a) * (1 - b) + (img[j + 1, i] * (1 - a) + img[j + 1, i + 1] * a) * b).T

def trace(S, O, D, T):
    """The nearest hit before T: distances and shape numbers (-1 = nothing)."""
    I = np.full(T.shape, -1, np.int32); T = T.copy()
    for g in S.G:
        o = g.R @ (O - g.c); d = g.R @ D; d = np.where(np.abs(d) < 1e-7, F(1e-7), d); inv = 1 / d
        a = (g.lo - o) * inv; b = (g.hi - o) * inv; n = np.minimum(a, b); f = np.maximum(a, b)
        n = np.maximum(np.maximum(n[0], n[1]), n[2]); f = np.minimum(np.minimum(f[0], f[1]), f[2])
        ix = np.nonzero((n < f) & (f > 0) & (n < T))[0]
        if not ix.size: continue
        o = o[:, ix]; d = d[:, ix]; inv = inv[:, ix]; tt = T[ix]; ii = I[ix]
        if g.nb:
            f = None
            for k in range(3):
                a = (g.bl[k] - o[k]) * inv[k]; b = (g.bh[k] - o[k]) * inv[k]; lo = np.minimum(a, b); hi = np.maximum(a, b)
                if f is None: n, f = lo, hi
                else: np.maximum(n, lo, out=n); np.minimum(f, hi, out=f)
            t = np.where((n < f) & (f > EPS), np.where(n > EPS, n, f), INF); k = t.argmin(0); t = t[k, np.arange(k.size)]; m = t < tt
            tt = np.where(m, t, tt); ii = np.where(m, g.bid[k], ii)
        for sh, num in zip(g.oth, g.oid): t = sh.hit(o, d, inv); m = t < tt; tt = np.where(m, t, tt); ii = np.where(m, num, ii)
        T[ix] = tt; I[ix] = ii
    return T.astype(F), I

def surface(S, O, D, T, I):
    """Position, normal and material at the hits."""
    I = np.maximum(I, 0); P = O + D * T; g = S.PG[I]; R = S.GR[g]; pl = np.einsum('nij,jn->in', R, P - S.GC[:, g]); H = S.PH[:, I]; q = pl - S.PC[:, I]
    n = np.zeros_like(pl); e = H - np.abs(q); k = e.argmin(0); r = S.PB[I]; ar = np.arange(k.size); sg = np.sign(q)
    b = np.clip(1 - e / np.maximum(np.minimum(r, .5 * H), 1e-5), 0, 1) ** 2 * .9; b[k, ar] = 1; n = norm(sg * b)
    ot = np.nonzero(S.PT[I] == OTHER)[0]
    if ot.size:
        io = I[ot]; order = np.argsort(io, kind='stable'); u, st = np.unique(io[order], return_index=True); st = np.append(st, io.size)
        for j, num in enumerate(u): w = ot[order[st[j]:st[j + 1]]]; n[:, w] = S.PS[num].normal(pl[:, w])
    m = S.PM[I]; alb = S.MA[:, m].copy(); em = S.ME[:, m].copy(); ro = S.Mr[m].copy(); sp = S.Ms[m].copy()
    for num, tex in S.MT:
        w = np.nonzero(m == num)[0]
        if w.size:
            t = tex(pl[:, w], q[:, w] / np.maximum(H[:, w], 1e-6), n[:, w])
            if 'alb' in t: alb[:, w] = t['alb']
            if 'emit' in t: em[:, w] = t['emit']
            if 'rough' in t: ro[w] = t['rough']
            if 'spec' in t: sp[w] = t['spec']
            if 'n' in t: n[:, w] = t['n']
    n = np.einsum('nji,jn->in', R, n); n = np.where((n * D).sum(0) > 0, -n, n); me = S.Mm[m]
    return P, n, alb, em, sp, ro, me, S.Mn[m]

def direct(S, P, n, rng, V=None, sp=None, ro=None):
    """Light from the lamps at P: one of them is chosen by how much it could give, then one shadow ray."""
    N = P.shape[1]; W = []; E = []; X = []
    for l in S.L:
        a = rng.random(N, F) * 2 - 1; b = rng.random(N, F) * 2 - 1
        if l['k'] == 0:
            x = l['c'] + l['u'] * a + l['v'] * b; w = x - P; d2 = (w * w).sum(0); w = w / np.sqrt(d2); cl = np.maximum(-(w * l['n']).sum(0), 0)
            rgb = l['rgb'] if l['img'] is None else l['img'][np.minimum(((1 - b) * 6).astype(np.int32), 11), np.minimum(((a + 1) * 8).astype(np.int32), 15)].T
        else:
            w = l['c'] - P; d2 = (w * w).sum(0); w = w / np.sqrt(d2); up = np.where(np.abs(w[1]) > .9, A3(1, 0, 0), A3(0, 1, 0)); s = norm(np.cross(w, up, axis=0)); t = np.cross(s, w, axis=0)
            rr = np.sqrt(np.abs(a)) * l['r']; an = b * F(math.pi); x = l['c'] + (s * np.cos(an) + t * np.sin(an)) * rr - w * (l['r'] * 1.25); w = x - P; d2 = np.maximum((w * w).sum(0), l['r'] ** 2 * .3); w = norm(w); cl = F(1); rgb = l['rgb']
        g = np.maximum((w * n).sum(0), 0) * cl * F(l['A'] / math.pi) / np.maximum(d2, .02); e = rgb * g; W.append(lum(e)); E.append(e); X.append(x)
    W = np.stack(W); tot = W.sum(0); c = np.cumsum(W, 0); u = rng.random(N, F) * tot; k = np.minimum((c < u).sum(0), len(W) - 1); ar = np.arange(N)
    E = np.stack(E)[k, :, ar].T; X = np.stack(X)[k, :, ar].T; pw = W[k, ar]; E = E * np.where(pw > 0, tot / np.maximum(pw, 1e-12), 0)
    go = np.nonzero(tot > 1e-7)[0]; vis = np.zeros(N, F)
    if go.size: w = X[:, go] - P[:, go]; ds = np.sqrt((w * w).sum(0)); w = w / ds; T, I = trace(S, P[:, go] + n[:, go] * 4e-3, w, ds - .02); vis[go] = I < 0
    E = E * vis
    if V is None: return E, None
    gh = np.array([l['ghost'] for l in S.L])[k] > 0
    w = norm(X - P); h = norm(w - V); nh = np.maximum((n * h).sum(0), 0); a2 = np.maximum(ro, .12) ** 4; ds = nh * nh * (a2 - 1) + 1; vh = np.maximum((w * h).sum(0), 0)      # highlight of the same lamp
    fr = sp + (1 - sp) * (1 - vh) ** 5; return E, E * np.minimum(fr * a2 / (4 * ds * ds) / np.maximum(vh, .25), 12) * (gh | (ro > .3)) * (ro > .1) * (np.max(sp, 0) > 0)

def cosdir(n, rng):
    N = n.shape[1]; v = rng.standard_normal((3, N), F); return norm(n + norm(v) * .999)

def render_tile(a):
    S, cam, W, H, y0, y1, spp, seed = a; S = build(S); rng = np.random.default_rng(seed); eye, fw, rt, up, tn = cam
    ys, xs = np.mgrid[y0:y1, 0:W]; ys = ys.ravel().astype(F); xs = xs.ravel().astype(F); N = xs.size
    acc = {k: np.zeros((3, N), F) for k in ('dif', 'spc', 'emi', 'alb', 'nrm', 'pos')}; m2 = np.zeros(N, F)
    for s in range(spp):
        jx = (s * .7548777 + .5) % 1 + rng.random(N, F) * .2 - .1; jy = (s * .5698403 + .5) % 1 + rng.random(N, F) * .2 - .1
        px = ((xs + jx) / W * 2 - 1) * tn * W / H; py = (1 - (ys + jy) / H * 2) * tn; D = norm(fw + rt * px + up * py).astype(F); O = np.broadcast_to(eye, D.shape).astype(F)
        T, I = trace(S, O, D, np.full(N, 1e4, F)); hit = I >= 0; T = np.where(hit, T, 100)
        P, n, alb, em, sp, ro, me, _ = surface(S, O, D, T, I); em = em * hit; alb = alb * hit
        nv = np.maximum(-(n * D).sum(0), 0); f0 = np.where(me > 0, alb, sp); fr = f0 + (1 - f0) * (1 - nv) ** 5 * (1 - ro) ** 2 * np.where(sp > 0, 1, 0); da = alb * (1 - me)
        E, hl = direct(S, P, n, rng, D, f0, ro)
        d = cosdir(n, rng); T2, I2 = trace(S, P + n * 4e-3, d, np.full(N, 60, F)); w = np.nonzero(I2 >= 0)[0]; B = np.repeat(S.amb, N, 1).astype(F)
        if w.size:
            P2, n2, a2, e2, _, _, _, nee = surface(S, P[:, w], d[:, w], T2[w], I2[w]); E2, _ = direct(S, P2, n2, rng); B[:, w] = np.minimum(a2 * (E2 + S.amb) + e2 * (nee == 0), 6)
        E = E + B; sc = hl
        w = np.nonzero(hit & (lum(fr) > .006))[0]
        if w.size:
            r2 = (ro[w] ** 2) * .9; h = norm(n[:, w] + norm(rng.standard_normal((3, w.size), F)) * r2 * rng.random(w.size, F) ** .5); d = D[:, w] - 2 * (D[:, w] * h).sum(0) * h; d = norm(d); dn = (d * n[:, w]).sum(0); d = np.where(dn < .01, norm(d + n[:, w] * (.02 - dn)), d)
            T2, I2 = trace(S, P[:, w] + n[:, w] * 4e-3, d, np.full(w.size, 1e3, F)); C = np.repeat(S.amb * 2, w.size, 1).astype(F); v = np.nonzero(I2 >= 0)[0]
            if v.size:
                P2, n2, a2, e2, s2, _, m2_, nee = surface(S, P[:, w[v]], d[:, v], T2[v], I2[v]); E2, _ = direct(S, P2, n2, rng); C[:, v] = np.minimum(a2 * (E2 + S.amb * 2) + e2 * np.where((nee > 0) & (ro[w[v]] > .3) & (nee < 2), 0, 1), 8)
            sc[:, w] += C * fr[:, w]
        acc['dif'] += E; acc['spc'] += np.minimum(sc, 8); acc['emi'] += np.minimum(em, 30); acc['alb'] += da; acc['nrm'] += n * hit; acc['pos'] += P; m2 += lum(E) ** 2
    r = {k: (v / spp).reshape(3, y1 - y0, W) for k, v in acc.items()}; r['var'] = (np.maximum(m2 / spp - lum(r['dif']).ravel() ** 2, 0) / spp).reshape(1, y1 - y0, W)
    return y0, r

_built = {}
def build(name):
    if name not in _built: _built[name] = SCENES[name]()
    return _built[name]

def camera(S, W, H):
    eye = np.array(S.eye, F); fw = np.array(S.tgt, F) - eye; fw /= np.linalg.norm(fw); rt = np.cross(fw, [0, 1, 0]); rt /= np.linalg.norm(rt); up = np.cross(rt, fw)
    return tuple(v.reshape(3, 1).astype(F) for v in (eye, fw, rt, up)) + (math.tan(math.radians(S.fov) / 2),)

def wavelet(c, var, nrm, pos, its, sl, scale):
    """Edge-stopping filter: spreads light over the same surface only."""
    H, W = c.shape[1:]; ker = [1 / 16, 1 / 4, 3 / 8, 1 / 4, 1 / 16]; nl = nrm / np.maximum(np.sqrt((nrm ** 2).sum(0)), 1e-6)
    for i in range(its):
        s = 1 << i; p = 2 * s; pad = lambda a: np.pad(a, ((0, 0), (p, p), (p, p)), 'edge'); cp, np_, pp, vp = pad(c), pad(nl), pad(pos), pad(var); L = lum(c); lp = np.pad(L, p, 'edge')
        vb = sum(vp[0, p + a:p + a + H, p + b:p + b + W] for a in (-1, 0, 1) for b in (-1, 0, 1)) / 9; k = 1 / (sl * np.sqrt(vb) + .02 * L + 1e-4); ac = np.zeros_like(c); aw = np.zeros((H, W), F); av = np.zeros((H, W), F)
        for y in range(5):
            for x in range(5):
                a, b = y * s, x * s; sl_ = (slice(None), slice(a, a + H), slice(b, b + W)); w = F(ker[y] * ker[x])
                if (y, x) != (2, 2):
                    dn = np.clip((np_[sl_] * nl).sum(0), 0, 1); dn = dn ** 32; dp = np.abs(((pp[sl_] - pos) * nl).sum(0)) * scale; w = w * dn * np.exp(-dp - np.abs(lp[sl_[1:]] - L) * k)
                ac += cp[sl_] * w; aw += w; av += vp[0][sl_[1:]] * w * w
        c = ac / np.maximum(aw, 1e-9); var = (av / np.maximum(aw, 1e-9) ** 2)[None]
    return c

def blur(a, r):
    """Gaussian blur of a (3, h, w) light picture."""
    n = int(r * 3) + 1; k = np.exp(-.5 * (np.arange(-n, n + 1) / r) ** 2); k /= k.sum(); f = lambda v: np.convolve(np.pad(v, n, 'edge'), k, 'valid')
    return np.apply_along_axis(f, 2, np.apply_along_axis(f, 1, a)).astype(F)

def project(S, W, H, p):
    eye, fw, rt, up, tn = camera(S, W, H); d = np.array(p, F).reshape(3, 1) - eye; z = float((d * fw).sum()); return ((float((d * rt).sum()) / z / tn * H / W + 1) * W / 2, (1 - float((d * up).sum()) / z / tn) * H / 2, z)

def render(name, W, H, spp, jobs=4):
    S = build(name); cam = camera(S, W, H); t0 = time.time(); step = max(H // 32, 8); tiles = [(name, cam, W, H, y, min(y + step, H), spp, 1000 + y) for y in range(0, H, step)]; b = None
    with Pool(jobs) as pool:
        for y0, r in pool.imap_unordered(render_tile, tiles):
            if b is None: b = {k: np.zeros((v.shape[0], H, W), F) for k, v in r.items()}
            for k, v in r.items(): b[k][:, y0:y0 + v.shape[1]] = v
    print(f'{name}: {W}x{H}, {spp} samples, {time.time() - t0:.0f} s', flush=True); return b

def develop(name, b):
    """From light to a picture: noise filter, smoke, bloom, film curve, vignette."""
    S = build(name); H, W = b['dif'].shape[1:]; f = W / 640
    d = wavelet(b['dif'], b['var'], b['nrm'], b['pos'], 5 if W > 400 else 4, 3., 6.); s = wavelet(b['spc'], b['var'], b['nrm'], b['pos'], 2, 1.5, 6.)
    c = b['alb'] * d + s + b['emi']
    for pts, w0, w1, gain in S.smoke: c = c + smoke(S, W, H, pts, w0, w1, gain)
    c = c * S.expo; br = np.minimum(c, 6); c = c * .86 + .07 * blur(br, 3 * f) + .045 * blur(br, 11 * f) + .03 * blur(br, 34 * f)
    y, x = np.mgrid[0:H, 0:W].astype(F); r2 = ((x / W - .5) ** 2 * 1.0 + (y / H - .5) ** 2 * 1.1) * 2; c = c * np.clip(1 - .55 * r2 ** 1.3, 0, 1)
    if S.dim: c = c * S.dim(x / W, y / H)
    c = np.maximum(c, 0); g = lum(c); c = np.maximum(g + (c - g) * 1.12, 0)
    c = (c * (2.51 * c + .03)) / (c * (2.43 * c + .59) + .14)                        # film curve
    return np.clip(c, 0, 1) ** (1 / 2.2)

def smoke(S, W, H, pts, w0, w1, gain):
    out = np.zeros((H, W), F); q = [project(S, W, H, p) for p in spline(pts, 40)]; n = len(q); rng = np.random.default_rng(3); y, x = np.mgrid[0:H, 0:W].astype(F)
    for i, (px, py, z) in enumerate(q):
        t = i / n; r = (w0 + (w1 - w0) * t) * W / 640; a = gain * (1 - t) ** 1.2 * min(1, t * 12) / (1 + 3 * t); R = int(r * 3) + 2; x0, x1, y0, y1 = max(int(px) - R, 0), min(int(px) + R, W), max(int(py) - R, 0), min(int(py) + R, H)
        if x0 < x1 and y0 < y1: X, Y = x[y0:y1, x0:x1], y[y0:y1, x0:x1]; dd = np.hypot(X - px, Y - py) / r; out[y0:y1, x0:x1] += a * (np.exp(-dd * dd * 1.5) * .35 + np.exp(-((dd - .8) / .22) ** 2) * .5) * (.4 + 1.2 * vnoise(X * .06, Y * .03, t * 9))
    return np.stack([out * .75, out * .95, out * 1.1])

# ------------------------------------------------------------------ surfaces
def wood(dark, light, ax=0, sc=1., rough=.34, plank=0):
    dk, lt = A3(*dark), A3(*light); b, c = (ax + 1) % 3, (ax + 2) % 3
    def tex(p, q, n):
        u, v, w = p[ax] * sc, p[b] * sc, p[c] * sc; pl = 0
        if plank: v0 = p[2 if ax == 0 else 0] / plank; pl = np.floor(v0); u = u + pl * 7.3; v = v + pl * 3.1
        a = fbm(u * .22, v * .8, w * .8, 2) * 2.4; g = fbm(u * .5, v * 8 + a * 3, w * 8 + a * 3, 3); r = .5 + .5 * np.sin((v + w * .8) * 4.5 + a * 7)
        k = np.clip(.12 + 1.3 * (g - .3) + .34 * r, 0, 1); al = dk + (lt - dk) * k; al = al * (1 - .35 * (vnoise(u * 1.3, v * 46, w * 46) > .74))
        if plank: f = np.abs(v0 - pl - .5); al = al * (.8 + .4 * vnoise(pl * 3.7, 0, 0)) * np.where(f > .485, .25, 1)
        return dict(alb=al, rough=rough + .16 * g)
    return tex
def mottle(col, amt=.3, sc=.6):
    c = A3(*col); return lambda p, q, n: dict(alb=c * (1 - amt + 2 * amt * fbm(p[0] * sc, p[1] * sc, p[2] * sc, 4)))
def shown(img, gain, dirt=0.):              # a picture that shines: a tube, a lit scale, the window
    g = F(gain)
    def tex(p, q, n):
        e = look(img, (q[0] + 1) / 2, (1 - q[1]) / 2) * g; return dict(emit=np.where(np.abs(n[2]) > .3, e, 0))
    return tex
def painted(img, back=(.3, .3, .3)):
    k = A3(*back); return lambda p, q, n: dict(alb=np.where(n[2] > .5, look(img, (q[0] + 1) / 2, (1 - q[1]) / 2), k))
def grille(col, pitch, ax=1):
    c = A3(*col); return lambda p, q, n: dict(alb=c * np.where((p[ax] / pitch) % 1 < .5, .12, 1))

# ------------------------------------------------------------------ pictures on screens
BARS = [(1, 1, 1), (1, 1, .04), (.04, 1, 1), (.04, 1, .04), (1, .04, 1), (1, .04, .04), (.05, .08, 1)]
def tube_look(im, x, y, fall=.35):           # darker corners and a trace of lines
    return im * (1 - fall * (np.abs(x) ** 2.4 + np.abs(y) ** 2.4) / 1.4)[..., None]
def card(w=768, h=576, split=.016, bg=(.055, .15, .2), bars=True):
    """The game's own test card: crosshatch with the guns pulling apart towards the edges, a disc with colour bars."""
    y, x = np.mgrid[0:h, 0:w].astype(F); x = x / w * 2 - 1; y = y / h * 2 - 1; out = np.zeros((h, w, 3), F); ink = np.zeros((h, w, 3), F)
    for c in range(3):
        k = (c - 1) * split; u = x + k * x * (.35 + 1.3 * np.abs(x)) + k * .25 * y * y; v = y + k * .8 * y * (.3 + 1.2 * np.abs(y)) - k * .3 * x * x
        d = np.minimum(np.abs((u * 6.0 + .5) % 1 - .5) / 6.0 * w / 2, np.abs((v * 4.5 + .5) % 1 - .5) / 4.5 * h / 2); ln = np.clip(2.3 - d, 0, 1); ink[..., c] = ln; out[..., c] = bg[c] + ln * .95
        r = np.hypot(u * 4 / 3, v); ring = np.clip(2.6 - np.abs(r - .88) * h / 2, 0, 1); out[..., c] = np.maximum(out[..., c], ring * .95)
        if bars:
            i = np.clip(((u / .75 + 1) * 3.5).astype(int), 0, 6); col = np.array(BARS, F)[:, c][i]; m = (np.abs(u) < .75) & (v > .555) & (v < .888); out[..., c] = np.where(m, col * .85, out[..., c])
            i = np.clip(((u / .5834 + 1) * 3.5).astype(int), 0, 6) / 6; m = (np.abs(u) < .5834) & (v > -.888) & (v < -.667); out[..., c] = np.where(m, i ** 2 * .95 + .01, out[..., c])
            dot = np.clip(3.4 - np.hypot(((u * 6 + .0) % 1 - .5) / 6 * w / 2, ((v * 4.5) % 1 - .5) / 4.5 * h / 2), 0, 1) * (np.abs(u) < .34) * (np.abs(v) < .34); out[..., c] = np.maximum(out[..., c], dot * .9)
    return tube_look(out, x, y)
def bars(w=256, h=192):
    y, x = np.mgrid[0:h, 0:w].astype(F); i = np.minimum((x / w * 7).astype(int), 6); return tube_look(np.array(BARS, F)[i] * .8, x / w * 2 - 1, y / h * 2 - 1)
def raster(col, w=256, h=192, kind=0, seed=1):
    y, x = np.mgrid[0:h, 0:w].astype(F); u = x / w * 2 - 1; v = y / h * 2 - 1; rng = np.random.default_rng(seed); k = np.ones((h, w), F) * .55
    if kind == 1: k = .25 + .75 * np.kron(rng.random((h // 4, w // 4)), np.ones((4, 4)))[:h, :w]                      # snow
    if kind == 2: k = .15 + .95 * np.exp(-(v * 9) ** 2)                                                                # no frame scan: a bright line
    if kind == 3: k = .3 + .5 * (np.sin((u + v * .55) * 16) > 0)                                                       # lost line hold
    if kind == 4: k = np.maximum(np.clip(2 - np.abs((u * 4 + .5) % 1 - .5) * w / 8, 0, 1), np.clip(2 - np.abs((v * 3 + .5) % 1 - .5) * h / 6, 0, 1)) * .9 + .12
    if kind == 5: k = .1 + .9 * np.exp(-((u * 1.1) ** 2 + v * v) * 9)                                                  # dying spot
    return tube_look(k[..., None] * np.array(col, F), u, v)
def text_img(lines, w, h, size, fg, bg, border=None):
    im = Image.new('RGB', (w, h), bg); d = ImageDraw.Draw(im); f = ImageFont.load_default(size)
    if border: d.rectangle([5, 5, w - 6, h - 6], outline=border, width=4)
    for i, t in enumerate(lines): d.text((w / 2, h * (i + .5) / len(lines) + (0 if len(lines) == 1 else (len(lines) / 2 - i - .5) * h * .06)), t, fill=fg, font=f, anchor='mm')
    return (np.asarray(im).astype(F) / 255) ** 2.2
def meter_scale():
    w, h = 360, 220; im = Image.new('RGB', (w, h), (255, 186, 84)); d = ImageDraw.Draw(im); cx, cy = w / 2, h * 1.02; f = ImageFont.load_default(17)
    for r, n in ((176, 30), (150, 20)):
        d.arc([cx - r, cy - r, cx + r, cy + r], 212, 328, fill=(30, 14, 6), width=3)
        for i in range(n + 1):
            a = math.radians(212 + 116 * i / n); L = 14 if i % 5 == 0 else 8; d.line([cx + r * math.cos(a), cy + r * math.sin(a), cx + (r + L) * math.cos(a), cy + (r + L) * math.sin(a)], fill=(30, 14, 6), width=3)
            if r == 176 and i % 5 == 0: d.text((cx + (r + 25) * math.cos(a), cy + (r + 25) * math.sin(a)), str(i * 10), fill=(30, 14, 6), font=f, anchor='mm')
    d.arc([cx - 134, cy - 134, cx + 134, cy + 134], 212, 328, fill=(170, 20, 10), width=4); a = math.radians(287); d.line([cx, cy, cx + 186 * math.cos(a), cy + 186 * math.sin(a)], fill=(120, 6, 4), width=5)
    d.text((cx, h * .80), 'VOLTS', fill=(30, 14, 6), font=ImageFont.load_default(20), anchor='mm'); y, x = np.mgrid[0:h, 0:w]
    a = (np.asarray(im.filter(ImageFilter.GaussianBlur(.7))).astype(F) / 255) ** 2.2; return a * (1.15 - .55 * np.hypot((x / w - .5) * 1.5, y / h - .75))[..., None].clip(.2, 1.2).astype(F)
def city(w=960, h=720, seed=5, top=.45, n=130, drops=1100, glow=(1, 1, 1), low=.92, calmto=.3, rmax=21):
    """A wet window on a night street: blurred lights seen through drops and runs of water."""
    rng = np.random.default_rng(seed); y, x = np.mgrid[0:h, 0:w].astype(F); v = y / h; im = np.array((.004, .010, .019), F) + sstep(.15, .95, v)[..., None] * np.array((.018, .04, .055), F)
    for i in range(26):                                                       # houses
        cx = rng.random() * w; bw = 30 + rng.random() * 60; ty = (top + .02 + rng.random() * .3) * h; m = sstep(ty - 8, ty + 8, y) * sstep(cx - bw - 7, cx - bw + 7, x) * sstep(cx + bw + 7, cx + bw - 7, x); im = im * (1 - .45 * m[..., None]) + m[..., None] * np.array((.004, .007, .010), F)
    cols = [(1, .50, .10), (1, .62, .22), (1, .38, .06), (1, .10, .04), (.10, .85, .70), (.16, .70, 1), (1, .82, .55), (.95, .12, .42)]; pr = np.array([.27, .2, .14, .12, .12, .10, .04, .01])
    for i in range(n):
        r = 5 + rmax * rng.random() ** 1.8; cx = rng.random() * w; cy = (top + (low - top) * rng.beta(2.0, 1.7)) * h; c = np.array(cols[rng.choice(8, p=pr / pr.sum())], F) * (.06 + .70 * rng.random() ** 2.4)
        x0, x1, y0, y1 = max(int(cx - r - 3), 0), int(cx + r + 4), max(int(cy - r - 3), 0), int(cy + r + 4); X, Y = x[y0:y1, x0:x1], y[y0:y1, x0:x1]; d = np.hypot(X - cx, Y - cy); im[y0:y1, x0:x1] += (np.clip((r - d) / 2.5 + .5, 0, 1) * (.65 + .45 * (d / r) ** 3))[..., None] * c
    H = np.zeros((h, w), F)
    def drop(cx, cy, r, sy=1.):
        x0, x1, y0, y1 = max(int(cx - r - 1), 0), int(cx + r + 2), max(int(cy - r * sy - 1), 0), int(cy + r * sy + 2)
        if x1 <= x0 or y1 <= y0: return
        X, Y = x[y0:y1, x0:x1], y[y0:y1, x0:x1]; d = ((X - cx) / r) ** 2 + ((Y - cy) / (r * sy)) ** 2; H[y0:y1, x0:x1] = np.maximum(H[y0:y1, x0:x1], np.sqrt(np.maximum(1 - d, 0)) * r)
    for i in range(drops): drop(rng.random() * w, rng.random() * h, 1.3 + 3.6 * rng.random() ** 3, 1 + .3 * rng.random())
    for i in range(int(drops / 24)):                                          # runs of water, each with a drop at its foot
        cx = rng.random() * w; cy = rng.random() * h * .7; r = 1.6 + 1.9 * rng.random(); L = int((.08 + .4 * rng.random()) * h); dx = 0
        for k in range(0, L, 2): dx = dx * .93 + rng.normal() * .16; cx += dx; drop(cx, cy + k, r * (.45 + .55 * k / L), 1.4)
        drop(cx, cy + L, r * 2.1, 1.35)
    gy, gx = np.gradient(H); q = look(np.minimum(im, 4), ((x - gx * 34) / w).ravel(), ((y - gy * 34) / h).ravel()).T.reshape(h, w, 3); wet = (H > .1)[..., None]
    calm = (.12 + .88 * sstep(calmto - .22, calmto + .12, v))[..., None]; out = np.where(wet, im + (q * .95 + np.clip(-gy - .25, 0, 1.5)[..., None] * np.array((.03, .07, .09), F) - im) * calm, im); return (out * np.array(glow, F)).astype(F)

# ------------------------------------------------------------------ things
def glass_mat(S, img, gain, nee=1): return S.mat((.012, .013, .014), .045, .02, tex=shown(img, gain), nee=nee)
def tv(S, pos, yaw, W, H, D, cab, img, gain, a, b, panel=1.1, light=1., knob=None, mask=None, legs=.12, detail=1, ears=0, trim=None, wide=5, rail=0):
    """A table set. Front at local z = D / 2, foot at y = 0; the controls to the right of the tube."""
    g = S.group(pos, yaw); z = D / 2; t = rail or .17 * min(W, H) / 3; cy = legs + (H - legs) / 2; hh = (H - legs) / 2; cx = -panel / 2; mask = S.dark if mask is None else mask; knob = S.steel if knob is None else knob
    g.box((0, cy, -.14), (W / 2, hh, z - .14), cab, .07)
    for s in (-1, 1): g.box((s * (W / 2 - t), cy, z - .12), (t, hh, .15), cab, .06); g.box((0, cy + s * (hh - t), z - .12), (W / 2 - 2 * t, t, .15), cab, .06); g.box((s * W * .36, legs / 2, 0), (.14, legs / 2 + .01, z * .75), S.dark, .02)
    R = 6 * a; dz = R - math.sqrt(R * R - a * a - b * b); g.box((0, cy, z - .24), (W / 2 - 2 * t, hh - 2 * t, .1), mask, .02); m = glass_mat(S, img, gain, 1 if light else 0); g.add(Glass((cx, cy, z - .13 + dz), a, b, R, wide), m)
    if light: S.rect(g, (cx, cy, z - .12 + dz), (a * .97, 0, 0), (0, b * .97, 0), (0, 0, 1), img=img, gain=gain * light)
    if detail:
        for s in (-1, 1): g.box((cx + s * (a + .10), cy, z - .10), (.028, b + .10, .05), S.gold, .01); g.box((cx, cy + s * (b + .10), z - .10), (a + .12, .028, .05), S.gold, .01)
    if panel > .3:
        px = W / 2 - 2 * t - panel / 2 + .06; ph = hh - 2 * t - .08; g.box((px, cy, z - .13), (panel / 2 - .08, ph, .05), trim if trim is not None else S.brush, .02); r = min(panel * .3, ph * .24)
        for k, yy in enumerate((.66, .1) if detail else (.55, 0)):
            y = cy + ph * yy; g.add(Cyl((px, y, z - .03), r * 1.15, .06, 2), S.dark); g.add(Cyl((px, y, z + .06), r * .8, .12, 2), knob)
            if detail: g.box((px, y + r * .3, z + .2), (r * .09, r * .42, .035), S.dark, .01)
        n = 7 if detail else 4
        for k in range(n): g.box((px, cy - ph * (.32 + .56 * k / (n - 1)), z - .06), (panel / 2 - .2, ph * .024, .035), S.dark, .01)
        if detail: g.box((px, cy + ph * .93, z - .07), (panel * .3, ph * .025, .02), S.gold, .01)
    if ears:
        e = S.group(g.world((0, H, -z * .3))[:, 0], yaw); e.add(Ell((0, 0, 0), (.45, .28, .35), 0, 1), S.dark)
        for s in (-1, 1): e.add(tube([(s * .1, .2, 0), (s * ears * .62, ears, .1)], .028), S.steel); e.add(Ell((s * ears * .62, ears, .1), (.06, .06, .06)), S.steel)
    return g
def lampshade(S, pos, r, h, col, power, bulb=.32, cord=9):
    """An enamel pendant lamp, white inside."""
    g = S.group(pos); en = S.mat(col, .06, .25); wh = S.mat((.8, .74, .62), .0, .6, tex=None); hot = S.mat((.9, .8, .6), 0, .5, emit=(9, 6.0, 2.9), nee=2)
    g.add(Cone((0, 0, 0), 0, h, r, r * .24), en); g.add(Cone((0, -.012, 0), 0, h * .97, r * .97, r * .22), wh); g.add(Cyl((0, h + .16, 0), r * .24, .2, 1), S.brass); g.add(Ell((0, h * .30, 0), (bulb, bulb * 1.15, bulb)), hot); g.add(Cyl((0, h + cord / 2, 0), .035, cord / 2, 1), S.dark)
    S.ball((pos[0], pos[1] + h * .30 - .1, pos[2]), bulb * 1.2, tuple(power * c for c in (9, 5.4, 2.2)), 0); g.shadow = True; return g
def basics(S):
    S.dark = S.mat((.022, .022, .025), .05, .3); S.steel = S.mat((.62, .62, .63), 0, .24, 1); S.brass = S.mat((.78, .50, .17), 0, .22, 1); S.gold = S.mat((.72, .52, .24), 0, .3, 1); S.brush = S.mat((.30, .29, .27), 0, .42, 1); S.copper = S.mat((.75, .33, .16), 0, .35, 1)
    S.walnut = S.mat((.2, .1, .05), .05, .3, tex=wood((.055, .020, .009), (.30, .135, .052))); S.teak = S.mat((.2, .1, .05), .045, .32, tex=wood((.10, .042, .015), (.42, .21, .085))); S.dim = None
def taped(S, ax, y0):                       # a degauss coil: tape round a ring of wire
    return S.mat((.35, .05, .03), .05, .3, tex=lambda p, q, n: dict(alb=np.where((np.arctan2(p[ax] - y0, p[0]) * 26 / math.pi) % 1 < .16, A3(.05, .012, .01), A3(.40, .055, .03))))
def valve(S, g, x, y, z, r=.15, h=.42, k=1.):
    m = S.mat((.05, .04, .04), .06, .05, tex=lambda p, q, n: dict(emit=A3(3.4, .95, .12) * k * np.exp(-(q[1] * 2.2 + .25) ** 2 * 1.6) * (np.abs(n[1]) < .6) + A3(.02, .01, .006)))
    g.add(Cyl((x, y + h, z), r, h, 1), m); g.add(Ell((x, y + 2 * h, z), (r, r * .8, r), 0, 1), S.steel); g.add(Cyl((x, y + .04, z), r * 1.25, .07, 1), S.dark)

def aim(at, a, b):
    """Yaw and pitch that make a mirror at `at` show b to someone at a."""
    at, a, b = (np.array(v, float) for v in (at, a, b)); u = a - at; v = b - at; n = u / np.linalg.norm(u) + v / np.linalg.norm(v); n /= np.linalg.norm(n); return math.degrees(math.atan2(n[0], n[2])), -math.degrees(math.asin(n[1]))

# ------------------------------------------------------------------ the three pictures. One unit is ten centimetres
def title():
    S = Scene(); basics(S); S.eye, S.tgt, S.fov = (-.35, 1.62, 7.9), (-.12, 2.72, 0), 44; S.expo = 1.25; S.amb = A3(.004, .007, .010)
    bench = S.mat((.2, .1, .05), .05, .2, tex=wood((.050, .022, .010), (.21, .098, .042), rough=.13, plank=2.1)); wall = S.mat((.05, .06, .07), .0, .8, tex=mottle((.050, .062, .070)))
    g = S.group(); g.box((0, -.3, 1), (16, .3, 7.2), bench, .05); g.box((0, 4, -7.4), (18, 9, .2), wall)
    img = city(1200, 800, 5, top=.285, n=620, low=.76, drops=1500, calmto=.36, rmax=15); w = S.group((0, 3.6, -6.9)); wn = S.mat((.01, .012, .014), .04, .04, tex=shown(img, 1.5), nee=1); w.box((0, 0, 0), (10.5, 7, .03), wn, .001); S.rect(w, (0, 0, .05), (10.4, 0, 0), (0, 6.9, 0), (0, 0, 1), img=img, gain=6)
    fr = S.mat((.035, .03, .027), .04, .4)
    for x in (-10.5, -5.1, 5.1, 10.5): w.box((x, 0, .14), (.17, 7, .16), fr)
    w.box((0, -6.2, .3), (10.7, .15, .5), fr)
    tv(S, (.42, 0, -2.0), 3.5, 6.6, 4.12, 4.0, S.walnut, card(), 1.2, 2.22, 1.61, panel=1.16, light=5., rail=.13)
    red = taped(S, 1, 1.42)
    c = S.group((-3.62, .02, 1.05), 24, -12); c.add(torus((0, 1.42, 0), 1.24, .18, 2), red); c.box((0, 2.86, 0), (.30, .13, .2), S.dark, .06); c.add(tube(spline([(.1, 2.9, -.1), (.8, 2.7, -.7), (1.1, 1.5, -1.1), (.7, .2, -.9), (-.6, .06, -.5), (-1.6, .06, -.2)], 5), .06), S.dark)
    m = S.group((1.92, .02, 2.55), -14, -13); bake = S.mat((.045, .014, .012), .05, .18); m.box((0, .86, 0), (.70, .86, .3), bake, .1); ms = S.mat((.1, .06, .03), .05, .06, tex=shown(meter_scale() * np.array((1, .86, .7), F), 1.25), nee=1); m.box((0, 1.14, .3), (.58, .38, .03), ms, .02); S.rect(m, (0, 1.14, .35), (.56, 0, 0), (0, .36, 0), (0, 0, 1), rgb=(1, .5, .13), gain=1.3)
    for a, b, h, v in ((0, 1.545, .61, .03), (0, .735, .61, .03)): m.box((a, b, .33), (h, v, .04), S.steel, .02)
    for s in (-1, 1): m.box((s * .6, 1.14, .33), (.03, .42, .04), S.steel, .02); m.add(Cyl((s * .47, .22, .34), .09, .1, 2), S.mat((.5, .03, .02) if s > 0 else (.02, .02, .02), .05, .2))
    m.add(Cyl((0, .42, .34), .24, .09, 2), S.dark); m.box((0, .50, .45), (.03, .14, .02), S.steel, .01)
    k = S.group((-1.92, 0, 2.05), 8); k.box((0, .07, 0), (.62, .07, .34), S.mat((.10, .11, .12), .05, .3), .03)
    for s, h in ((-.42, .86), (.36, .56)): k.add(tube([(s, .1, -.22), (s, h, -.17), (s, h - .12, 0), (s, h, .17), (s, .1, .22)], .032), S.steel)
    i = S.group((-1.96, .73, 2.05), 8, 0, -21); hand = S.mat((.30, .10, .03), .05, .3); i.add(Cyl((.75, .10, 0), .15, .55, 0), hand); i.add(Cyl((.14, .10, 0), .19, .05, 0), S.dark); i.add(Cyl((-.34, .10, 0), .065, .46, 0), S.steel); i.add(Cyl((-.95, .10, 0), .04, .19, 0), S.mat((.6, .3, .2), 0, .3, 1, emit=(.35, .06, .01)))
    i.add(tube(spline([(1.28, .10, 0), (1.7, .05, .1), (2.1, -.12, .5), (2.4, -.1, 1.2)], 5), .045), S.dark)
    M = (2.52, 2.42, 1.75); q = S.group((M[0], 0, M[2])); q.add(Cyl((0, .07, 0), .5, .07, 1), S.dark); q.add(Cyl((.10, 1.2, 0), .05, 1.2, 1), S.steel); q = S.group(M, *aim(M, S.eye, (-.15, 2.1, 0))); q.add(Cyl((0, 0, 0), .66, .04, 2), S.mat((.88, .92, .92), 0, .004, 1)); q.add(torus((0, 0, 0), .68, .06, 2), S.brass)
    tip = i.world((-1.12, .14, 0))[:, 0]; S.smoke = [([tip, tip + [.02, .5, 0], tip + [-.12, 1.1, 0], tip + [.10, 1.8, 0], tip + [-.10, 2.6, 0], tip + [.16, 3.5, 0], tip + [.0, 4.6, 0]], 1.2, 13, .06)]
    S.ball((5.4, 5.2, 5.0), .8, (36, 18.5, 6.4)); S.ball((-6.5, 5.6, 2.6), .7, (3.4, 12, 16)); S.dim = lambda x, y: 1 - .45 * sstep(.30, .02, y); return S.done()

def shop():
    S = Scene(); basics(S); S.eye, S.tgt, S.fov = (.2, 3.5, 13.5), (.15, 1.15, -3), 44; S.expo = 1.35; S.amb = A3(.004, .0065, .009); rng = np.random.default_rng(4)
    bench = S.mat((.2, .1, .05), .05, .24, tex=wood((.055, .025, .011), (.23, .11, .048), rough=.16, plank=1.45)); wall = S.mat((.05, .06, .07), .0, .8, tex=mottle((.075, .105, .108), .3)); front = S.mat((.05, .03, .02), .03, .4, tex=wood((.020, .010, .005), (.066, .031, .014)))
    g = S.group(); g.box((0, -.22, 0), (15, .22, 2.3), bench, .06); g.box((0, -5, 1.6), (15, 4.6, .3), front); g.box((0, 3, -9.3), (20, 9, .3), wall, .01); g.box((0, -6.1, -4), (20, .1, 9), front); g.box((14.5, 3, 0), (.3, 9, 10), wall); g.box((-14.5, 3, 0), (.3, 9, 10), wall)
    for x in (-9, -4.4, .2, 4.8, 9.4): g.box((x, -1.7, 1.94), (2.1, .9, .05), front, .05); g.box((x, -1.55, 2.04), (.5, .06, .05), S.gold, .03)
    img = city(900, 900, 9, top=.40, n=100, drops=1200); w = S.group((-7.9, 4.6, -8.9)); wn = S.mat((.01, .012, .014), .04, .05, tex=shown(img, 1.7), nee=1); w.box((0, 0, 0), (3.5, 3.6, .03), wn, .001); S.rect(w, (0, 0, .05), (3.4, 0, 0), (0, 3.5, 0), (0, 0, 1), img=img, gain=9); fr = S.mat((.16, .10, .055), .04, .4)
    for x in (-3.6, 0, 3.6): w.box((x, 0, .12), (.13 if x else .08, 3.7, .16), fr)
    for y in (-3.65, 3.65): w.box((0, y, .16), (3.75, .15, .3), fr)
    # neon in the window: a set with its aerial, and TV in it, the same from both sides
    pk = S.mat((.2, .05, .05), 0, .5, emit=(7.0, .75, 1.25), nee=1); bl = S.mat((.05, .1, .2), 0, .5, emit=(.5, 3.6, 5.2), nee=1); ne = S.group((-7.9, 5.0, -8.35))
    rr = [(-1.9, -1.1, 0), (-1.75, -1.25, 0), (1.75, -1.25, 0), (1.9, -1.1, 0), (1.9, 1.1, 0), (1.75, 1.25, 0), (-1.75, 1.25, 0), (-1.9, 1.1, 0), (-1.9, -1.1, 0)]; ne.add(tube(rr, .075), pk); ne.add(tube([(-1.0, 2.35, 0), (0, 1.35, 0), (1.0, 2.35, 0)], .06), pk)
    for a in ([(-1.25, .7, 0), (-.15, .7, 0)], [(-.7, .7, 0), (-.7, -.7, 0)], [(.2, .7, 0), (.72, -.7, 0), (1.24, .7, 0)]): ne.add(tube(a, .075), bl)
    S.ball((-7.9, 5.1, -7.4), .9, (15, 1.8, 3.0)); S.ball((-7.9, 5.0, -7.3), .5, (1.2, 8, 11))
    # shelves and the sets waiting on them
    pl = lambda *c: S.mat(c, .05, .22); cabs = [S.walnut, S.teak, pl(.55, .13, .02), pl(.50, .47, .40), S.walnut, pl(.10, .16, .10), pl(.05, .05, .055), pl(.42, .05, .035), S.teak]
    sg = S.group((4.3, 0, -8.0)); sh = S.mat((.2, .12, .06), .04, .4, tex=wood((.05, .024, .011), (.19, .09, .04)))
    for y in (.55, 3.35, 6.1): sg.box((0, y, 0), (7.6, .09, 1.25), sh)
    for x in (-7.5, -2.6, 2.6, 7.5): sg.box((x, 4, -.1), (.09, 5.4, 1.1), sh)
    pics = [(raster((.25, .55, .62)), .16), (raster((.5, .7, .75), kind=1, seed=3), .24), (raster((.35, .8, .85), kind=2), .55), (raster((.3, .6, .6)), .03), (raster((.35, .5, .75), kind=3), .22), (raster((.6, .75, .7), kind=4), .3), (raster((.7, .8, .8), kind=5), .7), (raster((.2, .4, .4)), .02), (bars(), .34)]
    n = 0; order = [0, 3, 1, 5, 2, 6, 8, 4, 7, 3, 1, 0, 5, 2, 7]
    for row, y in enumerate((.64, 3.44, 6.19)):
        x = -7.2
        while x < 6.0:
            W = 1.9 + 1.15 * rng.random(); H = W * (.70 + .14 * rng.random()); H = min(H, 2.25); pn = .0 if n % 4 == 2 else W * .24; a = (W - pn) / 2 - .24; b = min(a * .78, H / 2 - .26); im, gn = pics[order[n % 15]]
            if x + W > 7.3: break
            cb = -2.6 if x < -2.6 < x + W + .1 else 2.6 if x < 2.6 < x + W + .1 else None
            if cb is not None: x = cb + .2; continue
            tv(S, (4.3 + x + W / 2, y, -8.0 + .15 * rng.random()), (rng.random() - .5) * 16, W, H, 1.7, cabs[(n * 4 + row) % 9], im, gn, a, b, panel=pn, light=0, legs=.06, detail=0, wide=4 + n % 3, ears=0 if n % 5 or row == 2 and H > 1.6 else .8); x += W + .18 + .3 * rng.random(); n += 1
    # the open set: picture tube, yoke, chassis and glowing valves, no cabinet
    P = (2.35, .02, .0); Y = -50; o = S.group(P, Y); o.box((0, .16, -.75), (2.1, .16, 2.15), S.mat((.42, .43, .40), 0, .38, 1), .03); im = card(512, 384, .02); gm = glass_mat(S, im, 1.25); o.add(Glass((0, 1.98, 1.42), 1.92, 1.46, 7.4, 5), gm); S.rect(o, (0, 1.98, 1.44), (1.86, 0, 0), (0, 1.42, 0), (0, 0, 1), img=im, gain=8)
    o.box((0, 1.98, .98), (1.98, 1.52, .13), S.mat((.10, .10, .11), .05, .3), .1); o.box((0, 1.98, .83), (2.04, 1.58, .06), S.steel, .03)
    f = S.group(o.world((0, 1.98, .8))[:, 0], Y, -90); f.add(Cone((0, 0, 0), 0, 1.35, 1.75, .42), S.mat((.23, .22, .22), .06, .28)); f.add(torus((0, 1.36, 0), .46, .2, 1), S.copper); f.add(torus((0, 1.62, 0), .36, .17, 1), S.copper); f.add(Cyl((0, 2.2, 0), .16, .75, 1), S.mat((.10, .12, .13), .08, .08)); f.add(Cyl((0, 2.95, 0), .22, .12, 1), S.dark)
    pcb = S.mat((.08, .12, .05), .05, .3, tex=lambda p, q, n: dict(alb=np.where(vnoise(p[0] * 4.1, p[1] * 9, p[2] * 5) > .60, A3(.45, .27, .12), A3(.10, .13, .05)))); o.box((1.25, .37, -.95), (.80, .035, 1.8), pcb, .01)
    for z, h, c in ((.55, .16, (.5, .08, .03)), (.28, .13, (.05, .12, .4)), (-.62, .15, (.5, .36, .08)), (-1.42, .14, (.1, .3, .12)), (-2.45, .2, (.55, .5, .4))): o.add(Cyl((1.86, .40 + h, z), .10, h, 1), S.mat(c, .05, .3))
    for x, z, k, h in ((1.55, -.18, 1., .46), (1.55, -1.02, .9, .46), (1.50, -1.92, 1., .58), (.70, -2.35, .8, .5)): valve(S, o, x, .40, z, r=.19, h=h, k=k * .8)
    o.box((-.9, .9, -2.3), (.5, .55, .45), S.mat((.10, .10, .11), .05, .4), .04); o.add(tube(spline([(.3, 3.05, .1), (.9, 3.3, -.5), (1.35, 2.5, -1.3), (1.0, 1.3, -2.2), (.2, .9, -2.4)], 5), .045), S.mat((.5, .03, .02), .05, .3)); S.ball(o.world((2.5, 1.35, -.9))[:, 0], .30, (26, 8.6, 1.6)); S.ball(o.world((3.6, 4.6, -2.6))[:, 0], .5, (3.5, 8, 10))
    # the rest of the bench
    sc = S.group((-4.9, .02, -.75), 17); sc.box((0, .95, 0), (1.45, .95, 1.2), S.mat((.16, .19, .20), .05, .32), .08); y, x = np.mgrid[0:160, 0:200].astype(F); tr = np.exp(-((y - 80 - 42 * np.sin(x / 200 * 4 * math.pi) * np.exp(-((x % 100) / 70))) / 2.6) ** 2) * 2.4 + .035 + .06 * ((x % 25 < 1.2) | (y % 20 < 1.2)); si = tr[..., None] * np.array((.16, 1, .42), F); m = glass_mat(S, si, 1.2); sc.add(Glass((-.42, 1.02, 1.32), .78, .62, 5, 6), m); S.rect(sc, (-.42, 1.02, 1.34), (.7, 0, 0), (0, .55, 0), (0, 0, 1), rgb=(.03, .20, .09), gain=9); sc.box((-.42, 1.02, 1.2), (.9, .74, .06), S.dark, .03)
    for i in range(6): sc.add(Cyl((.72 + .44 * (i % 2), 1.5 - .5 * (i // 2), 1.24), .14, .1, 2), S.steel if i % 3 else S.dark)
    r = taped(S, 2, 0); S.group((-1.55, .02, .75), 20).add(torus((0, .17, 0), .82, .16, 1), r); mg = S.group((-.15, .02, 1.2), 15); mg.add(Cyl((0, .38, 0), .3, .38, 1), S.mat((.55, .52, .45), .05, .2)); mg.add(torus((.36, .40, 0), .19, .05, 2), S.mat((.55, .52, .45), .05, .2))
    st = S.group((-7.9, .02, .3), 12)
    for i, c in enumerate(((.45, .30, .16), (.34, .23, .13), (.5, .36, .2))): st.box((.1 * (i % 2), .3 + .6 * i, 0), (.85 - .12 * i, .29, .6), S.mat(c, .02, .6), .03)
    bk = S.group((7.2, .02, -.6), -14)
    for i, c in enumerate(((.30, .04, .03), (.04, .12, .16), (.34, .22, .05), (.05, .14, .07), (.2, .2, .2))): bk.box((.34 * i, .95 - .06 * (i % 3), 0), (.15, .95 - .06 * (i % 3), .7), S.mat(c, .04, .4), .02)
    lampshade(S, (-2.2, 5.15, .4), 1.25, .85, (.03, .13, .11), 5.5); S.ball((2, 9, 3), 1.2, (4, 11, 14))
    S.dim = lambda x, y: 1 - .62 * sstep(.68, .80, y); return S.done()

def counter():
    S = Scene(); basics(S); S.eye, S.tgt, S.fov = (.1, 2.75, 11), (0, .42, -6), 44; S.expo = 1.45; S.amb = A3(.005, .006, .007)
    top = S.mat((.2, .1, .05), .05, .2, tex=wood((.070, .028, .012), (.29, .130, .052), rough=.12, plank=1.3)); front = S.mat((.05, .03, .02), .03, .4, tex=wood((.024, .011, .005), (.080, .036, .015))); wall = S.mat((.05, .06, .07), 0, .8, tex=mottle((.085, .100, .085), .25))
    g = S.group(); g.box((0, -.2, 0), (13, .2, 1.9), top, .07); g.box((0, -5, 1.2), (13, 4.6, .3), front)
    for x in (-10, -6, -2, 2, 6, 10): g.box((x, -2.5, 1.52), (1.75, 1.7, .05), front, .08)
    g.box((0, 2, -16.4), (30, 14, .3), wall, .01); g.box((0, -9.6, -7), (30, .1, 12), front); dw = S.mat((.13, .06, .03), .05, .3, tex=wood((.045, .055, .045), (.10, .125, .10), ax=1)); d = S.group((-3.1, 0, -15.9)); img = city(640, 800, 21, top=.30, n=75, drops=900)
    for s in (-1, 1): d.box((s * 4.55, 1, .1), (.45, 11.5, .45), S.teak, .06); d.box((s * 3.45, 1, .05), (.65, 11, .22), dw, .05)
    d.box((0, 9.6, .05), (2.9, .9, .22), dw, .05); d.box((0, -4.6, .05), (2.9, 4.2, .2), dw, .05); d.box((0, 10.9, .1), (5, .45, .5), S.teak, .06); wn = S.mat((.01, .012, .014), .04, .05, tex=shown(img, 2.2), nee=1); d.box((0, 4.2, 0), (2.85, 4.6, .03), wn, .001); S.rect(d, (0, 4.2, .1), (2.8, 0, 0), (0, 4.5, 0), (0, 0, 1), img=img, gain=14); d.add(Ell((3.45, .2, .5), (.26, .26, .26)), S.brass); d.box((3.45, .2, .28), (.2, .7, .03), S.brass, .02)
    sg = S.group((-3.1, 4.4, -15.35), 0, 0, -3); sg.box((0, 0, 0), (1.75, .78, .05), S.mat((.7, .66, .55), .03, .5, tex=painted(text_img(['OPEN'], 420, 188, 128, (150, 22, 14), (238, 226, 196), (150, 22, 14)))), .01); sg.add(tube([(-1.3, .78, 0), (0, 2.1, 0), (1.3, .78, 0)], .035), S.brass)
    bs = S.group((-.4, 9.3, -15.2)); bs.add(Ell((0, 0, 0), (.5, .7, .5), -.2, 1), S.brass)
    tv(S, (1.62, .02, -.35), -13, 3.0, 2.62, 2.5, S.teak, card(512, 384, .012), .95, 1.0, .82, panel=.62, light=5., legs=.1, ears=1.25)
    # the till
    en = S.mat((.045, .075, .07), .06, .16); t = S.group((-1.78, .02, -.55), 19); t.box((0, .30, 0), (1.15, .30, 1.0), en, .07); t.box((0, .95, -.35), (1.12, .42, .62), en, .1); t.box((0, 1.62, -.5), (.95, .30, .34), en, .07); t.box((0, .28, 1.02), (.98, .19, .03), S.brass, .03); t.box((0, .28, 1.06), (.2, .05, .06), S.steel, .03); lab = S.mat((.8, .8, .7), .04, .2, tex=painted(text_img(['3 7 5 0'], 360, 100, 84, (20, 20, 20), (236, 226, 196)))); t.box((0, 1.64, -.15), (.72, .19, .02), lab, .01); t.box((0, 1.95, -.5), (1.0, .04, .38), S.brass, .02)
    k = S.group(t.world((0, .98, .42))[:, 0], 19, 38)
    k.box((0, 0, 0), (1.05, .06, .46), S.dark, .03)
    for r in range(4):
        for c in range(7): k.add(Cyl((-.84 + .28 * c, .13, -.33 + .22 * r), .088, .06, 1), S.mat((.72, .68, .56), .05, .25) if c < 5 else S.mat((.5, .05, .03), .05, .25))
    t.add(Cyl((1.24, .85, -.1), .05, .3, 1), S.steel); t.add(Ell((1.24, 1.22, -.1), (.12, .14, .12)), S.dark)
    b = S.group((-.10, .02, 1.0)); b.add(Cyl((0, .06, 0), .50, .06, 1), S.dark); b.add(Cyl((0, .15, 0), .485, .035, 1), S.brass); b.add(Ell((0, .16, 0), (.45, .44, .45), 0, 1), S.brass); b.add(Cyl((0, .66, 0), .05, .09, 1), S.steel); b.add(Cyl((0, .755, 0), .085, .03, 1), S.steel)
    pad = S.group((.72, .02, 1.30), -20); pad.box((0, .025, 0), (.42, .025, .3), S.mat((.62, .58, .45), .02, .6), .01); pad.add(tube([(-.2, .09, .1), (.3, .09, -.12)], .03), S.mat((.5, .3, .02), .05, .3))
    lampshade(S, (.62, 4.45, .5), 1.15, .8, (.16, .05, .02), 7); S.ball((-3.1, 6, -10), 1.5, (1.6, 5.4, 6.4)); S.ball((3, 8, -9), 1.5, (9, 4.6, 1.7))
    S.dim = lambda x, y: (1 - .62 * sstep(.68, .82, y)) * (1 - .55 * sstep(.27, .10, x)) * (1 - .55 * sstep(.74, .90, x)); return S.done()
SCENES = dict(title=title, shop=shop, counter=counter)

# ------------------------------------------------------------------ 216 colours
def oklab(c):
    c = np.maximum(c, 0) ** 2.2; l = np.cbrt(.4122 * c[..., 0] + .5363 * c[..., 1] + .0515 * c[..., 2]); m = np.cbrt(.2119 * c[..., 0] + .6807 * c[..., 1] + .1074 * c[..., 2]); s = np.cbrt(.0883 * c[..., 0] + .2817 * c[..., 1] + .6300 * c[..., 2])
    return np.stack([.2105 * l + .7936 * m - .0041 * s, (1.9780 * l - 2.4286 * m + .4506 * s) * 1.3, (.0259 * l + .7828 * m - .8087 * s) * 1.3], -1).astype(F)
def near(a, b, k=1):
    """For each row of a the nearest rows of b."""
    d = (a * a).sum(1)[:, None] + (b * b).sum(1)[None] - 2 * a @ b.T; return d.argmin(1) if k == 1 else np.argsort(d, 1)[:, :k]
def quantise(rgb, contrast=.35):
    """rgb: (h, w, 3), 0..1. Gives the picture in palette numbers and the palette in 6 bit values; number 0 is black."""
    h, w = rgb.shape[:2]; rng = np.random.default_rng(2); px = rgb.reshape(-1, 3); sm = px[rng.choice(len(px), min(70000, len(px)), False)]; lab = oklab(sm)
    boxes = [np.arange(len(sm))]                                              # median cut for a start, then k-means
    while len(boxes) < 215:
        i = int(np.argmax([np.ptp(lab[b], 0).max() * len(b) ** .42 for b in boxes])); b = boxes.pop(i); ax = int(np.ptp(lab[b], 0).argmax()); b = b[np.argsort(lab[b, ax])]; boxes += [b[:len(b) // 2], b[len(b) // 2:]]
    C = np.array([lab[b].mean(0) for b in boxes], F); mean = np.array([sm[b].mean(0) for b in boxes])
    for it in range(14):
        k = near(lab, C); n = np.bincount(k, minlength=215); C = np.stack([np.bincount(k, lab[:, j], 215) for j in range(3)], 1) / np.maximum(n, 1)[:, None]; mean = np.stack([np.bincount(k, sm[:, j], 215) for j in range(3)], 1) / np.maximum(n, 1)[:, None]
        e = np.sum((lab - C[k]) ** 2, 1); bad = np.nonzero(n < 6)[0]; C[bad] = lab[np.argsort(-e)[:len(bad) * 40:40][:len(bad)]] if len(bad) and it < 12 else C[bad]; C = C.astype(F)
    six = np.unique(np.clip(np.round(np.nan_to_num(mean) * 63), 0, 63).astype(int), axis=0); six = six[six.sum(1) > 0]
    while len(six) < 215:                                                    # rounding to 6 bits merged some: give the free places to the worst colours
        k = near(lab, oklab(six / 63.).astype(F)); e = np.sum((lab - oklab(six / 63.)[k]) ** 2, 1); add = np.clip(np.round(sm[np.argsort(-e)[::97][:215 - len(six)]] * 63), 0, 63).astype(int); new = np.unique(np.vstack([six, add]), axis=0); new = new[new.sum(1) > 0]
        if len(new) == len(six): six = np.vstack([six, np.repeat(six[-1:], 215 - len(six), 0)]); break
        six = new[:215] if len(new) <= 215 else new[rng.choice(len(new), 215, False)]
    # order: a short walk from colour to neighbouring colour, so that classes of numbers are classes of colours
    L = oklab(six / 63.); left = list(range(215)); walk = [int(L[:, 0].argmin())]; left.remove(walk[0])
    while left: d = ((L[left] - L[walk[-1]]) ** 2).sum(1) + .6 * L[left][:, 0] ** 2 * .12; walk.append(left.pop(int(d.argmin())))
    six = np.vstack([[0, 0, 0], six[walk]]); P = oklab(six / 63.).astype(F); nb = np.argsort(((P[:, None] - P[None]) ** 2).sum(-1), 1)[:, 1:15]
    out = np.zeros(h * w, np.uint8); bay = np.array([[0, 8, 2, 10], [12, 4, 14, 6], [3, 11, 1, 9], [15, 7, 13, 5]]); y, x = np.mgrid[0:h, 0:w]; thr = ((bay[y & 3, x & 3] + .5) / 16).ravel(); full = oklab(px)
    for s in range(0, h * w, 16384):                                         # each pixel: a mix of two near colours in a regular pattern
        v = full[s:s + 16384]; a = near(v, P); A = P[a]; B = P[nb[a]]; ab = B - A[:, None]; dd = np.maximum((ab ** 2).sum(-1), 1e-9); t = np.clip(((v - A)[:, None] * ab).sum(-1) / dd, 0, .5); t = np.round(t * 16) / 16
        err = ((A[:, None] + ab * t[..., None] - v[:, None]) ** 2).sum(-1) + contrast * dd * t * (1 - t); j = err.argmin(1); r = np.arange(len(v)); out[s:s + 16384] = np.where(thr[s:s + 16384] < t[r, j], nb[a, j], a)
    return out.reshape(h, w), six

# ------------------------------------------------------------------ packing: see the head of dos/src/scenes.c for the format
PACKER = r'''
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#define N 307200
#define NM 248
#define NN 53
#define ND 91
#define MAXL 513
static unsigned char p[N]; static float cost[N + 1]; static int bl[N], bd[N], run[NN], nd[NN], lsym[MAXL + 1], lbase[32], lext[32];
static float cm[217][NM], cdd[ND]; static int hm[217][NM], hd[ND]; static unsigned char lm[217][NM], ld[ND];
#define NF 10
static int flen[N][NF], fdist[N][NF];
static int K; static unsigned *out; static long nout; static unsigned bb; static int bc; static long nbits;
static void put(unsigned v, int n) { int i; for (i = 0; i < n; i++) { bb |= ((v >> i) & 1u) << bc; nbits++; if (++bc == 32) { out[nout++] = bb; bb = 0; bc = 0; } } }
static int dsym(int d, int *ext, int *val) { int i, v = d - 1, e; for (i = 0; i < NN; i++) if (nd[i] == d) { *ext = 0; *val = 0; return i; } if (v < 2) { *ext = 0; *val = 0; return NN + v; } e = 31 - __builtin_clz(v); *ext = e - 1; *val = v & ((1 << (e - 1)) - 1); return NN + 2 * e + ((v >> (e - 1)) & 1); }
static void lengths(const int *h, int n, unsigned char *len)    /* Huffman, at most 15 bits */
{
    static long w[600]; static int par[600], idx[600]; int i, k, m, scale = 0; long hh[300];
    for (;;) {
        int max = 0; m = 0; for (i = 0; i < n; i++) { hh[i] = h[i] ? (h[i] >> scale) + 1 : 0; len[i] = 0; if (h[i]) { w[m] = hh[i]; idx[m++] = i; } }
        if (!m) return; if (m == 1) { len[idx[0]] = 1; return; }
        { static char used[600]; int tot = m; memset(used, 0, sizeof used); for (k = 0; k < m - 1; k++) { int a = -1, b = -1; for (i = 0; i < tot; i++) if (!used[i]) { if (a < 0 || w[i] < w[a]) { b = a; a = i; } else if (b < 0 || w[i] < w[b]) b = i; } used[a] = used[b] = 1; w[tot] = w[a] + w[b]; par[a] = par[b] = tot; tot++; } par[tot - 1] = -1;
          for (i = 0; i < m; i++) { int l = 0, q = i; while (par[q] >= 0) { q = par[q]; l++; } len[idx[i]] = l; if (l > max) max = l; } }
        if (max <= 15) return; scale++;
    }
}
static void codes(const unsigned char *len, int n, unsigned *code) { int l, s; unsigned c = 0; for (l = 1; l < 16; l++) { for (s = 0; s < n; s++) if (len[s] == l) code[s] = c++; c <<= 1; } }
static void gam(int v) { int n = 31 - __builtin_clz(v); put(0, n); put(1, 1); put(v & ((1 << n) - 1), n); }
static void table(const unsigned char *len, int n) { int s, last = -1; for (s = 0; s < n; s++) if (len[s]) { gam(s - last); put(len[s], 4); last = s; } gam(n - last); }
static void putcode(unsigned c, int l) { while (l--) put((c >> l) & 1, 1); }
static void parse(void)
{
    int i, j, L; memset(run, 0, sizeof run); cost[N] = 0;
    for (i = N - 1; i >= 0; i--) {
        int c = i ? p[i - 1] * K / 216 : 0; float best = cm[c][p[i]] + cost[i + 1]; int blen = 1, bdist = 0; static float bdc[MAXL + 2]; static int bds[MAXL + 2]; int mx = 0;
        for (j = 0; j < NN; j++) { if (i >= nd[j] && p[i] == p[i - nd[j]]) { if (run[j] < MAXL) run[j]++; } else run[j] = 0; if (run[j] > mx) { for (L = mx + 1; L <= run[j]; L++) bdc[L] = 1e9f; mx = run[j]; } }
        for (j = 0; j < NF && flen[i][j]; j++) if (flen[i][j] > mx) { for (L = mx + 1; L <= flen[i][j]; L++) bdc[L] = 1e9f; mx = flen[i][j]; }
        /* cheapest distance for each length: enter at the full length, then let it fall to the shorter ones */
        for (j = 0; j < NN; j++) if (run[j] >= 2 && cdd[j] < bdc[run[j]]) { bdc[run[j]] = cdd[j]; bds[run[j]] = nd[j]; }
        for (j = 0; j < NF && flen[i][j]; j++) { int e, v, s = dsym(fdist[i][j], &e, &v); float q = cdd[s] + e; if (q < bdc[flen[i][j]]) { bdc[flen[i][j]] = q; bds[flen[i][j]] = fdist[i][j]; } }
        for (L = mx - 1; L >= 2; L--) if (bdc[L + 1] < bdc[L]) { bdc[L] = bdc[L + 1]; bds[L] = bds[L + 1]; }
        for (L = 2; L <= mx; L++) { float q = cm[c][216 + lsym[L]] + lext[lsym[L]] + bdc[L] + cost[i + L]; if (q < best) { best = q; blen = L; bdist = bds[L]; } }
        cost[i] = best; bl[i] = blen; bd[i] = bdist;
    }
}
static double entropy_costs(int it)
{
    int i, c, s, e, v; double tot = 0; memset(hm, 0, sizeof hm); memset(hd, 0, sizeof hd);
    for (i = 0; i < N; i += bl[i]) { c = i ? p[i - 1] * K / 216 : 0; if (bl[i] == 1) hm[c][p[i]]++; else { hm[c][216 + lsym[bl[i]]]++; hd[dsym(bd[i], &e, &v)]++; } }
    for (c = 0; c < K; c++) { long t = 0; lengths(hm[c], NM, lm[c]); for (s = 0; s < NM; s++) t += hm[c][s]; for (s = 0; s < NM; s++) { tot += hm[c][s] * lm[c][s] + (lm[c][s] ? 7 : 0); cm[c][s] = lm[c][s] ? (float)lm[c][s] : (float)(log2(t + 2.0) + 7); } }
    lengths(hd, ND, ld); for (s = 0; s < ND; s++) { tot += hd[s] * ld[s]; cdd[s] = ld[s] ? ld[s] : 14; } for (i = 0; i < N; i += bl[i]) if (bl[i] > 1) { s = dsym(bd[i], &e, &v); tot += e + lext[lsym[bl[i]]]; }
    return tot;
}
int main(void)
{
    static int head[65536], prevp[N]; static const int rows[5] = { 1, 2, 3, 4, 8 }; static const int ks[] = { 1, 8, 16, 24, 36, 54, 72, 108, 216 }; int i, j, k, s, e, v, best = 0; double bt = 1e18;
    if (fread(p, 1, N, stdin) != N) return 1; out = malloc(4 * N);
    for (i = 0, j = 2; i < 32; i++) { lbase[i] = j; lext[i] = i < 8 ? 0 : (i - 4) / 4; for (k = j; k < j + (1 << lext[i]) && k <= MAXL; k++) lsym[k] = i; j += 1 << lext[i]; }
    for (i = 0; i < 8; i++) nd[i] = i + 1; for (j = 0; j < 5; j++) for (i = -4; i <= 4; i++) nd[8 + j * 9 + i + 4] = rows[j] * 640 + i;
    memset(head, -1, sizeof head);
    for (i = 0; i + 4 <= N; i++) { unsigned h = ((p[i] | p[i + 1] << 8 | p[i + 2] << 16 | (unsigned)p[i + 3] << 24) * 2654435761u) >> 16; int q = head[h], n = 0, tries = 400, mx = 3; int L[400], D[400];
        while (q >= 0 && tries--) { int l = 0; while (l < MAXL && i + l < N && p[q + l] == p[i + l]) l++; if (l > mx) { mx = l; if (n < 400) { L[n] = l; D[n++] = i - q; } if (l == MAXL) break; } q = prevp[q]; }
        for (k = 0; k < NF && k < n; k++) { flen[i][k] = L[n - 1 - k]; fdist[i][k] = D[n - 1 - k]; } prevp[i] = head[h]; head[h] = i; }
    for (k = 0; k <= 9; k++) {
        int it, last = k == 9; double t = 0; K = ks[last ? best : k];
        for (i = 0; i < K; i++) for (s = 0; s < NM; s++) cm[i][s] = s < 216 ? 5.f : 6.f; for (s = 0; s < ND; s++) cdd[s] = s < NN ? 5 : 7;
        for (it = 0; it < (last ? 9 : 3); it++) { parse(); t = entropy_costs(it); }
        if (!last && t < bt) { bt = t; best = k; }
    }
    { static unsigned cc[217][NM], dc[ND]; long lits = 0, ms = 0; put(K, 8); for (i = 0; i < K; i++) { table(lm[i], NM); codes(lm[i], NM, cc[i]); } table(ld, ND); codes(ld, ND, dc); { long hb = nbits;
      for (i = 0; i < N; i += bl[i]) { int c = i ? p[i - 1] * K / 216 : 0; if (bl[i] == 1) { putcode(cc[c][p[i]], lm[c][p[i]]); lits++; } else { s = lsym[bl[i]]; putcode(cc[c][216 + s], lm[c][216 + s]); put(bl[i] - lbase[s], lext[s]); s = dsym(bd[i], &e, &v); putcode(dc[s], ld[s]); put(v, e); ms++; } }
      if (bc) out[nout++] = bb; fprintf(stderr, "%ld bytes (tables %ld), %d classes, %ld single pixels, %ld matches\n", nout * 4, hb / 8, K, lits, ms); } }
    fwrite(out, 4, nout, stdout); return 0;
}
'''
def pack(idx, tmp):
    exe = os.path.join(tmp, 'pack')
    if not os.path.exists(exe): open(exe + '.c', 'w').write(PACKER); subprocess.run(['gcc', '-O2', '-w', '-o', exe, exe + '.c', '-lm'], check=True)
    r = subprocess.run([exe], input=idx.tobytes(), stdout=subprocess.PIPE, stderr=subprocess.PIPE, check=True); return np.frombuffer(r.stdout, '<u4'), r.stderr.decode().strip()
def header(name, words, six):
    n = 'scn_' + name; o = [f'/* Made by tools/render_scenes.py: do not edit. The {name} picture, {len(words) * 4} bytes packed. */', f'#define {n.upper()}_WORDS {len(words)}L', f'static const unsigned char {n}_pal[648] = {{']
    p = [str(v) for v in six.ravel()]; o += [','.join(p[i:i + 48]) + ',' for i in range(0, 648, 48)]; o[-1] = o[-1][:-1] + ' };'; o.append(f'static const unsigned long {n}[{len(words)}] = {{'); q = [f'0x{v:X}' for v in words]; o += [','.join(q[i:i + 14]) + ',' for i in range(0, len(q), 14)]; o[-1] = o[-1][:-1] + ' };'
    (ROOT / 'dos/src' / f'{n}.h').write_text('\n'.join(o) + '\n')

def main():
    ap = argparse.ArgumentParser(description='Render the background pictures'); ap.add_argument('names', nargs='*', default=[]); ap.add_argument('--draft', action='store_true'); ap.add_argument('--spp', type=int, default=0); ap.add_argument('--requant', action='store_true'); ap.add_argument('--cache', default=os.path.join(tempfile.gettempdir(), 'convergence_scenes')); ap.add_argument('--out', default=''); ap.add_argument('--size', type=int, default=0); a = ap.parse_args()
    os.makedirs(a.cache, exist_ok=True)
    for name in a.names or list(SCENES):
        W = a.size or (320 if a.draft else 640); H = W * 3 // 4; f = os.path.join(a.cache, f'{name}_{W}.npz')
        if a.requant and os.path.exists(f): b = dict(np.load(f))
        else: b = render(name, W, H, a.spp or (12 if a.draft else 40)); np.savez(f, **b)
        t0 = time.time(); c = develop(name, b).transpose(1, 2, 0); out = pathlib.Path(a.out or a.cache); im = Image.fromarray((c * 255 + .5).astype(np.uint8)); im.save(out / f'{name}_full.png')
        if a.draft: print(f'{name}: developed in {time.time() - t0:.0f} s, {out}/{name}_full.png'); continue
        if W != 640: c = np.asarray(im.resize((640, 480), Image.LANCZOS)).astype(F) / 255
        idx, six = quantise(c); t1 = time.time(); w, msg = pack(idx, a.cache); header(name, w, six)
        p = Image.fromarray(idx); p.putpalette([int(v) * 255 // 63 for v in six.ravel()] + [0] * 120); p.save(ROOT / 'art/scenes' / f'{name}.png', optimize=True); print(f'{name}: {msg}; develop and quantise {t1 - t0:.0f} s, pack {time.time() - t1:.0f} s', flush=True)
if __name__ == '__main__': main()
