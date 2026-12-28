/* Short games before a job, one idea in each: twenty seconds with the thing itself instead of a page about it.
   Each has a tick (moves things, returns 1 when it is solved) and a draw. ESC skips. */
#include "g.h"

#define TX 40
#define TY 92
#define TW 560
#define TH 270
static int a, b, c, d, n, r, tgt; static int v[12]; static u32 clk;
static char note[90];
static int DARK, CY_, RED, GRN, BLU, DIM;
static int rnd(int k) { return rand() % k; }
static int lim(int x, int lo, int hi) { return x < lo ? lo : x > hi ? hi : x; }
static void cen(int x, int y, const char *t, int col) { text8(x - (int)strlen(t) * 4, y, t, col); }
static void thick(int x0, int y0, int x1, int y1, int col) { line(x0, y0, x1, y1, col); line(x0, y0 + 1, x1, y1 + 1, col); line(x0 + 1, y0, x1 + 1, y1, col); }
static void arrow(int x0, int y0, int x1, int y1, int col)
{
    int dx = x1 - x0, dy = y1 - y0, l = abs(dx) > abs(dy) ? abs(dx) : abs(dy);
    thick(x0, y0, x1, y1, col); if (l < 6) return;
    thick(x1, y1, x1 - (dx * 9 + dy * 6) / l, y1 - (dy * 9 - dx * 6) / l, col); thick(x1, y1, x1 - (dx * 9 - dy * 6) / l, y1 - (dy * 9 + dx * 6) / l, col);
}
static void tv(int x, int y, int w, int h) { fill(x - 9, y - 9, w + 18, h + 18, C_BEIGE0 + 3); bevel(x - 9, y - 9, w + 18, h + 18, C_BEIGE0 + 6, C_BEIGE0); fill(x - 2, y - 2, w + 4, h + 4, C_BLACK); }
static void meterbar(int x, int y, int w, int val, int max, int lo, int hi) /* a gauge with a green part from lo to hi */
{
    fill(x, y, w, 14, GRAY(3)); fill(x + lo * w / max, y, (hi - lo) * w / max, 14, rgbc(0, 102, 0)); box(x - 1, y - 1, w + 2, 16, GRAY(14));
    fill(x + lim(val, 0, max) * w / max - 2, y - 4, 5, 22, C_WHITE);
}

/* ---- 1: a sawtooth in a coil paints the picture ---- */
static void saw_i(void) { a = rnd(2) ? 5 : -5; b = 5; }
static int saw_t(int k, int dt) { (void)dt; if (k == K_LEFT) a--; if (k == K_RIGHT) a++; if (k == K_UP) b++; if (k == K_DOWN) b--; a = lim(a, -7, 7); b = lim(b, 3, 12); return a == 0 && b == 9; }
static void saw_d(void)
{
    int i, x, y, px = 0, py = 0, bx = 360, by = 120, ph = (int)(clk / 9) % 170;
    fill(60, 120, 220, 180, DARK); box(60, 120, 220, 180, DIM); hline(60, 279, 210, DIM);
    for (i = 0; i <= 200; i += 2) { int q = i % 100, w = q < 85 ? q * 2 - 85 : 85 - (q - 85) * 170 / 15; y = 210 - (w * b / 10) - a * 7; y = lim(y, 121, 298); if (i) thick(60 + (i - 2) * 110 / 100, py, 60 + i * 110 / 100, y, C_LEDG); py = y; }
    cen(170, 304, "current in the coil", C_WHITE); cen(170, 126, "one line of the picture", GRAY(13));
    tv(bx, by, 200, 150); clip(bx, by, bx + 199, by + 149);
    for (i = -4; i <= 4; i++) { x = bx + 100 + i * 25 * b / 9 + a * 9; vline(x, by + 4, by + 145, C_WHITE); }
    for (i = 0; i < 6; i++) hline(bx + 100 - 100 * b / 9 + a * 9, bx + 100 + 100 * b / 9 + a * 9, by + 4 + i * 28, C_WHITE);
    px = ph < 150 ? (ph - 75) * 100 / 75 : 100 - (ph - 150) * 10; disc(bx + 100 + px * b / 9 + a * 9, by + 74, 4, C_LEDG); unclip();
    { int q = ph < 150 ? ph * 85 / 150 : 85 + (ph - 150) * 15 / 20, w = q < 85 ? q * 2 - 85 : 85 - (q - 85) * 170 / 15; disc(60 + q * 110 / 100, lim(210 - w * b / 10 - a * 7, 121, 298), 4, C_SEL); }
}
/* ---- 2: a magnetic field pushes a beam sideways, a quarter turn from the field ---- */
static const signed char DX[4] = { 0, 1, 0, -1 }, DY[4] = { -1, 0, 1, 0 };      /* up right down left */
static void yok_i(void) { n = 0; tgt = rnd(4); a = -1; b = 0; }
static int yok_t(int k, int dt)
{
    int f = k == K_UP ? 0 : k == K_RIGHT ? 1 : k == K_DOWN ? 2 : k == K_LEFT ? 3 : -1;
    if (f >= 0 && b <= 0) { a = f; b = 700; }
    if (b > 0) { b -= dt; if (b <= 0) { if ((a + 3) % 4 == tgt) { snd_sfx(SFX_OK); if (++n >= 4) return 1; tgt = (tgt + 1 + rnd(3)) % 4; } else { snd_sfx(SFX_BUZZ); strcpy(note, "The beam goes a quarter turn from where the arrow of the field points."); } a = -1; } }
    return 0;
}
static void yok_d(void)
{
    int i, cx = 320, cy = 226, k = a < 0 ? 0 : (700 - b) * 90 / 700, o = a < 0 ? 0 : (a + 3) % 4;
    for (i = 0; i < 24; i++) { int q = i * 256 / 24; line(cx + COS(q) * 58 / 127, cy + SIN(q) * 58 / 127, cx + COS(q) * 78 / 127, cy + SIN(q) * 78 / 127, rgbc(204, 102, 51)); }
    circle(cx, cy, 58, rgbc(153, 102, 51)); circle(cx, cy, 78, rgbc(204, 153, 102));
    for (i = 0; i < 4; i++) { int x = cx + DX[i] * 112, y = cy + DY[i] * 112; disc(x, y, 14, i == tgt ? C_AMBER : GRAY(4)); circle(x, y, 14, GRAY(15)); }
    if (a >= 0) for (i = -1; i <= 1; i++) arrow(cx - DX[a] * 40 + DY[a] * i * 26, cy - DY[a] * 40 + DX[a] * i * 26, cx + DX[a] * 40 + DY[a] * i * 26, cy + DY[a] * 40 + DX[a] * i * 26, BLU);
    disc(cx, cy, 5, GRAY(10)); thick(cx, cy, cx + DX[o] * k * 112 / 90, cy + DY[o] * k * 112 / 90, C_LEDG); disc(cx + DX[o] * k * 112 / 90, cy + DY[o] * k * 112 / 90, 5, C_LEDG);
    text8(60, 130, "blue: the field", BLU); text8(60, 146, "green: the beam", C_LEDG); { char t[20]; sprintf(t, "%d OF 4", n); text(520, 130, t, C_AMBER); }
}
/* ---- 3: the corners are further away ---- */
static void pin_i(void) { a = rnd(2) ? 6 : -6; }
static int pin_t(int k, int dt) { (void)dt; if (k == K_UP) a++; if (k == K_DOWN) a--; a = lim(a, -8, 8); return a == 0; }
static void pin_d(void)
{
    int i, j, bx = 330, by = 112;
    tv(bx, by, 230, 180); clip(bx, by, bx + 229, by + 179);
    for (j = 0; j < 12; j++) { int y0 = j * 15, y1 = y0 + 15, w0 = 100 + a * (y0 - 90) * (y0 - 90) / 1400, w1 = 100 + a * (y1 - 90) * (y1 - 90) / 1400; for (i = -3; i <= 3; i++) line(bx + 115 + i * w0 / 3, by + y0, bx + 115 + i * w1 / 3, by + y1, C_WHITE); }
    for (j = 0; j <= 6; j++) { int y = j * 30, w = 100 + a * (y - 90) * (y - 90) / 1400; hline(bx + 115 - w, bx + 115 + w, by + y, C_WHITE); } unclip();
    /* side view: gun, flat screen */
    disc(70, 200, 6, GRAY(16)); thick(250, 110, 250, 290, C_WHITE); for (i = -3; i <= 3; i++) line(70, 200, 249, 200 + i * 28, i == 0 ? C_LEDG : abs(i) == 3 ? C_LEDR : DIM);
    cen(160, 296, "red is the longer way", C_LEDR);
    meterbar(330, 318, 230, a + 8, 16, 7, 9); cen(445, 340, "correction preset", GRAY(14));
}
/* ---- 4: a lens made of voltage ---- */
static void foc_i(void) { a = rnd(2) ? 3 : 17; tgt = 10; }
static int foc_t(int k, int dt) { (void)dt; if (k == K_RIGHT || k == K_UP) a++; if (k == K_LEFT || k == K_DOWN) a--; a = lim(a, 0, 20); return a == tgt; }
static void foc_d(void)
{
    int i, e = a - tgt, w, x, y; char t[30];   /* the letters soften as the spot grows */
    fill(60, 130, 300, 150, DARK); box(60, 130, 300, 150, DIM); fill(150, 134, 10, 40, GRAY(12)); fill(150, 236, 10, 40, GRAY(12)); thick(340, 134, 340, 276, C_WHITE);
    for (i = -3; i <= 3; i++) { int ys = 205 + i * 8 * -e / 4; line(70, 205, 155, 205 + i * 8, C_LEDG); line(155, 205 + i * 8, 340, ys, C_LEDG); }
    cen(155, 284, "focus electrode", GRAY(15)); cen(340, 284, "screen", GRAY(15));
    tv(410, 130, 150, 110); w = (abs(e) + 1) / 2; clip(410, 130, 559, 239);
    if (w == 0) textbig(430, 160, "FOCUS", C_WHITE, 3); else for (y = -w; y <= w; y += w > 4 ? 3 : 1) for (x = -w; x <= w; x += w > 4 ? 3 : 1) if (((x ^ y) & 1) == 0) textbig(430 + x, 160 + y, "FOCUS", GRAY(20 - w * 6 / 4 < 6 ? 6 : 20 - w * 6 / 4), 3);
    unclip(); sprintf(t, "%d,%d00 volts", 3 + a / 10, a % 10 * 1); text(440, 254, t, C_AMBER);
    meterbar(410, 286, 150, a, 20, tgt - 1, tgt + 1);
}
/* ---- 5: where the beam just goes out ---- */
static void cut_i(void) { a = rnd(2) ? 2 : 14; }
static int cut_t(int k, int dt) { (void)dt; if (k == K_UP) a++; if (k == K_DOWN) a--; a = lim(a, 0, 16); return a == 8; }
static void cut_d(void)
{
    int i, o = a - 8, g0, g1, g2;
    tv(330, 112, 230, 180); g0 = lim(o, 0, 23); g1 = lim(2 + o, 0, 23); g2 = lim(12 + o, 0, 23);
    fill(330, 112, 230, 180, GRAY(g0)); fill(330, 262, 230, 30, GRAY(lim(4 + o, 0, 23))); disc(400, 200, 13, GRAY(g1)); fill(388, 212, 25, 50, GRAY(g1)); fill(500, 130, 8, 132, GRAY(g2)); disc(504, 130, 12, GRAY(lim(23 + o, 0, 23)));
    fill(60, 130, 220, 150, DARK); box(60, 130, 220, 150, DIM); for (i = 0; i < 10; i++) { int y = 270 - i * 8 - o * 6; if (y > 270) y = 270; fill(70 + i * 20, y < 134 ? 134 : y, 18, 272 - (y < 134 ? 134 : y), GRAY(lim(i * 2 + o, 0, 23))); }
    hline(62, 278, 272, C_LEDR); cen(170, 284, "red line: the beam goes out here", C_LEDR); cen(445, 302, a < 8 ? "who is there?" : a > 8 ? "black has gone grey" : "there he is", C_AMBER);
}
/* ---- 6: degaussing: swing, and let it die away ---- */
static void deg_i(void) { a = 100; b = 0; c = 0; d = 0; n = 0; }                 /* a: swing left, b: last way, c: idle time, d: magnetism left */
static int deg_t(int k, int dt)
{
    int w = k == K_LEFT ? -1 : k == K_RIGHT ? 1 : 0;
    c += dt;
    if (w && w != b) { b = w; d = w * a; a = a * 84 / 100; c = 0; n++; snd_sfx(SFX_TICK); if (a < 14) { d = 0; return 1; } }
    else if (w) strcpy(note, "The other way! It has to swing to and fro.");
    if (n && c > 1500) { snd_sfx(SFX_BUZZ); strcpy(note, "You stopped with the field still strong, and the mask kept it. Again."); a = 100; b = 0; n = 0; c = 0; d = d ? d : 60; }
    return 0;
}
static void deg_d(void)
{
    int i, x, y, m = n ? abs(d) : 90, px = 0, py = 0;
    tv(330, 112, 230, 180); fill(330, 112, 230, 180, RED);
    for (y = 0; y < 90; y++) for (x = 0; x < 120; x++) { int q = (x - 70) * (x - 70) / 3 + (y - 45) * (y - 45), z = m - q * 100 / 1500; if (z > 0) pset(420 + x, 130 + y, dith(x, y, 255 - z, z / 3, z * 2)); }
    fill(60, 130, 220, 150, DARK); box(60, 130, 220, 150, DIM); hline(60, 279, 205, DIM);
    { int am = 100, x0 = 64; px = x0; py = 205; for (i = 0; i < n && i < 13; i++) { int yy = 205 - (((i & 1) ? -b : b) * ((n & 1) ? 1 : -1)) * am * 66 / 100; x0 = 64 + (i + 1) * 16; thick(px, py, x0, yy, C_LEDG); px = x0; py = yy; am = am * 84 / 100; } }
    cen(170, 286, "the coil's field, drawn over time", GRAY(15));
    arrow(320 - 6, 330, b < 0 ? 200 : 170, 330, b > 0 ? C_SEL : DIM); arrow(326, 330, b > 0 ? 440 : 470, 330, b < 0 ? C_SEL : DIM); if (!b) { arrow(314, 330, 170, 330, C_SEL); arrow(326, 330, 470, 330, C_SEL); }
}
/* ---- 7: three beams, one slot ---- */
static void slo_i(void) { a = rnd(2) ? 6 : -6; }
static int slo_t(int k, int dt) { (void)dt; if (k == K_UP) a++; if (k == K_DOWN) a--; a = lim(a, -8, 8); return a == 0; }
static void slo_d(void)
{
    int i, col[3], gy, sy = 220, ly; col[0] = RED; col[1] = GRN; col[2] = BLU;
    for (i = 0; i < 9; i++) { int y = 220 + (i - 4) * 28; fill(540, y - 11, 14, 22, col[(i + 2) % 3]); }                /* the stripes */
    fill(400, 100, 7, 108, GRAY(14)); fill(400, 233, 7, 112, GRAY(14));
    for (i = 0; i < 3; i++) {
        gy = 220 - (i - 1) * 40 + a * 9; ly = sy + (sy - gy) * 137 / 340 * 28 / 16; ly = sy + (i - 1) * 28 - a * 6;
        fill(50, gy - 7, 24, 15, col[i]); thick(74, gy, 403, sy, col[i]); thick(403, sy, 540, ly, col[i]); fill(556, ly - 5, 30, 11, col[(ly - 220 + 28 * 4 + 14) / 28 >= 0 ? ((ly - 220 + 28 * 4 + 14) / 28 + 2) % 3 : i]);
    }
    cen(62, 330, "guns", GRAY(15)); cen(403, 350, "slot in the mask", GRAY(15)); cen(547, 350, "stripes", GRAY(15));
}
/* ---- 8, 9: two tabs add up like arrows ---- */
static int six;
static void rin_go(void) { a = 0; b = 0; c = rnd(16); d = 3 + rnd(3); }
static void rin4_i(void) { six = 0; rin_go(); } static void rin6_i(void) { six = 1; rin_go(); }
static void rvec(int an, int sp, int *x, int *y) { *x = COS(an * 16) * SIN(sp * 9) * 60 / 16129; *y = SIN(an * 16) * SIN(sp * 9) * 60 / 16129; }
static int rin_t(int k, int dt)
{
    int x, y, X, Y; (void)dt;
    if (k == K_LEFT) a = (a + 15) % 16; if (k == K_RIGHT) a = (a + 1) % 16; if (k == K_UP) b = lim(b + 1, 0, 7); if (k == K_DOWN) b = lim(b - 1, 0, 7);
    rvec(a, b, &x, &y); rvec(c, d, &X, &Y); return abs(x - X) + abs(y - Y) < 8;
}
static void rin_d(void)
{
    int cx = 190, cy = 225, x, y, X, Y, i, e = a * 16, col = six ? rgbc(51, 230, 255) : rgbc(255, 88, 255);
    rvec(a, b, &x, &y); rvec(c, d, &X, &Y);
    circle(cx, cy, 92, col); circle(cx, cy, 91, col); circle(cx, cy, 90, col); disc(cx, cy, 60, GRAY(3));
    for (i = -1; i <= 1; i += 2) { int q = e + 64 * i - i * b * 9, h = e + i * b * 9 + i * 3, tx = cx + COS(h) * 91 / 127, ty = cy + SIN(h) * 91 / 127;     /* tabs together: the two fields face each other */
         fill(tx - 7, ty - 7, 15, 15, i < 0 ? col : C_WHITE); arrow(cx, cy, cx + COS(q) * 50 / 127, cy + SIN(q) * 50 / 127, GRAY(15)); }
    arrow(cx, cy, cx + x, cy + y, C_SEL); cen(cx, 330, "grey + grey = yellow, the push", GRAY(16));
    cx = 450; tv(cx - 100, 125, 200, 190);
    if (six) { int q = (X - x) * 3 / 2, w = (Y - y) * 3 / 2; hline(cx - 90, cx + 90, 220, GRN); vline(cx, 135, 305, GRN); hline(cx - 90, cx + 90, 220 + w, rgbc(255, 0, 255)); vline(cx + q, 135, 305, rgbc(255, 0, 255)); if (!q && !w) { hline(cx - 90, cx + 90, 220, C_WHITE); } }
    else { int q = X - x, w = Y - y; hline(cx - 90, cx + 90, 220 + w, RED); vline(cx + q, 135, 305, RED); hline(cx - 90, cx + 90, 220 - w, BLU); vline(cx - q, 135, 305, BLU); }
}
/* ---- 10: a strip pulls hard on what is near ---- */
static void str_i(void) { a = 1; b = 0; tgt = 7; }
static int pull(int i) { int q = a - i, w = 60 - q * q * 14; return w < 0 ? 0 : w * b / 5; }
static int str_t(int k, int dt) { (void)dt; if (k == K_LEFT) a--; if (k == K_RIGHT) a++; if (k == K_UP) b++; if (k == K_DOWN) b--; a = lim(a, 0, 8); b = lim(b, 0, 7); return a == tgt && b == 5; }
static void str_d(void)
{
    int i, x, y0 = 0, x0 = 0, y; hline(70, 570, 250, DIM);
    for (i = 0; i < 9; i++) { int e = (i == tgt ? 60 : abs(i - tgt) == 1 ? 46 : abs(i - tgt) == 2 ? 4 : 0) - pull(i); x = 80 + i * 60; y = 250 - e; if (i) { thick(x0, y0, x, y, RED); line(x0, 500 - y0, x, 500 - y, BLU); line(x0, 501 - y0, x, 501 - y, BLU); } disc(x, y, 4, abs(e) < 6 ? C_WHITE : RED); disc(x, 500 - y, 4, abs(e) < 6 ? C_WHITE : BLU); x0 = x; y0 = y; }
    x = 80 + a * 60; y = 128 + b * 7; fill(x - 22, y - 5, 44, 10, rgbc(255, 153, 51)); box(x - 22, y - 5, 44, 10, C_WHITE); for (i = 1; i < 3; i++) circle(x, y, 20 + i * 14, rgbc(102, 51, 0));
    cen(320, 330, "one edge of the screen, from left to right", GRAY(15));
}
/* ---- 11: the capacitor carries the set from one peak to the next ---- */
static void buc_i(void) { a = 100; n = 0; b = 0; c = 0; for (r = 0; r < 12; r++) v[r] = 100; }
static int mains(int t) { int q = (t / 8) & 255; q = SIN(q); return abs(q) * 100 / 127; }
static int buc_t(int k, int dt)
{
    int m0 = mains(b), m; b += dt; m = mains(b); a -= dt * 100 / 2600; if (a < 0) a = 0;
    if (c > 0) c -= dt;
    if (k == ' ' || k == K_ENTER) { c = 160; if (m >= 88) { a = 100; n++; snd_sfx(SFX_OK); if (n >= 7) return 1; } else { if (m > a) a = m; n = 0; snd_sfx(SFX_TICK); strcpy(note, "Too early or too late: catch it at the very top of the hump."); } }
    if (a < 62) { n = 0; if (m0 > 70) strcpy(note, "The level fell too low: the picture shrinks and wobbles."); }
    return 0;
}
static void buc_d(void)
{
    int i, y, w = a < 62 ? (62 - a) / 2 + 2 : 0; char t[20];
    fill(60, 110, 330, 200, DARK); box(60, 110, 330, 200, DIM);
    for (i = 0; i < 164; i++) { int q = b + (i - 82) * 12, h = mains(q); y = 300 - h * 170 / 100; vline(62 + i * 2, y, 300, i < 82 ? rgbc(102, 51, 0) : rgbc(153, 102, 0)); pset(62 + i * 2, y, C_AMBER); pset(63 + i * 2, y, C_AMBER); }
    vline(226, 112, 308, C_WHITE); hline(62, 388, 300 - 62 * 170 / 100, C_LEDR); fill(62, 300 - a * 170 / 100, 164, 3, C_LEDG); cen(225, 316, "SPACE at the top of each hump", C_SEL);
    tv(430, 120, 140, 105); for (i = 0; i < 105; i++) { int o = SIN(i * 10 + (int)(clk / 8)) * w / 127; hline(434 + w + o, 566 - w + o, 120 + i, (i / 15) & 1 ? rgbc(51, 102, 153) : rgbc(102, 153, 204)); }
    fill(480, 250, 40, 62, rgbc(0, 0, 102)); fill(480, 312 - a * 62 / 100, 40, a * 62 / 100, rgbc(51, 102, 255)); box(480, 250, 40, 62, GRAY(18)); sprintf(t, "%d OF 7", n); cen(500, 320, t, C_AMBER);
}
/* ---- 12: what the screen tells you ---- */
static const char *stage[4] = { "POWER OR HORIZONTAL", "VERTICAL", "ONE COLOUR DRIVE", "MAIN FILTER" };
static void sym_i(void) { n = 0; tgt = rnd(4); a = 0; }
static int sym_t(int k, int dt)
{
    (void)dt; if (k == K_UP) a = (a + 3) % 4; if (k == K_DOWN) a = (a + 1) % 4;
    if (k == K_ENTER || k == ' ') { if (a == tgt) { snd_sfx(SFX_OK); if (++n >= 4) return 1; tgt = (tgt + 1 + rnd(3)) % 4; note[0] = 0; }
        else { static const char *w[4] = { "Nothing at all: no light, no high voltage. The flyback makes both.", "There is light and a full line. Only up and down is missing.", "The shape is perfect. Just one colour has gone.", "Everything works, but it all breathes with the mains." }; snd_sfx(SFX_BUZZ); strcpy(note, w[tgt]); } }
    return 0;
}
static void sym_d(void)
{
    int i, y; static const u8 bc[7][3] = { {255,255,255},{255,255,0},{0,255,255},{0,255,0},{255,0,255},{255,0,0},{0,0,255} }; char t[20];
    tv(70, 120, 230, 176);
    if (tgt == 1) { hline(72, 298, 207, GRAY(15)); hline(72, 298, 208, C_WHITE); hline(72, 298, 209, C_WHITE); hline(72, 298, 210, GRAY(15)); }
    else if (tgt >= 2) for (y = 0; y < 176; y++) { int o = tgt == 3 ? SIN(y * 3 + (int)(clk / 9)) * 9 / 127 : 0, z = tgt == 3 ? 14 : 0; for (i = 0; i < 7; i++) { int x0 = 70 + z + o + i * (230 - 2 * z) / 7, x1 = 70 + z + o + (i + 1) * (230 - 2 * z) / 7 - 1; hline(x0, x1, 120 + y, rgbc(tgt == 2 ? 0 : bc[i][0], bc[i][1], bc[i][2])); } }
    for (i = 0; i < 4; i++) { fill(350, 128 + i * 42, 230, 32, i == a ? C_PANELL : C_PANEL); bevel(350, 128 + i * 42, 230, 32, i == a ? C_SEL : C_PANELH, C_BLACK); text(362, 136 + i * 42, stage[i], i == a ? C_WHITE : GRAY(15)); }
    sprintf(t, "%d OF 4", n); text(530, 306, t, C_AMBER);
}
/* ---- 13: three lights make every colour ---- */
static void rgb_i(void) { n = 0; tgt = 6; a = 7; }
static int rgb_t(int k, int dt)
{
    static const u8 seq[4] = { 6, 3, 5, 2 }; (void)dt;
    if (k == '1' || k == 'r' || k == 'R') a ^= 1; if (k == '2' || k == 'g' || k == 'G') a ^= 2; if (k == '3' || k == 'b' || k == 'B') a ^= 4;
    if (k == K_LEFT) d = (d + 2) % 3; if (k == K_RIGHT) d = (d + 1) % 3; if (k == ' ' || k == K_ENTER) a ^= 1 << d;
    if (a == tgt) { snd_sfx(SFX_OK); if (++n >= 4) return 1; tgt = seq[n]; }
    return 0;
}
static void rgb_d(void)
{
    int x, y, i, cx = 220, cy = 220; static const signed char ox[3] = { 0, -34, 34 }, oy[3] = { -30, 28, 28 }; char t[20];
    for (y = -100; y <= 100; y += 2) for (x = -110; x <= 110; x += 2) { int m = 0; for (i = 0; i < 3; i++) if ((a >> i) & 1 && (x - ox[i]) * (x - ox[i]) + (y - oy[i]) * (y - oy[i]) < 62 * 62) m |= 1 << i; if (m) fill(cx + x, cy + y, 2, 2, rgbc(m & 1 ? 255 : 0, m & 2 ? 255 : 0, m & 4 ? 255 : 0)); }
    for (i = 0; i < 3; i++) { circle(cx + ox[i], cy + oy[i], 62, DIM); fill(110 + i * 80, 326, 60, 20, (a >> i) & 1 ? (i == 0 ? RED : i == 1 ? GRN : BLU) : GRAY(4)); box(110 + i * 80, 326, 60, 20, i == d ? C_SEL : GRAY(12)); }
    text(400, 130, "MAKE THIS", C_WHITE); fill(400, 152, 150, 100, rgbc(tgt & 1 ? 255 : 0, tgt & 2 ? 255 : 0, tgt & 4 ? 255 : 0)); box(400, 152, 150, 100, C_WHITE); sprintf(t, "%d OF 4", n); text(500, 266, t, C_AMBER);
}
/* ---- 14: let go of the current and it kicks ---- */
static void fly_i(void) { n = 0; a = 0; b = 0; c = 0; }
static int fly_t(int k, int dt)
{
    if (b > 0) { b -= dt; if (b <= 0) { if (c > 1000) { snd_sfx(SFX_BUZZ); n = 0; strcpy(note, "Over 1,000 volts. That was the transistor. Let go sooner."); } else if (c < 850) { n = 0; strcpy(note, "Not enough current had built up. No high voltage from that."); } else { snd_sfx(SFX_OK); if (++n >= 3) return 1; } a = 0; } return 0; }
    a += dt; if (a > 1500) a = 1500;
    if (k == ' ' || k == K_ENTER) { c = a * 1100 / 1500; b = 600; }
    return 0;
}
static void fly_d(void)
{
    int i, h = b > 0 ? c * SIN((600 - b) * 128 / 600) / 127 : 0, cur = b > 0 ? 0 : a * 90 / 1500; char t[30];
    fill(60, 110, 200, 200, DARK); box(60, 110, 200, 200, DIM); thick(62, 305, 62 + a * 190 / 1500, 305 - (b > 0 ? 0 : cur), C_AMBER); cen(160, 316, "current in the flyback", C_AMBER);
    fill(300, 110, 60, 200, GRAY(2)); fill(300, 310 - 1000 * 200 / 1200, 60, 25, rgbc(0, 102, 0)); fill(300, 110, 60, 33, rgbc(102, 0, 0)); fill(312, 310 - h * 200 / 1200, 36, h * 200 / 1200, C_LEDG); box(300, 110, 60, 200, GRAY(14)); sprintf(t, "%d V", b > 0 ? c : 0); cen(330, 316, t, C_WHITE);
    tv(410, 130, 150, 112); { int g = n * 7 + (b > 0 && c >= 850 && c <= 1000 ? 4 : 0); fill(410, 130, 150, 112, GRAY(lim(g, 0, 23))); } for (i = 0; i < 3; i++) disc(450 + i * 34, 272, 8, i < n ? C_LEDG : GRAY(4)); cen(484, 300, b > 0 ? "OFF" : "switch closed: ON", b > 0 ? C_LEDR : C_LEDG);
}
/* ---- 15: halve it ---- */
static const char *box8[8] = { "FUSE", "BRIDGE", "FILTER", "REGULATOR", "OSC", "DRIVER", "OUTPUT", "FLYBACK" };
static void hal_i(void) { n = 0; r = 0; a = 0; tgt = rnd(8); memset(v, 0, sizeof v); }
static int hal_t(int k, int dt)
{
    int i, lo = 0, hi = 8; (void)dt; if (k == K_LEFT) a = (a + 7) % 8; if (k == K_RIGHT) a = (a + 1) % 8;
    if ((k == K_ENTER || k == ' ') && !v[a]) {
        v[a] = a < tgt ? 1 : 2; n++; snd_sfx(v[a] == 1 ? SFX_OK : SFX_BUZZ);
        for (i = 0; i < 8; i++) { if (v[i] == 1 && i + 1 > lo) lo = i + 1; if (v[i] == 2 && i + 1 < hi) hi = i + 1; }
        if (hi - lo == 1) { if (n <= 3) { if (++r >= 2) return 1; strcpy(note, "Found it in three. Once more."); } else strcpy(note, "Found it, but it took too long. Start in the middle each time."); n = 0; tgt = rnd(8); memset(v, 0, sizeof v); }
    }
    return 0;
}
static void hal_d(void)
{
    int i; char t[40];
    for (i = 0; i < 8; i++) { int x = 48 + i * 70; fill(x, 180, 56, 50, v[i] == 1 ? rgbc(0, 102, 0) : v[i] == 2 ? rgbc(102, 0, 0) : C_PANEL); bevel(x, 180, 56, 50, C_PANELH, C_BLACK); if (i < 7) arrow(x + 57, 205, x + 69, 205, GRAY(14)); cen(x + 28, 236, box8[i], i == a ? C_SEL : GRAY(15)); if (v[i]) cen(x + 28, 201, v[i] == 1 ? "GOOD" : "DEAD", C_WHITE); if (i == a) { thick(x + 56, 170, x + 72, 130, C_AMBER); fill(x + 68, 112, 14, 20, C_LEDR); disc(x + 56, 172, 3, C_SEL); } }
    sprintf(t, "probes used: %d    found: %d of 2", n, r); cen(320, 280, t, C_AMBER); cen(320, 300, "Good here: the fault is further on. Dead here: it is this one or one before it.", GRAY(16));
}
/* ---- 16: which one is shorted? ---- */
static void sho_i(void) { n = 0; tgt = rnd(5); a = 0; memset(v, 0, sizeof v); }
static int sho_t(int k, int dt)
{
    (void)dt; if (k == K_LEFT) a = (a + 4) % 5; if (k == K_RIGHT) a = (a + 1) % 5; if (k == K_UP || k == K_DOWN) v[a] ^= 3;
    if (!v[a]) v[a] = 1; v[a] |= 4;
    if (k == K_ENTER || k == ' ') { if (a == tgt) { snd_sfx(SFX_OK); if (++n >= 3) return 1; tgt = rnd(5); memset(v, 0, sizeof v); note[0] = 0; } else { snd_sfx(SFX_BUZZ); strcpy(note, "That one conducts one way and blocks the other. It is healthy."); } }
    return 0;
}
static void sho_d(void)
{
    int i, rev = (v[a] & 3) == 2; char t[20];
    for (i = 0; i < 5; i++) { int x = 80 + i * 110; fill(x - 30, 190, 60, 50, GRAY(4)); fill(x - 30, 178, 60, 14, GRAY(16)); disc(x, 185, 4, GRAY(5)); hline(x - 20, x + 19, 215, GRAY(9)); vline(x - 16, 240, 268, GRAY(18)); vline(x + 16, 240, 268, GRAY(18)); if (i == a) { box(x - 36, 170, 72, 104, C_SEL); thick(x - 16, 268, x - 30, 310, rev ? C_BLACK : C_LEDR); thick(x + 16, 268, x + 30, 310, rev ? C_LEDR : GRAY(8)); } }
    fill(220, 104, 200, 44, C_BLACK); box(219, 103, 202, 46, GRAY(12)); textbig(240, 110, a == tgt ? "0.00" : rev ? " OL" : "0.55", C_LEDR, 2); text8(330, 122, "diode test", GRAY(14));
    sprintf(t, "%d OF 3", n); text(540, 110, t, C_AMBER); cen(320, 330, "up or down swaps the two leads", GRAY(16));
}
/* ---- 17: a cathode works upside down ---- */
static void cat_i(void) { n = 0; a = 60; tgt = 150; }
static int cat_t(int k, int dt) { static const short q[4] = { 150, 70, 180, 100 }; (void)dt; if (k == K_UP) a += 10; if (k == K_DOWN) a -= 10; a = lim(a, 40, 200); if (a == tgt) { snd_sfx(SFX_OK); if (++n >= 4) return 1; tgt = q[n]; } return 0; }
static void cat_d(void)
{
    int l = lim((200 - a) * 255 / 160, 0, 255), m = lim((200 - tgt) * 255 / 160, 0, 255); char t[30];
    fill(100, 110, 50, 200, GRAY(2)); fill(100, 310 - a, 50, a, RED); box(100, 110, 50, 200, GRAY(14)); sprintf(t, "%d V", a); cen(125, 316, t, C_WHITE); cen(125, 330, "on the red cathode", GRAY(15));
    dfill(230, 130, 150, 150, l, l / 6, l / 8, l, l / 6, l / 8); box(230, 130, 150, 150, C_WHITE); cen(305, 290, "you", C_WHITE); dfill(420, 130, 150, 150, m, m / 6, m / 8, m, m / 6, m / 8); box(420, 130, 150, 150, C_SEL); cen(495, 290, "match this", C_SEL); sprintf(t, "%d OF 4", n); text(510, 306, t, C_AMBER);
}
/* ---- 18: what comes first ---- */
static const char *ord[6] = { "DISCHARGE THE TUBE", "FIND AND FIT THE BAD PARTS", "SET THE B+ SUPPLY", "SIZE AND CENTRE", "DEGAUSS AND PURITY", "CONVERGENCE" };
static const char *oy_[6] = { "Nothing before your own skin.", "A set that does not run cannot be adjusted.", "The size of the picture hangs on the supply. Supply first.", "The beams must be sent to the right place before you judge colour there.", "Convergence is judged by colour, so the colours must be pure first.", "" };
static void ord_i(void) { int i, j, t; for (i = 0; i < 6; i++) v[i] = i; for (i = 5; i > 0; i--) { j = rnd(i + 1); t = v[i]; v[i] = v[j]; v[j] = t; } n = 0; a = 0; }
static int ord_t(int k, int dt) { (void)dt; if (k == K_UP) a = (a + 5) % 6; if (k == K_DOWN) a = (a + 1) % 6; if (k == K_ENTER || k == ' ') { if (v[a] == n) { snd_sfx(SFX_OK); if (++n >= 6) return 1; note[0] = 0; } else if (v[a] > n) { snd_sfx(SFX_BUZZ); strcpy(note, oy_[n]); } } return 0; }
static void ord_d(void) { int i; for (i = 0; i < 6; i++) { int y = 108 + i * 38, dn = v[i] < n; fill(140, y, 360, 30, dn ? rgbc(0, 51, 0) : i == a ? C_PANELL : C_PANEL); bevel(140, y, 360, 30, i == a ? C_SEL : C_PANELH, C_BLACK); text(190, y + 7, ord[v[i]], dn ? C_LEDG : i == a ? C_WHITE : GRAY(15)); if (dn) { char t[4]; sprintf(t, "%d", v[i] + 1); textbig(152, y - 1, t, C_LEDG, 2); } } }

typedef struct { const char *title, *how, *won; void (*init)(void); int (*tick)(int, int); void (*draw)(void); } Mini;
static const Mini mg[NMINI] = {
 { "THE BEAM IS A PAINTBRUSH", "Arrows: move the wave and stretch it, until the picture fills the screen.", "Steady current moves the picture. More swing makes it bigger.", saw_i, saw_t, saw_d },
 { "STEER BY MAGNET", "Arrows point the field. Send the beam to the lit lamp.", "Always a quarter turn from the field. Turn the yoke, and the picture turns.", yok_i, yok_t, yok_d },
 { "THE LONG WAY ROUND", "Up and Down: straighten the sides.", "The corners are further away, so the beam swings too far there.", pin_i, pin_t, pin_d },
 { "A LENS MADE OF VOLTAGE", "Left and Right: bring the beam to a point ON the screen.", "Too little and it meets behind the glass. Too much and it meets in front.", foc_i, foc_t, foc_d },
 { "SOMEBODY IN THE DARK", "Up and Down: find him, without turning the night grey.", "Black level: the darkest thing just shows, and black stays black.", cut_i, cut_t, cut_d },
 { "SWING AND LET GO", "Left, Right, Left, Right. Do not stop until the field has died away.", "Each swing is a little weaker, so in the end nothing is left.", deg_i, deg_t, deg_d },
 { "THREE BEAMS, ONE SLOT", "Up and Down: move the place the beams come from.", "The angle through the slot decides the colour. The purity rings set it.", slo_i, slo_t, slo_d },
 { "TWO TABS, ONE PUSH", "Left, Right turn the pair. Up, Down spread it. Lay red on blue.", "Tabs together cancel. Spread for strength, turn for direction.", rin4_i, rin_t, rin_d },
 { "RED AND BLUE, HAND IN HAND", "The six-pole moves both. Lay the magenta on the green.", "Green stays put in the middle. Everything else comes to it.", rin6_i, rin_t, rin_d },
 { "NEAR IS STRONG", "Left, Right along the edge; Up, Down nearer and further. Close the gap.", "A strip mends what is close and leaves the rest alone.", str_i, str_t, str_d },
 { "FROM PEAK TO PEAK", "Top up the capacitor at the top of each hump. Seven in a row.", "A filter capacitor's whole life. Dried out, it cannot carry the gap.", buc_i, buc_t, buc_d },
 { "THE SCREEN IS A WITNESS", "Up, Down, ENTER: what has died?", "Look before you measure. The picture has already told you half of it.", sym_i, sym_t, sym_d },
 { "THREE LIGHTS", "R G B switch the guns. Match the patch.", "White without red is cyan. One colour gone means one small drive has gone.", rgb_i, rgb_t, rgb_d },
 { "LET GO AND IT KICKS", "SPACE opens the switch. Aim for the green band, three times.", "Fifteen thousand kicks a second. That one transistor takes them all.", fly_i, fly_t, fly_d },
 { "HALVE IT", "Left, Right, ENTER to probe. Find the dead stage in three.", "Eight stages, three measurements. Start in the middle, always.", hal_i, hal_t, hal_d },
 { "ONE WAY STREET", "Left, Right choose. ENTER on the one that is shorted.", "A good junction lets current through one way. A shorted one does not care.", sho_i, sho_t, sho_d },
 { "UPSIDE DOWN", "Up and Down change the voltage. Match the brightness.", "On a cathode, less voltage is MORE light. Pull it to the floor and it floods.", cat_i, cat_t, cat_d },
 { "WHAT COMES FIRST?", "Choose the six steps in order.", "Every step stands on the one before it.", ord_i, ord_t, ord_d } };

void mini_play(int id)
{
    const Mini *m; int k, won = 0; u32 last, now;
    if (id < 0 || id >= NMINI) return;
    m = &mg[id]; DARK = rgbc(0, 0, 51); CY_ = rgbc(0, 255, 255); RED = rgbc(255, 0, 0); GRN = rgbc(0, 255, 0); BLU = rgbc(51, 102, 255); DIM = GRAY(8);
    note[0] = 0; unclip(); pal_apply(64, 7); fill(0, 0, SW, SH, C_INK); dfill(0, 0, SW, 80, 36, 50, 96, 10, 14, 34);
    textbig(320 - (int)strlen(m->title) * 8, 12, m->title, C_AMBER, 2); textc(320, 52, m->how, C_WHITE);
    m->init(); last = ms_now(); clk = 0;
    for (;;) {
        k = key_get();
        if (k == K_ESC) return;
        if (k == K_F12) { vid_shot("MINI.BMP"); k = 0; }
        now = ms_now(); if (now - last > 90) last = now - 90;
        if (!won) { if (m->tick(k, (int)(now - last)) || (k == '`' && auto_mode)) { won = 1; snd_jingle(JING_STAR); } }
        else if (k == K_ENTER || k == ' ') return;
        clk += now - last; last = now;
        fill(TX, TY, TW, TH, C_INK); m->draw();
        fill(0, 378, SW, 102, C_INK); hline(0, SW - 1, 378, won ? C_LEDG : DIM);
        if (won) { textc(320, 396, m->won, C_LEDG); textc(320, 444, "ENTER", C_SEL); }
        else { if (note[0]) textc(320, 396, note, C_SEL); text8(536, 464, "ESC skip", GRAY(12)); }
        vid_vsync(); vid_present();
    }
}

/* all of them again, from the handbook */
void mini_menu(void)
{
    int i, k, s = 0;
    for (;;) {
        unclip(); pal_apply(64, 7); fill(0, 0, SW, SH, C_INK); dfill(0, 0, SW, 60, 36, 50, 96, 10, 14, 34); textbig(320 - 15 * 8, 14, "THE SMALL GAMES", C_AMBER, 2);
        for (i = 0; i < NMINI; i++) { int x = i < 9 ? 30 : 330, y = 84 + i % 9 * 38; fill(x, y, 280, 30, i == s ? C_PANELL : C_PANEL); bevel(x, y, 280, 30, i == s ? C_SEL : C_PANELH, C_BLACK); text(x + 12, y + 7, mg[i].title, i == s ? C_WHITE : GRAY(15)); }
        textc(320, 446, "Arrow keys choose    ENTER play    ESC back", C_SEL); vid_vsync(); vid_present(); k = key_wait();
        if (k == K_ESC) return; if (k == K_UP) s = (s + NMINI - 1) % NMINI; if (k == K_DOWN) s = (s + 1) % NMINI; if (k == K_LEFT || k == K_RIGHT) s = (s + 9) % NMINI;
        if (k == K_ENTER) mini_play(s); snd_sfx(SFX_TICK);
    }
}
