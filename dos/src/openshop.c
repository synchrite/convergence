/* The open shop: after the year the counter is yours. Choose sets, buy tools, keep the books. */
#include "g.h"

enum { IT_COIL, IT_PLAST, IT_PROBE, IT_SCOPE, IT_ESR, IT_ISO, IT_VARIAC, IT_GEN, IT_REJUV, IT_STRIPS, IT_CAPS, IT_HAND, IT_NEON, IT_KETTLE, NIT };
#define OWN(i) ((int)((own >> (i)) & 1))
#define RENT 60
#define WAGES 40
#define ANYSTRIP ((u32)F_STRIP1 | F_STRIP2 | F_STRIP3)
#define PAPER (C_BEIGE0 + 6)
#define PAPER2 (C_BEIGE0 + 5)

/* ---------------- words ---------------- */
typedef struct { const char *name; int price; const char *use, *effect; } Item;   /* use: 3 lines of 28, effect: 28 characters */
static const Item item[NIT] = {
 { "DEGAUSSING COIL", 24, "Clears stray magnetism from the shadow mask. Draw it away slowly.", "Magnetised sets: +$8." },
 { "PLASTIC TRIM TOOLS", 9, "A steel blade detunes the coil it is turning. Plastic does not.", "Alignment: par time +10%." },
 { "HIGH VOLTAGE PROBE", 59, "Reads the final anode, about 25,000 volts, through a huge resistor.", "A third fewer returned sets." },
 { "20 MHz DUAL SCOPE", 695, "Draws two voltages against time, so you see where one goes wrong.", "Electronic sets: pay +25%." },
 { "ESR METER", 139, "Finds dried-out capacitors while they are still in circuit.", "Electronic sets: pay +10%." },
 { "ISOLATION TRANSFORMER", 84, "Makes it safe to clip a scope's earth to a live chassis.", "Electronic: +1 reputation." },
 { "VARIAC, 5 AMP", 92, "Brings a set up slowly, so a fault does not blow the new part.", "A third fewer returned sets." },
 { "PATTERN GENERATOR", 185, "Crosshatch, dots and plain fields, the same every time.", "Alignment: par time +15%." },
 { "CRT REJUVENATOR", 389, "Strips a tired cathode so it emits again. Can also finish it off.", "Old tubes saved: +$6 a set." },
 { "CONVERGENCE STRIPS", 12, "Magnetic strips. Slid under the yoke, one pulls in a bad corner.", "Corner fringe sets: +$10." },
 { "CAPACITOR KIT", 34, "120 electrolytics. Heat dries the old ones out. These are not dry.", "Electronic sets: +$8." },
 { "ASSISTANT'S WAGES", 160, "Three afternoons a week. Lifts, sweeps, answers the telephone.", "3 sets a day. $40 a week." },
 { "NEON SIGN REPAIR", 115, "New glass, pumped out, filled with neon. Neon glows orange-red.", "Good work: +1 reputation." },
 { "KETTLE, 3 PINT", 17, "Boils water. The one item here that needs no explanation.", "Complaints hurt half as much" } };

typedef struct { const char *name, *who; int rep, pay; u8 w, h, sx, sy, sw, sh, r, g, b; } Kind;
#define NHOME 6
#define NKIND 11
static const Kind kind[NKIND] = {
 { "PORTABLE 12 INCH", "a student", 0, 100, 98, 68, 8, 8, 62, 50, 226, 104, 44 },
 { "WALNUT CONSOLE", "a retired bus driver", 0, 110, 126, 78, 9, 9, 74, 56, 142, 84, 42 },
 { "OFFICE MONITOR", "an accountant", 0, 112, 100, 72, 11, 8, 78, 54, 204, 194, 164 },
 { "KITCHEN SET", "the baker", 0, 95, 90, 66, 8, 8, 58, 48, 196, 220, 214 },
 { "HOME COMPUTER MONITOR", "somebody's nephew", 0, 105, 102, 76, 11, 8, 80, 54, 112, 112, 126 },
 { "BOARDING HOUSE SET", "the landlady", 0, 100, 116, 74, 9, 9, 70, 54, 74, 124, 98 },
 { "FLIGHT CLUB TERMINAL", "the flying club", 40, 150, 106, 76, 12, 8, 82, 52, 124, 138, 86 },
 { "ARCADE CABINET", "the arcade on the pier", 45, 160, 84, 112, 11, 28, 62, 44, 50, 70, 176 },
 { "DOCTOR'S DISPLAY", "the hospital", 55, 180, 98, 74, 11, 9, 76, 52, 226, 232, 230 },
 { "BROADCAST MONITOR", "the local station", 65, 210, 114, 76, 17, 8, 80, 52, 126, 134, 146 },
 { "STUDIO GRADING MONITOR", "a film studio", 75, 240, 110, 82, 15, 14, 80, 54, 52, 52, 60 } };

typedef struct { const char *say; u32 f; int pat, hard, kind; } Line;    /* kind -1: any household set */
static const Line ln[] = {
 { "Everything leans. The newsreader looks drunk.", F_TILT, PAT_HATCH, 1, -1 },
 { "My columns slope. So does my desk, but less.", F_TILT, PAT_HATCH, 1, 2 },
 { "The sea is downhill. It was level before we moved.", F_TILT, PAT_HATCH, 1, -1 },
 { "The red is pink on the left. My team plays in red.", F_PUR, PAT_RED, 2, -1 },
 { "One side of a plain red screen is not red. I checked twice.", F_PUR, PAT_RED, 2, -1 },
 { "Purple cloud since the speakers moved.", F_MAGNET, PAT_WHITE, 1, -1 },
 { "My son held a magnet to the glass. He wants to be a scientist.", F_MAGNET, PAT_WHITE, 1, -1 },
 { "A coloured patch where the vacuum cleaner stands. Good motor in it.", F_MAGNET, PAT_WHITE, 1, -1 },
 { "Letters have a red shadow. They have done nothing wrong.", F_P4, PAT_HATCH, 2, -1 },
 { "Subtitles have a red side and a blue side. I read the middle.", F_P4, PAT_HATCH, 2, -1 },
 { "Three of everything. I paid for one.", F_P4 | F_P6, PAT_DOTS, 3, -1 },
 { "Every star at night is three stars, and none of them white.", F_P4 | F_P6, PAT_DOTS, 3, -1 },
 { "White lines are green, with a purple one keeping them company.", F_P6, PAT_HATCH, 2, -1 },
 { "One corner has fringes. So has my lampshade, but on purpose.", F_STRIP1, PAT_HATCH, 2, -1 },
 { "The clock in the corner has coloured edges. Only the clock.", F_STRIP1, PAT_HATCH, 2, -1 },
 { "Two corners have rainbows. The forecast said dry.", F_STRIP1 | F_STRIP2, PAT_HATCH, 3, -1 },
 { "Fuzzy. I bought new glasses. It was not the glasses.", F_FOCUS, PAT_HATCH, 1, -1 },
 { "The small print is soft. I read small print for a living.", F_FOCUS, PAT_HATCH, 1, 2 },
 { "Blacks are grey. The burglar film has no dark in it.", F_BRIGHT, PAT_PLUGE, 1, -1 },
 { "Night scenes look like fog. Nobody in the film mentions fog.", F_BRIGHT, PAT_PLUGE, 1, -1 },
 { "Fuzzy, and the blacks are grey. Like the seaside in March.", F_FOCUS | F_BRIGHT, PAT_HATCH, 2, -1 },
 { "The sides bow in. The goalposts have waists.", F_PIN, PAT_HATCH, 1, -1 },
 { "The sides bow in, and circles are eggs. It is not Easter.", F_PIN | F_HS, PAT_HATCH, 2, -1 },
 { "One end of the picture is wider. Door frames look nervous.", F_TRAP, PAT_HATCH, 1, -1 },
 { "The picture sits to one side, as if someone were joining it.", F_HC, PAT_HATCH, 1, -1 },
 { "The picture sits at the wrong height, like a bad chair.", F_VC, PAT_HATCH, 1, -1 },
 { "Circles are eggs. The wrong height, not the wrong width.", F_VS, PAT_HATCH, 1, -1 },
 { "It leans, and it sits to one side. So does my uncle.", F_TILT | F_HC, PAT_HATCH, 2, -1 },
 { "Purple cloud since the move, and the red is pink on the left.", F_MAGNET | F_PUR, PAT_RED, 2, -1 },
 { "Red shadow on the letters, and one corner is worse.", F_P4 | F_STRIP1, PAT_HATCH, 3, -1 },
 { "Three of everything, and one corner has more ideas.", F_P4 | F_P6 | F_STRIP1, PAT_DOTS, 3, -1 },
 { "The runway leans. We would prefer it did not.", F_TILT, PAT_HATCH, 1, 6 },
 { "The compass rose is an egg and the sides bow in.", F_PIN | F_HS, PAT_HATCH, 2, 6 },
 { "The maze has three walls for every wall. Scores are down.", F_P4 | F_P6, PAT_DOTS, 3, 7 },
 { "The sides bow in. The invaders squeeze through the middle.", F_PIN, PAT_HATCH, 1, 7 },
 { "Purple cloud since the next machine got a bigger loudspeaker.", F_MAGNET, PAT_WHITE, 1, 7 },
 { "Fuzzy. I look at small things all day. They were sharper.", F_FOCUS, PAT_HATCH, 1, 8 },
 { "Blacks are grey. On this one the greys matter.", F_BRIGHT | F_FOCUS, PAT_PLUGE, 2, 8 },
 { "Captions have a red shadow. Viewers have written in. Both.", F_P4, PAT_HATCH, 2, 9 },
 { "One corner has fringes. It is where we put the clock.", F_STRIP1 | F_P4, PAT_HATCH, 3, 9 },
 { "The red is pink on the left. The star sits on the left.", F_PUR | F_MAGNET, PAT_RED, 2, 10 },
 { "Blacks are grey. We made a whole film too dark.", F_BRIGHT, PAT_PLUGE, 1, 10 },
 { "Three of everything in one corner. Only the editor noticed.", F_STRIP1 | F_STRIP2, PAT_HATCH, 3, 10 } };
#define NLINE ((int)(sizeof ln / sizeof ln[0]))

static const char *good_day[] = {
 "Ed: \"Not bad. I have seen worse. I have done worse.\"",
 "Ed: \"You swept up. I noticed. I shall not mention it again.\"",
 "Ed: \"The till is heavier and so is the bin. Both are good signs.\"",
 "Ed: \"Black level before contrast. I say it in my sleep, I am told.\"",
 "Ed: \"A set that works makes no noise about it. Listen. Lovely.\"",
 "Ed: \"Twenty minutes to warm up. The set, I mean. You take longer.\"",
 "Ed: \"One hand in your pocket near the anode. The other hand agrees.\"",
 "Customer: \"It works. I had prepared a speech.\"",
 "Customer: \"I can see the weatherman's jumper now. I miss the blur.\"",
 "Customer: \"The red is red. I had forgotten about red.\"",
 "Customer: \"My neighbour wants one like it. I said it was just mended.\"",
 "Customer: \"So it was the magnet. And I blamed the government.\"" };
static const char *idle_day[] = { "Ed: \"A quiet day. The cat enjoyed it.\"", "Ed: \"Nothing mended, nothing broken. A draw.\"", "Ed: \"We are closed, then. Somebody tell the kettle.\"" };
static const char *bad_day[] = { "Ed: \"It happens. It happened to me in 1961, with a crowd.\"", "Ed: \"That one beat us. Write down what you tried. It helps.\"" };

/* ---------------- state ---------------- */
typedef struct { int on, kind, line, elec, hard, age, pay; } Set;     /* elec: 0, or 1 + number of the electronic fault */
typedef struct { int day, kind, elec, stars, pay; } Entry;
#define NLOG 10
static int started, lev, money, loan, day, rep, repaired, used, taken, spent, certs, ret_kind, today_pay, today_n;
static u32 own;
static Set cnt[4];
static Entry led[NLOG];                                               /* newest first */
static Entry today[3];
static char msg[96];
static u8 *bg;

static int rnd(int n) { return n > 0 ? (rand() >> 3) % n : 0; }
static int clampi(int v, int a, int b) { return v < a ? a : v > b ? b : v; }
static int slots(void) { return OWN(IT_HAND) ? 3 : 2; }
static int nsets(void) { return rep >= 50 ? 4 : 3; }
static int nowned(void) { int i, n = 0; for (i = 0; i < NIT; i++) n += OWN(i); return n; }
static u32 set_faults(const Set *s) { return s->elec ? 0 : ln[s->line].f; }
static const char *say(const Set *s) { return s->elec ? fault_line(s->elec - 1, 0) : ln[s->line].say; }
static const char *set_name(int k, int elec) { return elec && elec <= fault_count ? fault_name(elec - 1) : kind[clampi(k, 0, NKIND - 1)].name; }

static int offer(const Set *s)          /* the tools raise what a job pays, so the tag shows it at once */
{
    int p = s->pay; u32 f = set_faults(s);
    if (s->elec) { if (OWN(IT_SCOPE)) p += s->pay / 4; if (OWN(IT_ESR)) p += s->pay / 10; if (OWN(IT_CAPS)) p += 8; }
    if ((f & F_MAGNET) && OWN(IT_COIL)) p += 8;
    if ((f & ANYSTRIP) && OWN(IT_STRIPS)) p += 10;
    if (OWN(IT_REJUV)) p += 6;
    return p;
}
static int par_of(const Set *s)
{
    static const u8 sec[16] = { 40, 40, 40, 40, 40, 50, 50, 40, 50, 45, 110, 130, 110, 130, 60, 60 };   /* by fault bit */
    u32 f = set_faults(s); int i, t = 10;
    for (i = 0; i < 16; i++) if ((f >> i) & 1) t += sec[i];
    t = t * (100 + (OWN(IT_PLAST) ? 10 : 0) + (OWN(IT_GEN) ? 15 : 0) - lev * 10) / 100;
    return t;
}
static void make_set(int i)
{
    Set *s = &cnt[i]; int t, j, n, dup;
    for (t = 0; t < 60; t++) {
        s->elec = 0;
        if (i && fault_count > 0 && rnd(OWN(IT_SCOPE) ? 3 : 4) == 0) {
            s->elec = 1 + rnd(fault_count); s->line = 0; s->hard = 2 + rnd(2);
            do n = rnd(NKIND); while (kind[n].rep > rep);
            s->kind = n;
        } else {
            n = rnd(NLINE);
            if (ln[n].kind >= 0 && kind[ln[n].kind].rep > rep) continue;
            if (rep >= 40 && t < 12 && ln[n].kind < NHOME && rnd(3)) continue;      /* a good name brings better sets */
            if (i == 0 && ln[n].hard > 1 && t < 40) continue;                      /* always one easy one */
            if (rep < 36 && ln[n].hard > 2) continue;
            s->line = n; s->hard = ln[n].hard; s->kind = ln[n].kind >= 0 ? ln[n].kind : rnd(NHOME);
        }
        dup = 0;
        for (j = 0; j < 4; j++) if (j != i && cnt[j].on && (cnt[j].kind == s->kind || (s->elec ? cnt[j].elec == s->elec : !cnt[j].elec && ln[cnt[j].line].f == ln[s->line].f))) dup = 1;
        if (!dup) break;
    }
    s->on = 1; s->age = 0;
    s->pay = (12 + 11 * s->hard + rnd(7) + (s->elec ? 10 : 0) + lev * 3) * kind[s->kind].pay / 100;
}
static void fill_counter(void) { int i; for (i = 0; i < nsets(); i++) if (!cnt[i].on) make_set(i); }
static void new_shop(void)
{
    memset(cnt, 0, sizeof cnt); memset(led, 0, sizeof led); memset(today, 0, sizeof today);
    money = 60; loan = 0; day = 1; rep = 30; repaired = used = taken = spent = certs = ret_kind = today_pay = today_n = 0; own = 0;
    msg[0] = 0; started = 1;
}
static void book(int k, int elec, int st, int pay)
{
    int i;
    for (i = NLOG - 1; i > 0; i--) led[i] = led[i - 1];
    led[0].day = day; led[0].kind = k; led[0].elec = elec; led[0].stars = st; led[0].pay = pay;
    if (today_n < 3) today[today_n++] = led[0];
}

/* ---------------- small drawing helpers ---------------- */
static void restore(int x, int y, int w, int h)
{
    int j;
    if (!bg) return;
    if (x < 0) { w += x; x = 0; }
    if (y < 0) { h += y; y = 0; }
    if (x + w > SW) w = SW - x;
    if (y + h > SH) h = SH - y;
    for (j = 0; j < h && w > 0; j++) memcpy(back + (u32)(y + j) * SW + x, bg + (u32)(y + j) * SW + x, w);
}
static int wrap8(int x, int y, const char *s, int cols, int lead, int c, int maxl)      /* word wrap; returns the lines used */
{
    char t[84]; int n = 0, i, cut;
    if (cols > 80) cols = 80;
    while (*s && n < maxl) {
        for (i = 0; i < cols && s[i]; i++) ;
        cut = i;
        if (s[i]) { while (cut > 0 && s[cut] != ' ') cut--; if (!cut) cut = i; }
        memcpy(t, s, cut); t[cut] = 0;
        if (c >= 0) text8(x, y + n * lead, t, c);
        s += cut; while (*s == ' ') s++;
        n++;
    }
    return n;
}
static void rbox(int x, int y, int w, int h, int rad, int r, int g, int b)       /* a moulded box lit from the upper left */
{
    int i, j, in, v, e;
    for (j = 0; j < h; j++) {
        in = 0; v = j < rad ? rad - j : j >= h - rad ? j - (h - rad) + 1 : 0;
        if (v) while (in < rad && (rad - in) * (rad - in) + v * v > rad * rad + rad) in++;
        for (i = in; i < w - in; i++) {
            e = 116 - 46 * j / h - (i * 26 / w);
            if (j < 2 || i < in + 2) e += 26;
            if (j > h - 3 || i > w - in - 3) e -= 24;
            pset(x + i, y + j, dith(x + i, y + j, r * e / 100, g * e / 100, b * e / 100));
        }
    }
}
static void glow(int cx, int cy, int rx, int ry, int r, int g, int b)            /* a soft pool of light */
{
    int x, y, d, k;
    for (y = -ry; y <= ry; y++) for (x = -rx; x <= rx; x++) {
        d = x * x * 64 / (rx * rx) + y * y * 64 / (ry * ry);
        if (d >= 64) continue;
        k = 64 - d; k = k * k / 64;
        addrgb(cx + x, cy + y, r * k / 64, g * k / 64, b * k / 64);
    }
}

/* ---------------- tools: one drawing, used in colour on the shelf and in ink in the catalogue ---------------- */
static int tx, ty, ts, tink;           /* origin, scale in quarters, 1 = halftone */
static const u8 ht4[16] = { 12, 5, 6, 13, 4, 0, 1, 7, 11, 3, 2, 8, 15, 10, 9, 14 };
#define INK rgbc(0, 0, 51)
static void tone(int x, int y, int r, int g, int b)
{
    if (tink) { int d = 17 - (r * 3 + g * 5 + b * 2) * 17 / 2550; pset(x, y, ht4[(y & 3) * 4 + (x & 3)] < d ? INK : PAPER); }
    else pset(x, y, dith(x, y, r, g, b));
}
static void P(int x, int y, int w, int h, int r, int g, int b)
{
    int i, j, e, X = tx + x * ts / 4, Y = ty + y * ts / 4, W = (x + w) * ts / 4 - x * ts / 4, H = (y + h) * ts / 4 - y * ts / 4;
    if (W < 1) W = 1;
    if (H < 1) H = 1;
    for (j = 0; j < H; j++) for (i = 0; i < W; i++) { e = 118 - 36 * j / H - 20 * i / W; tone(X + i, Y + j, r * e / 100, g * e / 100, b * e / 100); }
    if (tink && W > 4 && H > 4) box(X, Y, W, H, INK);
}
static void D(int x, int y, int rad, int r, int g, int b)
{
    int i, j, e, X = tx + x * ts / 4, Y = ty + y * ts / 4, R = rad * ts / 4;
    if (R < 1) R = 1;
    for (j = -R; j <= R; j++) for (i = -R; i <= R; i++) if (i * i + j * j <= R * R + R / 2) { e = 104 - (i + j) * 26 / R; tone(X + i, Y + j, r * e / 100, g * e / 100, b * e / 100); }
    if (tink) circle(X, Y, R, INK);
}
static void RG(int x, int y, int ro, int ri, int r, int g, int b)
{
    int i, j, d, e, X = tx + x * ts / 4, Y = ty + y * ts / 4, R = ro * ts / 4, Q = ri * ts / 4;
    for (j = -R; j <= R; j++) for (i = -R; i <= R; i++) { d = i * i + j * j; if (d <= R * R + R / 2 && d >= Q * Q) { e = 104 - (i + j) * 26 / R; tone(X + i, Y + j, r * e / 100, g * e / 100, b * e / 100); } }
    if (tink) { circle(X, Y, R, INK); circle(X, Y, Q, INK); }
}
static void LN(int x0, int y0, int x1, int y1, int r, int g, int b) { line(tx + x0 * ts / 4, ty + y0 * ts / 4, tx + x1 * ts / 4, ty + y1 * ts / 4, tink ? INK : rgbc(r, g, b)); }
static void tool(int n, int x, int y, int sc, int ink)          /* in a 44 x 34 box, standing on its lower edge */
{
    int i;
    tx = x; ty = y; ts = sc; tink = ink;
    switch (n) {
    case IT_COIL: RG(20, 17, 16, 11, 60, 60, 74); for (i = 0; i < 8; i++) LN(20 + COS(i * 32) * 11 / 127, 17 + SIN(i * 32) * 11 / 127, 20 + COS(i * 32 + 6) * 16 / 127, 17 + SIN(i * 32 + 6) * 16 / 127, 150, 150, 160); P(33, 13, 8, 9, 200, 50, 40); LN(40, 22, 43, 33, 40, 40, 44); break;
    case IT_PLAST: for (i = 0; i < 4; i++) { P(7 + i * 9, 3 + (i & 1) * 3, 3, 14, 250, 240, 190); P(6 + i * 9, 14, 5, 10, i & 1 ? 230 : 40, i == 2 ? 180 : 90, i & 1 ? 40 : 200); } P(2, 22, 40, 12, 90, 60, 44); break;
    case IT_PROBE: P(0, 18, 22, 8, 190, 40, 36); D(11, 15, 8, 240, 236, 220); LN(11, 17, 15, 9, 0, 0, 0); P(22, 16, 3, 12, 40, 40, 44); P(25, 20, 14, 4, 220, 200, 120); P(39, 21, 5, 2, 200, 200, 210); LN(1, 26, 6, 33, 40, 40, 44); LN(6, 33, 24, 33, 40, 40, 44); break;
    case IT_SCOPE: P(0, 5, 44, 27, 126, 140, 160); P(3, 8, 23, 20, 8, 44, 22); for (i = 0; i < 20; i++) LN(4 + i, 18 + SIN(i * 26) * 6 / 127, 5 + i, 18 + SIN(i * 26 + 26) * 6 / 127, 90, 255, 120); D(32, 11, 3, 40, 40, 48); D(39, 11, 3, 40, 40, 48); D(32, 19, 3, 40, 40, 48); D(39, 19, 3, 40, 40, 48); P(30, 25, 11, 3, 220, 210, 180); P(3, 32, 4, 2, 30, 30, 34); P(37, 32, 4, 2, 30, 30, 34); break;
    case IT_ESR: P(8, 6, 28, 28, 230, 180, 40); P(11, 9, 22, 12, 245, 244, 230); LN(22, 20, 29, 11, 200, 20, 20); D(22, 27, 4, 40, 40, 44); LN(12, 33, 2, 33, 200, 30, 30); LN(32, 33, 42, 33, 30, 30, 30); break;
    case IT_ISO: P(5, 10, 34, 24, 86, 92, 104); for (i = 0; i < 5; i++) LN(8 + i * 7, 11, 8 + i * 7, 32, 50, 54, 62); P(12, 4, 20, 26, 196, 116, 56); P(10, 1, 24, 4, 60, 60, 66); D(17, 20, 3, 250, 240, 220); D(27, 20, 3, 250, 240, 220); break;
    case IT_VARIAC: P(4, 16, 36, 18, 104, 110, 120); D(22, 16, 13, 230, 226, 210); D(22, 16, 7, 34, 34, 40); LN(22, 16, 30, 8, 220, 40, 30); P(8, 29, 8, 3, 30, 30, 30); break;
    case IT_GEN: P(1, 10, 42, 22, 60, 110, 170); P(4, 13, 16, 11, 20, 24, 34); for (i = 0; i < 4; i++) { LN(6 + i * 4, 14, 6 + i * 4, 22, 220, 220, 230); } LN(5, 16, 19, 16, 220, 220, 230); LN(5, 20, 19, 20, 220, 220, 230); for (i = 0; i < 5; i++) P(4 + i * 8, 26, 6, 4, i == 1 ? 250 : 220, i == 1 ? 90 : 216, i == 1 ? 50 : 200); D(30, 17, 4, 230, 226, 210); D(38, 17, 3, 230, 226, 210); break;
    case IT_REJUV: P(2, 5, 40, 29, 122, 66, 46); P(5, 8, 15, 11, 246, 240, 216); P(24, 8, 15, 11, 246, 240, 216); LN(12, 18, 8, 10, 200, 20, 20); LN(31, 18, 36, 10, 200, 20, 20); for (i = 0; i < 4; i++) D(8 + i * 9, 26, 3, i == 3 ? 220 : 40, 40, 40); break;
    case IT_STRIPS: for (i = 0; i < 6; i++) P(7 + i * 5, 6 + (i * 5) % 7, 3, 16, 70, 56, 50); P(4, 18, 36, 16, 210, 60, 50); P(9, 22, 26, 7, 250, 240, 210); break;
    case IT_CAPS: for (i = 0; i < 5; i++) { P(5 + i * 7, 7 + (i & 1) * 3, 6, 15, i & 1 ? 40 : 230, i & 1 ? 90 : 120, i & 1 ? 190 : 40); LN(6 + i * 7, 9 + (i & 1) * 3, 6 + i * 7, 20, 240, 240, 240); } P(2, 21, 40, 13, 150, 140, 120); break;
    case IT_HAND: P(8, 17, 28, 17, 176, 150, 104); D(22, 9, 8, 236, 190, 150); P(14, 1, 16, 4, 70, 60, 60); LN(22, 18, 22, 33, 100, 80, 60); D(19, 9, 1, 20, 20, 20); D(25, 9, 1, 20, 20, 20); break;
    case IT_NEON: P(2, 6, 40, 24, 36, 36, 48); LN(7, 11, 19, 11, 255, 100, 40); LN(13, 11, 13, 25, 255, 100, 40); LN(24, 11, 30, 25, 255, 100, 40); LN(30, 25, 36, 11, 255, 100, 40); LN(10, 6, 14, 0, 160, 160, 170); LN(34, 6, 30, 0, 160, 160, 170); if (ink) { P(8, 9, 11, 3, 250, 250, 250); P(12, 11, 3, 15, 250, 250, 250); } break;
    case IT_KETTLE: RG(20, 11, 11, 8, 40, 40, 44); P(29, 17, 9, 4, 190, 196, 206); P(35, 12, 4, 7, 190, 196, 206); D(20, 23, 11, 200, 206, 216); P(13, 11, 14, 4, 170, 176, 186); D(20, 9, 2, 30, 30, 34); break;
    }
}

/* ---------------- the sets ---------------- */
static int mfl_cx, mfl_cy, mfl_hw, mfl_hh; static u32 mfl;
static void mpt(int u, int v, int gun, int *x, int *y)          /* a point of the tiny crosshatch as this fault shows it; u, v -16..16 */
{
    int px = u * mfl_hw * 4, py = v * mfl_hh * 4, q;            /* 1/64 pixel */
    if (mfl & F_HS) px = px * 12 / 16;
    if (mfl & F_VS) py = py * 11 / 16;
    if (mfl & F_PIN) px -= px * (256 - v * v) / 256 * 7 / 32;
    if (mfl & F_TRAP) px -= px * (v + 16) / 32 * 9 / 32;
    if (mfl & F_TILT) { q = px; px -= py * 5 / 32; py += q * 5 / 32; }
    if (mfl & F_HC) px += 6 * 64;
    if (mfl & F_VC) py -= 5 * 64;
    if (gun != 1) {
        if (mfl & F_P4) px += gun ? 128 : -128;
        if (mfl & F_P6) py += 150;
        if ((mfl & ANYSTRIP) && u > 0 && v < 0) px += (gun ? 1 : -1) * u * -v * 200 / 256;
        if ((mfl & F_STRIP2) && u < 0 && v > 0) py += (gun ? 1 : -1) * -u * v * 200 / 256;
    }
    *x = mfl_cx + px / 64; *y = mfl_cy + py / 64;
}
static void mini(int x, int y, int w, int h, u32 f)             /* the fault itself, in small, on the set's own screen */
{
    int i, j, k, g, a, b, c, d, o, d2;
    mfl = f; mfl_cx = x + w / 2; mfl_cy = y + h / 2; mfl_hw = w / 2 - 6; mfl_hh = h / 2 - 5;
    clip(x, y, x + w - 1, y + h - 1);
    if (f & (F_PUR | F_MAGNET)) {
        for (j = 0; j < h; j++) for (i = 0; i < w; i++) {
            int r = 176, gg = 176, bb = 170;
            if (f & F_PUR) { r = 210; gg = 14; bb = i < w / 2 ? 14 + (w / 2 - i) * 300 / w : 14; }
            if (f & F_MAGNET) { d2 = (i - w * 3 / 4) * (i - w * 3 / 4) + (j - h / 3) * (j - h / 3); k = 100 - d2 * 100 / (h * h / 5); if (k > 0) { r += (150 - r) * k / 100; gg += (30 - gg) * k / 100; bb += (190 - bb) * k / 100; } }
            pset(x + i, y + j, dith(x + i, y + j, r, gg, bb));
        }
        unclip(); return;
    }
    if (f & F_BRIGHT) for (j = 0; j < h; j++) for (i = 0; i < w; i++) pset(x + i, y + j, dith(x + i, y + j, 84, 84, 92));
    for (g = 0; g < 3; g++) for (o = (f & F_FOCUS) ? -1 : 0; o <= ((f & F_FOCUS) ? 1 : 0); o++) for (i = -16; i <= 16; i += 8) for (j = -16; j < 16; j += 8) {
        k = (f & F_FOCUS) ? (o ? 80 : 120) : 225;
        mpt(i, j, g, &a, &b); mpt(i, j + 8, g, &c, &d); addline1(a + o, b, c + o, d, g, k);
        mpt(j, i, g, &a, &b); mpt(j + 8, i, g, &c, &d); addline1(a, b + o, c, d + o, g, k);
    }
    unclip();
}
static void tube(int x, int y, int w, int h, u32 f, int on)
{
    int i, j, in, v;
    rbox(x - 3, y - 3, w + 6, h + 6, 6, 30, 30, 34);
    for (j = 0; j < h; j++) for (i = 0; i < w; i++) pset(x + i, y + j, on ? dith(x + i, y + j, 8, 12, 22) : dith(x + i, y + j, 44 - j / 2, 54 - j / 2, 52 - j / 2));
    if (on) mini(x, y, w, h, f);
    for (j = 0; j < h; j++) {                                    /* rounded corners of the glass */
        v = j < 5 ? 5 - j : j >= h - 5 ? j - (h - 5) + 1 : 0; in = v * v / 5;
        for (i = 0; i < in; i++) { pset(x + i, y + j, C_BLACK); pset(x + w - 1 - i, y + j, C_BLACK); }
    }
    for (i = 0; i < 12; i++) { addrgb(x + 7 + i, y + 4, 60, 60, 70); addrgb(x + 6 + i / 2, y + 6, 40, 40, 46); }
}
static void knob(int x, int y, int r) { disc(x + 1, y + 1, r, GRAY(2)); disc(x, y, r, GRAY(9)); disc(x - 1, y - 1, r > 2 ? r - 2 : 0, GRAY(15)); }
static int set_top(int k) { return 268 - kind[k].h - (k == 7 ? 0 : 4); }
static void draw_set(int k, int cx, u32 f, int elec)
{
    const Kind *q = &kind[k]; int w = q->w, h = q->h, x = cx - w / 2, y = set_top(k), i, px = x + q->sx + q->sw + 6;
    int rx = x + w - px - 4;
    glow(cx, 270, w / 2 + 16, 7, 0, 0, 0);
    for (i = 0; i < 5; i++) hline(x - 2 + i, x + w + 8 - i, 268 + i, rgbc(40, 24, 14));      /* contact shadow */
    switch (k) {                                                 /* what lies behind or under the body */
    case 0: line(cx + 10, y + 1, cx + 44, y - 34, GRAY(17)); line(cx + 11, y + 1, cx + 45, y - 34, GRAY(10)); line(cx - 6, y + 1, cx - 26, y - 28, GRAY(17)); fill(x + 20, y - 6, w - 40, 4, rgbc(50, 40, 40)); fill(x + 20, y - 6, 4, 8, rgbc(50, 40, 40)); fill(x + w - 24, y - 6, 4, 8, rgbc(50, 40, 40)); fill(x + 8, y + h, 8, 4, GRAY(3)); fill(x + w - 16, y + h, 8, 4, GRAY(3)); break;
    case 1: fill(x + 8, y + h, 6, 4, rgbc(60, 34, 18)); fill(x + w - 14, y + h, 6, 4, rgbc(60, 34, 18)); break;
    case 2: case 4: case 8: rbox(cx - 24, y + h - 2, 48, 6, 2, q->r * 3 / 4, q->g * 3 / 4, q->b * 3 / 4); break;
    case 7: break;
    default: fill(x + 8, y + h, 10, 4, GRAY(3)); fill(x + w - 18, y + h, 10, 4, GRAY(3)); break;
    }
    rbox(x, y, w, h, k == 3 ? 14 : k == 0 ? 10 : k == 1 || k == 7 || k == 9 ? 3 : 7, q->r, q->g, q->b);
    tube(x + q->sx, y + q->sy, q->sw, q->sh, f, !elec);
    switch (k) {
    case 0: knob(px + rx / 2, y + 16, 6); knob(px + rx / 2, y + 32, 4); for (i = 0; i < 5; i++) hline(px + 1, px + rx - 2, y + 44 + i * 3, rgbc(90, 40, 20)); break;
    case 1: for (i = 0; i < h; i += 7) hline(x + 3, x + w - 4, y + i + (i % 3), rgbc(102, 51, 0)); tube(x + q->sx, y + q->sy, q->sw, q->sh, f, !elec);
        for (i = 0; i < 28; i += 2) vline(px + 2 + i, y + 26, y + h - 12, i & 2 ? rgbc(150, 110, 60) : rgbc(100, 70, 36)); knob(px + 9, y + 15, 6); knob(px + 24, y + 15, 6); break;
    case 2: hline(x + 14, x + w - 15, y + h - 7, rgbc(120, 110, 90)); fill(x + w - 20, y + h - 6, 5, 3, C_LEDG); break;
    case 3: knob(px + rx / 2 - 2, y + 20, 7); for (i = 0; i < 4; i++) hline(px, px + rx - 8, y + 36 + i * 4, rgbc(90, 110, 110)); break;
    case 4: for (i = 0; i < 4; i++) knob(x + 20 + i * 12, y + h - 6, 2); fill(x + w - 22, y + h - 8, 6, 3, C_LEDR); break;
    case 5: rbox(px, y + 12, 26, 40, 3, 150, 150, 158); fill(px + 11, y + 18, 3, 10, C_BLACK); text8(px + 5, y + 36, "10c", C_BLACK); knob(px + 13, y + 62, 4); break;    /* the coin meter */
    case 6: rbox(x - 4, y + h - 9, w + 8, 13, 3, 100, 112, 70); for (i = 0; i < 24; i++) fill(x + 4 + (i % 12) * 8, y + h - 6 + (i / 12) * 4, 6, 3, GRAY(17)); break;
    case 7: rbox(x + 5, y + 4, w - 10, 17, 3, 255, 210, 80); text8(cx - 24, y + 9, "ORBITS", rgbc(204, 0, 51)); rbox(x - 2, y + 76, w + 4, 13, 3, 60, 60, 70); vline(x + 18, y + 72, y + 80, GRAY(14)); disc(x + 18, y + 71, 3, C_LEDR); disc(x + 44, y + 81, 3, C_AMBER); disc(x + 56, y + 81, 3, C_LEDG); disc(x + 68, y + 81, 3, rgbc(80, 140, 255)); box(cx - 12, y + 94, 24, 14, GRAY(2)); fill(cx - 5, y + 98, 2, 6, C_AMBER); fill(cx + 4, y + 98, 2, 6, C_AMBER); break;
    case 8: fill(x + 3, y + h - 9, w - 6, 3, rgbc(40, 110, 190)); for (i = 0; i < 3; i++) knob(x + w - 34 + i * 10, y + h - 4, 2); break;
    case 9: for (i = 0; i < 2; i++) { int hx = i ? x + w - 9 : x + 4; rbox(hx, y + 14, 5, h - 28, 2, 210, 214, 222); } for (i = 0; i < 6; i++) knob(x + 24 + i * 11, y + h - 8, 3); fill(x + w - 26, y + h - 10, 8, 4, C_LEDR); break;
    case 10: for (i = 0; i < 9; i++) hline(x - 8 + i, x + w + 7 - i, y - 2 + i, dith(i, i, 30 - i * 2, 30 - i * 2, 36 - i * 2)); box(x + q->sx - 5, y + q->sy - 5, q->sw + 10, q->sh + 10, GRAY(10)); for (i = 0; i < 4; i++) knob(x + 30 + i * 16, y + h - 6, 2); break;
    }
}

/* ---------------- the shop ---------------- */
static int light;                                                /* 0 before dawn, 1 dawn, 2 morning, 3 evening */
static void frame(int x, int y, int got, int c)                  /* a certificate on the wall, or the place for one */
{
    int i;
    fill(x + 2, y + 2, 42, 34, C_BLACK); rbox(x, y, 42, 34, 1, got ? 190 : 96, got ? 140 : 66, got ? 50 : 40);
    if (!got) { fill(x + 4, y + 4, 34, 26, dith(x, y, 60, 48, 40)); for (i = 0; i < 26; i++) line(x + 4 + i, y + 29, x + 4 + i, y + 29 - (i & 1), GRAY(4)); return; }
    fill(x + 4, y + 4, 34, 26, PAPER); for (i = 0; i < 4; i++) hline(x + 8 + (i == 0 ? 4 : 0), x + 33 - (i == 0 ? 4 : 0) - (i == 3 ? 10 : 0), y + 8 + i * 4, rgbc(60, 60, 110)); disc(x + 31, y + 24, 4, c); circle(x + 31, y + 24, 4, C_AMBER);
}
static void meter(int x, int y)                                  /* reputation on a needle */
{
    int i, a, v = clampi(rep, 0, 100);
    rbox(x, y, 84, 50, 4, 60, 60, 68); fill(x + 5, y + 5, 74, 32, PAPER);
    for (i = 0; i <= 20; i++) { a = 146 + i * 92 / 20; line(x + 42 + COS(a) * 36 / 127, y + 46 + SIN(a) * 36 / 127, x + 42 + COS(a) * (i % 5 ? 33 : 29) / 127, y + 46 + SIN(a) * (i % 5 ? 33 : 29) / 127, i >= 18 ? rgbc(0, 153, 0) : C_BLACK); }
    a = 146 + v * 92 / 100; clip(x + 5, y + 5, x + 78, y + 36); line(x + 42, y + 46, x + 42 + COS(a) * 34 / 127, y + 46 + SIN(a) * 34 / 127, rgbc(204, 0, 0)); line(x + 43, y + 46, x + 43 + COS(a) * 34 / 127, y + 46 + SIN(a) * 34 / 127, rgbc(204, 0, 0)); unclip();
    text8(x + 2, y + 40, "REPUTATION", GRAY(19));
}
static int col_x(int i) { int n = nsets(); return 640 * (2 * i + 1) / (2 * n); }
static void window(void)
{
    int i, x, y;
    static const u8 sky[4][6] = { { 4, 8, 30, 20, 26, 66 }, { 40, 44, 96, 255, 140, 80 }, { 110, 170, 230, 230, 226, 200 }, { 24, 14, 50, 110, 44, 70 } };
    const u8 *s = sky[light];
    fill(8, 22, 160, 146, rgbc(70, 46, 28)); box(8, 22, 160, 146, rgbc(130, 90, 54)); box(9, 23, 158, 144, rgbc(40, 26, 16));
    dfill(14, 28, 148, 130, s[0], s[1], s[2], s[3], s[4], s[5]);
    clip(14, 28, 161, 157);
    if (light == 0 || light == 3) for (i = 0; i < 26; i++) pset(16 + (i * 71) % 144, 30 + (i * 37) % 60, GRAY(12 + i % 10));
    if (light == 1) glow(120, 142, 50, 34, 200, 120, 40);
    if (light == 2) { disc(126, 52, 10, rgbc(255, 250, 200)); glow(126, 52, 30, 26, 90, 80, 30); }
    for (i = 0; i < 7; i++) {                                    /* the other side of the street */
        int bx = 12 + i * 22, bh = 16 + (i * 29) % 26, c = light == 2 ? rgbc(110, 96, 104) : light == 1 ? rgbc(56, 40, 62) : rgbc(10, 10, 26);
        fill(bx, 158 - bh, 21, bh, c); for (y = 162 - bh; y < 154; y += 8) for (x = bx + 4; x < bx + 18; x += 6) if ((x * 7 + y * 5 + day) % 4 == 0 && light != 2) fill(x, y, 3, 4, C_AMBER);
    }
    unclip();
    vline(87, 28, 157, rgbc(70, 46, 28)); vline(88, 28, 157, rgbc(110, 76, 46));
    fill(4, 164, 168, 7, rgbc(120, 84, 50)); hline(4, 171, 164, rgbc(180, 130, 84)); hline(4, 171, 170, rgbc(50, 32, 18));
}
static void shop_static(void)
{
    int i, j, x, y; char t[90];
    static const u8 wall[4][6] = { { 34, 38, 74, 18, 18, 38 }, { 96, 66, 78, 52, 36, 50 }, { 150, 136, 112, 104, 88, 72 }, { 50, 36, 62, 26, 18, 36 } };
    static const u8 wood[4] = { 60, 80, 100, 64 };
    const u8 *w = wall[light]; int q = wood[light];
    unclip();
    dfill(0, 16, SW, 246, w[0], w[1], w[2], w[3], w[4], w[5]);
    for (x = 20; x < SW; x += 40) for (y = 24; y < 262; y += 2) addrgb(x, y, 14, 12, 14);          /* faint wallpaper stripe */
    if (light == 1 || light == 2) for (y = 60; y < 262; y++) {                                       /* the sun comes in low */
        int a = 172 + (y - 60) * 3 / 4; for (x = a; x < a + 110 && x < SW; x++) if ((x - a) / 4 != 13) addrgb(x, y, light == 1 ? 70 : 50, light == 1 ? 36 : 44, light == 1 ? 10 : 26);
    }
    window();
    for (i = 0; i < 3; i++) {                                    /* shelves */
        y = 74 + i * 48;
        for (x = 180; x < 480; x++) { addrgb(x, y + 8, 0, 0, 0); pset(x, y + 7, GRAY(1)); if ((x + y) & 1) pset(x, y + 8, C_BLACK); }
        dfill(178, y, 304, 7, 170 * q / 100, 116 * q / 100, 66 * q / 100, 96 * q / 100, 62 * q / 100, 34 * q / 100); hline(178, 481, y, rgbc(220 * q / 100, 160 * q / 100, 100 * q / 100));
        for (j = 0; j < 2; j++) { x = j ? 466 : 190; line(x, y + 7, x, y + 18, GRAY(5)); line(x + 1, y + 7, x + 6, y + 7, GRAY(7)); line(x, y + 18, x + 8, y + 7, GRAY(7)); }
    }
    for (i = 0, j = 0; i < NIT; i++) if (i != IT_HAND && i != IT_NEON) {                             /* tools: a fixed place each, so gaps show */
        x = 182 + (j % 6) * 50; y = 40 + (j / 6) * 48; j++;
        if (OWN(i)) tool(i, x, y, 4, 0); else for (y += 33, x += 6; x < 214 + ((j - 1) % 6) * 50; x += 3) pset(x, y, GRAY(9));
    }
    for (i = 0; i < clampi(rep / 14 + 1, 1, 7); i++) {           /* sets waiting their turn */
        x = 184 + i * 42; rbox(x, 144, 37, 26, 3, kind[(i * 5 + day) % NKIND].r * q / 100, kind[(i * 5 + day) % NKIND].g * q / 100, kind[(i * 5 + day) % NKIND].b * q / 100);
        rbox(x + 3, 147, 24, 19, 3, 34, 42, 42); fill(x + 30, 150, 4, 3, GRAY(3)); fill(x + 30, 156, 4, 3, GRAY(3)); line(x + 26, 166, x + 28, 172, GRAY(18)); fill(x + 24, 171, 9, 6, PAPER2);
    }
    frame(490, 24, certs & 1, rgbc(204, 0, 0)); frame(539, 24, certs & 2, rgbc(0, 102, 204)); frame(588, 24, certs & 4, rgbc(0, 153, 51));
    sprintf(t, "%d/50", clampi(repaired, 0, 50)); text8(511 - (int)strlen(t) * 4, 62, t, GRAY(17)); sprintf(t, "%d/90", clampi(rep, 0, 90)); text8(560 - (int)strlen(t) * 4, 62, t, GRAY(17)); sprintf(t, "%d/%d", nowned(), NIT); text8(609 - (int)strlen(t) * 4, 62, t, GRAY(17));
    meter(490, 80);
    fill(586, 82, 46, 52, C_BLACK); fill(584, 80, 46, 52, PAPER); fill(584, 80, 46, 13, rgbc(204, 0, 0)); text8(595, 83, "DAY", C_WHITE);        /* calendar */
    sprintf(t, "%d", day); if (day < 100) textbig(607 - (int)strlen(t) * 8, 96, t, C_BLACK, 2); else text(607 - (int)strlen(t) * 4, 104, t, C_BLACK);
    if (OWN(IT_HAND)) { fill(540, 140, 60, 4, rgbc(90, 60, 36)); vline(568, 142, 150, GRAY(16)); rbox(550, 150, 36, 60, 6, 176, 150, 104); rbox(544, 154, 9, 44, 4, 160, 134, 92); rbox(583, 154, 9, 44, 4, 150, 126, 84); vline(568, 152, 209, rgbc(100, 80, 50)); fill(574, 164, 8, 9, rgbc(130, 104, 70)); fill(576, 160, 2, 6, C_LEDR); }   /* the assistant's coat */
    dfill(0, 262, SW, 12, 214 * q / 100, 150 * q / 100, 92 * q / 100, 150 * q / 100, 100 * q / 100, 56 * q / 100); hline(0, SW - 1, 262, rgbc(250 * q / 100, 190 * q / 100, 130 * q / 100));    /* counter */
    for (i = 0; i < 90; i++) hline((i * 97) % 640, (i * 97) % 640 + 20 + i % 30, 263 + i % 10, dith(i, i, 170 * q / 100, 116 * q / 100, 68 * q / 100));
    fill(0, 274, SW, 5, rgbc(60, 36, 20)); hline(0, SW - 1, 274, rgbc(150 * q / 100, 100 * q / 100, 60 * q / 100));
    dfill(0, 279, SW, 131, 104 * q / 100, 62 * q / 100, 34 * q / 100, 44 * q / 100, 26 * q / 100, 16 * q / 100);
    for (x = 0; x < SW; x += 64) { vline(x, 279, 409, rgbc(30, 16, 8)); vline(x + 1, 279, 409, rgbc(130 * q / 100, 84 * q / 100, 48 * q / 100)); }
    for (i = 0; i < nsets(); i++) if (cnt[i].on) draw_set(cnt[i].kind, col_x(i), set_faults(&cnt[i]), cnt[i].elec);
        else { fill(col_x(i) - 36, 252, 72, 14, PAPER2); box(col_x(i) - 36, 252, 72, 14, GRAY(4)); text8(col_x(i) - 32, 255, "NEXT DAY", rgbc(0, 0, 102)); }
    fill(0, 0, SW, 17, C_INK); hline(0, SW - 1, 17, rgbc(130, 90, 54));
    sprintf(t, "TILL $%d", money); text8(8, 5, t, C_AMBER);
    sprintf(t, "REPAIRED %d", repaired); text8(148, 5, t, C_WHITE);
    i = slots() - used; sprintf(t, i > 1 ? "TIME FOR %d MORE SETS" : i == 1 ? "TIME FOR ONE MORE SET" : "CLOSING TIME", i); text8(270, 5, t, C_SEL);
    i = (7 - day % 7) % 7; if (i) sprintf(t, "RENT $%d IN %d DAY%s", RENT + (OWN(IT_HAND) ? WAGES : 0), i, i > 1 ? "S" : ""); else sprintf(t, "RENT $%d TONIGHT", RENT + (OWN(IT_HAND) ? WAGES : 0));
    text8(SW - 8 - (int)strlen(t) * 8, 5, t, i ? GRAY(17) : C_AMBER);
}
static void driver(int x, int y, int on)                         /* a small screwdriver: how hard it looks */
{
    fill(x, y, 9, 5, on ? rgbc(204, 0, 0) : GRAY(16)); hline(x, x + 8, y + 1, on ? rgbc(255, 102, 51) : GRAY(18)); fill(x + 9, y + 1, 2, 3, on ? GRAY(8) : GRAY(16)); hline(x + 11, x + 18, y + 2, on ? GRAY(5) : GRAY(16)); vline(x + 18, y + 1, y + 3, on ? GRAY(5) : GRAY(16));
}
static void tag(int i, int sel)
{
    int n = nsets(), w = n == 4 ? 148 : 188, x = col_x(i) - w / 2, y = sel ? 291 : 295, h = 108, j, c = sel ? PAPER : PAPER2; char t[24];
    if (!cnt[i].on) return;
    line(col_x(i), 268, col_x(i) - 1, y + 8, C_WHITE); line(col_x(i) + 1, 268, col_x(i), y + 8, GRAY(12));
    fill(x + 4, y + 4, w, h, rgbc(20, 10, 6));
    for (j = 0; j < h; j++) { int in = j < 10 ? 10 - j : 0; hline(x + in, x + w - 1 - in, y + j, c); }
    if (sel) { hline(x + 10, x + w - 11, y, C_AMBER); hline(x + 10, x + w - 11, y + 1, C_AMBER); for (j = 0; j < 2; j++) { line(x + j, y + 10, x + 10 + j, y, C_AMBER); line(x + w - 1 - j, y + 10, x + w - 11 - j, y, C_AMBER); vline(x + j, y + 10, y + h - 1, C_AMBER); vline(x + w - 1 - j, y + 10, y + h - 1, C_AMBER); hline(x, x + w - 1, y + h - 1 - j, C_AMBER); } }
    disc(col_x(i), y + 9, 4, rgbc(153, 51, 0)); disc(col_x(i), y + 9, 2, C_BLACK);
    wrap8(x + 10, y + 19, say(&cnt[i]), (w - 18) / 8, 10, rgbc(0, 0, 102), 6);
    hline(x + 8, x + w - 9, y + 82, GRAY(15));
    sprintf(t, "$%d", offer(&cnt[i])); text(x + 10, y + 87, t, rgbc(0, 102, 0)); text(x + 11, y + 87, t, rgbc(0, 102, 0));
    for (j = 0; j < 3; j++) driver(x + w - 74 + j * 23, y + 92, j < cnt[i].hard);
}
static void info(int sel)                                        /* the panel under the counter */
{
    char t[100]; const Set *s = &cnt[sel];
    fill(0, 410, SW, 70, C_INK); hline(0, SW - 1, 410, C_AMBER); hline(0, SW - 1, 411, rgbc(102, 51, 0));
    if (msg[0]) { text(12, 416, msg, C_SEL); }
    else if (s->on) {
        sprintf(t, "%s, from %s.", set_name(s->kind, s->elec), kind[s->kind].who); text(12, 416, t, C_AMBER);
        if (s->elec) sprintf(t, "Meter and scope"); else sprintf(t, "Alignment, par %d:%02d", par_of(s) / 60, par_of(s) % 60);
        text(SW - 12 - (int)strlen(t) * 8, 416, t, GRAY(16));
    } else text(12, 416, "That place is empty until tomorrow.", GRAY(16));
    if (s->on) { text(12, 435, say(s), C_WHITE); }
    text8(12, 462, "LEFT RIGHT choose  ENTER take it  B buy tools  L ledger  N end day  ESC leave", rgbc(153, 204, 255));
}

/* ---------------- the small moving things ---------------- */
static int neon_st, cat_st, cat_x, cat_y; static u32 anim_t;
static void neon_draw(int st)                                    /* st 0 dark, 1 lit */
{
    int o, f = OWN(IT_NEON); int dim = rgbc(90, 44, 40), core = rgbc(255, 204, 153);
    restore(14, 28, 148, 100);
    clip(14, 28, 161, 157);
    line(50, 28, 50, 40, GRAY(8)); line(126, 28, 126, 40, GRAY(8));
    textbig(65, 38, "TV", dim, 3); textbig(40, 84, "REPAIR", dim, 2);
    if (st) {
        const char *r = f ? "REPAIR" : " EPAIR";                 /* the first R is dead until it is mended */
        glow(88, 78, 72, 48, f ? 120 : 84, f ? 40 : 26, 16);
        for (o = 0; o < 4; o++) { int dx = (o & 1) ? 2 : -2, dy = (o & 2) ? 2 : -2; textadd(65 + dx, 38 + dy, "TV", 3, 90, 20, 8); textadd(40 + dx, 84 + dy, r, 2, 90, 20, 8); }
        textbig(65, 38, "TV", rgbc(255, 80, 30), 3); textbig(40, 84, r, rgbc(255, 80, 30), 2);
        textadd(66, 39, "TV", 2, 0, 0, 0); text8(0, 0, "", core);
    }
    unclip();
}
static void cat_place(void)                                      /* a different place each day, always warm */
{
    int p = day % 5, i = 0;
    if (p == 3 && !(cnt[0].on && cnt[0].kind != 0 && cnt[0].kind != 7)) p = 0;
    if (p == 4) { i = nsets() - 1; if (!(cnt[i].on && cnt[i].kind != 0 && cnt[i].kind != 7)) p = 2; }
    if (p == 0) { cat_x = 112; cat_y = 164; }
    else if (p == 1) { cat_x = 30; cat_y = 164; }
    else if (p == 2) { cat_x = 594; cat_y = 262; if (nsets() == 4 || cnt[nsets() - 1].on) { cat_x = 212; cat_y = 262; if (nsets() == 4) { cat_x = 132; cat_y = 164; } } }
    else { cat_x = col_x(p == 3 ? 0 : i) - 22; cat_y = set_top(cnt[p == 3 ? 0 : i].kind) - (cnt[p == 3 ? 0 : i].kind == 10 ? 2 : 0); }
}
static void cat_draw(int breath)                                 /* 46 x 20, lying on cat_y */
{
    int i, j, x = cat_x, y = cat_y - 1, h = 13 + breath;
    restore(cat_x - 2, cat_y - 22, 52, 22);
    for (j = 0; j < h; j++) for (i = 0; i < 38; i++) {
        int dx = i - 19, a = dx * dx * 100 / 361 + j * j * 100 / (h * h);
        if (a > 100) continue;
        a = 80 + j * 3 - i / 2; if ((i % 7) < 2 && j > h / 3) a -= 34;                              /* tabby stripes */
        pset(x + 6 + i, y - j, dith(x + 6 + i, y - j, 236 * a / 100, 140 * a / 100, 56 * a / 100));
    }
    disc(x + 8, y - 6, 6, rgbc(230, 130, 50)); for (i = 0; i < 4; i++) { hline(x + 3, x + 3 + 3 - i, y - 11 - i + 1, rgbc(230, 130, 50)); hline(x + 10 + i, x + 13, y - 11 - i + 1, rgbc(230, 130, 50)); }
    hline(x + 4, x + 6, y - 6, C_BLACK); hline(x + 9, x + 11, y - 6, C_BLACK); pset(x + 7, y - 4, rgbc(255, 153, 153)); pset(x + 8, y - 4, rgbc(255, 153, 153));
    for (i = 0; i < 26; i++) { fill(x + 14 + i, y - 2 + (i > 22 ? -(i - 22) : 0), 2, 3, i > 20 ? PAPER : (i / 4) & 1 ? rgbc(153, 51, 0) : rgbc(230, 130, 50)); }          /* tail round the front */
}
static void steam(u32 t)
{
    int i, j; restore(420, 88, 60, 8 + 14); clip(420, 60, 479, 109);
    for (j = 0; j < 2; j++) for (i = 0; i < 20; i++) { int a = i * 12 + j * 90 - (int)(t / 9 % 256), v = 150 - i * 6; addrgb(470 - 1 + j * 3 + SIN(a) * (2 + i / 6) / 127, 98 - i, v, v, v); }
    unclip();
}
static int animate(int force)                                    /* 1 if anything changed */
{
    u32 t = ms_now(); int st, br, any = 0;
    if (!force && t - anim_t < 90) return 0;
    if (!bg) return 0;
    anim_t = t;
    if (OWN(IT_NEON)) st = (t / 90) % 97 != 3; else st = ((t / 90) * 31 % 53) > 9 && (t / 4000) % 4 != 3;    /* a bad joint: it comes and goes */
    if (light == 2 && !OWN(IT_NEON)) st = st && ((t / 90) & 1);
    br = (int)((t / 1100) & 1);
    if (force || st != neon_st) { neon_draw(st); neon_st = st; force = 1; any = 1; }
    if (force || br != cat_st) { cat_draw(br); cat_st = br; any = 1; }
    if (OWN(IT_KETTLE)) { steam(t); any = 1; }
    return any;
}
static void shop_paint(int sel)
{
    int i;
    pal_apply(64, 7); shop_static(); cat_place();
    if (bg) memcpy(bg, back, (u32)SW * SH);
    for (i = 0; i < nsets(); i++) tag(i, i == sel);
    info(sel); neon_st = -1; animate(1); vid_vsync(); vid_present();
}
static void resel(int sel)
{
    int i; restore(0, 274, SW, 136);
    for (i = 0; i < nsets(); i++) tag(i, i == sel);
    info(sel);
}

/* ---------------- certificates ---------------- */
static void cert_show(int n)
{
    static const char *big[3] = { "FIFTY SETS REPAIRED", "A NAME YOU CAN TRUST", "EVERY TOOL IN THE BOOK" };
    static const char *small[3] = { "Fifty sets came in wrong and went home right.", "Reputation ninety. People cross the road, towards you.", "Nothing left to order. The catalogue sent a card." };
    int i, a, k;
    static const u8 sc[3][3] = { { 190, 20, 30 }, { 20, 90, 190 }, { 10, 130, 60 } };
    unclip(); dfill(0, 0, SW, SH, 90, 56, 34, 34, 20, 14); for (i = 0; i < SW; i += 80) vline(i, 0, SH - 1, rgbc(30, 16, 8));
    fill(68, 68, 520, 360, C_BLACK); rbox(56, 56, 528, 368, 4, 200, 150, 56); fill(72, 72, 496, 336, PAPER);
    for (i = 0; i < 1024; i++) {                                 /* an engraved border: two waves round the edge */
        int s = i * 460 / 1024, u = i * 300 / 1024; a = SIN(i * 4) * 6 / 127;
        pset(90 + s, 90 + a, rgbc(0, 102, 51)); pset(90 + s, 90 - a, rgbc(153, 102, 0)); pset(90 + s, 390 + a, rgbc(0, 102, 51)); pset(90 + s, 390 - a, rgbc(153, 102, 0));
        pset(90 + a, 90 + u, rgbc(0, 102, 51)); pset(90 - a, 90 + u, rgbc(153, 102, 0)); pset(550 + a, 90 + u, rgbc(0, 102, 51)); pset(550 - a, 90 + u, rgbc(153, 102, 0));
    }
    textbig(320 - 11 * 12, 112, "CERTIFICATE", rgbc(0, 0, 102), 3);
    text(320 - 28 * 4, 176, "THE RADIO AND TELEVISION TRADE", C_BLACK);
    textbig(320 - (int)strlen(big[n]) * 8, 210, big[n], rgbc(102, 0, 0), 2);
    text(320 - (int)strlen(small[n]) * 4, 262, small[n], C_BLACK);
    hline(150, 300, 352, C_BLACK); text8(170, 358, "Ed, for the shop", C_BLACK); text(176, 332, "Ed", rgbc(0, 0, 153));
    for (i = 0; i < 24; i++) line(460, 330, 460 + COS(i * 256 / 24) * 42 / 127, 330 + SIN(i * 256 / 24) * 42 / 127, C_AMBER);
    for (a = -34; a <= 34; a++) for (i = -34; i <= 34; i++) if (a * a + i * i < 34 * 34) { k = 100 - (a + i) / 2; pset(460 + i, 330 + a, dith(460 + i, 330 + a, sc[n][0] * k / 100, sc[n][1] * k / 100, sc[n][2] * k / 100)); }
    circle(460, 330, 28, C_AMBER); text(460 - 16, 322, "1982", C_WHITE);
    textc(320, 446, "It goes in the empty frame.  ENTER", C_SEL);
    snd_jingle(JING_STAR); vid_vsync(); vid_present();
    do { k = key_wait(); if (k == K_F12) vid_shot("CERT.BMP"); } while (k != K_ENTER && k != K_ESC && k != ' ');
}
static void check_certs(void)
{
    int i, got = (repaired >= 50 ? 1 : 0) | (rep >= 90 ? 2 : 0) | (nowned() == NIT ? 4 : 0);
    for (i = 0; i < 3; i++) if ((got >> i & 1) && !(certs >> i & 1)) { certs |= 1 << i; cert_show(i); }
}

/* ---------------- the catalogue ---------------- */
static void cat_cell(int i, int sel)
{
    int x = i < 7 ? 8 : 328, y = 34 + (i % 7) * 58, c; char t[16];
    fill(x, y, 304, 57, PAPER);
    tool(i, x + 6, y + 7, 5, 1);
    text8(x + 70, y + 4, item[i].name, INK); text8(x + 71, y + 4, item[i].name, INK);
    sprintf(t, "$%d", item[i].price); text8(x + 298 - (int)strlen(t) * 8, y + 4, t, rgbc(204, 0, 0)); text8(x + 299 - (int)strlen(t) * 8, y + 4, t, rgbc(204, 0, 0));
    wrap8(x + 70, y + 15, item[i].use, 28, 9, C_BLACK, 3);
    text8(x + 70, y + 45, item[i].effect, rgbc(0, 102, 51));
    if (OWN(i)) { c = rgbc(204, 0, 0); fill(x + 8, y + 20, 52, 15, PAPER); box(x + 8, y + 20, 52, 15, c); box(x + 9, y + 21, 50, 13, c); text8(x + 14, y + 24, "OWNED", c); }
    if (sel) { box(x, y, 304, 57, rgbc(204, 0, 0)); box(x + 1, y + 1, 302, 55, rgbc(204, 0, 0)); } else hline(x + 4, x + 299, y + 56, GRAY(17));
}
static void cat_foot(const char *m, int c)
{
    char t[40];
    fill(0, 446, SW, 34, C_INK); hline(0, SW - 1, 446, C_AMBER);
    text(12, 450, m, c); sprintf(t, "TILL $%d", money); text(SW - 12 - (int)strlen(t) * 8, 450, t, C_AMBER);
    text8(12, 468, "ARROWS choose     ENTER order     ESC back to the counter", rgbc(153, 204, 255));
}
static void catalogue(void)
{
    static int sel; int i, k, o; char t[90];
    unclip(); fill(0, 0, SW, SH, PAPER);
    fill(0, 0, SW, 30, rgbc(204, 0, 0)); text(12, 8, "THE BENCH AND COUNTER CATALOGUE", PAPER); text(13, 8, "THE BENCH AND COUNTER CATALOGUE", PAPER);
    text8(368, 6, "TEST GEAR, TOOLS AND SUNDRIES", PAPER); text8(368, 18, "FALL 1982.  POST PAID.", PAPER);
    for (i = 0; i < 14; i++) for (k = 31; k < 446; k++) { o = i * 16 / 14; if (ht4[(k & 3) * 4 + (i & 3)] < 9 - o * 9 / 16) { pset(319 - i, k, GRAY(13)); pset(320 + i, k, GRAY(13)); } }   /* the fold */
    for (i = 0; i < NIT; i++) cat_cell(i, i == sel);
    cat_foot("What does the shop need next?", C_WHITE); vid_vsync(); vid_present();
    for (;;) {
        k = key_get(); if (!k) { vid_vsync(); continue; }
        o = sel;
        if (k == K_ESC || k == 'b' || k == 'B') return;
        if (k == K_F12) vid_shot("CATALOG.BMP");
        if (k == K_UP) sel = sel % 7 ? sel - 1 : sel + 6;
        if (k == K_DOWN) sel = sel % 7 < 6 ? sel + 1 : sel - 6;
        if (k == K_LEFT || k == K_RIGHT) sel = (sel + 7) % 14;
        if (o != sel) { snd_sfx(SFX_TICK); cat_cell(o, 0); cat_cell(sel, 1); cat_foot(OWN(sel) ? "You own this one." : money >= item[sel].price ? "You can afford it." : "Not yet. The till disagrees.", C_WHITE); }
        if (k == K_ENTER) {
            if (OWN(sel)) cat_foot("One is enough. Ed had two once. It led to lending.", C_WHITE);
            else if (money < item[sel].price) { sprintf(t, "You need $%d more. It will still be here.", item[sel].price - money); cat_foot(t, C_SEL); snd_sfx(SFX_BUZZ); }
            else {
                money -= item[sel].price; spent += item[sel].price; own |= (u32)1 << sel; snd_sfx(SFX_OK);
                cat_cell(sel, 1); cat_foot(sel == IT_HAND ? "Hired. Starts today, already asking about lunch." : "Delivered. It goes on the shelf at once.", C_LEDG);
            }
        }
        vid_vsync(); vid_present();
    }
}

/* ---------------- the ledger ---------------- */
static void ledger(void)
{
    int i, j, y, k, g = rgbc(153, 204, 153), ink = rgbc(0, 0, 102), red = rgbc(204, 0, 0); char t[90];
    unclip(); fill(0, 0, SW, SH, rgbc(60, 30, 16)); fill(14, 10, 616, 462, C_BLACK); fill(10, 6, 616, 462, PAPER);
    for (y = 60; y < 440; y += 20) hline(10, 625, y, g);
    hline(10, 625, 80, rgbc(0, 102, 51)); hline(10, 625, 81, rgbc(0, 102, 51));
    vline(66, 46, 300, red); vline(330, 46, 300, red); vline(420, 46, 300, red); vline(422, 46, 300, red);
    textbig(24, 12, "SHOP LEDGER", rgbc(0, 102, 51), 2); text(236, 22, "1982, and as long after as it takes", ink);
    text(22, 63, "DAY", ink); text(76, 63, "SET", ink); text(340, 63, "WORK", ink); text(436, 63, "TAKEN", ink);
    for (i = 0; i < NLOG; i++) {
        y = 83 + i * 20; if (!led[i].day) { if (!i) text(76, y, "Nothing yet. A clean page.", GRAY(9)); break; }
        sprintf(t, "%3d", led[i].day); text(22, y, t, ink); text(76, y, set_name(led[i].kind, led[i].elec), ink);
        if (led[i].stars) for (j = 0; j < 3; j++) { if (j < led[i].stars) { disc(350 + j * 20, y + 8, 6, C_AMBER); circle(350 + j * 20, y + 8, 6, rgbc(153, 102, 0)); } else circle(350 + j * 20, y + 8, 6, GRAY(15)); } else text8(340, y + 5, "not done", red);
        sprintf(t, "$%d", led[i].pay); text(484 - (int)strlen(t) * 8, y, t, ink);
    }
    hline(10, 625, 300, rgbc(0, 102, 51)); hline(10, 625, 301, rgbc(0, 102, 51));
    text(22, 303, "TAKINGS", ink); sprintf(t, "$%d", taken); text(260 - (int)strlen(t) * 8, 303, t, ink);
    text(22, 323, "SPENT", ink); sprintf(t, "$%d", spent); text(260 - (int)strlen(t) * 8, 323, t, red);
    text(22, 343, "OWED TO ED", ink); sprintf(t, "$%d", loan); text(260 - (int)strlen(t) * 8, 343, t, loan ? red : ink);
    text(22, 363, "IN THE TILL", ink); sprintf(t, "$%d", money); text(260 - (int)strlen(t) * 8, 363, t, rgbc(0, 102, 0)); text(261 - (int)strlen(t) * 8, 363, t, rgbc(0, 102, 0)); hline(180, 262, 380, ink); hline(180, 262, 382, ink);
    text(300, 303, "FOR THE THREE FRAMES ON THE WALL", rgbc(102, 0, 0));
    for (i = 0; i < 3; i++) {
        static const char *nm[3] = { "Sets repaired", "Reputation", "Tools owned" }; int v = i == 0 ? repaired : i == 1 ? rep : nowned(), m = i == 0 ? 50 : i == 1 ? 90 : NIT;
        y = 323 + i * 20; text(300, y, nm[i], ink); box(420, y + 3, 122, 11, ink); fill(421, y + 4, clampi(v, 0, m) * 120 / m, 9, (certs >> i) & 1 ? rgbc(0, 153, 51) : C_AMBER);
        sprintf(t, "%d/%d", v, m); text(552, y, t, ink);
    }
    text(22, 403, loan ? "Ed takes the loan back when the till can spare it. No hurry, says Ed, daily." : "No debts. Ed finds this suspicious.", GRAY(6));
    text8(22, 450, "ESC  close the book", rgbc(0, 102, 51));
    vid_vsync(); vid_present();
    do { k = key_wait(); if (k == K_F12) vid_shot("LEDGER.BMP"); } while (k != K_ESC && k != K_ENTER && k != 'l' && k != 'L' && k != ' ');
}

/* ---------------- closing time ---------------- */
static void evening(void)
{
    int i, y = 70, k, out = 0, fails = 0, ink = rgbc(0, 0, 51); char t[90]; const char *w;
    for (i = 0; i < today_n; i++) if (!today[i].stars) fails++;
    light = 3; shop_static(); cat_place(); if (bg) memcpy(bg, back, (u32)SW * SH); neon_st = -1; animate(1);
    w = !today_n ? idle_day[rnd(3)] : fails && fails == today_n ? bad_day[rnd(2)] : good_day[rnd(12)];
    fill(174, 34, 300, 344, C_BLACK); fill(168, 28, 300, 344, PAPER);
    for (i = 0; i < 300; i += 8) for (k = 0; k < 4; k++) hline(168 + i + k, 168 + i + 7 - k, 372 + k, PAPER);          /* torn edge */
    text(318 - 9 * 4, 34, "ED'S SHOP", ink); text(319 - 9 * 4, 34, "ED'S SHOP", ink); sprintf(t, "Day %d, closing time", day); text(318 - (int)strlen(t) * 4, 50, t, ink); hline(180, 455, y, ink); y += 8;
#define ROW(name, amt, col) { text(182, y, name, col); sprintf(t, (amt) < 0 ? "-$%d" : "$%d", (amt) < 0 ? -(amt) : (amt)); text(454 - (int)strlen(t) * 8, y, t, col); y += 20; }
    for (i = 0; i < today_n; i++) ROW(set_name(today[i].kind, today[i].elec), today[i].pay, ink)
    if (!today_n) { text(182, y, "No sets today.", ink); y += 20; }
    hline(180, 455, y, ink); y += 6; ROW("TAKINGS TODAY", today_pay, rgbc(0, 102, 0))
    if (day % 7 == 0) {
        out = RENT; ROW("Rent, one week", -RENT, rgbc(204, 0, 0)) if (OWN(IT_HAND)) { out += WAGES; ROW("Assistant, one week", -WAGES, rgbc(204, 0, 0)) }
        money -= out; spent += out; w = "The landlord came. The landlord always comes.";
        if (money < 0) { k = 20 - money; money += k; loan += k; ROW("Lent by Ed", k, rgbc(0, 0, 153)) w = "Ed put notes in the till. \"That is not a loan. Well. It is a loan.\""; }
    }
    if (loan && money >= loan + 60) { ROW("Paid back to Ed", -loan, rgbc(204, 0, 0)) money -= loan; loan = 0; w = "Ed counted it twice, then bought you a sandwich with it."; }
    y += 2; hline(180, 455, y, ink); hline(180, 455, y + 2, ink); y += 8; ROW("IN THE TILL", money, ink)
    if (rep < 50) sprintf(t, "Reputation %d. At 50, a fourth set.", rep); else if (rep < 90) sprintf(t, "Reputation %d. The frame wants 90.", rep); else sprintf(t, "Reputation %d.", rep);
    text8(182, 352, t, GRAY(6));
    fill(0, 410, SW, 70, C_INK); hline(0, SW - 1, 410, C_AMBER); text(12, 422, w, C_WHITE); text8(12, 462, "ENTER  sleep, then open again", C_SEL);
    if (today_pay > 0) snd_jingle(JING_WIN);
    vid_vsync(); vid_present();
    do { k = key_wait(); if (k == K_F12) vid_shot("EVENING.BMP"); } while (k != K_ENTER && k != K_ESC && k != ' ');
    /* a new day */
    day++; used = 0; today_n = 0; today_pay = 0; msg[0] = 0; light = 0;
    for (i = 0; i < 4; i++) if (cnt[i].on && ++cnt[i].age > 2) cnt[i].on = 0;       /* nobody waits for ever */
    fill_counter();
    if (ret_kind) {
        i = OWN(IT_KETTLE) ? 1 : 2; rep = clampi(rep - i, 0, 100);
        sprintf(msg, "The %.24s came back. Put right, no charge. Reputation -%d.", kind[(ret_kind - 1) % NKIND].name, i); ret_kind = 0;
    }
}

/* ---------------- one job ---------------- */
static void take(int n)
{
    Set s; int r, p, c, g; char t[80];
    s = cnt[n]; p = offer(&s);
    if (s.elec) r = fault_job(s.elec - 1, lev);
    else { sprintf(t, "%s", kind[s.kind].name); r = run_bench_job(t, set_faults(&s), par_of(&s), ln[s.line].pat); }
    snd_song(SONG_SHOP); unclip(); vid_invalidate();
    if (r < 0) { sprintf(msg, "Back on the counter. It will wait, and so will its owner."); return; }
    used++; cnt[n].on = 0;
    if (r == 0) {
        c = OWN(IT_KETTLE) ? 1 : 2; rep = clampi(rep - c, 0, 100); book(s.kind, s.elec, 0, 0);
        sprintf(msg, "It went home as it came. No charge. Reputation -%d.", c); return;
    }
    if (r > 3) r = 3;
    if (r == 1) p = p * 4 / 5; else if (r == 3) p = p * 23 / 20;                    /* a little off for rough work, a tip for fine work */
    g = r + (r >= 2 && OWN(IT_NEON)) + (s.elec && OWN(IT_ISO));
    money += p; taken += p; today_pay += p; repaired++; rep = clampi(rep + g, 0, 100); book(s.kind, s.elec, r, p);
    c = r == 3 ? 0 : r == 2 ? 12 : 30;
    if (OWN(IT_PROBE)) c = c * 2 / 3;
    if (OWN(IT_VARIAC)) c = c * 2 / 3;
    if (rnd(100) < c) ret_kind = s.kind + 1;
    sprintf(msg, r == 3 ? "$%d with the tip, and they shook your hand. Reputation +%d." : r == 2 ? "$%d, and a nod. A good nod. Reputation +%d." : "$%d. They looked at it twice. Reputation +%d.", p, g);
}

void open_shop(int level)
{
    int k, sel = 0, o;
    lev = clampi(level, 0, 2);
    if (!started) new_shop();
    if (!bg) bg = (u8 *)malloc((u32)SW * SH);
    fill_counter(); snd_song(SONG_SHOP);
    for (;;) {
        if (used >= slots()) { light = 2; shop_paint(sel); check_certs(); evening(); sel = 0; }
        light = clampi(used, 0, 2);
        for (k = 0; k < 4 && !cnt[sel].on; k++) sel = (sel + 1) % nsets();
        shop_paint(sel);
        for (;;) {                                               /* until the whole picture must change */
            k = key_get();
            if (!k) { if (animate(0)) { vid_vsync(); vid_present(); } else vid_vsync(); continue; }
            o = sel;
            if (k == K_ESC) { msg[0] = 0; return; }
            if (k == K_F12) vid_shot("OPENSHOP.BMP");
            if (k == K_LEFT) sel = (sel + nsets() - 1) % nsets();
            if (k == K_RIGHT) sel = (sel + 1) % nsets();
            if (o != sel) { msg[0] = 0; snd_sfx(SFX_TICK); if (bg) { resel(sel); vid_vsync(); vid_present(); } else break; }
            if (k == K_ENTER && cnt[sel].on) { msg[0] = 0; snd_sfx(SFX_THUNK); take(sel); check_certs(); break; }
            if (k == 'b' || k == 'B') { msg[0] = 0; snd_sfx(SFX_CLICK); catalogue(); check_certs(); break; }
            if (k == 'l' || k == 'L') { snd_sfx(SFX_CLICK); ledger(); break; }
            if (k == 'n' || k == 'N') { evening(); sel = 0; break; }
        }
    }
}

/* ---------------- saving: fixed size, byte by byte, so every compiler agrees ---------------- */
#define SVSIZE 200
#define SVVER 1
static u8 sv[SVSIZE]; static int svp;
static void put(int v) { if (svp < SVSIZE) sv[svp++] = (u8)v; }
static void put4(int v) { put(v); put(v >> 8); put(v >> 16); put(v >> 24); }
static int get(void) { return svp < SVSIZE ? sv[svp++] : 0; }
static int get4(void) { int a = get(), b = get(), c = get(), d = get(); if (d > 127) d -= 256; return a | (b << 8) | (c << 16) | (d * 16777216); }
void openshop_save(FILE *f)
{
    int i;
    if (!f) return;
    if (!started) new_shop();
    memset(sv, 0, SVSIZE); svp = 0;
    put(SVVER); put4(money); put4(loan); put4(day); put4(repaired); put4(taken); put4(spent); put4((int)own); put4(today_pay);
    put(rep); put(used); put(certs); put(ret_kind); put(today_n);
    for (i = 0; i < 4; i++) { put(cnt[i].on); put(cnt[i].kind); put(cnt[i].line); put(cnt[i].elec); put(cnt[i].hard); put(cnt[i].age); put(cnt[i].pay); put(cnt[i].pay >> 8); }
    for (i = 0; i < NLOG; i++) { put(led[i].day); put(led[i].day >> 8); put(led[i].kind); put(led[i].elec); put(led[i].stars); put(led[i].pay); put(led[i].pay >> 8); }
    fwrite(sv, 1, SVSIZE, f);
}
void openshop_load(FILE *f)
{
    int i;
    new_shop();
    if (!f) return;
    if (fread(sv, 1, SVSIZE, f) != SVSIZE || sv[0] != SVVER) return;                /* an old save: a new shop */
    svp = 1; money = get4(); loan = get4(); day = get4(); repaired = get4(); taken = get4(); spent = get4(); own = (u32)get4() & (((u32)1 << NIT) - 1); today_pay = get4();
    rep = clampi(get(), 0, 100); used = clampi(get(), 0, 3); certs = get() & 7; ret_kind = get(); today_n = clampi(get(), 0, 3);
    if (ret_kind > NKIND) ret_kind = 0;
    money = clampi(money, 0, 999999); loan = clampi(loan, 0, 9999); day = clampi(day, 1, 9999); repaired = clampi(repaired, 0, 99999); taken = clampi(taken, 0, 9999999); spent = clampi(spent, 0, 9999999);
    for (i = 0; i < 4; i++) {                                    /* a damaged file must not index past a table */
        cnt[i].on = get() & 1; cnt[i].kind = get() % NKIND; cnt[i].line = get() % NLINE; cnt[i].elec = get(); cnt[i].hard = clampi(get(), 1, 3); cnt[i].age = get(); cnt[i].pay = get(); cnt[i].pay |= get() << 8;
        if (cnt[i].elec > fault_count) { cnt[i].elec = 0; cnt[i].hard = ln[cnt[i].line].hard; }
    }
    for (i = 0; i < NLOG; i++) { led[i].day = get(); led[i].day |= get() << 8; led[i].kind = get() % NKIND; led[i].elec = get(); led[i].stars = clampi(get(), 0, 3); led[i].pay = get(); led[i].pay |= get() << 8; }
    for (i = 0; i < today_n; i++) today[i] = led[today_n - 1 - i];
}

/* /BENCH */
void shop_bench(u32 *t)
{
    u32 a; if (!started) new_shop(); if (!bg) bg = (u8 *)malloc((u32)SW * SH); fill_counter();
    a = ms_now(); shop_paint(0); t[0] = ms_now() - a; a = ms_now(); resel(1); vid_present(); t[1] = ms_now() - a;
}
