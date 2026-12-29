/* The people of 1982: customers, Ed, Bias the cat, and what they say.
   Every portrait is a small facetted bust, turned and lit by two lights: the blue-green of a picture tube
   from the right, a warm lamp from the left. Drawn at twice the size, then averaged and dithered. */
#include "g.h"

/* ---------------- a very small solid renderer ---------------- */
#define BW 256
#define BH 320
#define NOZ (-32000)
typedef struct { int x, y, z; } V3;                 /* model units times 8; x right, y down, z to the viewer */
typedef struct { int r, g, b, sp; } Mat;            /* own colour, and how much it shines */
static short *zb; static u8 *cb;                    /* depth and colour of the bust, BW x BH */
static int yaw_s, yaw_c, pit_s, pit_c, org_x, org_y;
static int clip_l, clip_t, clip_r, clip_b;          /* part of the bust to draw */

static int isq(u32 v) { u32 r = 0, b = 1UL << 30; while (b > v) b >>= 2; while (b) { if (v >= r + b) { v -= r + b; r = (r >> 1) + b; } else r >>= 1; b >>= 2; } return (int)r; }
static V3 mk(int x, int y, int z) { V3 v; v.x = x; v.y = y; v.z = z; return v; }
static V3 turn(V3 a)
{
    V3 o; int z;
    o.x = (a.x * yaw_c + a.z * yaw_s) / 127; z = (a.z * yaw_c - a.x * yaw_s) / 127;
    o.y = (a.y * pit_c + z * pit_s) / 127; o.z = (z * pit_c - a.y * pit_s) / 127;
    return o;
}
/* flat triangle. add = 1: light laid over what is there (glass), no depth written */
static void raster(V3 a, V3 b, V3 c, int cr, int cg, int cb_, int add)
{
    V3 t; int y, xa, xb, za, zc, x, z, dz, n; short *zp; u8 *cp;
    if (a.y > b.y) { t = a; a = b; b = t; }
    if (b.y > c.y) { t = b; b = c; c = t; }
    if (a.y > b.y) { t = a; a = b; b = t; }
    if (c.y == a.y) return;
    for (y = a.y < clip_t ? clip_t : a.y; y < c.y && y <= clip_b; y++) {
        xa = a.x + (c.x - a.x) * (y - a.y) / (c.y - a.y); za = a.z + (c.z - a.z) * (y - a.y) / (c.y - a.y);
        if (y < b.y) { xb = a.x + (b.x - a.x) * (y - a.y) / (b.y - a.y); zc = a.z + (b.z - a.z) * (y - a.y) / (b.y - a.y); }
        else { if (c.y == b.y) continue; xb = b.x + (c.x - b.x) * (y - b.y) / (c.y - b.y); zc = b.z + (c.z - b.z) * (y - b.y) / (c.y - b.y); }
        if (xa > xb) { x = xa; xa = xb; xb = x; z = za; za = zc; zc = z; }
        n = xb - xa; if (!n) continue;
        dz = (zc - za) * 256 / n; z = za * 256;
        if (xa < clip_l) { z += dz * (clip_l - xa); xa = clip_l; }
        if (xb > clip_r + 1) xb = clip_r + 1;
        zp = zb + y * BW + xa; cp = cb + (y * BW + xa) * 3;
        for (x = xa; x < xb; x++, zp++, cp += 3, z += dz) {
            if ((z >> 8) < *zp) continue;
            if (add) { n = cp[0] + cr; cp[0] = (u8)(n > 255 ? 255 : n); n = cp[1] + cg; cp[1] = (u8)(n > 255 ? 255 : n); n = cp[2] + cb_; cp[2] = (u8)(n > 255 ? 255 : n); }
            else { *zp = (short)(z >> 8); cp[0] = (u8)cr; cp[1] = (u8)cg; cp[2] = (u8)cb_; }
        }
    }
}
static V3 proj(V3 a) { V3 o; int d = 2400 - a.z; o.x = org_x + (a.x * 525 + (a.x > 0 ? d / 2 : -d / 2)) / d; o.y = org_y + (a.y * 525 + (a.y > 0 ? d / 2 : -d / 2)) / d; o.z = a.z * 16; return o; }

/* the two lights, unit vectors times 256, and their colours */
static const int Lc[3] = { 200, 30, 156 }, Ll[3] = { -206, -128, 78 };
static const int Cc[3] = { 70, 232, 300 }, Cl[3] = { 390, 214, 84 }, Ca[3] = { 30, 24, 52 };
static int lim(int v) { return v < 0 ? 0 : v > 255 ? 255 : v; }
/* a lit triangle from turned points */
static void face3(V3 a, V3 b, V3 c, const Mat *m, int lift)
{
    int ux = b.x - a.x, uy = b.y - a.y, uz = b.z - a.z, vx = c.x - a.x, vy = c.y - a.y, vz = c.z - a.z;
    int nx = uy * vz - uz * vy, ny = uz * vx - ux * vz, nz = ux * vy - uy * vx, k, d1, d2, s1, s2, r, g, bl;
    while (abs(nx) > 8000 || abs(ny) > 8000 || abs(nz) > 8000) { nx /= 2; ny /= 2; nz /= 2; }
    k = isq((u32)(nx * nx + ny * ny + nz * nz)); if (!k) return;
    if (nz < 0) { nx = -nx; ny = -ny; nz = -nz; }
    nx = nx * 256 / k; ny = ny * 256 / k; nz = nz * 256 / k;
    d1 = (nx * Lc[0] + ny * Lc[1] + nz * Lc[2]) >> 8; if (d1 < 0) d1 = 0;
    d2 = (nx * Ll[0] + ny * Ll[1] + nz * Ll[2]) >> 8; if (d2 < 0) d2 = 0;
    d1 = d1 * (90 + d1 * 166 / 256) >> 8; d2 = d2 * (90 + d2 * 166 / 256) >> 8;      /* a little more contrast than nature */
    s1 = d1 * d1 >> 8; s1 = s1 * s1 >> 8; s2 = d2 * d2 >> 8; s2 = s2 * s2 >> 8;
    r = m->r * (Ca[0] + (Cc[0] * d1 >> 8) + (Cl[0] * d2 >> 8)) >> 8; r += m->sp * (s1 * 120 + s2 * 255) >> 16;
    g = m->g * (Ca[1] + (Cc[1] * d1 >> 8) + (Cl[1] * d2 >> 8)) >> 8; g += m->sp * (s1 * 230 + s2 * 170) >> 16;
    bl = m->b * (Ca[2] + (Cc[2] * d1 >> 8) + (Cl[2] * d2 >> 8)) >> 8; bl += m->sp * (s1 * 255 + s2 * 80) >> 16;
    a.z += lift; b.z += lift; c.z += lift;
    raster(proj(a), proj(b), proj(c), lim(r), lim(g), lim(bl), 0);
}
static void quad(V3 a, V3 b, V3 c, V3 d, const Mat *m, int lift) { face3(a, b, c, m, lift); face3(a, c, d, m, lift); }
/* a flat shape with its own light, for eyes and glass */
static void plain(const V3 *v, int n, int r, int g, int b, int add)
{
    int i; V3 p[12]; if (n > 12) n = 12;
    for (i = 0; i < n; i++) p[i] = proj(turn(v[i]));
    for (i = 1; i + 1 < n; i++) raster(p[0], p[i], p[i + 1], r, g, b, add);
}
/* a lit shape from model points in whole units; side -1 mirrors it, 0 does both */
static void shape(const signed char (*p)[3], int n, int side, const Mat *m)
{
    int i, s; V3 v[12];
    for (s = -1; s <= 1; s += 2) {
        if (side && s != side) continue;
        for (i = 0; i < n; i++) v[i] = turn(mk(p[i][0] * 8 * s, p[i][1] * 8, p[i][2] * 8));
        for (i = 1; i + 1 < n; i++) face3(v[0], v[i], v[i + 1], m, 0);
    }
}

/* ---------------- the face mask: half of it, rows from crown to throat, columns from the middle to the ear ---------------- */
#define FR 18
#define FC 9
static const signed char fmask[FR][FC][3] = {
 {{0,-59,-4},{2,-59,-4},{4,-59,-5},{6,-59,-5},{9,-58,-6},{11,-58,-8},{13,-57,-11},{14,-57,-16},{12,-57,-22}},
 {{0,-53,13},{4,-53,13},{7,-53,12},{11,-53,10},{16,-52,7},{20,-51,3},{23,-50,-3},{25,-49,-11},{23,-49,-22}},
 {{0,-43,24},{4,-43,24},{8,-43,23},{12,-43,21},{18,-42,17},{23,-41,11},{27,-39,3},{30,-37,-7},{29,-36,-20}},
 {{0,-30,30},{4,-30,30},{8,-30,29},{12,-30,28},{18,-30,24},{24,-29,17},{28,-28,8},{31,-26,-4},{31,-25,-19}},
 {{0,-16,30},{4,-16,32},{8,-17,32},{12,-18,31},{17,-19,28},{23,-17,22},{28,-15,11},{31,-14,-3},{31,-14,-18}},
 {{0,-10,29},{3,-9,28},{7,-6,23},{11,-10,26},{17,-10,25},{22,-5,18},{28,-7,10},{32,-6,-3},{31,-6,-18}},
 {{0,-4,31},{3,-4,29},{7,-5,23},{11,-2,25},{17,-2,24},{22,-4,18},{28,-1,12},{32,1,-3},{31,2,-18}},
 {{0,3,35},{3,4,32},{6,5,27},{11,5,27},{17,5,26},{23,5,21},{28,6,12},{31,8,-3},{30,9,-18}},
 {{0,11,42},{3,11,39},{6,12,33},{10,12,28},{17,13,25},{23,13,19},{27,14,10},{30,16,-3},{29,17,-17}},
 {{0,16,36},{3,16,35},{6,16,31},{10,17,28},{16,19,24},{21,20,17},{26,21,8},{29,23,-4},{27,24,-16}},
 {{0,22,34},{3,21,34},{6,22,32},{10,25,28},{14,24,24},{19,25,16},{24,27,6},{27,29,-5},{25,30,-15}},
 {{0,26,34},{3,26,33},{6,26,31},{10,26,27},{14,28,23},{18,30,16},{22,32,6},{25,34,-5},{23,35,-14}},
 {{0,26,33},{3,26,33},{6,26,31},{10,26,27},{14,28,23},{18,30,16},{22,32,6},{25,34,-5},{23,35,-14}},
 {{0,31,33},{3,31,33},{6,30,31},{10,28,27},{13,32,23},{17,35,15},{21,37,6},{23,39,-4},{21,39,-13}},
 {{0,35,29},{3,35,29},{6,35,28},{9,35,26},{13,37,22},{16,40,14},{19,42,6},{21,43,-4},{19,43,-12}},
 {{0,42,32},{3,42,32},{6,42,30},{9,42,27},{12,43,21},{15,45,13},{17,46,5},{18,47,-4},{17,47,-12}},
 {{0,48,26},{3,48,26},{6,48,25},{9,47,22},{12,47,17},{14,48,10},{16,49,3},{17,50,-4},{16,50,-12}},
 {{0,47,8},{3,47,8},{6,47,8},{9,48,6},{11,48,4},{13,49,1},{14,50,-3},{15,51,-7},{15,51,-12}}
};
static const signed char body[4][6][3] = {
 {{0,68,14},{8,65,13},{15,60,6},{20,57,-4},{22,57,-10},{22,58,-14}},
 {{0,80,24},{14,78,23},{28,72,16},{42,68,4},{50,68,-6},{54,70,-14}},
 {{0,94,28},{16,94,28},{34,90,22},{52,84,10},{62,82,-4},{66,84,-14}},
 {{0,116,30},{18,116,30},{38,114,25},{58,110,14},{70,108,0},{76,110,-12}} };

/* ---------------- the cast ---------------- */
enum { ED, NELL, PYM, IRIS, WALTER, KIT, STAN, DEV, MAREN, TAMSIN, FRANCES, VOSS, NWHO };
enum { GL_NONE, GL_ROUND, GL_SQUARE, GL_CAT, GL_HALF };
enum { HT_NONE, HT_PEAK, HT_WOOL, HT_BRIM, HT_BAND };
enum { BD_NONE, BD_TASH, BD_FULL, BD_STUBBLE, BD_SHORT };
enum { CL_SHIRT, CL_TIE, CL_ROLL, CL_COAT, CL_HOOD, CL_SCARF, CL_NURSE, CL_BOW };
enum { EX_NONE, EX_PENCIL, EX_PHONES, EX_RINGS, EX_HEADSET, EX_BUN };
typedef struct {
    const char *name, *role;
    u8 skin[3], hair[3], coat[3], shirt[3];
    signed char wide, jaw, chin, nose, eye, browy, turn;   /* face width, jaw width, chin length, nose, eye opening, brow height, turn of the head */
    u8 glasses, hat, beard, collar, extra;
    signed char hr[4];                                    /* hair: half width, height, depth, bump */
    signed char flare;
    signed char hl[2][9];                                 /* hairline height, front to back, left side then right side; 127 = no hair there */
} Who;
static const Who who_[NWHO] = {
 { "ED", "the owner", {214,164,132}, {150,146,140}, {126,92,56}, {200,196,180}, 1, 1, 1, 3, 0, 0, -9, GL_HALF, HT_NONE, BD_TASH, CL_COAT, EX_PENCIL,
   {34,41,36,3}, 0, {{-46,-45,-40,-26,-12,2,6,8,8},{-46,-45,-40,-26,-12,2,6,8,8}} },
 { "NELL ADEYEMI", "night nurse", {142,92,64}, {44,30,32}, {70,110,160}, {230,236,244}, 0, -1, 0, 0, 1, 0, 9, GL_NONE, HT_NONE, BD_NONE, CL_NURSE, EX_RINGS,
   {41,50,43,9}, 0, {{-36,-36,-33,-24,-10,4,10,12,12},{-36,-36,-33,-24,-10,4,10,12,12}} },
 { "MR PYM", "office manager", {226,184,160}, {92,60,36}, {74,78,96}, {226,226,232}, -3, -2, 3, 2, 0, 0, 7, GL_ROUND, HT_NONE, BD_NONE, CL_TIE, EX_NONE,
   {33,43,36,0}, 0, {{-38,-37,-34,-28,-14,-2,4,6,6},{-44,-45,-43,-30,-14,-2,4,6,6}} },
 { "IRIS LUND", "draws bridges", {232,190,166}, {176,72,36}, {36,44,60}, {60,70,92}, -1, -2, 0, 1, 1, -1, 10, GL_CAT, HT_NONE, BD_NONE, CL_ROLL, EX_BUN,
   {33,43,36,0}, 0, {{-42,-41,-37,-24,-8,4,10,12,12},{-42,-41,-37,-24,-8,4,10,12,12}} },
 { "WALTER BRIGHT", "runs film night", {206,150,118}, {226,222,214}, {96,40,44}, {236,230,214}, 2, 2, 0, 3, -1, 1, 8, GL_NONE, HT_NONE, BD_FULL, CL_BOW, EX_NONE,
   {34,40,36,4}, 0, {{127,127,127,127,-12,4,10,14,14},{127,127,127,127,-12,4,10,14,14}} },
 { "KIT", "second on the score table", {216,166,128}, {30,34,60}, {190,52,60}, {240,200,70}, -1, -3, -2, -1, 1, -1, 11, GL_NONE, HT_BAND, BD_NONE, CL_HOOD, EX_NONE,
   {37,47,41,8}, 0, {{-28,-30,-24,-18,-4,10,16,18,18},{-30,-26,-28,-16,-4,10,16,18,18}} },
 { "STAN MORROW", "night watchman", {200,146,116}, {110,104,100}, {40,48,72}, {150,160,180}, 2, 3, 1, 2, -1, 1, 8, GL_NONE, HT_PEAK, BD_STUBBLE, CL_COAT, EX_NONE,
   {33,40,35,0}, 0, {{127,127,127,-26,-10,2,6,8,8},{127,127,127,-26,-10,2,6,8,8}} },
 { "DEV RAO", "teaches music", {176,116,78}, {34,26,30}, {44,88,82}, {222,186,120}, 0, 0, 1, 2, 0, 0, 9, GL_NONE, HT_NONE, BD_SHORT, CL_SHIRT, EX_PHONES,
   {37,47,40,4}, 10, {{-36,-38,-36,-24,-4,16,30,34,34},{-40,-41,-37,-24,-4,16,30,34,34}} },
 { "DR MAREN HOLT", "weather station", {236,196,174}, {214,178,104}, {196,140,40}, {60,90,120}, 1, 0, 0, 0, 0, 0, 10, GL_NONE, HT_WOOL, BD_NONE, CL_SCARF, EX_NONE,
   {35,42,37,3}, 14, {{127,127,127,-20,6,26,40,46,46},{127,127,127,-20,6,26,40,46,46}} },
 { "TAMSIN REED", "travel agent", {188,130,96}, {92,38,30}, {28,120,128}, {250,220,120}, 0, -2, -1, 0, 1, 0, 9, GL_NONE, HT_NONE, BD_NONE, CL_SHIRT, EX_RINGS,
   {42,49,44,7}, 24, {{-32,-34,-34,-26,0,24,38,46,46},{-40,-41,-38,-26,0,24,38,46,46}} },
 { "FRANCES VALE", "studio engineer", {112,72,54}, {24,22,28}, {84,84,92}, {170,60,60}, -1, -1, 1, 1, 0, 0, 10, GL_SQUARE, HT_NONE, BD_NONE, CL_SHIRT, EX_HEADSET,
   {33,41,35,2}, 0, {{-42,-42,-39,-28,-14,-4,0,2,2},{-42,-42,-39,-28,-14,-4,0,2,2}} },
 { "MR VOSS", "pawn shop", {222,178,150}, {60,52,50}, {60,48,40}, {180,150,90}, 0, 1, 2, 4, -1, 0, 7, GL_NONE, HT_BRIM, BD_TASH, CL_COAT, EX_NONE,
   {33,40,35,0}, 0, {{127,127,127,-24,-8,4,8,10,10},{127,127,127,-24,-8,4,8,10,10}} }
};

static Mat mt(const u8 *c, int k, int sp) { Mat m; m.r = lim(c[0] * k / 100); m.g = lim(c[1] * k / 100); m.b = lim(c[2] * k / 100); m.sp = sp; return m; }
static Mat rgbm(int r, int g, int b, int sp) { Mat m; m.r = r; m.g = g; m.b = b; m.sp = sp; return m; }

/* a cap over the skull: columns run round the head, each from the crown down to its own hairline */
static void cap(int rx, int ry, int rz, int yc, int bump, int flare, const signed char (*hl)[9], const Mat *m)
{
    static const u8 st[8] = { 0, 5, 14, 27, 43, 61, 80, 100 };
    static V3 g[8][17]; int i, j, s, c;
    for (j = 0; j < 17; j++) {
        s = j < 8 ? 0 : 1; c = abs(j - 8);
        for (i = 0; i < 8; i++) {
            int top = yc - ry, end = hl[s][c] == 127 ? top : hl[s][c], y8 = top * 8 + (end - top) * 8 * st[i] / 100, dy = y8 - yc * 8, f, a = c * 16, n;
            if (dy < 0) f = isq((u32)(ry * 8 * ry * 8 - dy * dy)) * 256 / (ry * 8); else f = 256 + flare * dy / 32;
            n = ((i * 7 + j * 5) % 4) - 1; if (i > 0) f += f * n * bump / 200;
            g[i][j] = turn(mk((s ? 1 : -1) * rx * SIN(a) / 127 * f / 32, y8, -4 * 8 + rz * COS(a) / 127 * f / 32));
        }
    }
    for (j = 0; j < 16; j++) {
        s = j < 8 ? 0 : 1; if (hl[s][abs(j - 8)] == 127 && hl[s][abs(j + 1 - 8)] == 127) continue;
        for (i = 0; i < 7; i++) quad(g[i][j], g[i][j + 1], g[i + 1][j + 1], g[i + 1][j], m, 0);
    }
}
static void brim(int rx, int rz, int y, int w, int droop, int from, int to, const Mat *m)     /* columns -8..8 round the head */
{
    int j; V3 a, b, c, d;
    for (j = from; j < to; j++) {
        int s0 = SIN(j * 16), c0 = COS(j * 16), s1 = SIN(j * 16 + 16), c1 = COS(j * 16 + 16);
        a = turn(mk(rx * 8 * s0 / 127, y * 8, -32 + rz * 8 * c0 / 127)); b = turn(mk(rx * 8 * s1 / 127, y * 8, -32 + rz * 8 * c1 / 127));
        c = turn(mk((rx + w) * 8 * s1 / 127, (y + droop) * 8 + 24 * abs(s1) / 127, -32 + (rz + w) * 8 * c1 / 127));
        d = turn(mk((rx + w) * 8 * s0 / 127, (y + droop) * 8 + 24 * abs(s0) / 127, -32 + (rz + w) * 8 * c0 / 127));
        quad(a, b, c, d, m, 0);
    }
}
/* one lens rim as a ring of quads round eight points */
static void lens(int side, int kind)
{
    static const signed char pt[5][8][2] = {
      {{0,0}}, {{-8,0},{-6,-6},{0,-8},{6,-6},{8,0},{6,6},{0,8},{-6,6}}, {{-9,0},{-9,-6},{0,-7},{9,-7},{10,0},{8,6},{0,7},{-8,6}},
      {{-8,0},{-8,-5},{0,-6},{12,-10},{10,-1},{7,5},{0,7},{-6,5}}, {{-8,3},{-9,0},{0,0},{9,0},{8,3},{5,7},{0,8},{-5,7}} };
    int i; Mat m = kind == GL_CAT ? rgbm(210, 40, 60, 160) : kind == GL_HALF ? rgbm(220, 190, 110, 200) : rgbm(70, 60, 64, 200);
    V3 o[8], n[8], q[8]; int dy = kind == GL_HALF ? 1 : -6;
    for (i = 0; i < 8; i++) {
        int px = pt[kind][i][0], py = pt[kind][i][1], z = 34 - (14 + px) * (14 + px) / 70;
        o[i] = turn(mk(side * (14 * 8 + px * 9), dy * 8 + py * 9, z * 8)); n[i] = turn(mk(side * (14 * 8 + px * 7), dy * 8 + py * 7, z * 8 + 6));
        q[i] = mk(side * (14 * 8 + px * 7), dy * 8 + py * 7, z * 8);
    }
    for (i = 0; i < 8; i++) quad(o[i], o[(i + 1) & 7], n[(i + 1) & 7], n[i], &m, 0);
    plain(q, 8, 6, 14, 18, 1);
    { V3 gl[4]; gl[0] = q[side > 0 ? 3 : 1]; gl[1] = q[2]; gl[2] = q[side > 0 ? 7 : 5]; gl[3] = q[side > 0 ? 4 : 0]; plain(gl, 4, 14, 58, 70, 1); }      /* the tube, seen in the glass */
    if (side > 0) { V3 a = turn(mk(-6 * 8, dy * 8 - 8, 34 * 8)), b = turn(mk(6 * 8, dy * 8 - 8, 34 * 8)), c = turn(mk(6 * 8, dy * 8 + 6, 34 * 8)), d = turn(mk(-6 * 8, dy * 8 + 6, 34 * 8)); quad(a, b, c, d, &m, 0); }
    { V3 a = turn(mk(side * 24 * 8, dy * 8 - 10, 20 * 8)), b = turn(mk(side * 33 * 8, -7 * 8, -4 * 8)), c = turn(mk(side * 33 * 8, -5 * 8, -4 * 8)), d = turn(mk(side * 24 * 8, dy * 8 + 6, 20 * 8)); quad(a, b, c, d, &m, 0); }
}

/* the whole bust into zb and cb. blink 0..1, talk = mouth opening 0..6 */
static void bust(int w, int mood, int blink, int talk)
{
    static V3 fg[FR][FC * 2 - 1];
    static const signed char bi[4] = { 0, -4, -3, 4 }, bo[4] = { 0, 2, -3, -2 }, mc[4] = { 0, 2, -4, 2 }, op[4] = { 0, 0, 5, 0 }, lid[4] = { 0, -1, 1, 2 };
    const Who *p = &who_[w]; int r, c, s, i, open;
    Mat skin = mt(p->skin, 100, 50), cheek = mt(p->skin, 100, 60), lipm = mt(p->skin, 86, 90), hair = mt(p->hair, 100, 60), coat = mt(p->coat, 100, 20), shirt = mt(p->shirt, 100, 20), dark, nosem, jawm;
    cheek.g = cheek.g * 92 / 100; cheek.b = cheek.b * 92 / 100; lipm.g = lipm.g * 72 / 100; lipm.b = lipm.b * 78 / 100; nosem = cheek; nosem.sp = 110; jawm = skin;
    if (p->beard == BD_STUBBLE) { jawm.r = (skin.r * 3 + p->hair[0]) / 4 - 20; jawm.g = (skin.g * 3 + p->hair[1]) / 4 - 14; jawm.b = (skin.b * 3 + p->hair[2]) / 4 - 4; }
    dark = rgbm(26, 10, 14, 0);
    if (!zb) zb = (short *)malloc((u32)BW * BH * 2);
    if (!cb) cb = (u8 *)malloc((u32)BW * BH * 3);
    if (!zb || !cb) return;
    for (i = 0; i < BW * BH; i++) zb[i] = NOZ;
    memset(cb, 0, (u32)BW * BH * 3);
    org_x = BW / 2 - p->turn / 2; org_y = 140;
    open = op[mood]; if (talk > open) open = talk;
    /* body first: it does not turn with the head */
    yaw_s = SIN(p->turn / 2); yaw_c = COS(p->turn / 2); pit_s = 0; pit_c = 127;
    for (r = 0; r < 3; r++) for (s = -1; s <= 1; s += 2) for (c = 0; c < 5; c++) {
#define BP(R, C) turn(mk(body[R][C][0] * 8 * s, body[R][C][1] * 8, body[R][C][2] * 8))
        quad(BP(r, c), BP(r, c + 1), BP(r + 1, c + 1), BP(r + 1, c), &coat, 0);
    }
    { static const signed char nk[2][5][2] = { {{0,10},{8,8},{13,1},{15,-8},{14,-16}}, {{0,14},{9,12},{15,4},{18,-6},{17,-16}} };
      for (s = -1; s <= 1; s += 2) for (c = 0; c < 4; c++) quad(turn(mk(nk[0][c][0] * 8 * s, 40 * 8, nk[0][c][1] * 8)), turn(mk(nk[0][c + 1][0] * 8 * s, 40 * 8, nk[0][c + 1][1] * 8)), turn(mk(nk[1][c + 1][0] * 8 * s, 70 * 8, nk[1][c + 1][1] * 8)), turn(mk(nk[1][c][0] * 8 * s, 70 * 8, nk[1][c][1] * 8)), &skin, 0); }
    {   /* collars */
        static const signed char pt_[4][3] = {{1,70,18},{15,57,8},{20,64,12},{11,82,28}}, vee[3][3] = {{0,66,15},{0,100,30},{14,62,12}}, lap[5][3] = {{16,58,8},{24,60,8},{30,76,22},{18,92,31},{3,112,33}};
        static const signed char tie[4][3] = {{0,72,24},{4,73,24},{6,112,34},{0,116,34}}, bow[4][3] = {{0,72,25},{11,67,24},{12,79,27},{0,75,26}}, badge[4][3] = {{20,84,30},{26,83,28},{26,92,29},{20,93,31}};
        Mat tm = rgbm(170, 40, 50, 60), wh = rgbm(236, 236, 230, 40);
        if (p->collar == CL_SHIRT) { shape(vee, 3, 0, &skin); shape(pt_, 4, 0, &shirt); }
        if (p->collar == CL_NURSE) { shape(vee, 3, 0, &wh); shape(pt_, 4, 0, &wh); shape(badge, 4, 1, &wh); }
        if (p->collar == CL_TIE) { shape(vee, 3, 0, &shirt); shape(lap, 5, 0, &coat); shape(tie, 4, 0, &tm); shape(pt_, 4, 0, &shirt); }
        if (p->collar == CL_BOW) { shape(vee, 3, 0, &shirt); shape(lap, 5, 0, &coat); shape(pt_, 4, 0, &shirt); shape(bow, 4, 0, &dark); tm = rgbm(210, 170, 60, 80); shape(bow, 4, 0, &tm); }
        if (p->collar == CL_COAT) { Mat lm = mt(p->coat, 125, 30); shape(vee, 3, 0, &shirt); shape(pt_, 4, 0, &shirt); shape(lap, 5, 0, &lm); }
        if (p->collar == CL_ROLL || p->collar == CL_SCARF || p->collar == CL_HOOD) {
            int k, a, big = p->collar == CL_ROLL ? 0 : p->collar == CL_SCARF ? 5 : 3; const Mat *mm = p->collar == CL_ROLL ? &coat : p->collar == CL_SCARF ? &shirt : &coat;
            for (k = 0; k < 2; k++) for (a = -5; a < 5; a++) {
                int r0 = 17 + big + k * 3, r1 = 20 + big + k * 2, y0 = 52 + k * 8 + (p->collar == CL_HOOD ? 6 : 0), y1 = y0 + 8;
                quad(turn(mk(r0 * 8 * SIN(a * 16) / 127, y0 * 8 + (a & 1) * 8, -24 + r0 * 8 * COS(a * 16) / 127)), turn(mk(r0 * 8 * SIN(a * 16 + 16) / 127, y0 * 8 + ((a + 1) & 1) * 8, -24 + r0 * 8 * COS(a * 16 + 16) / 127)),
                     turn(mk(r1 * 8 * SIN(a * 16 + 16) / 127, y1 * 8, -20 + (r1 + 3) * 8 * COS(a * 16 + 16) / 127)), turn(mk(r1 * 8 * SIN(a * 16) / 127, y1 * 8, -20 + (r1 + 3) * 8 * COS(a * 16) / 127)), mm, 0);
            }
            if (p->collar == CL_HOOD) { static const signed char cord[4][3] = {{6,72,27},{8,72,27},{9,98,33},{7,98,33}}; shape(cord, 4, 0, &shirt); }
        }
    }
    /* head */
    i = p->turn + (mood == 3 ? -2 : 0); yaw_s = SIN(i); yaw_c = COS(i); i = mood == 1 ? 3 : mood == 2 ? -3 : 0; pit_s = SIN(i); pit_c = COS(i);
    for (r = 0; r < FR; r++) for (c = 0; c < FC; c++) {
        int x = fmask[r][c][0] * 8, y = fmask[r][c][1] * 8, z = fmask[r][c][2] * 8;
        x += x * p->wide / 40; if (r >= 9 && c >= 4) x += x * p->jaw / 40;
        if (r >= 13) y += p->chin * 8 * (r - 12) / 4;
        if (r >= 7 && r <= 9 && c <= 2) { z += p->nose * (r == 8 ? 10 : 5); if (c) x += p->nose * 3; if (r == 8) y += p->nose * 4; }
        if (r == 4) { y += p->browy * 6; if (c <= 3) y += bi[mood] * 5; else if (c <= 6) y += bo[mood] * 4; }
        if (r == 5 && c >= 3 && c <= 4) { y += lid[mood] * 8 - p->eye * 6; if (blink) y = fmask[6][c][1] * 8 - 4; }
        if (r == 6 && c >= 3 && c <= 4 && mood == 2) y -= 10;
        if (r == 7 && mood == 2 && c >= 3 && c <= 5) { y -= 12; z += 10; }
        if (r >= 10 && r <= 13 && c >= 2 && c <= 4) { int k = c == 3 ? 8 : 4; y += mc[mood] * k; if (mood == 2) { x += k * 2; z -= k; } if (mood == 3) x -= k; }
        if (r == 12 || r == 13) { if (c <= 2) y += open * (c == 2 ? 6 : 8); }
        if (r >= 14 && r <= 16) y += open * 5;
        if (r == 13 && c > 3) y += open * 4;
        fg[r][8 + c] = turn(mk(x, y, z)); fg[r][8 - c] = turn(mk(-x, y, z));
    }
    for (r = 0; r < FR - 1; r++) for (c = 0; c < FC * 2 - 2; c++) {
        int a = c < 8 ? 7 - c : c - 8; const Mat *m = &skin;       /* a = half column of the cell */
        if (r == 5 && a >= 2 && a <= 4) continue;
        if (r == 11 && a < 3) continue;
        if ((r == 10 || r == 12) && a < 3) m = &lipm;
        else if (r >= 7 && r <= 8 && a <= 1) m = &nosem;
        else if ((r == 7 || r == 8) && a >= 3 && a <= 4) m = &cheek;
        else if (r >= 9 && (a >= 3 || r >= 13)) m = &jawm;
        quad(fg[r][c], fg[r][c + 1], fg[r + 1][c + 1], fg[r + 1][c], m, 0);
    }
    /* eyes: ball, iris, pupil, and the tube reflected in them */
    for (s = -1; s <= 1; s += 2) {
        V3 e[8]; int gx = 14 * 8 * s + 10, gy = -6 * 8 + (mood == 1 ? -4 : 2), gz = 25 * 8;
        static const signed char oc[8][2] = {{3,1},{1,3},{-1,3},{-3,1},{-3,-1},{-1,-3},{1,-3},{3,-1}};
        e[0] = mk(s * 6 * 8, -5 * 8, 23 * 8); e[1] = mk(s * 11 * 8, -12 * 8, 24 * 8); e[2] = mk(s * 17 * 8, -12 * 8, 23 * 8); e[3] = mk(s * 23 * 8, -5 * 8, 18 * 8); e[4] = mk(s * 17 * 8, 0, 23 * 8); e[5] = mk(s * 11 * 8, 0, 24 * 8);
        if (s > 0) plain(e, 6, 150, 196, 206, 0); else plain(e, 6, 150, 146, 140, 0);
        for (i = 0; i < 8; i++) e[i] = mk(gx + oc[i][0] * 10, gy + oc[i][1] * 10, gz); plain(e, 8, 40, 52, 60, 0);
        for (i = 0; i < 8; i++) e[i] = mk(gx + oc[i][0] * 5, gy + oc[i][1] * 5, gz + 2); plain(e, 8, 6, 6, 12, 0);
        e[0] = mk(gx + 5, gy - 18, gz + 4); e[1] = mk(gx + 20, gy - 18, gz + 4); e[2] = mk(gx + 20, gy - 6, gz + 4); e[3] = mk(gx + 5, gy - 6, gz + 4); plain(e, 4, 200, 255, 255, 0);
        /* upper lid line and brow */
        for (c = 2; c < 5; c++) {
            V3 a = fg[5][8 + s * c], b = fg[5][8 + s * (c + 1)], a2 = a, b2 = b; a.y -= 5; b.y -= 5; a2.y += 6; b2.y += 6;
            quad(a, b, b2, a2, &dark, 8);
        }
        for (c = 2; c < 5; c++) {
            V3 a = fg[4][8 + s * c], b = fg[4][8 + s * (c + 1)], a2 = a, b2 = b; int t = c == 4 ? 4 : 0, k = p->beard == BD_FULL || w == ED ? 10 : 0;
            Mat bm = mt(p->hair, 70, 20); a.y -= 12 + k; b.y -= 12 + k - t * 2; a2.y += 14; b2.y += 12 - t * 2;
            quad(a, b, b2, a2, &bm, 26);
        }
    }
    /* mouth */
    if (open) {
        V3 q[8]; int mw = mood == 2 ? 11 : 8, my = 26 * 8 + (mood == 2 ? -8 : 0);
        q[0] = mk(-mw * 8, my + mc[mood] * 4, 26 * 8); q[1] = mk(-4 * 8, my - 16, 30 * 8); q[2] = mk(4 * 8, my - 16, 30 * 8); q[3] = mk(mw * 8, my + mc[mood] * 4, 26 * 8); q[4] = mk(5 * 8, my + open * 10 + 8, 28 * 8); q[5] = mk(-5 * 8, my + open * 10 + 8, 28 * 8);
        plain(q, 6, 34, 8, 14, 0);
        if (mood == 2) { q[0] = mk(-7 * 8, my - 14, 30 * 8 + 4); q[1] = mk(7 * 8, my - 14, 30 * 8 + 4); q[2] = mk(6 * 8, my + 16, 30 * 8 + 2); q[3] = mk(-6 * 8, my + 16, 30 * 8 + 2); plain(q, 4, 196, 214, 214, 0); }
    } else for (c = 0; c < 6; c++) { V3 a = fg[11][5 + c], b = fg[11][6 + c], a2 = a, b2 = b; a.y -= 4; b.y -= 4; a2.y += 5; b2.y += 5; quad(a, b, b2, a2, &dark, 10); }
    /* ears */
    if (p->hr[0] < 40 && p->extra != EX_PHONES) {
        static const signed char ear[6][3] = {{31,-7,-4},{36,-10,-6},{39,-5,-8},{38,3,-8},{35,10,-6},{31,9,-3}}, in[4][3] = {{33,-5,-3},{36,-6,-5},{36,2,-6},{33,5,-3}}; Mat em = cheek, ei = mt(p->skin, 60, 0);
        shape(ear, 6, 0, &em); shape(in, 4, 0, &ei);
    }
    /* beard: the lower face again, a little larger */
    if (p->beard == BD_FULL || p->beard == BD_SHORT) {
        int big = p->beard == BD_FULL ? 1 : 0; Mat bm = mt(p->hair, big ? 100 : 110, 30);
        for (r = 8; r < 17; r++) for (c = 0; c < 16; c++) {
            int a = c < 8 ? 7 - c : c - 8, k, need = r == 8 ? 7 : r == 9 ? 5 : r == 10 ? 4 : r == 11 || r == 12 ? 3 : r == 13 ? (big ? 0 : 1) : 0; V3 q[4];
            if (a < need || a > 7) continue;
            q[0] = fg[r][c]; q[1] = fg[r][c + 1]; q[2] = fg[r + 1][c + 1]; q[3] = fg[r + 1][c];
            for (k = 0; k < 4; k++) { int rr = r + (k > 1), g = (big ? 18 + (rr > 13 ? (rr - 13) * 14 : 0) : 8) + ((rr * 5 + c + (k == 1 || k == 2)) % 3) * (big ? 8 : 3); q[k].x += q[k].x * g / 260; q[k].z += g; if (rr > 12) q[k].y += big ? g : g / 3; }
            quad(q[0], q[1], q[2], q[3], &bm, 0);
        }
    }
    if (p->beard == BD_TASH || p->beard == BD_FULL || p->beard == BD_SHORT) {
        static const signed char ts[6][3] = {{0,18,39},{5,17,37},{12,22,32},{15,28,27},{8,25,35},{0,24,38}}; Mat bm = mt(p->hair, p->beard == BD_SHORT ? 110 : 96, 40); shape(ts, 6, 0, &bm);
    }
    /* hair, hats and what they wear on their heads */
    cap(p->hr[0], p->hr[1], p->hr[2], -18, p->hr[3], p->flare, p->hl, &hair);
    if (p->hat == HT_WOOL) {
        static const signed char h1[2][9] = {{-26,-26,-25,-23,-20,-17,-15,-14,-14},{-26,-26,-25,-23,-20,-17,-15,-14,-14}}, h2[2][9] = {{-38,-38,-37,-35,-32,-29,-27,-26,-26},{-38,-38,-37,-35,-32,-29,-27,-26,-26}}; Mat a = rgbm(180, 50, 60, 10), b = rgbm(230, 224, 210, 10);
        cap(38, 49, 41, -18, 3, 0, h1, &b); cap(40, 50, 42, -18, 4, 0, h2, &a);
        { static const signed char pom[6][3] = {{0,-74,0},{7,-70,2},{7,-62,4},{0,-60,8},{-7,-62,4},{-7,-70,2}}; shape(pom, 6, 1, &b); }
    }
    if (p->hat == HT_PEAK) {
        static const signed char h1[2][9] = {{-28,-28,-28,-27,-26,-25,-24,-24,-24},{-28,-28,-28,-27,-26,-25,-24,-24,-24}}, h2[2][9] = {{-38,-38,-38,-37,-36,-35,-34,-34,-34},{-38,-38,-38,-37,-36,-35,-34,-34,-34}};
        Mat a = rgbm(44, 54, 84, 40), b = rgbm(20, 22, 30, 40), v = rgbm(24, 26, 34, 255), bd = rgbm(230, 190, 80, 255); static const signed char bdg[5][3] = {{0,-41,42},{5,-39,41},{4,-32,41},{0,-29,41},{-4,-33,41}};
        cap(36, 44, 38, -18, 0, 0, h1, &b); cap(44, 42, 44, -20, 0, 0, h2, &a); brim(35, 37, -29, 12, 6, -4, 4, &v); shape(bdg, 5, 1, &bd);
    }
    if (p->hat == HT_BRIM) {
        static const signed char h1[2][9] = {{-28,-28,-27,-26,-25,-24,-24,-24,-24},{-28,-28,-27,-26,-25,-24,-24,-24,-24}}, h2[2][9] = {{-36,-36,-35,-34,-33,-32,-32,-32,-32},{-36,-36,-35,-34,-33,-32,-32,-32,-32}};
        Mat a = rgbm(120, 96, 70, 20), b = rgbm(50, 30, 30, 30); cap(35, 44, 37, -18, 0, 0, h1, &b); cap(36, 47, 38, -18, 0, 0, h2, &a); brim(35, 37, -28, 17, 1, -8, 8, &a);
    }
    if (p->hat == HT_BAND) { int j; Mat a = rgbm(250, 210, 60, 30); for (j = -6; j < 6; j++) { V3 q[4]; int x0 = 304 * SIN(j * 16) / 127, x1 = 304 * SIN(j * 16 + 16) / 127, z0 = 312 * COS(j * 16) / 127, z1 = 312 * COS(j * 16 + 16) / 127; q[0] = turn(mk(x0, -37 * 8, z0 - 16)); q[1] = turn(mk(x1, -37 * 8, z1 - 16)); q[2] = turn(mk(x1, -30 * 8, z1 - 16)); q[3] = turn(mk(x0, -30 * 8, z0 - 16)); quad(q[0], q[1], q[2], q[3], &a, 0); } }
    if (p->glasses) { lens(-1, p->glasses); lens(1, p->glasses); }
    if (p->extra == EX_PENCIL) { static const signed char pn[4][3] = {{33,-16,-2},{35,-14,0},{41,8,-22},{39,6,-24}}; Mat a = rgbm(240, 180, 40, 60); static const signed char pt2[4][3] = {{30,-22,14},{33,-23,13},{39,-7,-10},{37,-5,-10}}; shape(pt2, 4, 1, &a); shape(pn, 4, 1, &a); }
    if (p->extra == EX_RINGS) { static const signed char rg[4][3] = {{35,12,0},{38,16,0},{35,22,0},{32,16,0}}; Mat a = rgbm(250, 210, 90, 255); shape(rg, 4, 0, &a); }
    if (p->extra == EX_BUN) { static const signed char bn[8][3] = {{0,-60,4},{9,-63,2},{12,-70,-4},{8,-77,-6},{0,-79,-6},{-8,-77,-6},{-12,-70,-4},{-9,-63,2}}, pc[4][3] = {{-18,-80,4},{-16,-82,4},{18,-62,8},{16,-60,8}}; Mat a = rgbm(240, 190, 60, 60); shape(bn, 8, 1, &hair); shape(pc, 4, 1, &a); }
    if (p->extra == EX_PHONES || p->extra == EX_HEADSET) {
        int j, big = p->extra == EX_PHONES; Mat a = rgbm(200, 204, 214, 255), b = big ? rgbm(60, 40, 40, 80) : rgbm(34, 36, 44, 120), g = rgbm(180, 150, 100, 120); static const signed char mic[4][3] = {{37,8,0},{38,11,0},{20,33,34},{19,30,34}}, mt2[4][3] = {{21,28,34},{15,28,38},{15,34,38},{21,34,34}};
        for (j = -4; j < 4; j++) { V3 q[4]; int x0 = 42 * 8 * SIN(j * 16) / 127, x1 = 42 * 8 * SIN(j * 16 + 16) / 127, y0 = -18 * 8 - (p->hr[1] + 4) * 8 * COS(j * 16) / 127, y1 = -18 * 8 - (p->hr[1] + 4) * 8 * COS(j * 16 + 16) / 127;
            q[0] = turn(mk(x0, y0, 24)); q[1] = turn(mk(x1, y1, 24)); q[2] = turn(mk(x1, y1 + 8, -40)); q[3] = turn(mk(x0, y0 + 8, -40)); quad(q[0], q[1], q[2], q[3], &a, 0);
            q[0] = turn(mk(x0, y0, 24)); q[1] = turn(mk(x1, y1, 24)); q[2] = turn(mk(x1 * 15 / 16, y1 + 20, 26)); q[3] = turn(mk(x0 * 15 / 16, y0 + 20, 26)); quad(q[0], q[1], q[2], q[3], &a, 0); }
        for (s = -1; s <= 1; s += 2) for (j = 0; j < 8; j++) { int rr = big ? 13 : 9; V3 o = turn(mk(s * 45 * 8, 0, 0)), a1 = turn(mk(s * 42 * 8, rr * SIN(j * 32) * 8 / 127, rr * COS(j * 32) * 8 / 127)), a2 = turn(mk(s * 42 * 8, rr * SIN(j * 32 + 32) * 8 / 127, rr * COS(j * 32 + 32) * 8 / 127)), b1 = turn(mk(s * 34 * 8, rr * SIN(j * 32) * 8 / 127, rr * COS(j * 32) * 8 / 127)), b2 = turn(mk(s * 34 * 8, rr * SIN(j * 32 + 32) * 8 / 127, rr * COS(j * 32 + 32) * 8 / 127)); face3(o, a1, a2, big ? &g : &b, 0); quad(a1, a2, b2, b1, &b, 0); }
        if (!big) { shape(mic, 4, 1, &a); shape(mt2, 4, 1, &b); }
    }
}
static void whole(void) { clip_l = clip_t = 0; clip_r = BW - 1; clip_b = BH - 1; }

/* the framed portrait: average four points, dark tube behind, scan lines, thin bezel */
#define NCACHE 6
static u8 *pc_[NCACHE]; static int pk[NCACHE]; static int pnext;
static void blit(const u8 *s, int x, int y) { int i, j; for (j = 0; j < 160; j++, s += 128) for (i = 0; i < 128; i++) pset(x + i, y + j, s[i]); }
static void portrait(int w, int mood, int blink, int talk, int x, int y)
{
    int i, j, k, key = 1 + w * 64 + mood * 16 + blink * 8 + talk; u8 *o;
    if (w < 0 || w >= NWHO) w = 0;
    mood &= 3;
    for (i = 0; i < NCACHE; i++) if (pk[i] == key && pc_[i]) { blit(pc_[i], x, y); return; }
    k = pnext; pnext = (pnext + 1) % NCACHE;
    if (!pc_[k]) pc_[k] = (u8 *)malloc(128 * 160);
    if (!pc_[k]) return;
    whole(); bust(w, mood, blink, talk); if (!zb || !cb) return;
    o = pc_[k]; pk[k] = key;
    for (j = 0; j < 160; j++) for (i = 0; i < 128; i++) {
        int r = 0, g = 0, b = 0, q, dx = i - 64, dy = j - 72, v = 58 - (dx * dx + dy * dy) / 120, br, bg, bb;
        if (v < 0) v = 0;
        br = 8 + v / 3 + (i < 40 ? (40 - i) / 3 : 0); bg = 10 + v / 2 + (i > 90 ? (i - 90) / 3 : 0); bb = 24 + v + (i > 90 ? (i - 90) / 2 : 0);
        if ((j & 3) == 3) { br = br / 3; bg = bg / 3; bb = bb / 2; }
        for (q = 0; q < 4; q++) { int at = (j * 2 + (q >> 1)) * BW + i * 2 + (q & 1); if (zb[at] == NOZ) { r += br; g += bg; b += bb; } else { r += cb[at * 3]; g += cb[at * 3 + 1]; b += cb[at * 3 + 2]; } }
        o[j * 128 + i] = (u8)dith(i, j, r / 4, g / 4, b / 4);
    }
    for (i = 0; i < 128; i++) for (j = 0; j < 160; j++) {           /* bezel, corners rounded */
        int e = i, f; if (127 - i < e) e = 127 - i; f = j; if (159 - j < f) f = 159 - j;
        if (e + f < 5) { o[j * 128 + i] = 0; continue; }
        if (e == 0 || f == 0 || e + f == 5) o[j * 128 + i] = (u8)GRAY(i + j < 140 ? 15 : 7);
        else if (e == 1 || f == 1 || e + f == 6) o[j * 128 + i] = (u8)GRAY(5);
        else if (e == 2 || f == 2 || e + f == 7) o[j * 128 + i] = 0;
    }
    blit(o, x, y);
}
void person_draw(int who, int mood, int x, int y) { portrait(who, mood, 0, 0, x, y); }


/* ---------------- Bias, the shop cat ---------------- */
static void tri(int x0, int y0, int x1, int y1, int x2, int y2, int c)
{
    int y, t, xa, xb;
    if (y0 > y1) { t = x0; x0 = x1; x1 = t; t = y0; y0 = y1; y1 = t; }
    if (y1 > y2) { t = x1; x1 = x2; x2 = t; t = y1; y1 = y2; y2 = t; }
    if (y0 > y1) { t = x0; x0 = x1; x1 = t; t = y0; y0 = y1; y1 = t; }
    if (y0 == y2) return;
    for (y = y0; y <= y2; y++) {
        xa = x0 + (x2 - x0) * (y - y0) / (y2 - y0);
        if (y < y1) xb = x0 + (x1 - x0) * (y - y0) / (y1 - y0); else xb = y2 == y1 ? x1 : x1 + (x2 - x1) * (y - y1) / (y2 - y1);
        if (xa < xb) hline(xa, xb, y, c); else hline(xb, xa, y, c);
    }
}
static void cat_portrait(int blink, int x, int y)
{
    int cx = x + 64, cy = y + 84, i, w1 = rgbc(204, 102, 51), w2 = rgbc(153, 51, 0), c1 = rgbc(102, 102, 153), c2 = rgbc(51, 51, 102), e = rgbc(153, 255, 102);
    for (i = 0; i < 160; i++) hline(x, x + 127, y + i, (i & 3) == 3 ? C_BLACK : rgbc(0, 0, 51));
    box(x, y, 128, 160, GRAY(13)); box(x + 1, y + 1, 126, 158, GRAY(4));
    clip(x + 2, y + 2, x + 125, y + 157);
    tri(cx - 40, cy + 76, cx, cy + 10, cx, cy + 76, w2); tri(cx + 40, cy + 76, cx, cy + 10, cx, cy + 76, c2);                   /* shoulders */
    tri(cx - 40, cy - 52, cx - 40, cy - 6, cx - 8, cy - 30, w1); tri(cx + 40, cy - 52, cx + 40, cy - 6, cx + 8, cy - 30, c1);   /* ears */
    tri(cx - 35, cy - 42, cx - 34, cy - 14, cx - 16, cy - 28, rgbc(255, 153, 153)); tri(cx + 35, cy - 42, cx + 34, cy - 14, cx + 16, cy - 28, rgbc(153, 102, 153));
    tri(cx - 42, cy - 8, cx, cy - 32, cx, cy + 4, w1); tri(cx + 42, cy - 8, cx, cy - 32, cx, cy + 4, c1);                       /* brow */
    tri(cx - 42, cy - 8, cx, cy + 4, cx - 26, cy + 26, w2); tri(cx + 42, cy - 8, cx, cy + 4, cx + 26, cy + 26, c2);             /* cheeks */
    tri(cx - 26, cy + 26, cx, cy + 4, cx, cy + 36, w1); tri(cx + 26, cy + 26, cx, cy + 4, cx, cy + 36, c1);                     /* muzzle */
    for (i = -1; i <= 1; i++) { tri(cx + i * 7 - 2, cy - 30, cx + i * 7 + 2, cy - 30, cx + i * 5, cy - 14, i < 0 ? rgbc(102, 51, 0) : c2); }
    if (blink) { hline(cx - 27, cx - 10, cy, C_BLACK); hline(cx + 10, cx + 27, cy, C_BLACK); hline(cx - 25, cx - 12, cy + 1, C_BLACK); hline(cx + 12, cx + 25, cy + 1, C_BLACK); }
    else for (i = -1; i <= 1; i += 2) { disc(cx + i * 18, cy - 1, 8, C_BLACK); disc(cx + i * 18, cy - 1, 7, e); fill(cx + i * 18 - 1, cy - 7, 3, 13, C_BLACK); fill(cx + i * 18 + 3, cy - 5, 2, 2, C_WHITE); }
    tri(cx - 5, cy + 12, cx + 5, cy + 12, cx, cy + 18, rgbc(255, 153, 153));
    line(cx, cy + 18, cx - 7, cy + 24, C_BLACK); line(cx, cy + 18, cx + 7, cy + 24, C_BLACK);
    for (i = 0; i < 3; i++) { line(cx - 14, cy + 15 + i * 4, cx - 52, cy + 8 + i * 8, GRAY(20)); line(cx + 14, cy + 15 + i * 4, cx + 52, cy + 8 + i * 8, rgbc(153, 204, 255)); }
    unclip();
}

/* ---------------- what they say ----------------
   in: the customer brings the set. ed: what to look for. out: the customer when it went very well. why: Ed, on why it worked. */
typedef struct { u8 who, mood; const char *in[4], *ed[3], *out[2], *why[3]; } Tale;
#define NTALE 30
static const Tale tale[NTALE] = {
 { NELL, 1, { "It is the portable from the nurses' station.", "The picture has wandered off to one side, and half of", "every name has gone with it. I have been calling people", "Mr Son and Mrs Ham." },
   { "Nothing is broken. The picture is all there, only not in the middle.", "Put up the crosshatch and compare the margins, left and right.", 0 },
   { "Whole names! Mr Robinson will be so pleased.", "So will Mrs Cunningham." },
   { "A pulse in the signal says when each line begins. Shift that moment, or", "send a little steady current through the yoke, and the picture slides.", "Always centre first: size is measured from the middle." } },
 { PYM, 3, { "Every column in my accounts leans. I straightened the desk.", "I straightened the building, as far as I was able.", "I now believe it is the machine.", 0 },
   { "The yoke is the copper collar that steers the beam. It has slipped round", "on the neck and taken the picture with it. Turn it back, and gently:", "the neck is thin glass with nothing inside." },
   { "Upright. I shall tell the desk it was never in doubt.", 0 },
   { "Turn the yoke and the whole picture turns, because the yoke is what says", "which way is up. Level the middle line to the bezel, then do up the clamp.", 0 } },
 { IRIS, 1, { "I draw bridges. On paper the towers are straight.", "On this screen they bow, and the whole span has shrunk.", "The contractor has only seen the screen.", 0 },
   { "The edges of a screen are further from the gun than the middle, so a", "picture bows by itself. The set corrects it, and this correction has", "drifted. Straighten the sides first, then set the width." },
   { "Straight towers. He can have his bridge.", 0 },
   { "The cure is to make the line scan a little wider halfway down the screen", "than at the top and bottom. That is all pincushion correction is, and", "one small preset on the board decides how much." } },
 { WALTER, 1, { "Film night at the chapel hall. Every wheel is an egg", "and the captions have slid out of sight.", "We sang from memory. It did not go well.", 0 },
   { "Height and vertical position. Centre it first. Then look at the circle", "on the crosshatch and set the height until it is round.", 0 },
   { "Round wheels, and words to sing. You must come on Thursday.", "There are biscuits." },
   { "Height is how far the field coils swing the beam, sixty times a second.", "The circle is the honest judge. Your eye forgives an egg after ten", "minutes. The circle never does." } },
 { KIT, 1, { "I am four hundred points behind the high score and I", "cannot see what is killing me. It is all fuzzy, and the", "dark bits are grey.", 0 },
   { "Two controls, two patterns. Focus on the crosshatch: make the lines thin.", "Then F5 for the black level. The left bar must vanish into the black, and", "the next one must only just show." },
   { "I can see the edges of EVERYTHING.", "It was a moth. I was being killed by a moth." },
   { "Focus is a few thousand volts that squeeze the beam to a point. Black", "level is where the beam just cuts off. Set it too high and black is grey.", "Too low, and whatever hides in the dark stays hidden." } },
 { STAN, 0, { "Nights at the car park. Twelve dark corners, one screen.", "If a man stood in one of them I would not know it.", "I have been waving at all twelve, in case.", 0 },
   { "Black level only. On the PLUGE pattern the second bar must just show.", "Think of that bar as your man in the corner.", 0 },
   { "There is somebody in corner nine.", "There has BEEN somebody in corner nine. Excuse me a moment." },
   { "The signal had him all along. With the black level too low, everything", "darker than a street lamp came out the same black.", 0 } },
 { DEV, 1, { "I bought new loudspeakers. Enormous. The sound is wonderful.", "Now there is a purple cloud in the corner of the picture,", "and it does not go away when the music stops.", 0 },
   { "Loudspeakers have magnets in them. Behind the glass is a thin steel mask,", "and it has been magnetised. Look at a plain field, then press D.", "And tell him to move the speakers." },
   { "It went round in swirls, and then it was simply gone.", "I shall move the speakers. Possibly the piano." },
   { "The coil swings the steel's magnetism to and fro, a little less each time,", "until there is none left. The dying away is what does it. Cut it short", "and you leave the mask worse than you found it." } },
 { NELL, 1, { "I have moved house. The set came in the van with my mother.", "Now red is not red any more on one side. The ambulance on", "the hospital programme is orange. I notice these things.", 0 },
   { "I have degaussed it already, and it made no difference. So the beams are", "landing beside their own stripes. Purity rings, on the red field: spread", "the tabs to push, turn the pair to steer. Press X to watch them land." },
   { "Now THAT is an ambulance. I would know it anywhere.", 0 },
   { "The rings push all three beams together, until each one comes through the", "slots at the angle that lands it on its own colour. A knock in a van is", "enough to spoil it." } },
 { MAREN, 1, { "The radar display. Green is light rain and red means run.", "Today the storm off the coast is both, and mauve.", "I would like to know which one it is.", 0 },
   { "Two faults, one lying on the other. A patch that the rings cannot shift", "is magnetism. Clear that first or you will chase it all night.", 0 },
   { "Red. Twelve miles out, and moving away.", "I can send the lifeboat crew home." },
   { "The rings can only move the whole picture. A magnetised patch bends the", "beams in one place. Set the rings before you degauss, and you have set", "them wrong everywhere else." } },
 { PYM, 3, { "The new colour terminal. Every letter has a red shadow on", "one side and a blue one on the other. My totals look as", "though they are about to jump out.", 0 },
   { "Three guns, three beams, and red and blue have parted company. The", "four-pole rings move those two in opposite directions. Spread the tabs to", "see which way they go, then turn the pair until they meet." },
   { "One set of figures. They are not good figures.", "But there is one set." },
   { "Green runs down the middle of the neck, where the rings' fields cancel, so", "it stays put. The four-pole ring pushes the two outer beams opposite ways.", "Set it at the centre of the screen and leave the corners for later." } },
 { KIT, 1, { "Now there are three of everything. Three ships. Three moths.", "I shot the wrong one for an HOUR.", "I am six hundred points behind.", 0 },
   { "Two jobs, and the order matters. Four-pole first: lay red on blue and you", "get magenta. Then the six-pole carries the magenta across to green.", 0 },
   { "One ship. One moth. No excuses.", "Oh no." },
   { "The four-pole moves red and blue apart or together. The six-pole moves", "them as a pair. One job each. Do it the other way about and you go round", "in circles. I did, for most of 1974." } },
 { TAMSIN, 1, { "The departures screen at the agency. Everything has a green", "twin. A gentleman bought two tickets to Lisbon and says", "he only ever saw one and a half.", 0 },
   { "Look closely: the other twin is magenta, not red and not blue. So those", "two agree with each other already. Only the pair needs moving.", "Six-pole rings, and nothing else." },
   { "One Lisbon! He is keeping both tickets.", "He has met someone." },
   { "Reading the colours first saves half the work. Red and blue together make", "magenta. If you see magenta and green, the four-pole is right already.", "Leave it alone." } },
 { IRIS, 1, { "The bridge screen again. The middle is perfect now.", "But in one corner every line comes apart into colours,", "like a cable fraying. I do not like that near a bridge.", 0 },
   { "The rings act on the whole picture, so they cannot help one corner. A", "strip is a small magnet that works on what is near it. Slide one under the", "front of the yoke, at the place nearest the fault." },
   { "Not a strand out of place.", "The bridge opens on Friday. I have been told to bring scissors." },
   { "A magnet's pull falls off quickly with distance. Most days that is a", "nuisance. Here it is the whole trick: the strip mends the near corner,", "and the rest of the picture never notices." } },
 { FRANCES, 1, { "The picture monitor from the studio. First live programme", "tonight. The presenter has a red ear and a blue ear, and", "something is wrong at the edge. We are on air in an hour.", 0 },
   { "An hour is plenty. The centre first, with the four-pole. Only when the", "middle is white do you look at the edge and reach for a strip.", "The wedges are tight, so nobody touches the yoke." },
   { "Two normal ears. On air in four minutes.", "Stay and watch. You have earned the chair." },
   { "Move the rings and every edge moves too, so a strip fitted early is fitted", "wrong. The centre, then the edges.", 0 } },
 { WALTER, 1, { "We carried the chapel set down the stairs, and something", "rattled. I shook it to be sure. It rattled again.", "Now the edges are pink and green, all the way round.", 0 },
   { "That rattle is a rubber wedge. Three of them hold the yoke at its angle on", "the glass, and one has come unstuck. This is the one time you tilt the yoke.", "When all three are tight, leave it alone and use a strip." },
   { "Clean to the edges, and it no longer rattles.", "I shook it. I am sorry. I will not do that again." },
   { "On a sound set the wedges are glued, and moving the yoke undoes the purity", "and the centre as well. So in somebody's front room it is always a strip.", "The yoke is for when the yoke has moved." } },
 { PYM, 1, { "My own set, from home. It went pop during the news.", "I assumed it was a protest. There has been nothing since,", "neither news nor protest.", 0 },
   { "A new kind of work. No more turning things: now you measure. Start where", "the electricity comes in. Fuses do not blow for fun, so find what killed", "this one before you fit another." },
   { "The news is back.", "I had forgotten how much of it there is." },
   { "A shorted part draws more current than the fuse will stand, and the fuse", "dies to save the rest. It is the witness, never the culprit.", 0 } },
 { TAMSIN, 0, { "It shows one bright line, straight across the middle.", "My son has watched it for two days.", "He says it is about the sea.", 0 },
   { "The line scan must be working, or there would be no high voltage and no", "line. What has gone is the field scan, the part that moves the beam down", "the screen. Keep it dim while you work: that line burns the phosphor." },
   { "He says the old programme was better.", "I disagree." },
   { "One bright line tells you a lot. The supply is good, the line stage is", "good, the tube is good. Everything you rule out by looking is an hour", "you keep." } },
 { STAN, 0, { "This is not mine. I am carrying it for the landlord.", "The picture wobbles like jelly, with dark bars going up it.", "The regulars blame the beer. It is the one thing it is not.", 0 },
   { "Bars that keep step with the mains come from the mains. Something that", "should smooth the supply has stopped smoothing. Use the scope: a meter", "shows you the average, the scope shows you the ripple." },
   { "Steady as a post. They are back to blaming the football.", "And corner nine got eighteen months." },
   { "The big capacitor fills on every peak of the mains and feeds the set in", "between. Heat dries them out over the years, until they hold too little", "and the dips show on the screen. Always suspect it. Often guilty." } },
 { MAREN, 1, { "This one is my own. Everyone on it looks seasick.", "Even the man with the weather, who is a colleague.", "He has never looked well, but he was never that colour.", 0 },
   { "White has turned cyan. Take red away from white, and cyan is what is", "left. So one colour is missing and two are fine. That is a small part of", "the set. Go to the neck board and compare the three drives." },
   { "He looks well! He must have had good news.", "High pressure, I expect." },
   { "Three drives side by side, all meant to be alike. When one is out, the", "other two are your service sheet. Compare, do not guess.", 0 } },
 { KIT, 1, { "I work weekends at the arcade now. This machine ate a fuse.", "I gave it another. It ate that too. It has had nine.", "They say the fuses are coming out of my wages.", 0 },
   { "Do not feed it a tenth. Something behind the fuse is a dead short. Power", "off, meter on ohms, and measure across the big parts until one of them", "reads next to nothing." },
   { "It WORKS. And the high score on it is mine.", "It was mine before. But still." },
   { "The line output transistor has the hardest job in the set. It switches the", "supply nearly sixteen thousand times a second. When it goes it usually", "goes short, and takes the fuse with it." } },
 { WALTER, 1, { "The big console from the hall. Some days it works if I", "hit it. I do not like to hit things.", "Today I hurt my hand, and I think it was pleased.", 0 },
   { "A set that answers to a slap nearly always has a bad joint. Look for a", "fine ring in the solder round a heavy part. Then measure: where does the", "signal stop?" },
   { "It came on the moment I looked at it.", "We need never argue again." },
   { "Heavy parts get hot and swell, cool and shrink, every evening for years.", "In the end the solder cracks in a ring round the leg. Melt it, add fresh", "solder, and it is good for another ten years." } },
 { TAMSIN, 1, { "The set in the travel agents' cafe. The top of every head is", "folded over. The newsreader has two foreheads.", "People have stopped eating to look at it.", 0 },
   { "Sixty times a second the beam has to fly from the bottom back to the top.", "It is arriving late, and the first lines land on top of each other. One", "capacitor gives it the push. It lives next to the hottest part up front." },
   { "One forehead each. They are eating again.", "One of them has sent the soup back." },
   { "Heat is what dries a capacitor, and that one sits beside a heat sink all", "its life. Fit the 105 degree kind and you will not see this set again.", 0 } },
 { DEV, 1, { "It is from the school. The picture shrinks whenever", "something exciting happens. So do the pupils.", "Then it creeps back when it thinks nobody is looking.", 0 },
   { "Small, dim and soft, all together. Do not chase three faults. Ask what", "all three have in common, and measure that first.", 0 },
   { "It held still for a whole volcano.", "So did the pupils. That is a first." },
   { "Everything in a set hangs on the B+. When several things go weak at once", "it is seldom several things. Fit the part, set the 120 volts, and watch", "the rest come back by themselves." } },
 { STAN, 0, { "From the bus station. My cousin runs it. It has never been", "switched off. Not once, in eleven years. Until Tuesday.", "It was the switch that upset it, he thinks.", 0 },
   { "Nothing in there is broken. It is all just old. More than one part has", "dried out, so mend one, look at the screen again, and let it tell you", "about the next. Adjust nothing until the parts are good." },
   { "He has switched it on and thrown away the switch.", 0 },
   { "The parts first, then the supply, then the shape. If you had set the", "height before you changed that capacitor, you would have set it twice.", 0 } },
 { NELL, 1, { "It turned green. Not the picture. The ROOM.", "I could read the charts by it with the lights off.", "It is rather restful, but I do not think it is right.", 0 },
   { "Not a colour missing this time: a colour that will not stop. The green gun", "is wide open. Remember which way a cathode works, and look at the neck", "board. When one part takes another with it, change both." },
   { "The room has gone back to being beige.", "I had forgotten how beige it is." },
   { "A cathode pulled down to nothing gives all it has. You mended two parts,", "then set the three cutoffs, because a new transistor is never quite the", "same as the old one. That last part is what people forget." } },
 { VOSS, 0, { "I bought it in a lot, with a tuba and some skis.", "It was cheap. I believe I now know why it was cheap.", "The tuba is fine, if you know anyone.", 0 },
   { "Several faults, and nobody to tell you the order.", "You know the order.", 0 },
   { "I shall have to charge more for it. I am almost sorry.", "The music teacher took the tuba. The street is not speaking to me." },
   { "The shape first, then the sharpness, then the colours. You judge each one", "by looking through the one before. That is all the order ever was.", 0 } },
 { ED, 0, { "This one is ours. The set from the shop window.", "It fell off the van. I was driving the van.", "I would do it myself, but I would rather watch.", 0 },
   { "(Bias, the shop cat, looks at the set, and then at you.)", "(She goes to sleep on the one beside it, which is warmer.)", 0 },
   { "White lines, black blacks, and not one fringe.", "That set has been a little wrong since 1979. Not any more." },
   { "Degauss, shape, focus, centre, edges. Every set you ever open is those", "five things in that order, and one screw you will never find.", 0 } },
 { VOSS, 1, { "Another shop has fixed this twice. It lasts a week.", "They have stopped answering when I ring.", "I sold it as nearly new. It is, in a sense.", 0 },
   { "The same part, twice. Then that part is the victim. Fit it, by all means,", "but do not switch on until you know what kills it. Look at its neighbour,", "the one that decides how hard it gets hit." },
   { "Three weeks now, and not a word from it.", "I have put the price up. You taught me something." },
   { "What failed is one question. Why it failed is another, and the second one", "is the trade. Anybody can change a transistor every Tuesday.", 0 } },
 { PYM, 1, { "It fell off the counter. The cat did it.", "I am told that this is not covered.", "The cat has offered no comment.", 0 },
   { "Nothing in there has worn out. It has been SHAKEN. So think what a knock", "can move: a joint, the yoke, the rings, the mask. Then put them back in", "the right order, or you will do it all twice." },
   { "Level, clean, and with its blue back where it belongs.", "I have moved the counter. The cat is reviewing the matter." },
   { "Joint, yoke, degauss, purity, rings. Each one is judged by looking through", "the one before it. You did not need me to say so. I noticed that.", 0 } },
 { ED, 0, { "This one is mine. It has been under the stairs since 1974.", "It was the first set I ever gave up on.", "I would like to see it working before I go home.", 0 },
   { "I am not going to tell you anything.", "The kettle is there. Take all night.", 0 },
   { "Well. Look at that.", "Eight years. It was the RESISTOR." },
   { "Four parts and seven adjustments. I changed that transistor three times", "in 1974 and never looked at the screen in between.", "Turn the sign round, would you? I think we are closed." } }
};
static const char *say2[NWHO] = { "Good work. I would put that in the window.", "Much better. Thank you, truly.", "Satisfactory. I do not say that often.", "Good lines. I can work with that.", "Splendid. The hall will be delighted.", "That is so much better.",
    "That will do me nicely.", "Lovely. In tune again.", "Clear skies. Thank you.", "Wonderful. I shall send you somewhere warm.", "That will hold. Good.", "I could sell that." };
static const char *say1[NWHO] = { "It works. Slower is fine. Slower is how I learned it.", "It works. I will not ask how long it took.", "It functions. I have made a note of the hour.", "It will do. Measure twice next time.", "It works, and patience is a virtue. So I tell them.", "It works! I grew an inch waiting.",
    "It works. I have waited longer for less.", "It works. A slow movement, but it resolved.", "It works. The front has been and gone, but it works.", "It works. I had time to sell a cruise.", "It works. We ran a film while we waited.", "It works. That is the main thing, with goods." };

/* ---------------- the counter ---------------- */
#define WX 176
#define WY 36
#define WW 288
#define WH 150
static u8 *cbuf;                    /* the counter without its moving parts */
static int week_now = 1;
static int season(int w) { return w < 10 || w > 47 ? 0 : w < 22 ? 1 : w < 36 ? 2 : 3; }      /* winter, spring, summer, autumn */
static void mix2(int x, int y, int w, int h, int c0, int c1)      /* from one exact colour to another by ordered dither */
{
    static const u8 bay4[16] = { 0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5 };
    int i, j;
    for (j = 0; j < h; j++) { int t = j * 17 / h; for (i = 0; i < w; i++) pset(x + i, y + j, bay4[((j & 3) << 2) | (i & 3)] < t ? c1 : c0); }
}
/* a crosshatch with one beam's errors, added to what is there. All in 1/16 pixel. */
typedef struct { int dx, dy, sx, sy, tilt, pin; } Shape;
static void hatch1(int x, int y, int w, int h, const Shape *s, int ox, int oy, int corner, int cr, int cg, int cb1)
{
    int d, k, i, u, v, px = 0, py = 0, X, Y;
    for (d = 0; d < 2; d++) for (k = -3; k <= 3; k++) for (i = 0; i <= 8; i++) {
        if (d) { u = k * 80; v = i * 60 - 240; } else { u = i * 60 - 240; v = k * 80; }
        X = u * s->sx / 100; Y = v * s->sy / 100; X += X * (v * v / 256) / 256 * s->pin / 256;
        { int tx = X - Y * s->tilt / 100, ty = Y + X * s->tilt / 100; X = tx + s->dx; Y = ty + s->dy; }
        X = x * 16 + w * 8 + X * w / 32 + ox; Y = y * 16 + h * 8 + Y * h / 32 + oy;
        if (corner && u > 60 && v < -60) { X += ox ? 0 : corner * (u - 60) / 180; Y += corner * (u - 60) / 180; }
        X /= 16; Y /= 16;
        if (i) addline(px, py, X, Y, cr, cg, cb1);
        px = X; py = Y;
    }
}
static void bars(int x, int y, int w, int h, int red)
{
    static const u8 bc[7][3] = { {255,255,255},{255,255,0},{0,255,255},{0,255,0},{255,0,255},{255,0,0},{0,0,255} }; int i;
    for (i = 0; i < 7; i++) fill(x + i * w / 7, y, (i + 1) * w / 7 - i * w / 7, h, rgbc(red ? bc[i][0] : 0, bc[i][1], bc[i][2]));
}
/* what the customer's set shows: the complaint, or the shop's test card when it is mended */
static void screen_of(int step, int x, int y, int w, int h, int good)
{
    static const Shape sq = { 0, 0, 92, 92, 0, 0 }; Shape s = sq; int i, j, k = 0, r = 0, b = 0, m = 0, cor = 0;
    fill(x, y, w, h, C_BLACK); clip(x, y, x + w - 1, y + h - 1);
    if (good) {
        fill(x, y, w, h, GRAY(7)); bars(x, y + h / 6, w, h / 2, 1);
        for (i = 0; i < 6; i++) fill(x + i * w / 6, y + h * 2 / 3, w / 6 + 1, h / 6, GRAY(i * 23 / 5));
        circle(x + w / 2, y + h / 2, h / 2 - 4, C_WHITE); circle(x + w / 2, y + h / 2, h / 2 - 5, C_WHITE);
        vline(x + w / 2, y + 4, y + h - 5, C_WHITE); hline(x + 4, x + w - 5, y + h / 2, C_WHITE); unclip(); return;
    }
    switch (step) {
    case 0: s.dx = 90; k = 1; break;
    case 1: s.tilt = 14; s.sx = 84; s.sy = 84; k = 1; break;
    case 2: s.pin = 190; s.sx = 62; k = 1; break;
    case 3: s.sy = 128; s.dy = 70; k = 1; break;
    case 4: fill(x, y, w, h, GRAY(6)); for (i = -2; i <= 2; i++) for (j = -1; j <= 1; j++) hatch1(x + i, y + j, w, h, &sq, 0, 0, 0, 26, 26, 28); break;
    case 5: fill(x, y, w, h, GRAY(0)); fill(x + w * 3 / 4, y + h / 2, 5, 14, GRAY(1)); disc(x + w * 3 / 4 + 2, y + h / 2 - 4, 3, GRAY(1)); line(x, y + h - 14, x + w / 2, y + h / 2, GRAY(3)); line(x + w - 1, y + h - 14, x + w / 2, y + h / 2, GRAY(3)); fill(x + w / 2 - 1, y + 14, 3, 3, C_WHITE); break;
    case 6: dfill(x, y, w, h, 120, 170, 230, 90, 160, 90); fill(x, y + h * 2 / 3, w, h / 3, rgbc(51, 153, 51)); for (j = 0; j < h / 2; j++) for (i = w * 3 / 5; i < w; i++) { int d = (w - i) * (w - i) / 3 + j * j; if (d < 700) pset(x + i, y + j, dith(i, j, 190, 40 + d / 8, 220)); } break;
    case 7: for (i = 0; i < w; i += 4) dfill(x + i, y, 4, h, 255 - (w - i) * 20 / w, (w - i) * 150 / w, (w - i) * 40 / w, 255 - (w - i) * 20 / w, (w - i) * 130 / w, (w - i) * 40 / w); break;
    case 8: for (i = 1; i < 4; i++) circle(x + w / 2, y + h / 2, i * h / 7, rgbc(0, 102, 0)); hline(x, x + w - 1, y + h / 2, rgbc(0, 102, 0)); vline(x + w / 2, y, y + h - 1, rgbc(0, 102, 0));
        for (j = -12; j < 13; j++) for (i = -20; i < 21; i++) { int d = i * i / 3 + j * j; if (d < 130) pset(x + w * 2 / 3 + i, y + h / 3 + j, dith(i + 64, j + 64, 200 - d, 40 + d, 190)); } break;
    case 9: for (j = 0; j < 5; j++) { text8(x + 6, y + 7 + j * 13, j & 1 ? "0471 83" : "TOTAL 9", rgbc(255, 0, 0)); text8(x + 10, y + 7 + j * 13, j & 1 ? "0471 83" : "TOTAL 9", rgbc(0, 0, 255)); text8(x + 8, y + 7 + j * 13, j & 1 ? "0471 83" : "TOTAL 9", rgbc(204, 255, 204)); } break;
    case 10: r = 70; b = -60; k = 2; break;
    case 11: m = 56; k = 3; break;
    case 12: cor = 80; k = 4; break;
    case 13: r = 40; b = -40; cor = 60; k = 2; break;
    case 15: hline(x, x + w - 1, y + h / 2 - 1, GRAY(15)); hline(x, x + w - 1, y + h / 2, C_WHITE); hline(x, x + w - 1, y + h / 2 + 1, GRAY(15)); break;
    case 16: for (j = 0; j < h; j++) { int o = SIN(j * 9) * 4 / 127, dk = (j / 20) & 1; hline(x + 12 + o, x + w - 13 + o, y + j, dk ? GRAY(5) : (j / 6) & 1 ? rgbc(102, 153, 204) : rgbc(153, 153, 102)); } break;
    case 17: bars(x, y, w, h, 0); break;
    case 20: s.sy = 70; r = 40; b = -40; k = 2; break;
    case 21: s.tilt = 12; r = 50; b = -50; s.sx = s.sy = 84; k = 2; break;
    default: line(x + 12, y + 10, x + 34, y + 10, GRAY(5)); line(x + 10, y + 14, x + 24, y + 14, GRAY(4)); break;            /* dead: only the room reflected in the glass */
    }
    if (k == 1) hatch1(x, y, w, h, &s, 0, 0, 0, 255, 255, 255);
    if (k == 2) { hatch1(x, y, w, h, &s, r, 0, cor, 255, 0, 0); hatch1(x, y, w, h, &s, 0, 0, 0, 0, 255, 0); hatch1(x, y, w, h, &s, b, 0, -cor, 0, 0, 255); }
    if (k == 3) { hatch1(x, y, w, h, &s, m, 0, 0, 255, 0, 255); hatch1(x, y, w, h, &s, 0, 0, 0, 0, 255, 0); }
    if (k == 4) { hatch1(x, y, w, h, &s, 0, 0, cor, 255, 0, 0); hatch1(x, y, w, h, &s, 0, 0, 0, 0, 255, 0); hatch1(x, y, w, h, &s, 0, 0, -cor, 0, 0, 255); }
    unclip();
}
static void counter_draw(int step, int good)
{
    static const u8 sky[4][6] = { { 24, 34, 74, 70, 84, 120 }, { 60, 76, 110, 120, 134, 150 }, { 90, 50, 110, 250, 150, 80 }, { 60, 44, 70, 190, 110, 60 } };
    int i, j, x, y, s = season(week_now), lit; char t[20]; const u8 *k = sky[s];
    unclip();
    mix2(0, 0, SW, 300, rgbc(51, 51, 102), rgbc(0, 0, 51));                                     /* the wall, darker toward the counter */
    for (i = 0; i < SW; i += 40) vline(i, 0, 299, rgbc(0, 0, 51));
    /* window, street and lamps */
    dfill(WX, WY, WW, WH, k[0], k[1], k[2], k[3], k[4], k[5]);
    for (i = 0; i < 9; i++) {
        x = WX + i * 32; j = 46 + (i * 47) % 44; fill(x, WY + WH - j, 30, j, rgbc(0, 0, 51)); lit = rgbc(255, 204, 102);
        for (y = WY + WH - j + 6; y < WY + WH - 16; y += 11) { if ((x + y * 3) % 5 < 2) fill(x + 5, y, 5, 6, lit); if ((x * 3 + y) % 7 < 2) fill(x + 18, y, 5, 6, lit); }
    }
    fill(WX, WY + WH - 12, WW, 12, s == 0 ? rgbc(204, 204, 255) : rgbc(51, 51, 51));
    for (i = 0; i < 2; i++) { x = WX + 58 + i * 170; fill(x, WY + WH - 78, 3, 68, C_BLACK); fill(x - 5, WY + WH - 82, 13, 5, rgbc(255, 255, 153)); for (j = 18; j > 0; j -= 3) { int q; for (q = 0; q < 24; q++) addrgb(x + 1 + COS(q * 11) * j / 127, WY + WH - 78 + SIN(q * 11) * j / 127, 70 - j * 3, 60 - j * 3, 20); } }
    /* the sign on the glass, seen from inside: written backwards */
    textbig(WX + 84, WY + 14, "ED'S TV", rgbc(255, 51, 102), 2);
    for (y = WY + 14; y < WY + 46; y++) { u8 *p = back + (u32)y * SW + WX + 84; for (i = 0; i < 56; i++) { u8 q = p[i]; p[i] = p[111 - i]; p[111 - i] = q; } }
    for (i = 0; i < 4; i++) bevel(WX - 4 + i, WY - 4 + i, WW + 8 - 2 * i, WH + 8 - 2 * i, rgbc(153, 102, 51), rgbc(51, 0, 0));
    fill(WX + WW / 2 - 3, WY, 6, WH, rgbc(102, 51, 0)); vline(WX + WW / 2 - 3, WY, WY + WH - 1, rgbc(153, 102, 51));
    /* calendar and clock on the wall */
    fill(26, 14, 60, 38, C_BEIGE0 + 6); fill(26, 14, 60, 11, C_LEDR); text8(40, 16, "WEEK", C_WHITE); sprintf(t, "%d", week_now); text(56 - (int)strlen(t) * 4, 30, t, C_INK);
    disc(552, 32, 17, C_BEIGE0 + 6); circle(552, 32, 17, C_BEIGE0 + 1); for (i = 0; i < 12; i++) pset(552 + COS(i * 21) * 14 / 127, 32 + SIN(i * 21) * 14 / 127, C_INK); line(552, 32, 552, 21, C_INK); line(552, 32, 560, 36, C_INK);
    /* the counter */
    mix2(0, 296, SW, 30, rgbc(153, 102, 51), rgbc(102, 51, 0)); hline(0, SW - 1, 296, rgbc(255, 204, 153)); hline(0, SW - 1, 297, rgbc(204, 153, 102));
    mix2(0, 326, SW, SH - 326, rgbc(51, 0, 0), C_BLACK);
    for (i = 0; i < 40; i++) { x = (i * 151) % SW; line(x, 300 + (i * 7) % 24, x + 30 + i % 40, 300 + (i * 7) % 24, rgbc(102, 51, 0)); }
    disc(196, 292, 9, rgbc(204, 153, 51)); fill(186, 292, 21, 5, rgbc(153, 102, 0)); disc(193, 288, 2, rgbc(255, 255, 204)); fill(195, 281, 3, 4, rgbc(204, 153, 51));      /* the bell */
    /* the set: shadow, case, screen, knobs */
    fill(240, 298, 168, 6, rgbc(51, 0, 0));
    if (step == 3 || step == 19 || step == 21) { mix2(234, 190, 176, 108, rgbc(153, 102, 51), rgbc(102, 51, 0)); for (i = 0; i < 6; i++) hline(236, 408, 196 + i * 17, rgbc(102, 51, 0)); }
    else mix2(234, 190, 176, 108, step % 3 == 1 ? rgbc(204, 204, 153) : step % 3 == 2 ? rgbc(153, 153, 153) : rgbc(255, 153, 102), step % 3 == 1 ? rgbc(153, 153, 102) : step % 3 == 2 ? rgbc(102, 102, 102) : rgbc(204, 102, 51));
    bevel(234, 190, 176, 108, C_WHITE, C_BLACK); bevel(235, 191, 174, 106, rgbc(255, 204, 153), rgbc(51, 0, 0));
    fill(242, 197, 120, 92, C_BLACK); bevel(242, 197, 120, 92, C_BLACK, GRAY(14));
    screen_of(step, 246, 201, 112, 84, good);
    for (i = 0; i < 2; i++) { disc(386, 212 + i * 26, 9, GRAY(5)); disc(385, 211 + i * 26, 6, GRAY(13)); line(385, 211 + i * 26, 389, 206 + i * 26, C_WHITE); }
    for (i = 0; i < 7; i++) hline(374, 398, 256 + i * 5, C_BLACK);
    disc(386, 293, 2, good ? C_LEDG : C_LEDR);
    line(270, 190, 236, 150, GRAY(18)); line(300, 190, 344, 146, GRAY(18)); disc(236, 150, 2, C_WHITE); disc(344, 146, 2, C_WHITE);           /* rabbit ears */
    line(372, 190, 380, 204, GRAY(20));
    if (!cbuf) cbuf = (u8 *)malloc((u32)SW * SH);
    if (cbuf) memcpy(cbuf, back, (u32)SW * SH);
}
static void unpaint(int x, int y, int w, int h) { int j; if (!cbuf) return; for (j = 0; j < h; j++) memcpy(back + (u32)(y + j) * SW + x, cbuf + (u32)(y + j) * SW + x, w); }
/* rain, snow or the evening sun's dust, in the part of the window above the set */
static void weather(u32 now)
{
    int i, s = season(week_now), f = (int)(now / 40), h = 104;
    unpaint(WX, WY, WW, h); clip(WX, WY, WX + WW - 1, WY + h - 1);
    if (s == 0) for (i = 0; i < 46; i++) { int y = (i * 61 + f * (1 + i % 3) / 2) % WH, x = (i * 97 + SIN(y * 3 + i * 40) * 6 / 127 + WW) % WW; fill(WX + x, WY + y, 1 + (i & 1), 1 + (i & 1), C_WHITE); }
    else if (s == 2) for (i = 0; i < 14; i++) { int y = (i * 61 + 400 - (f / 3) % 400) % WH, x = (i * 83 + SIN(y * 2 + i * 30) * 10 / 127 + WW) % WW; pset(WX + x, WY + y, rgbc(255, 255, 153)); }
    else for (i = 0; i < 34; i++) { int x = (i * 53 + f * 2) % (WW + 20), y = (i * 97 + f * 9) % WH; line(WX + WW - x, WY + y, WX + WW - x - 2, WY + y + 8, rgbc(153, 153, 204)); }
    unclip();
}
static void face(int who, int mood, int blink, int talk, int x) { if (who == NWHO) cat_portrait(blink, x, 60); else portrait(who, mood, blink, talk, x, 60); }
/* One speaker's lines, typed out. Returns 1 to go on, 0 for ESC. */
static int page(int who, int mood, int x, const char *const *ln, int max, const char *prompt)
{
    int n = 0, i, total = 0, shown = 0, want, skip = 0, k, m, b, om = -1, ob = -1, l = 0, c = 0; u32 t0 = ms_now(), tw = 0, now; char t[60];
    while (n < max && ln[n]) total += (int)strlen(ln[n++]);
    unpaint(0, 326, SW, SH - 326);
    fill(12, 340, 616, 132, C_INK); bevel(12, 340, 616, 132, C_PANELH, C_BLACK); box(14, 342, 612, 128, C_PANEL);
    if (who == NWHO) strcpy(t, "BIAS, the shop cat"); else sprintf(t, "%s, %s", who_[who].name, who_[who].role);
    i = x < 320 ? 24 : SW - 40 - (int)strlen(t) * 8;
    fill(i, 330, (int)strlen(t) * 8 + 16, 20, C_AMBER); bevel(i, 330, (int)strlen(t) * 8 + 16, 20, C_WHITE, rgbc(102, 51, 0)); text(i + 8, 332, t, C_INK);
    for (;;) {
        now = ms_now();
        want = skip ? total : (int)((now - t0) / 26); if (want > total) want = total;
        while (shown < want) { char q[2]; while (l < n && !ln[l][c]) { l++; c = 0; } if (l >= n) break; q[0] = ln[l][c]; q[1] = 0; text(30 + c * 8, 358 + l * 20, q, C_WHITE); c++; shown++; }
        m = shown < total ? (int)((now / 120) & 1) * 4 : 0; b = shown >= total && now % 3700 < 140;
        if (m != om || b != ob) { face(who, mood, b, m, x); om = m; ob = b; }
        if (shown >= total && prompt) { text8(30, 456, prompt, C_SEL); }
        if (now - tw > 70 || !tw) { weather(now); tw = now; }
        vid_vsync(); vid_present();
        k = key_get();
        if (k == K_ESC) return 0;
        if (k == K_F12) vid_shot("COUNTER.BMP");
        else if (k == K_ENTER || k == ' ') { if (shown < total) skip = 1; else return 1; }
    }
}
int story_before(int step, int week, const char *setname)
{
    const Tale *q; int second;
    if (step < 0 || step >= NTALE) return 1;
    (void)setname; q = &tale[step]; week_now = week; second = q->who == ED ? NWHO : ED;
    snd_song(SONG_SHOP); counter_draw(step, 0); snd_sfx(SFX_OK);
    face(q->who, q->mood, 0, 0, 24); face(second, 0, 0, 0, 488);
    if (!page(q->who, q->mood, 24, q->in, 4, "ENTER")) return 0;
    snd_sfx(SFX_CLICK);
    return page(second, 0, 488, q->ed, 3, "ENTER  take it to the bench        ESC  back to the board");
}
void story_after(int step, int st)
{
    static const char *no[2] = { "Not yet, then. I can leave it with you another night.", 0 };
    static const char *edno[3] = { "Nobody gets them all the first time. It will still be on the bench in the", "morning, and it will be easier. It always is.", 0 };
    const Tale *q; const char *one[2]; int mood;
    if (step < 0 || step >= NTALE) return;
    q = &tale[step]; mood = st >= 2 ? 2 : st == 1 ? 0 : 1; one[1] = 0;
    snd_song(SONG_SHOP); counter_draw(step, st > 0); snd_sfx(SFX_OK);
    face(q->who, mood, 0, 0, 24); face(ED, st > 0 ? 2 : 0, 0, 0, 488);
    if (st >= 3) page(q->who, mood, 24, q->out, 2, "ENTER");
    else if (st > 0) { one[0] = st == 2 ? say2[q->who] : say1[q->who]; page(q->who, mood, 24, one, 1, "ENTER"); }
    else page(q->who, mood, 24, no, 1, "ENTER");
    snd_sfx(SFX_CLICK);
    page(ED, st > 0 ? 2 : 0, 488, st > 0 ? q->why : edno, 3, "ENTER");
}
/* New Year's Eve: every mended set in the window, everyone who brought one, and the keys. */
void year_end(int got, int max)
{
    static const char *rank[4] = { "APPRENTICE, PAID IN FULL", "JOURNEYMAN", "TECHNICIAN", "MASTER TECHNICIAN" };
    static const char *bye[4] = { "Thirty sets came in broken, and thirty went home.", "I am sixty-four and my back says seventy. The keys are on the hook.", "The shop is yours in the morning. Keep the kettle. Feed the cat.", 0 };
    int i, j, w, pc = max > 0 ? got * 100 / max : 0, r = pc >= 95 ? 3 : pc >= 75 ? 2 : pc >= 50 ? 1 : 0, k; u32 t0 = ms_now(), tw = 0; char t[80];
    unclip(); snd_song(SONG_TITLE);
    mix2(0, 0, SW, 210, C_BLACK, rgbc(0, 0, 51)); mix2(0, 210, SW, SH - 210, rgbc(51, 0, 51), C_BLACK);
    for (i = 0; i < 60; i++) pset((i * 173) % SW, (i * 59) % 90, GRAY(10 + i % 12));
    /* two shelves of sets, all showing the same card */
    for (j = 0; j < 2; j++) {
        mix2(20, 122 + j * 66, 600, 8, rgbc(153, 102, 51), rgbc(102, 51, 0));
        for (i = 0; i < 11; i++) { int x = 28 + i * 54, y = 76 + j * 66; fill(x, y, 46, 46, i % 3 == 0 ? rgbc(153, 102, 51) : i % 3 == 1 ? rgbc(102, 102, 102) : rgbc(204, 102, 51)); bevel(x, y, 46, 46, C_WHITE, C_BLACK); screen_of(0, x + 4, y + 5, 38, 30, 1); disc(x + 38, y + 40, 2, C_LEDG); }
    }
    textbig(320 - 14 * 12, 8, "HAPPY NEW YEAR", C_AMBER, 3); textbig(320 - 5 * 8, 52, "1983", C_WHITE, 1);
    for (i = 0; i < 12; i++) {                /* everyone, at half size */
        int x = 8 + i * 52; const u8 *s; portrait(i, 2, 0, 0, 0, 300);
        for (k = 0, j = 0; j < NCACHE; j++) if (pk[j] == 1 + i * 64 + 2 * 16 && pc_[j]) k = j + 1;
        mix2(0, 300, 128, 160, rgbc(51, 0, 51), C_BLACK);
        if (k) { s = pc_[k - 1]; for (j = 0; j < 80; j++) for (w = 0; w < 50; w++) back[(u32)(212 + j) * SW + x + w] = s[(u32)(j * 2) * 128 + 14 + w * 2]; }
        box(x - 1, 211, 52, 82, GRAY(14));
    }
    mix2(0, 296, SW, SH - 296, rgbc(51, 0, 51), C_BLACK);
    fill(40, 304, 560, 160, C_INK); bevel(40, 304, 560, 160, C_PANELH, C_BLACK); box(43, 307, 554, 154, C_AMBER);
    text(56, 314, "ED:", C_AMBER); for (i = 0; i < 3; i++) text(56, 332 + i * 18, bye[i], C_WHITE);
    sprintf(t, "%d stars of %d", got, max); text(56, 394, t, C_SEL); textbig(320 - (int)strlen(rank[r]) * 8, 412, rank[r], C_AMBER, 2);
    text8(56, 450, "THE OPEN SHOP is waiting on the main menu.          ENTER", C_LEDG);
    if (!cbuf) cbuf = (u8 *)malloc((u32)SW * SH);
    if (cbuf) memcpy(cbuf, back, (u32)SW * SH);
    snd_jingle(JING_WIN);
    for (;;) {                                /* fireworks over the roof */
        u32 now = ms_now();
        if (now - tw > 60 || !tw) {
            tw = now; unpaint(0, 0, SW, 76); clip(0, 0, SW - 1, 75);
            for (i = 0; i < 3; i++) {
                int age = (int)((now - t0 + i * 700) % 2100), n = (int)((now - t0 + i * 700) / 2100), x = (n * 197 + i * 233 + 60) % SW, y = 18 + (n * 31 + i * 17) % 40, rr = age / 45, q;
                if (age < 1500) for (q = 0; q < 20; q++) { int a = q * 13 + n * 7, px = x + COS(a) * rr / 127, py = y + SIN(a) * rr / 127 + age * age / 160000; int v = 255 - age / 7; addrgb(px, py, n % 3 == 0 ? v : v / 3, n % 3 == 1 ? v : v / 2, n % 3 == 2 ? v : v / 3); addrgb(px + 1, py, v / 2, v / 2, v / 2); }
            }
            unclip(); vid_vsync(); vid_present();
        }
        k = key_get();
        if (k == K_F12) vid_shot("YEAREND.BMP");
        else if (k == K_ENTER || k == K_ESC || k == ' ') return;
        if (!k) vid_vsync();
    }
}

/* /BENCH */
void people_bench(u32 *t)
{
    u32 a = ms_now(); int i;
    portrait(3, 0, 0, 0, 24, 60); t[0] = ms_now() - a; a = ms_now(); portrait(3, 0, 0, 0, 24, 60); t[1] = ms_now() - a;
    a = ms_now(); counter_draw(3, 0); t[2] = ms_now() - a;
    a = ms_now(); i = scene_load(SCN_SHOP); t[3] = ms_now() - a; if (!i) scene_leave();
}
