/* The workbench close-up: the set from behind with its back off, and the phosphor under a loupe or a microscope.
   The slow parts are painted once into two buffers; a key press only redraws rings, tabs and tool. */
#include "g.h"

#define AX 8
#define AY 30
#define AW 456
#define AH 354
#define AX1 (AX + AW - 1)
#define AY1 (AY + AH - 1)

static u8 *base, *mid;                 /* base: everything that never moves. mid: base plus yoke and strips */
static int mid_ok, mid_tilt, mid_st[8];
static int iabs(int a) { return a < 0 ? -a : a; }
static int clampi(int v, int a, int b) { return v < a ? a : v > b ? b : v; }
static void put_area(const u8 *s) { int y; for (y = 0; y < AH; y++) memcpy(back + (u32)(AY + y) * SW + AX, s + (u32)y * AW, AW); }
static void get_area(u8 *d) { int y; for (y = 0; y < AH; y++) memcpy(d + (u32)y * AW, back + (u32)(AY + y) * SW + AX, AW); }
static int isq(long n) { long r = 0, b = 1L << 24; while (b > n) b >>= 2; while (b) { if (n >= r + b) { n -= r + b; r = (r >> 1) + b; } else r >>= 1; b >>= 2; } return (int)r; }
static void px(int x, int y, int r, int g, int b)
{
    if (x < cx0 || x > cx1 || y < cy0 || y > cy1) return;
    back[(u32)y * SW + x] = (u8)dith(x, y, r, g, b);      /* dith() keeps the values in range */
}
static u32 seed_;
static int rnd(int n) { seed_ = (seed_ * 1103515245ul + 12345ul) & 0x7FFFFFFFul; return (int)((seed_ >> 12) % (u32)n); }
static int ang8(int y, int x)          /* direction 0..255, 0 = right, 64 = down */
{
    int ax = iabs(x), ay = iabs(y), a;
    if (!ax && !ay) return 0;
    a = ax > ay ? ay * 32 / ax : 64 - ax * 32 / ay;
    if (x < 0) a = 128 - a;
    if (y < 0) a = -a;
    return a & 255;
}

/* ---------------- round solids on the axis of the tube ----------------
   The axis runs from the screen (far, left) to the neck (near, right). A solid is a row of slices drawn from
   near to far; each row of pixels remembers what is covered, so every pixel is shaded once. */
enum { M_STEEL, M_GLASS, M_DAG, M_COPPER, M_CORE, M_CREAM, M_NECK, M_CAB, M_YEL, M_MAG, M_CYA };
static short rl[480], rr[480];
static u8 wt2[130], wt4[130];          /* half width of a circle and of a rounded rectangle, by height */
static int dim;                        /* rings that are not being touched are drawn darker */
static int yrot;                       /* how far the yoke is turned */
static int axx(int t) { return 128 + t * 220 / 256; }
static int axy(int t) { return 158 + t * 38 / 256; }
static void rev_begin(void)
{
    int i;
    if (!wt2[0]) for (i = 0; i < 130; i++) { int q = i > 128 ? 128 : i, k = 16384 - q * q, m = 16384 - (q * q / 128) * (q * q / 128);
        wt2[i] = (u8)clampi(isq((long)k * 4) , 0, 255); wt4[i] = (u8)clampi(isq((long)isq((long)m * 256) * 32) , 0, 255); }
    for (i = 0; i < 480; i++) { rl[i] = 32000; rr[i] = -32000; }
}
static int dry;                        /* mark a slice as covered without painting it */
static void shade(int m, int x, int y, int nx, int ny, int face, int t)
{
    int l = 118 + (((-nx * 62 - ny * 84) * (128 - (face >> 1))) >> 14) + ((face * 85) >> 8), r, g, b, a, s;
    l = clampi(l, 14, 255);
    s = l > 178 ? (l - 178) * 2 : 0;       /* the shine */
    switch (m) {
    case M_STEEL: r = l + s; g = l + s; b = l + (l >> 4) + s; break;
    case M_GLASS: r = ((l * 77) >> 7) + s; g = ((l * 90) >> 7) + s; b = ((l * 99) >> 7) + s; break;
    case M_DAG: r = ((l * 38) >> 7) + (s >> 2); g = r; b = ((l * 45) >> 7) + (s >> 1); break;
    case M_COPPER:                         /* end turns: the wires run across the slices */
        a = ang8(ny, nx) + yrot;
        l = (l * (((a * 3 + (t >> 1)) & 3) == 0 ? 92 : ((a * 3) & 3) == 2 ? 146 : 124)) >> 7;
        r = ((l * 181) >> 7) + s; g = ((l * 98) >> 7) + s; b = ((l * 43) >> 7) + (s >> 1); break;
    case M_CORE:                           /* four windings on a dark ferrite ring */
        a = (ang8(ny, nx) + yrot) & 63;
        if (a > 8 && a < 56) { l = (l * ((a & 1) ? 108 : 142)) >> 7; if (a < 11 || a > 53) l = (l * 96) >> 7; r = ((l * 171) >> 7) + s; g = ((l * 86) >> 7) + s; b = ((l * 35) >> 7) + (s >> 1); }
        else { r = (l * 50) >> 7; g = (l * 46) >> 7; b = (l * 50) >> 7; }
        break;
    case M_CREAM: r = ((l * 161) >> 7) + s; g = ((l * 154) >> 7) + s; b = l + s; break;
    case M_NECK: r = ((l * 98) >> 7) + s * 2; g = ((l * 110) >> 7) + s * 2; b = ((l * 119) >> 7) + s * 2; break;
    case M_CAB: r = (l * 113) >> 7; g = (l * 104) >> 7; b = (l * 84) >> 7; break;
    case M_YEL: r = ((l * 218) >> 7) + s; g = ((l * 181) >> 7) + s; b = ((l * 43) >> 7) + s; break;
    case M_MAG: r = ((l * 205) >> 7) + s; g = ((l * 60) >> 7) + s; b = ((l * 201) >> 7) + s; break;
    default: r = ((l * 43) >> 7) + s; g = ((l * 183) >> 7) + s; b = ((l * 205) >> 7) + s; break;
    }
    if (dim) { r = (r * 5) >> 3; g = (g * 5) >> 3; b = (b * 5) >> 3; }
    px(x, y, r, g, b);
}
static void span(int m, int x0, int x1, int y, int cx, int ny, int rx, int face, int t)
{
    int x, st = 127 * 256 / rx;
    if (dry) return;
    if (x0 < cx0) x0 = cx0;
    if (x1 > cx1) x1 = cx1;
    for (x = x0; x <= x1; x++) shade(m, x, y, ((x - cx) * st) >> 8, ny, face, t);
}
static void slice(int t, int rx, int ry, int sq, int m, int face)   /* sq 0 = round .. 256 = nearly square; face 0 = side, 127 = end face */
{
    int cx = axx(t), cy = axy(t), y;
    if (rx < 1 || ry < 1) return;
    for (y = -ry; y <= ry; y++) {
        int yy = cy + y, q = iabs(y) * 128 / ry, w = rx * ((wt2[q] * (256 - sq) + wt4[q] * sq) >> 8) / 255, a = cx - w, b = cx + w, ny = y * 127 / ry;
        if (yy < cy0 || yy > cy1) continue;
        if (rl[yy] > rr[yy]) { span(m, a, b, yy, cx, ny, rx, face, t); rl[yy] = (short)a; rr[yy] = (short)b; }
        else {
            if (a < rl[yy]) { span(m, a, rl[yy] - 1, yy, cx, ny, rx, face, t); rl[yy] = (short)a; }
            if (b > rr[yy]) { span(m, rr[yy] + 1, b, yy, cx, ny, rx, face, t); rr[yy] = (short)b; }
        }
    }
}
static void solid(int t1, int t0, int rx1, int ry1, int rx0, int ry0, int m, int face)   /* from t1 (near) down to t0 (far) */
{
    int t, d = t1 - t0 ? t1 - t0 : 1;
    slice(t1, rx1, ry1, 0, m, 110);        /* the near end face, where it is not hidden */
    for (t = t1 - 1; t >= t0; t--) slice(t, rx1 + (rx0 - rx1) * (t1 - t) / d, ry1 + (ry0 - ry1) * (t1 - t) / d, 0, m, face);
}

/* ---------------- small shaded things ---------------- */
static void caps(int x0, int y0, int x1, int y1, int rad, int r, int g, int b)   /* a round bar: wire, tool, handle */
{
    int xa = (x0 < x1 ? x0 : x1) - rad, xb = (x0 > x1 ? x0 : x1) + rad, ya = (y0 < y1 ? y0 : y1) - rad, yb = (y0 > y1 ? y0 : y1) + rad;
    int dx = x1 - x0, dy = y1 - y0, L = dx * dx + dy * dy, x, y, R2 = rad * rad + rad;
    if (xa < cx0) xa = cx0;
    if (xb > cx1) xb = cx1;
    if (ya < cy0) ya = cy0;
    if (yb > cy1) yb = cy1;
    for (y = ya; y <= yb; y++) for (x = xa; x <= xb; x++) {
        int k = L ? ((x - x0) * dx + (y - y0) * dy) * 256 / L : 0, ex, ey, d, l;
        k = clampi(k, 0, 256); ex = ((x - x0) * 256 - dx * k) / 4; ey = ((y - y0) * 256 - dy * k) / 4;
        d = (ex / 8) * (ex / 8) + (ey / 8) * (ey / 8);
        if (d > R2 * 64) continue;
        l = 200 - (ex * 62 + ey * 84) / (64 * rad);
        if (d > (rad - 1) * (rad - 1) * 64 && rad > 3) l = l * 5 / 8;
        if (l > 285) px(x, y, r + (l - 285) * 2, g + (l - 285) * 2, b + (l - 285) * 2);
        else px(x, y, r * l / 240, g * l / 240, b * l / 240);
    }
}
static void wire(int x0, int y0, int x1, int y1, int x2, int y2, int rad, int r, int g, int b)   /* a hanging lead: one curve */
{
    int i, ax = x0, ay = y0;
    for (i = 1; i <= 16; i++) {
        int j = 16 - i, bx = (x0 * j * j + 2 * x1 * i * j + x2 * i * i) / 256, by = (y0 * j * j + 2 * y1 * i * j + y2 * i * i) / 256;
        caps(ax, ay, bx, by, rad, r, g, b); ax = bx; ay = by;
    }
}
static void can(int x, int y, int w, int h, int r, int g, int b)   /* an upright round can, base centre at x, y */
{
    int i, j, e = w / 3;
    for (i = -w; i <= w; i++) {
        int q = iabs(i) * 128 / w, c = e * wt2[q] / 255, l = 200 - i * 90 / w - (i > w * 2 / 3 ? 50 : 0) + (iabs(i + w / 2) < w / 6 + 1 ? 80 : 0);
        for (j = y - h; j <= y + c; j++) px(x + i, j, r * l / 220, g * l / 220, b * l / 220);
        for (j = -c; j <= c; j++) px(x + i, y - h + j, 170 - i * 40 / w, 172 - i * 40 / w, 180 - i * 40 / w);
    }
}
static void slab(int x, int y, int w, int h, int d, int r, int g, int b)   /* a box seen from slightly above */
{
    int i, j;
    for (j = 0; j < h; j++) for (i = 0; i < w; i++) { int l = 210 - j * 70 / h - i * 50 / w; px(x + i, y + j, r * l / 200, g * l / 200, b * l / 200); }
    for (j = 0; j < d; j++) for (i = 0; i < w; i++) px(x + i + d - j, y - d + j, r * 280 / 200, g * 280 / 200, b * 280 / 200);
    for (i = 0; i < d; i++) for (j = 0; j < h; j++) px(x + w + i, y - i + j, r / 2, g / 2, b / 2);
}
static void shadow(int x, int y, int rx, int ry)
{
    int i, j;
    for (j = -ry; j <= ry; j++) for (i = -rx; i <= rx; i++) if (i * i * ry * ry + j * j * rx * rx <= rx * rx * ry * ry && ((i + j) & 1)) pset(x + i, y + j, rgbc(24, 14, 8));
}

/* ---------------- where things are ---------------- */
#define NPOT 6
static const int potc[NPOT] = { CT_VS, CT_HC, CT_VC, CT_PIN, CT_TRAP, CT_BRIGHT };
static const char *potn[NPOT] = { "HGT", "H.C", "V.C", "PIN", "TRAP", "BRT" };
#define POTX(i) (142 + (i) * 37)
#define POTY 346
#define COILX 378
#define COILY 352
#define FBX 26                 /* flyback transformer */
#define FBY 252
#define KNX (FBX + 26)
#define KNY (FBY + 32)
#define KNY2 (FBY + 76)

static void pot(int i, int turn)
{
    int x = POTX(i), y = POTY, j, k;
    slab(x - 10, y - 2, 20, 12, 5, 40, 74, 140);
    for (j = -6; j <= 6; j++) for (k = -9; k <= 9; k++) if (j * j * 81 + k * k * 36 <= 2916) px(x + 2 + k, y - 5 + j, 235 - k * 6, 230 - k * 6, 214 - k * 6);
    { int a = turn * 6 - 32, cx = COS(a) * 7 / 127, cy = SIN(a) * 4 / 127; line(x + 2 - cx, y - 5 - cy, x + 2 + cx, y - 5 + cy, C_BLACK); line(x + 2 - cx, y - 4 - cy, x + 2 + cx, y - 4 + cy, C_BLACK); }
}
static void knob(int x, int y, int turn)
{
    int a = turn * 5 - 64, i;
    disc(x + 2, y + 2, 11, C_BLACK);
    caps(x, y, x, y, 11, 214, 206, 184);
    for (i = 0; i < 12; i++) line(x + COS(i * 21 + a) * 9 / 127, y + SIN(i * 21 + a) * 9 / 127, x + COS(i * 21 + a) * 11 / 127, y + SIN(i * 21 + a) * 11 / 127, GRAY(6));
    line(x, y, x + COS(a) * 9 / 127, y + SIN(a) * 9 / 127, C_LEDR); line(x + 1, y, x + 1 + COS(a) * 9 / 127, y + SIN(a) * 9 / 127, C_LEDR);
}
static void coil(int turn)
{
    int j, x = COILX, y = COILY;
    can(x, y, 11, 34, 200, 190, 160);
    for (j = 0; j < 22; j++) { int i; for (i = -13; i <= 13; i++) { int l = 210 - i * 7 + (iabs(i + 6) < 3 ? 70 : 0); if (j % 3 == 2) l = l * 5 / 8; px(x + i, y - 26 + j + 4 * wt2[iabs(i) * 128 / 13] / 255, 226 * l / 230, 122 * l / 230, 54 * l / 230); } }
    { int a, r = 7; for (a = -r; a <= r; a++) { int b; for (b = -3; b <= 3; b++) if (a * a * 9 + b * b * 49 <= 441) px(x + a, y - 34 + b, 46, 42, 46); } }
    { int a = turn * 7, cx = COS(a) * 4 / 127, cy = SIN(a) * 2 / 127; line(x - cx, y - 34 - cy, x + cx, y - 34 + cy, GRAY(18)); }
}
static void flyback(void)
{
    int x = FBX, y = FBY, i;
    slab(x + 60, y + 8, 14, 84, 6, 70, 66, 70);                          /* ferrite core */
    slab(x, y, 62, 100, 8, 52, 50, 58);
    for (i = 0; i < 2; i++) hline(x + 2, x + 58, y + 92 + i * 4, rgbc(20, 20, 26));
    box(x + 4, y + 5, 53, 84, GRAY(7));
    text8(x + 11, y + 10, "FOCUS", C_WHITE); text8(x + 7, y + 54, "SCREEN", C_WHITE); knob(KNX, KNY2, 4);
}
static void board(void)
{
    int x, y, i;
    for (y = 288; y <= 376; y++) {
        int k = y - 288, a = 58 - k * 46 / 88, b = 444 + k * 16 / 88;
        for (x = a; x <= b; x++) { int l = 190 + k / 2 - (x - 240) / 6; px(x, y, 176 * l / 220, 112 * l / 220, 52 * l / 220); }
    }
    for (y = 377; y <= 382; y++) for (x = 12; x <= 460; x++) px(x, y, 86, 50, 22);
    seed_ = 77;
    for (i = 0; i < 46; i++) {                                          /* copper tracks showing through */
        int tx = 40 + rnd(400), ty = 292 + rnd(80), w = 14 + rnd(46), c = rgbc(204, 153, 51);
        hline(tx, tx + w, ty, c); line(tx + w, ty, tx + w + 8, ty + 8, c); hline(tx + w + 8, tx + w + 18, ty + 8, c); disc(tx, ty, 2, rgbc(204, 204, 204)); pset(tx, ty, C_BLACK);
    }
    for (i = 0; i < 12; i++) {                                          /* resistors, with colour bands */
        static const u8 band[6][3] = { {200,40,30}, {240,150,30}, {230,220,60}, {40,150,60}, {120,60,160}, {120,70,30} };
        int rx = 130 + (i * 61) % 240, ry = 306 + (i * 23) % 24, j;
        line(rx - 9, ry + 3, rx + 21, ry + 3, GRAY(18)); caps(rx, ry, rx + 12, ry, 3, 226, 196, 140);
        for (j = 0; j < 3; j++) vline(rx + 2 + j * 4, ry - 3, ry + 3, rgbc(band[(i + j * 2) % 6][0], band[(i + j * 2) % 6][1], band[(i + j * 2) % 6][2]));
    }
}
static void paint_base(void)
{
    int t, i;
    clip(AX, AY, AX1, AY1);
    dfill(AX, AY, AW, 250, 24, 30, 48, 44, 46, 58);
    dfill(AX, AY + 250, AW, AH - 250, 74, 50, 32, 30, 18, 12);
    for (i = AY + 10; i < 284; i += 16) for (t = AX + 8 + ((i >> 4) & 1) * 8; t < AX1; t += 16) { pset(t, i, 0); pset(t + 1, i, 0); pset(t, i + 1, 0); pset(t + 1, i + 1, rgbc(70, 80, 104)); }   /* pegboard */
    /* tube, near to far: cone, graphite, bare glass, steel band, the front of the cabinet */
    rev_begin();
    for (t = 140; t >= 8; t--) {
        int k = (140 - t) * 256 / 132, q = k * (384 - k / 2) / 256;
        slice(t, 30 + 66 * q / 256, 42 + 78 * q / 256, k, t < 26 ? M_GLASS : M_DAG, 40);
    }
    for (t = 7; t >= -4; t--) slice(t, 100, 124, 256, M_STEEL, t == 7 ? 90 : 0);
    for (t = -5; t >= -34; t--) slice(t, 118, 142, 256, M_CAB, t == -5 ? 100 : 0);
    /* the anode: a clear patch in the graphite, the rubber cap, the red lead */
    { int cx = 190, cy = 88, a, b; for (b = -13; b <= 13; b++) for (a = -22; a <= 22; a++) if (a * a * 169 + b * b * 484 <= 81796) px(cx + a, cy + b, 104 - a, 118 - a, 130 - a); }
    board();
    shadow(FBX + 50, FBY + 100, 50, 8);
    flyback();
    wire(FBX + 40, FBY - 4, 176, 226, 189, 88, 3, 220, 30, 24);
    caps(188, 88, 192, 86, 11, 150, 30, 28); caps(188, 85, 192, 83, 6, 196, 44, 38);
    /* mains capacitors, heat sinks */
    shadow(132, 322, 20, 7); shadow(166, 324, 20, 7);
    can(126, 316, 15, 46, 40, 70, 130); can(162, 318, 15, 46, 40, 70, 130);
    for (i = 0; i < 6; i++) { vline(117, 278 + i * 5, 280 + i * 5, C_WHITE); vline(153, 280 + i * 5, 282 + i * 5, C_WHITE); }
    for (i = 0; i < 8; i++) slab(398 + i * 7, 292 - i, 4, 40, 6, 150, 156, 168);
    slab(404, 322, 14, 14, 3, 40, 40, 46); slab(430, 322, 14, 14, 3, 40, 40, 46);
    for (i = 0; i < NPOT; i++) { pot(i, 0); text8(POTX(i) - (int)strlen(potn[i]) * 4, 364, potn[i], C_WHITE); }
    coil(0); text8(COILX - 20, 366, "WIDTH", C_WHITE);
}
/* a point on the front lip of the yoke, clock position i */
static void lip(int i, int k, int *x, int *y) { int a = i * 32 - 64; *x = axx(128) + COS(a) * (58 + k * 3 / 4) / 127; *y = axy(128) + SIN(a) * (86 + k) / 127; }
static void strip(int i, int n, int out)   /* n 0: one strip in the hand, not yet in place */
{
    int x0, y0, x1, y1, j, m = n ? iabs(n) : 1;
    for (j = m - 1; j >= 0; j--) {
        int ox = j * 3, oy = -j * 4;
        lip(i, -6 + out, &x0, &y0); lip(i, 19 + out, &x1, &y1);
        caps(x0 + ox, y0 + oy, x1 + ox, y1 + oy, 6, 20, 20, 24);
        caps(x0 + ox, y0 + oy, x1 + ox, y1 + oy, 5, 206, 200, 184);
        caps((x0 + x1) / 2 + ox, (y0 + y1) / 2 + oy, x1 + ox, y1 + oy, 4, n > 0 ? 255 : n < 0 ? 60 : 150, n > 0 ? 50 : n < 0 ? 110 : 150, n > 0 ? 40 : n < 0 ? 255 : 150);
    }
}
/* a tapered rubber wedge between the glass and the front lip, at angle a; out: how far it still sticks out */
static void wedge(int a, int out, int held)
{
    int x0 = axx(124) + COS(a) * (56 + out) / 127, y0 = axy(124) + SIN(a) * (84 + out) / 127, dx = COS(a), dy = SIN(a) * 3 / 2, L = isq((long)dx * dx + (long)dy * dy), i, j;
    if (L < 1) L = 1;
    for (i = 0; i < 68; i++) {                   /* along it in half pixels, thin end first; across it in half pixels too */
        int w = 5 + i / 6;
        for (j = -2 * w; j <= 2 * w; j++) {
            int x = x0 + (i * dx - j * dy) / (2 * L), y = y0 + (i * dy + j * dx) / (2 * L), g = (held ? 104 : 74) - j * 2;
            if (i > 57) g += 46; if (abs(j) > 2 * w - 3 || i > 65) g = 26;
            px(x, y, g, g, g + 8);
        }
    }
}
static void paint_yoke(void)
{
    int i;
    yrot = val[CT_TILT] * 2;
    rev_begin();
    solid(212, 204, 19, 28, 19, 28, M_STEEL, 0);
    solid(203, 198, 34, 50, 35, 51, M_CREAM, 0);
    solid(197, 184, 33, 49, 40, 60, M_COPPER, 50);
    solid(183, 152, 40, 60, 48, 72, M_CORE, 30);
    solid(151, 146, 54, 81, 55, 82, M_CREAM, 0);
    solid(145, 133, 52, 78, 58, 86, M_COPPER, 50);
    solid(132, 127, 58, 86, 59, 87, M_CREAM, 0);
    /* the terminal block turns with the yoke, so the angle can be seen */
    { int a = -64 + yrot, x = axx(200) + COS(a) * 36 / 127, y = axy(200) + SIN(a) * 52 / 127, j;
      caps(x - 10 * COS(a + 64) / 127, y - 10 * SIN(a + 64) / 127, x + 10 * COS(a + 64) / 127, y + 10 * SIN(a + 64) / 127, 6, 90, 60, 36);
      for (j = -1; j <= 1; j++) disc(x + j * 8 * COS(a + 64) / 127, y + j * 8 * SIN(a + 64) / 127, 2, GRAY(20)); }
    for (i = 0; i < 8; i++) if (val[CT_ST0 + i]) strip(i, val[CT_ST0 + i], 0);      /* drawn last, or the yoke would hide those on the right */
    /* clamp screw */
    slab(axx(208) - 5, axy(208) - 38, 10, 12, 3, 170, 174, 184); caps(axx(208) + 10, axy(208) - 33, axx(208) + 14, axy(208) - 33, 4, 210, 214, 224);
}

/* ---------------- rings, neck, neck board ---------------- */
static const int ringt[3] = { 224, 243, 262 };
static void tab(int p, int s, int *x, int *y, int out)      /* same angles as the diagram on the panel */
{
    int a = CT_PURA + p * 2, ang = val[a] * 32 / 3 - 64 + s * (val[a + 1] * 64 / 10), t = ringt[p] + (s > 0 ? 5 : 0);
    *x = axx(t) + COS(ang) * (24 + out * 3 / 4) / 127; *y = axy(t) + SIN(ang) * (35 + out) / 127;
}
static void rings(int control)
{
    static const u8 rc[3][3] = { {255,212,50}, {240,70,236}, {50,214,240} };
    int p, s, x0, y0, x1, y1;
    rev_begin(); solid(222, 214, 14, 20, 14, 20, M_NECK, 0);
    for (p = 0; p < 3; p++) {
        int on = control == CT_PURA + p * 2 || control == CT_PURA + p * 2 + 1;
        dim = !on && control >= CT_PURA && control <= CT_P6S;
        for (s = -1; s <= 1; s += 2) {
            tab(p, s, &x0, &y0, -4); tab(p, s, &x1, &y1, 13);
            if (on) caps(x0, y0, x1, y1, 7, 255, 255, 255);
            caps(x0, y0, x1, y1, 5, rc[p][0] * (dim ? 5 : 8) / 8, rc[p][1] * (dim ? 5 : 8) / 8, rc[p][2] * (dim ? 5 : 8) / 8);
            rev_begin(); dry = 1;                         /* what the next ring will cover is not painted */
            if (s < 0) slice(ringt[p] + 8, 24, 35, 0, 0, 0); else if (p < 2) slice(ringt[p + 1] + 3, 24, 35, 0, 0, 0); else slice(270, 14, 20, 0, 0, 0);
            dry = 0; solid(ringt[p] + (s > 0 ? 8 : 3), ringt[p] + (s > 0 ? 5 : 0), 24, 35, 24, 35, M_YEL + p, 0);
        }
    }
    dim = 0;
    rev_begin(); solid(326, 270, 14, 20, 14, 20, M_NECK, 0);
}
static void neckboard_paint(void)
{
    static const u8 wc[4][3] = { {220,40,30}, {40,170,60}, {60,100,230}, {200,200,200} };
    int cx = axx(326), cy = axy(326), x, y, i;
    for (i = 0; i < 4; i++) wire(cx - 30 + i * 8, cy + 54, cx - 60 + i * 9, cy + 80, 300 + i * 12, 306 + i * 3, 1, wc[i][0], wc[i][1], wc[i][2]);   /* red, green, blue drive and earth */
    for (x = -38; x <= 38; x++) for (y = -58; y <= 58; y++) { int l = 224 - (x + 38) / 2 - (y + 58) / 3; px(cx + x, cy + y - x / 8, 170 * l / 220, 108 * l / 220, 50 * l / 220); }
    for (i = 0; i < 4; i++) for (y = -58; y <= 58; y++) px(cx + 39 + i, cy + y - 5, 80, 46, 20);
    for (i = 0; i < 7; i++) { int yy = cy - 50 + i * 16; line(cx - 34, yy + 4, cx - 18, yy + 2, rgbc(204, 153, 51)); line(cx + 18, yy - 2, cx + 34, yy - 4, rgbc(204, 153, 51)); disc(cx - 34, yy + 4, 2, GRAY(19)); disc(cx + 34, yy - 4, 2, GRAY(19)); }
    for (y = -28; y <= 28; y++) for (x = -20; x <= 20; x++) { int d = x * x * 784 + y * y * 400; if (d <= 313600) { int l = d > 250000 ? 150 - x * 2 - y : 214 - x * 2 - y; px(cx + x, cy + y, l, l, l * 9 / 10); } }
    for (i = 1; i < 11; i++) { int a = i * 256 / 11 + 64; disc(cx + COS(a) * 13 / 127, cy + SIN(a) * 19 / 127, 2, GRAY(8)); pset(cx + COS(a) * 13 / 127, cy + SIN(a) * 19 / 127, C_WHITE); }
    for (y = -9; y <= 9; y++) for (x = -6; x <= 6; x++) if (x * x * 81 + y * y * 36 <= 2916) px(cx + x, cy + y, 60 - x * 6 - y * 3, 70 - x * 6 - y * 3, 84 - x * 6 - y * 3);
    for (i = 0; i < 3; i++) { slab(cx - 30 + i * 22, cy - 52 - i * 2, 11, 12, 3, 44, 44, 50); caps(cx - 26 + i * 22, cy + 43 - i * 2, cx - 26 + i * 22, cy + 50 - i * 2, 3, 226, 196, 140); }
}

/* ---------------- tools ---------------- */
/* The socket board never changes but sits over the rings, so it is painted once on a colour it does not use and kept. */
#define NBX 270
#define NBY 80
#define NBW (AX1 - NBX + 1)
#define NBH (AY1 - NBY + 1)
static void neckboard(void)
{
    static u8 *nb, *under; int x, y;
    if (!nb) {
        nb = (u8 *)malloc((u32)NBW * NBH); under = (u8 *)malloc((u32)NBW * NBH);
        if (nb && under) {
            for (y = 0; y < NBH; y++) memcpy(under + (u32)y * NBW, back + (u32)(NBY + y) * SW + NBX, NBW);
            fill(NBX, NBY, NBW, NBH, C_SEL); neckboard_paint();
            for (y = 0; y < NBH; y++) { memcpy(nb + (u32)y * NBW, back + (u32)(NBY + y) * SW + NBX, NBW); memcpy(back + (u32)(NBY + y) * SW + NBX, under + (u32)y * NBW, NBW); }
        } else { free(nb); nb = 0; }
        free(under);
    }
    if (!nb) { neckboard_paint(); return; }
    for (y = 0; y < NBH; y++) { const u8 *s = nb + (u32)y * NBW; u8 *d = back + (u32)(NBY + y) * SW + NBX; for (x = 0; x < NBW; x++) if (s[x] != C_SEL) d[x] = s[x]; }
}
static void grip(int tx, int ty, int len, int turn, int hr, int hg, int hb, int hex)   /* the tool, standing in the part. No hand: it hid the work and never looked right */
{
    int dx = len * 5 / 16, i, hx = tx + dx / 2, hy = ty - len / 2, ex = tx + dx, ey = ty - len;
    caps(tx, ty, hx, hy, hex ? 3 : 2, hex ? 240 : 190, hex ? 240 : 196, hex ? 230 : 206);
    caps(hx - 1, hy + 3, hx + 1, hy - 3, 5, hr * 5 / 8, hg * 5 / 8, hb * 5 / 8);                                 /* collar */
    caps(hx + 3, hy - 9, ex, ey, 9, hr, hg, hb);
    for (i = 0; i < 4; i++) { int o = ((i * 4 + turn * 2) % 16 + 16) % 16 - 8; line(hx + 3 + o, hy - 8, ex + o, ey + 3, rgbc(hr / 2, hg / 2, hb / 2)); }      /* the ridges go round as it turns */
}
static int hand_x, hand_y;
void cu_hand(int *x, int *y) { *x = hand_x; *y = hand_y; }
static void halo(int x, int y, int rx, int ry)            /* amber light round the part being worked on */
{
    int i, j; hand_x = x; hand_y = y;
    for (j = -ry - 8; j <= ry + 8; j++) for (i = -rx - 8; i <= rx + 8; i++) {
        int d = isq((long)(i * i) * 4096 / (rx * rx) + (long)(j * j) * 4096 / (ry * ry)), k = 60 - iabs(d - 64) * 4;
        if (k > 0) addrgb(x + i, y + j, k * 4, k * 3, k / 2);
    }
}
void cu_back_draw(int control, int turn)
{
    int i, x0, y0, x1, y1, st = 0;
    clip(AX, AY, AX1, AY1);
    if (!base) { base = (u8 *)malloc((u32)AW * AH); mid = (u8 *)malloc((u32)AW * AH); if (base) { rev_begin(); paint_base(); get_area(base); } mid_ok = 0; }
    for (i = 0; i < 8; i++) if (mid_st[i] != val[CT_ST0 + i]) st = 1;
    if (!base || !mid) { rev_begin(); paint_base(); paint_yoke(); }
    else if (!mid_ok || st || mid_tilt != val[CT_TILT]) {
        put_area(base); paint_yoke(); get_area(mid);
        mid_ok = 1; mid_tilt = val[CT_TILT]; for (i = 0; i < 8; i++) mid_st[i] = val[CT_ST0 + i];
    } else put_area(mid);
    {   /* the rings are the slowest part: keep them while neither they nor the choice of ring has changed */
        static u8 *kept; static int key[7], ok; int k[7], same = ok && !st;
        for (i = 0; i < 6; i++) k[i] = val[CT_PURA + i];
        k[6] = (control >= CT_PURA && control <= CT_P6S ? (control - CT_PURA) / 2 + 1 : 0) * 64 + val[CT_TILT] + 32;
        for (i = 0; i < 7; i++) if (k[i] != key[i]) same = 0;
        if (!kept) kept = (u8 *)malloc((u32)AW * AH);
        if (same && kept) put_area(kept);
        else { rings(control); neckboard(); if (kept) { get_area(kept); ok = 1; for (i = 0; i < 7; i++) key[i] = k[i]; } }
    }
    knob(KNX, KNY, val[CT_FOCUS]);
    if (control == CT_HS) { coil(turn); halo(COILX, COILY - 16, 22, 28); grip(COILX, COILY - 34, 96, turn, 240, 236, 220, 1); }
    else if (control == CT_FOCUS) { knob(KNX, KNY, turn); halo(KNX, KNY, 18, 18); }
    else if (control == CT_TILT) {
        halo(axx(208), axy(208) - 34, 18, 14);
        for (i = 0; i < 13; i++) { int a = -104 + i * 6, c = a + 6;
            caps(axx(128) + COS(a) * 70 / 127, axy(128) + SIN(a) * 98 / 127, axx(128) + COS(c) * 70 / 127, axy(128) + SIN(c) * 98 / 127, 2, 255, 214, 60); }
        for (i = 0; i < 9; i++) { int xa = axx(128) + COS(-26) * 70 / 127, ya = axy(128) + SIN(-26) * 98 / 127, xb = axx(128) + COS(-104) * 70 / 127, yb = axy(128) + SIN(-104) * 98 / 127; hline(xa - i, xa + i, ya + 8 - i, C_SEL); vline(xb - 8 + i, yb - i, yb + i, C_SEL); }
    }
    else if (control >= CT_PURA && control <= CT_P6S) {
        int p = (control - CT_PURA) / 2;
        tab(p, -1, &x0, &y0, 14); tab(p, 1, &x1, &y1, 14);
        halo(x0, y0, 9, 9); if (abs(x0 - x1) + abs(y0 - y1) > 10) halo(x1, y1, 9, 9);
    }
    else if (control == CT_WV || control == CT_WH) {        /* the three places of the manual, and the one being moved */
        int up = control == CT_WV, a = up ? -64 : 128, o = 4 + abs(turn) * 2, x, y, k, c = rgbc(255, 214, 60);
        wedge(64, 0, 0); if (!up) wedge(-64, 0, 0); wedge(a, o, 1);      /* the far side is behind the yoke */
        x = axx(124) + COS(a) * (74 + o) / 127; y = axy(124) + SIN(a) * (104 + o) / 127; hand_x = x; hand_y = y;
        for (k = 0; k < 10; k++) if (up) { hline(x + 40 - k, x + 40 + k, y - 18 + k, c); hline(x + 40 - k, x + 40 + k, y + 22 - k, c); } else { vline(x + 14 - k, y + 30 - k, y + 30 + k, c); vline(x - 26 + k, y + 30 - k, y + 30 + k, c); }
    }
    else if (control >= CT_ST0 && control <= CT_ST7) {
        i = control - CT_ST0; if (!turn) strip(i, 0, 14); lip(i, turn ? 22 : 34, &x0, &y0); halo(x0, y0, 16, 16);
    }
    else for (i = 0; i < NPOT; i++) if (potc[i] == control) { pot(i, turn); halo(POTX(i) + 2, POTY - 2, 20, 16); grip(POTX(i) + 2, POTY - 5, 100, turn, 220, 60, 40, 0); }
    unclip();
}
const char *cu_part(int c)
{
    static const char *t[NCTL] = {
    "Width coil. Plastic hex tool: a steel one would change the coil by itself.",
    "Height preset. Insulated trimmer: this chassis can be live to the mains.",
    "H-centre preset. Insulated trimmer. Go slowly, the picture moves at once.",
    "V-centre preset. It passes a small steady current through the yoke.",
    "Yoke. Slacken the clamp first, and never force it: the neck is thin glass.",
    "Pincushion preset. It widens the middle lines to straighten the sides.",
    "Trapezoid preset. It tapers the line width from the top to the bottom.",
    "Focus knob: several kilovolts behind it. Keep one hand behind your back.",
    "Black level preset. SCREEN on the flyback is the coarse one: leave it.",
    "Purity rings, two-pole. Crack the paint seal, then turn both tabs as one.",
    "Purity rings, two-pole. Tabs together cancel, tabs apart pull harder.",
    "Four-pole rings. They push red and blue opposite ways. Green stays put.",
    "Four-pole rings. Open the tabs a little: red and blue part or meet.",
    "Six-pole rings. They move red and blue the same way. Green stays put.",
    "Six-pole rings. Open the tabs to carry red and blue further together.",
    "Rubber wedge, top. Slide it in until it just touches the yoke, no further.",
    "Rubber wedge, side. All three glued, or the yoke will sag again.",
    "Magnetic strip, 12 o'clock, slid under the yoke's front edge. Tape it.",
    "Magnetic strip, half past 1, between the glass and the yoke. Tape it.",
    "Magnetic strip, 3 o'clock, slid under the yoke's front edge. Tape it.",
    "Magnetic strip, half past 4, between the glass and the yoke. Tape it.",
    "Magnetic strip, 6 o'clock, slid under the yoke's front edge. Tape it.",
    "Magnetic strip, half past 7, between the glass and the yoke. Tape it.",
    "Magnetic strip, 9 o'clock, slid under the yoke's front edge. Tape it.",
    "Magnetic strip, half past 10, between the glass and the yoke. Tape it." };
    return c >= 0 && c < NCTL ? t[c] : "";
}

/* ---------------- phosphor ----------------
   Stripes run red, green, blue. One set of three is 0.75 mm. Landing error is worked out in 1/64 of a stripe pitch (0.25 mm). */
static int land_x, land_y, land_mag;
static void landing(int fx, int fy)
{
    int u = (fx - FW / 2) * 256 / 187, v = (fy - FH / 2) * 256 / 140, rx, ry, m, t, k = 0;
    vec_res(CT_PURA, &rx, &ry);
    m = iabs(rx) > iabs(ry) ? iabs(rx) + iabs(ry) / 2 : iabs(ry) + iabs(rx) / 2;
    land_x = land_y = land_mag = 0;
    if (m) { t = m / 127 + ((rx * u + ry * v) >> 15); if (t < 0) t = 0; k = t * 3; land_x = rx * k / m; land_y = ry * k / m; }
    if (magnetized) {
        int du = u - blot_u, dv = v - blot_v, d2 = du * du + dv * dv;
        if (d2 < 22500) { land_mag = 42 * (22500 - d2) / 22500; land_x += land_mag; land_y += land_mag / 4; }
    }
    land_x = clampi(land_x, -90, 90); land_y = clampi(land_y, -90, 90);
}
static u8 grain[64 * 64];
static int soft(int d, int half, int edge) { d = half - iabs(d); return d <= -edge ? 0 : d >= edge ? 256 : (d + edge) * 256 / (2 * edge); }
/* Fill a disc with lit phosphor. sp = stripe pitch in pixels, q = slot pitch. */
static void rim(int cx, int cy, int r0, int r1, int mid_)   /* a round metal rim, lit from the upper left */
{
    int x, y, d, r, l;
    for (y = -r1; y <= r1; y++) for (x = -r1; x <= r1; x++) {
        d = x * x + y * y;
        if (d < r0 * r0) { if (x < 0) x = -x; continue; }                  /* skip the inside of the ring */
        if (d > r1 * r1) continue;
        r = isq((long)d * 256) - r0 * 16; l = (r1 - r0) * 8;
        l = mid_ - (x * 62 + y * 84) / r1 + 60 - iabs(r - l) * 100 / l;
        if (l > 235) l += (l - 235) * 2;
        px(cx + x, cy + y, l, l + 2, l + 12);
    }
}
static void phosphor_disc(int cx, int cy, int R, int sp, int q)
{
    static short lit[460][3], unl[460], vt[400]; static u8 own[460], col_[460], sl[2][512];
    static const u8 pc[3][3] = { {255, 44, 20}, {36, 255, 62}, {44, 84, 255} };
    int st = R > 100 ? 2 : 1, i, x, y, g, n = 2 * R + 1, sx = land_x * sp / 64, sy = land_y * sp / 64, tri = sp * 3, one = pattern == PAT_RED, sh;
    if (n > 460) n = 460;
    if (!grain[1]) { seed_ = 4711; for (x = 0; x < 4096; x++) grain[x] = (u8)(206 + rnd(50)); }
    for (x = 0; x < n; x++) {
        int X = x - R + tri * 40 + sp / 2 - sp, s = X / sp, o = X - s * sp - sp / 2, c = s % 3, stripe = soft(o, sp * 11 / 32, sp / 16 + 1);
        own[x] = (u8)c; unl[x] = (short)stripe;
        for (g = 0; g < 3; g++) lit[x][g] = 0;
        for (g = 0; g < 3; g++) {                         /* the beam of gun g: nearest landing place to this pixel */
            int d = X - sx - (g * sp + sp / 2), b; d = ((d % tri) + tri) % tri; if (d > tri / 2) d -= tri;
            if (one && g) continue;
            b = soft(d, sp * 13 / 32, sp / 6 + 1);
            lit[x][c] = (short)(lit[x][c] + stripe * b / 256);           /* a phosphor shines in its own colour, whichever beam hits it */
            lit[x][g] = (short)(lit[x][g] + b * (256 - stripe) / 256 * 56 / 256 + soft(d, sp / 2, sp) * 14 / 256);
        }
        col_[x] = (u8)(((X - sx + tri) / tri) & 1);
    }
    for (y = 0; y < n && y < 512; y++) for (g = 0; g < 2; g++) {
        int d = y - R - sy + q * 40 + g * q / 2; d = d % q; if (d > q / 2) d -= q;
        sl[g][y] = (u8)clampi(soft(d, q * 27 / 64, q / 14 + 1) * 236 / 256 + 14, 0, 255);
    }
    sh = R > 100 ? 6 : 3;
    for (x = 0; x < 400; x++) {                           /* the eyepiece is darker towards its rim */
        int d = x << sh, v = 270 - d * 120 / (R * R); if (d > R * R * 7 / 8) v = v * (R * R - d) / (R * R / 8);
        vt[x] = (short)(v < 0 ? 0 : v);
    }
    for (y = 0; y < n; y += 2) {                          /* two rows share a colour: the dither still differs */
        int dy = y - R; const u8 *G = grain + (((cy + y) >> 1) & 63) * 64;
        for (x = 0; x < n; x += st) {                   /* the big view in blocks of two: the dither hides it */
            int dx = x - R, d = dx * dx + dy * dy, v, w, r, gg, b, c, m;
            if (d > R * R) continue;
            v = (vt[d >> sh] * G[(cx + x) & 63]) >> 8; w = (sl[col_[x]][y] * v) >> 8;
            c = own[x]; m = (unl[x] * v) >> 11;           /* the powder in room light */
            r = (pc[c][0] * m) >> 8; gg = (pc[c][1] * m) >> 8; b = (pc[c][2] * m) >> 8;
            for (c = 0; c < 3; c++) if (lit[x][c]) {
                m = (lit[x][c] * w) >> 8; r += (pc[c][0] * m) >> 8; gg += (pc[c][1] * m) >> 8; b += (pc[c][2] * m) >> 8;
                if (m > 190) { m = ((m - 190) * 3) >> 1; r += m; gg += m; b += m; }      /* the hottest part runs to white */
            }
            for (i = 0; i < st; i++) { px(cx + dx + i, cy + dy, r, gg, b); if (d + 2 * dy + 1 <= R * R) px(cx + dx + i, cy + dy + 1, r, gg, b); }
        }
    }
}
void cu_phosphor(int fx, int fy)
{
    int cx = 236, cy = 193, R = 153, h; char t[80]; const char *l2;
    clip(AX, AY, AX1, AY1);
    landing(fx, fy);
    {   /* moving about changes nothing when the beams land the same: keep the last view, and the rim for good */
        static u8 *kept; static int kx, ky, kp, ok;
        if (!kept) kept = (u8 *)malloc((u32)AW * AH);
        if (ok && kept) put_area(kept);
        if (!ok || !kept) { fill(AX, AY, AW, AH, 0); rim(cx, cy, R + 1, R + 9, 104); }
        if (!ok || !kept || kx != land_x || ky != land_y || kp != (pattern == PAT_RED)) {
            phosphor_disc(cx, cy, R, 32, 88);
            if (kept) { get_area(kept); ok = 1; kx = land_x; ky = land_y; kp = pattern == PAT_RED; }
        }
    }
    /* where on the face */
    box(20, 42, 54, 40, GRAY(12)); fill(21, 43, 52, 38, GRAY(3)); { int mx = 21 + clampi(fx, 0, FW - 1) * 52 / FW, my = 43 + clampi(fy, 0, FH - 1) * 38 / FH; hline(mx - 4, mx + 4, my, C_SEL); vline(mx, my - 4, my + 4, C_SEL); }
    text8(20, 86, "HERE", GRAY(14));
    /* 0.25 mm is one stripe pitch: 32 pixels */
    hline(404, 435, 330, C_WHITE); hline(404, 435, 331, C_WHITE); vline(404, 326, 335, C_WHITE); vline(435, 326, 335, C_WHITE); text8(392, 340, "0.25 mm", C_WHITE);
    h = iabs(land_x) * 25 / 64;
    if (h < 2) { strcpy(t, "Beams land on their own stripes."); l2 = iabs(land_y) > 8 ? "The error is up and down, along the stripes: no harm." : "Pure colour here."; }
    else {
        sprintf(t, "The red beam is landing 0.%02d mm off: %s", h, land_mag > iabs(land_x) / 2 ? "magnetised mask." : "purity.");
        l2 = h < 6 ? "Each stripe is only part lit: dimmer, but the colour is pure." : land_x > 0 ? "It spills on to the green stripe next door." : "It spills on to the blue stripe next door.";
    }
    fill(AX, 358, AW, 26, C_INK); hline(AX, AX1, 358, GRAY(6));
    text8(236 - (int)strlen(t) * 4, 362, t, h < 2 ? C_LEDG : C_AMBER); text8(236 - (int)strlen(l2) * 4, 373, l2, GRAY(17));
    unclip();
}
void cu_loupe_draw(int fx, int fy)
{
    int cx = FX + fx, cy = FY + fy, R = 56, a;
    clip(AX, AY, AX1, AY1);
    landing(fx, fy);
    caps(cx + 45, cy + 45, cx + 54, cy + 54, 6, 200, 206, 216); caps(cx + 58, cy + 58, cx + 104, cy + 104, 9, 70, 40, 26);
    phosphor_disc(cx, cy, R - 4, 10, 26);
    rim(cx, cy, R - 4, R + 3, 150);
    for (a = 150; a < 176; a++) px(cx + COS(a) * 44 / 127, cy + SIN(a) * 44 / 127, 255, 255, 255);     /* the window, reflected */
    unclip();
}
