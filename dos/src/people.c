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

