/* The workbench close-up: the set from behind with its back off, and the phosphor under a loupe or a microscope.
   The slow parts are painted once into two buffers; a key press only redraws rings, tabs, tool and hand. */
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
    back[(u32)y * SW + x] = (u8)dith(x, y, clampi(r, 0, 255), clampi(g, 0, 255), clampi(b, 0, 255));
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
static void shade(int m, int x, int y, int nx, int ny, int face, int t)
{
    int l = 118 + (-nx * 62 - ny * 84) * (128 - face / 2) / 16384 + face / 3, r, g, b, a, s;
    l = clampi(l, 14, 255);
    s = l > 178 ? (l - 178) * 2 : 0;       /* the shine */
    switch (m) {
    case M_STEEL: r = l * 200 / 200 + s; g = l * 204 / 200 + s; b = l * 214 / 200 + s; break;
    case M_GLASS: r = l * 96 / 160 + s; g = l * 112 / 160 + s; b = l * 124 / 160 + s; break;
    case M_DAG: r = l * 46 / 160 + s / 3; g = l * 46 / 160 + s / 3; b = l * 54 / 160 + s / 2; break;
    case M_COPPER:
        a = ang8(ny, nx) + yrot;
        l = l * (((a * 3 + t / 3) & 3) == 0 ? 150 : ((a * 3) & 3) == 2 ? 226 : 196) / 200;
        r = l * 226 / 160 + s; g = l * 122 / 160 + s; b = l * 54 / 160 + s / 2; break;
    case M_CORE:                           /* four windings on a dark ferrite ring */
        a = (ang8(ny, nx) + yrot) & 63;
        if (a > 8 && a < 56) { l = l * ((a & 1) ? 170 : 220) / 200; if (a < 11 || a > 53) l = l * 3 / 4; r = l * 214 / 160 + s; g = l * 108 / 160 + s; b = l * 44 / 160 + s / 2; }
        else { r = l * 62 / 160; g = l * 58 / 160; b = l * 62 / 160; }
        break;
    case M_CREAM: r = l * 214 / 170 + s; g = l * 204 / 170 + s; b = l * 170 / 170 + s; break;
    case M_NECK: r = l * 130 / 170 + s * 2; g = l * 146 / 170 + s * 2; b = l * 158 / 170 + s * 2; break;
    case M_CAB: r = l * 150 / 170; g = l * 138 / 170; b = l * 112 / 170; break;
    case M_YEL: r = l * 255 / 150 + s; g = l * 212 / 150 + s; b = l * 50 / 150 + s; break;
    case M_MAG: r = l * 240 / 150 + s; g = l * 70 / 150 + s; b = l * 236 / 150 + s; break;
    default: r = l * 50 / 150 + s; g = l * 214 / 150 + s; b = l * 240 / 150 + s; break;
    }
    px(x, y, r, g, b);
}
static void span(int m, int x0, int x1, int y, int cx, int ny, int rx, int face, int t)
{
    int x;
    if (x0 < cx0) x0 = cx0;
    if (x1 > cx1) x1 = cx1;
    for (x = x0; x <= x1; x++) shade(m, x, y, (x - cx) * 127 / rx, ny, face, t);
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
static void caps(int x0, int y0, int x1, int y1, int rad, int r, int g, int b)   /* a round bar: wire, finger, handle */
{
    int xa = (x0 < x1 ? x0 : x1) - rad, xb = (x0 > x1 ? x0 : x1) + rad, ya = (y0 < y1 ? y0 : y1) - rad, yb = (y0 > y1 ? y0 : y1) + rad;
    int dx = x1 - x0, dy = y1 - y0, L = dx * dx + dy * dy, x, y, R2 = rad * rad + rad;
    if (xa < cx0) xa = cx0;
    if (xb > cx1) xb = cx1;
    if (ya < cy0) ya = cy0;
    if (yb > cy1) yb = cy1;
    for (y = ya; y <= yb; y++) for (x = xa; x <= xb; x++) {
        int k = L ? ((x - x0) * dx + (y - y0) * dy) * 64 / L : 0, ex, ey, d, l;
        k = clampi(k, 0, 64); ex = (x - x0) * 64 - dx * k; ey = (y - y0) * 64 - dy * k;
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
#define KNY (FBY + 34)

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
    for (i = 0; i < 4; i++) hline(x + 2, x + 58, y + 76 + i * 5, rgbc(20, 20, 26));
    box(x + 6, y + 8, 50, 62, GRAY(7));
    text8(x + 11, y + 12, "FOCUS", C_WHITE); text8(x + 7, y + 60, "SCREEN", C_WHITE);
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
    /* tube, near to far: cone, graphite, bare glass, steel band, the front of the cabinet */
    rev_begin();
    for (t = 140; t >= 8; t--) {
        int k = (140 - t) * 256 / 132, q = k * (384 - k / 2) / 256;
        slice(t, 30 + 66 * q / 256, 42 + 78 * q / 256, k, t < 26 ? M_GLASS : M_DAG, 40);
    }
    for (t = 7; t >= -4; t--) slice(t, 100, 124, 256, M_STEEL, t == 7 ? 90 : 0);
    for (t = -5; t >= -34; t--) slice(t, 118, 142, 256, M_CAB, t == -5 ? 100 : 0);
    /* the anode: a clear patch in the graphite, the rubber cap, the red lead */
    { int cx = 172, cy = 96, a, b; for (b = -13; b <= 13; b++) for (a = -22; a <= 22; a++) if (a * a * 169 + b * b * 484 <= 81796) px(cx + a, cy + b, 104 - a, 118 - a, 130 - a); }
    board();
    shadow(FBX + 50, FBY + 100, 50, 8);
    flyback();
    wire(FBX + 40, FBY - 4, 10, 60, 170, 92, 3, 220, 30, 24);
    caps(170, 95, 174, 93, 11, 150, 30, 28); caps(170, 92, 174, 90, 6, 196, 44, 38);
    /* braid from the graphite to the neck board */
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
static void strip(int i, int n, int out)
{
    int x0, y0, x1, y1, j;
    for (j = iabs(n) - 1; j >= 0; j--) {
        lip(i, -4 + out - j * 2, &x0, &y0); lip(i, 13 + out - j * 2, &x1, &y1);
        caps(x0 + j * 2, y0 - j * 3, x1 + j * 2, y1 - j * 3, 5, 70, 64, 66);
        caps(x1 + j * 2, y1 - j * 3, x1 + j * 2, y1 - j * 3, 4, n > 0 ? 255 : 50, n > 0 ? 50 : 110, n > 0 ? 40 : 255);
    }
}
static void paint_yoke(void)
{
    int i;
    yrot = val[CT_TILT] * 2;
    for (i = 0; i < 8; i++) if (val[CT_ST0 + i]) strip(i, val[CT_ST0 + i], 0);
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
        for (s = -1; s <= 1; s += 2) {
            tab(p, s, &x0, &y0, -4); tab(p, s, &x1, &y1, 13);
            if (on) caps(x0, y0, x1, y1, 7, 255, 255, 255);
            caps(x0, y0, x1, y1, 5, rc[p][0], rc[p][1], rc[p][2]);
            rev_begin(); solid(ringt[p] + (s > 0 ? 8 : 3), ringt[p] + (s > 0 ? 5 : 0), 24, 35, 24, 35, M_YEL + p, 0);
        }
    }
    rev_begin(); solid(326, 270, 14, 20, 14, 20, M_NECK, 0);
}
static void neckboard(void)
{
    int cx = axx(326), cy = axy(326), x, y, i;
    for (x = -38; x <= 38; x++) for (y = -58; y <= 58; y++) { int l = 224 - (x + 38) / 2 - (y + 58) / 3; px(cx + x, cy + y - x / 8, 170 * l / 220, 108 * l / 220, 50 * l / 220); }
    for (i = 0; i < 4; i++) for (y = -58; y <= 58; y++) px(cx + 39 + i, cy + y - 5, 80, 46, 20);
    for (i = 0; i < 7; i++) { int yy = cy - 50 + i * 16; line(cx - 34, yy + 4, cx - 18, yy + 2, rgbc(204, 153, 51)); line(cx + 18, yy - 2, cx + 34, yy - 4, rgbc(204, 153, 51)); disc(cx - 34, yy + 4, 2, GRAY(19)); disc(cx + 34, yy - 4, 2, GRAY(19)); }
    for (y = -28; y <= 28; y++) for (x = -20; x <= 20; x++) { int d = x * x * 784 + y * y * 400; if (d <= 313600) { int l = d > 250000 ? 150 - x * 2 - y : 214 - x * 2 - y; px(cx + x, cy + y, l, l, l * 9 / 10); } }
    for (i = 1; i < 11; i++) { int a = i * 256 / 11 + 64; disc(cx + COS(a) * 13 / 127, cy + SIN(a) * 19 / 127, 2, GRAY(8)); pset(cx + COS(a) * 13 / 127, cy + SIN(a) * 19 / 127, C_WHITE); }
    for (y = -9; y <= 9; y++) for (x = -6; x <= 6; x++) if (x * x * 81 + y * y * 36 <= 2916) px(cx + x, cy + y, 60 - x * 6 - y * 3, 70 - x * 6 - y * 3, 84 - x * 6 - y * 3);
    for (i = 0; i < 3; i++) { slab(cx - 30 + i * 22, cy - 52 - i * 2, 11, 12, 3, 44, 44, 50); caps(cx - 26 + i * 22, cy + 43 - i * 2, cx - 26 + i * 22, cy + 50 - i * 2, 3, 226, 196, 140); }
}

/* ---------------- hand and tools ---------------- */
#define SKIN 226, 160, 118
static void arm(int x, int y, int x1, int y1)
{
    caps(x, y, x1, y1, 15, SKIN);
    caps((x + x1 * 2) / 3, (y + y1 * 2) / 3, x1, y1, 20, 44, 78, 150);        /* the sleeve of a blue shop coat */
}
static void grip(int tx, int ty, int len, int turn, int hr, int hg, int hb, int hex)   /* a tool standing on tx, ty, held from above right */
{
    int dx = len * 5 / 16, i, hx = tx + dx * 5 / 8, hy = ty - len * 5 / 8, ex = tx + dx, ey = ty - len;
    arm(hx + 26, hy + 6, hx + 92 > AX1 + 20 ? AX1 + 20 : hx + 92, hy + 42);
    caps(hx + 18, hy + 6, hx + 24, hy - 12, 17, SKIN);
    caps(tx, ty, hx, hy, hex ? 3 : 2, hex ? 240 : 190, hex ? 240 : 196, hex ? 230 : 206);
    caps(hx, hy + 6, ex, ey, 7, hr, hg, hb);
    for (i = 0; i < 3; i++) { int o = ((i * 5 + turn * 2) % 15 + 15) % 15 - 7; line(hx + o, hy + 4, ex + o, ey + 2, rgbc(hr / 2, hg / 2, hb / 2)); }
    for (i = 0; i < 4; i++) { int fx = hx + (ex - hx) * i / 4 + 1, fy = hy + 6 + (ey - hy) * i / 4; caps(fx - 9, fy + 2, fx + 18, fy - 1, 5, SKIN); caps(fx - 10, fy + 1, fx - 8, fy + 1, 2, 250, 208, 186); }
    caps(hx + 22, hy + 14, hx - 2, hy + 14, 6, SKIN);
}
static void fingers(int x0, int y0, int x1, int y1)       /* finger and thumb on two places */
{
    int mx = (x0 + x1) / 2, my = (y0 + y1) / 2, hx, hy;
    hx = clampi(mx + 62, AX + 40, AX1 - 18); hy = clampi(my + 40, AY + 50, AY1 - 30);
    arm(hx, hy + 6, AX1 + 24, clampi(hy + 60, 0, AY1 + 30));
    caps(hx - 6, hy + 2, hx + 8, hy + 14, 18, SKIN);
    caps(hx - 8, hy + 16, hx - 26, hy + 24, 7, SKIN); caps(hx - 6, hy + 24, hx - 20, hy + 34, 6, SKIN);        /* fingers curled out of the way */
    caps(hx - 8, hy - 8, (x0 + hx) / 2 + 4, (y0 + hy) / 2 - 18, 7, SKIN); caps((x0 + hx) / 2 + 4, (y0 + hy) / 2 - 18, x0 + 5, y0 - 1, 6, SKIN);
    caps(hx - 14, hy + 6, (x1 + hx) / 2, (y1 + hy) / 2 + 8, 7, SKIN); caps((x1 + hx) / 2, (y1 + hy) / 2 + 8, x1 + 5, y1 + 3, 6, SKIN);
    caps(x0 + 6, y0 - 3, x0 + 9, y0 - 5, 2, 250, 208, 186);
}
static void halo(int x, int y, int rx, int ry)            /* amber light round the part being worked on */
{
    int i, j;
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
    rings(control); neckboard();
    knob(KNX, KNY, val[CT_FOCUS]); knob(KNX, KNY - 0 + 0 * turn, val[CT_FOCUS]);
    if (control == CT_HS) { coil(turn); halo(COILX, COILY - 16, 22, 28); grip(COILX, COILY - 34, 96, turn, 240, 236, 220, 1); }
    else if (control == CT_FOCUS) { knob(KNX, KNY, turn); halo(KNX, KNY, 18, 18); fingers(KNX + 10, KNY - 6, KNX + 9, KNY + 8); }
    else if (control == CT_TILT) {
        halo(axx(208), axy(208) - 34, 18, 14);
        lip(1, 0, &x0, &y0); lip(3, 0, &x1, &y1); fingers(x0 - 4, y0 + yrot, x1 - 4, y1 + yrot);
    }
    else if (control >= CT_PURA && control <= CT_P6S) {
        int p = (control - CT_PURA) / 2;
        tab(p, -1, &x0, &y0, 14); tab(p, 1, &x1, &y1, 14);
        if ((control - CT_PURA) & 1) { if (y0 > y1) { i = x0; x0 = x1; x1 = i; i = y0; y0 = y1; y1 = i; } fingers(x0, y0, x1, y1); }
        else fingers(x1, y1 - 3, x1, y1 + 3);
    }
    else if (control >= CT_ST0 && control <= CT_ST7) {
        i = control - CT_ST0; strip(i, turn ? turn : 1, 10); lip(i, 26, &x0, &y0); halo(x0, y0, 16, 16); fingers(x0, y0 - 3, x0, y0 + 3);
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
        if (d2 < 22500) { land_mag = 58 * (22500 - d2) / 22500; land_x += blot_u < 0 ? land_mag : -land_mag; land_y += land_mag / 4; }
    }
    land_x = clampi(land_x, -90, 90); land_y = clampi(land_y, -90, 90);
}
static u8 grain[64 * 64];
static int soft(int d, int half, int edge) { d = half - iabs(d); return d <= -edge ? 0 : d >= edge ? 256 : (d + edge) * 256 / (2 * edge); }
/* Fill a disc with lit phosphor. sp = stripe pitch in pixels, q = slot pitch. */
static void phosphor_disc(int cx, int cy, int R, int sp, int q)
{
    static short lit[460][3], unl[460]; static u8 own[460], col_[460], sl[2][512];
    static const u8 pc[3][3] = { {255, 44, 20}, {36, 255, 62}, {44, 84, 255} };
    int x, y, g, n = 2 * R + 1, sx = land_x * sp / 64, sy = land_y * sp / 64, tri = sp * 3, one = pattern == PAT_RED;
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
            lit[x][g] = (short)(lit[x][g] + b * (256 - stripe) / 256 * 34 / 256 + soft(d, sp / 2, sp) * 14 / 256);
        }
        col_[x] = (u8)(((X - sx + tri) / tri) & 1);
    }
    for (y = 0; y < n && y < 512; y++) for (g = 0; g < 2; g++) {
        int d = y - R - sy + q * 40 + g * q / 2; d = d % q; if (d > q / 2) d -= q;
        sl[g][y] = (u8)clampi(soft(d, q * 27 / 64, q / 14 + 1) * 236 / 256 + 14, 0, 255);
    }
    for (y = 0; y < n; y++) for (x = 0; x < n; x++) {
        int dx = x - R, dy = y - R, d = dx * dx + dy * dy, v, w, r, gg, b, c, m, gr, base_;
        if (d > R * R) continue;
        v = 256 - d / (R * R / 200 + 1); if (d > R * R * 7 / 8) v = v * (R * R - d) / (R * R / 8 + 1);      /* eyepiece vignette */
        gr = grain[((cy + y) & 63) * 64 + ((cx + x) & 63)]; w = sl[col_[x]][y] * v / 256 * gr / 256;
        r = gg = b = 0; base_ = unl[x] * v / 256 * gr / 256; c = own[x];
        r = pc[c][0] * base_ / 1800; gg = pc[c][1] * base_ / 1800; b = pc[c][2] * base_ / 1800;           /* the powder in room light */
        for (c = 0; c < 3; c++) if (lit[x][c]) { m = lit[x][c] * w / 256; r += pc[c][0] * m / 256; gg += pc[c][1] * m / 256; b += pc[c][2] * m / 256; if (m > 190) { m = (m - 190) * 3 / 2; r += m; gg += m; b += m; } }
        px(cx + dx, cy + dy, r, gg, b);
    }
}
void cu_phosphor(int fx, int fy)
{
    int cx = 236, cy = 190, R = 154, i, a, h; char t[80]; const char *l2;
    clip(AX, AY, AX1, AY1);
    fill(AX, AY, AW, AH, 0);
    landing(fx, fy);
    phosphor_disc(cx, cy, R, 32, 88);
    for (i = 0; i < 5; i++) circle(cx, cy, R + i, GRAY(i == 0 ? 2 : i == 4 ? 3 : 5 + i));
    for (a = 0; a < 256; a++) { int l = 90 + (-COS(a) * 60 - SIN(a) * 84) / 100; for (i = 5; i < 9; i++) px(cx + COS(a) * (R + i) / 127, cy + SIN(a) * (R + i) / 127, l, l, l + 12); }
    /* where on the face */
    box(20, 42, 54, 40, GRAY(12)); fill(21, 43, 52, 38, GRAY(3)); { int mx = 21 + clampi(fx, 0, FW - 1) * 52 / FW, my = 43 + clampi(fy, 0, FH - 1) * 38 / FH; hline(mx - 4, mx + 4, my, C_SEL); vline(mx, my - 4, my + 4, C_SEL); }
    text8(20, 86, "HERE", GRAY(14));
    /* 0.25 mm is one stripe pitch: 32 pixels */
    hline(404, 435, 330, C_WHITE); hline(404, 435, 331, C_WHITE); vline(404, 326, 335, C_WHITE); vline(435, 326, 335, C_WHITE); text8(392, 340, "0.25 mm", C_WHITE);
    h = iabs(land_x) * 25 / 64;
    if (h < 2) { strcpy(t, "Beams land on their own stripes."); l2 = iabs(land_y) > 8 ? "The error is up and down, along the stripes: no harm." : "Pure colour here."; }
    else {
        sprintf(t, "The red beam is landing 0.%02d mm off: %s", h, land_mag > iabs(land_x) / 2 ? "magnetised mask." : "purity.");
        l2 = h < 6 ? "Only the sideways part counts, and this is still safe." : land_x > 0 ? "It lights the green stripe next door. Only sideways counts." : "It lights the blue stripe next door. Only sideways counts.";
    }
    fill(AX, 358, AW, 26, C_INK); hline(AX, AX1, 358, GRAY(6));
    text8(236 - (int)strlen(t) * 4, 362, t, h < 2 ? C_LEDG : C_AMBER); text8(236 - (int)strlen(l2) * 4, 373, l2, GRAY(17));
    unclip();
}
void cu_loupe_draw(int fx, int fy)
{
    int cx = FX + fx, cy = FY + fy, R = 56, a, i;
    clip(AX, AY, AX1, AY1);
    landing(fx, fy);
    caps(cx + 45, cy + 45, cx + 54, cy + 54, 6, 200, 206, 216); caps(cx + 58, cy + 58, cx + 104, cy + 104, 9, 70, 40, 26);
    phosphor_disc(cx, cy, R - 4, 10, 26);
    for (i = 0; i < 6; i++) for (a = 0; a < 1024; a++) {
        int s = SIN(a >> 2), c = COS(a >> 2), l = 130 + (-c * 70 - s * 90) / 127 + (i == 2 ? 60 : i == 5 || i == 0 ? -70 : 0);
        px(cx + c * (R - 4 + i) / 127, cy + s * (R - 4 + i) / 127, l, l + 4, l + 14);
    }
    for (a = 150; a < 176; a++) px(cx + COS(a) * 44 / 127, cy + SIN(a) * 44 / 127, 255, 255, 255);     /* the window, reflected */
    unclip();
}
