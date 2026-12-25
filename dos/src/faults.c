/* Chapter 6: fault finding. A dead or sick colour monitor on the bench, a meter, a scope and the service sheet.
   The set runs from 115 V mains through an isolating transformer. Every reading comes from tp_read() and ohm_read(),
   which look only at bad[], so the meter, the scope and the small picture always agree with each other. */
#include "g.h"

/* ---------------- the board: test points first, then parts ---------------- */
enum { N_TP1, N_TP2, N_TP3, N_TP4, N_TP5, N_TP6, N_TP7, N_TP8, N_TP9, N_TP10, N_TP11, N_TP12, N_TP13, N_HV, NTP = 13,
       P_F1 = 14, P_T1, P_BR, P_C1, P_Q1, P_R2, P_C3, P_IC1, P_IC2, P_Q3, P_T2, P_Q4, P_C8, P_T3, P_R12, P_IC3, P_C12, P_C13,
       P_Q6, P_Q7, P_Q8, NN };
enum { B_MAINS, B_REG, B_OSC, B_OUT, B_FLD, B_VID, NBLK };
enum { OK_, SHORT_, OPEN_, DRY_, JOINT_ };          /* states of a part */
typedef struct { short x, y, rx, ry; int blk; const char *tag, *what; int cents, mins, anode; } Node;
static const Node nd[NN] = {
 { 210, 58, 7, 7, B_MAINS, "TP1", "raw DC from the bridge rectifier", 0, 0, 0 },
 { 418, 58, 7, 7, B_REG, "TP2", "regulated B+, the main supply", 0, 0, 0 },
 { 418, 104, 7, 7, B_REG, "TP3", "12 V supply for the small-signal stages", 0, 0, 0 },
 { 100, 158, 7, 7, B_OSC, "TP4", "line oscillator output, 15.7 kHz", 0, 0, 0 },
 { 182, 212, 7, 7, B_OSC, "TP5", "drive to the base of the line output transistor", 0, 0, 0 },
 { 298, 158, 7, 7, B_OUT, "TP6", "collector of the line output transistor: 950 V peaks", 0, 0, 0 },
 { 420, 206, 7, 7, B_OUT, "TP7", "200 V video supply, made by the flyback", 0, 0, 0 },
 { 82, 256, 7, 7, B_FLD, "TP8", "24 V field supply, made by the flyback, after R12", 0, 0, 0 },
 { 190, 256, 7, 7, B_FLD, "TP9", "field output to the deflection yoke, 60 Hz", 0, 0, 0 },
 { 246, 306, 7, 7, B_VID, "TP10", "red cathode", 0, 0, 0 },
 { 298, 306, 7, 7, B_VID, "TP11", "green cathode", 0, 0, 0 },
 { 350, 306, 7, 7, B_VID, "TP12", "blue cathode", 0, 0, 0 },
 { 400, 306, 7, 7, B_VID, "TP13", "tube heater, 6.3 V from a flyback winding", 0, 0, 0 },
 { 420, 158, 9, 9, B_OUT, "ANODE", "tube anode lead, 25 000 V", 0, 0, 0 },
 { 38, 62, 21, 10, B_MAINS, "F1", "mains fuse, 2 A", 40, 2, 0 },
 { 78, 98, 32, 26, B_MAINS, "T1", "mains transformer", 2400, 30, 0 },
 { 124, 62, 14, 14, B_MAINS, "BR1", "bridge rectifier", 180, 10, 0 },
 { 164, 96, 26, 26, B_MAINS, "C1", "main filter capacitor, 470 uF 250 V", 650, 15, 0 },
 { 270, 86, 34, 26, B_REG, "Q1", "regulator pass transistor", 420, 15, 0 },
 { 338, 58, 28, 10, B_REG, "R2", "bypass resistor across Q1, 270 ohm 25 W", 110, 10, 0 },
 { 330, 98, 14, 14, B_REG, "C3", "B+ smoothing capacitor, 47 uF", 140, 10, 0 },
 { 376, 98, 15, 13, B_REG, "IC1", "12 V regulator", 150, 10, 0 },
 { 52, 184, 26, 14, B_OSC, "IC2", "line oscillator chip", 380, 20, 0 },
 { 100, 198, 12, 11, B_OSC, "Q3", "line driver transistor", 90, 10, 0 },
 { 146, 180, 21, 20, B_OSC, "T2", "line driver transformer", 450, 15, 0 },
 { 244, 190, 34, 28, B_OUT, "Q4", "line output transistor", 580, 20, 1 },
 { 302, 204, 13, 10, B_OUT, "C8", "tuning capacitor, 6.8 nF 1600 V", 120, 10, 1 },
 { 360, 182, 34, 34, B_OUT, "T3", "flyback transformer", 3200, 40, 1 },
 { 40, 264, 22, 8, B_FLD, "R12", "field supply resistor, 2.2 ohm fusible", 15, 5, 0 },
 { 132, 288, 27, 20, B_FLD, "IC3", "field output chip", 360, 20, 0 },
 { 62, 304, 12, 12, B_FLD, "C12", "field flyback boost capacitor, 100 uF", 60, 5, 0 },
 { 184, 300, 16, 16, B_FLD, "C13", "field output coupling capacitor, 1000 uF", 160, 10, 0 },
 { 246, 268, 13, 12, B_VID, "Q6", "red drive transistor", 120, 10, 1 },
 { 298, 268, 13, 12, B_VID, "Q7", "green drive transistor", 120, 10, 1 },
 { 350, 268, 13, 12, B_VID, "Q8", "blue drive transistor", 120, 10, 1 } };
typedef struct { short x, y, w, h; const char *name; } Blk;
static const Blk blk[NBLK] = {
 { 12, 32, 212, 98, "MAINS AND RECTIFIER" }, { 230, 32, 206, 98, "B+ REGULATOR" }, { 12, 134, 184, 96, "LINE OSCILLATOR, DRIVER" },
 { 202, 134, 234, 96, "LINE OUTPUT AND FLYBACK" }, { 12, 234, 196, 92, "FIELD OUTPUT" }, { 214, 234, 222, 92, "VIDEO, NECK BOARD" } };

/* ---------------- what a good set gives: mean in tenths of a volt, shape, tenths of a volt peak to peak ---------------- */
enum { W_RIP, W_SQ, W_BASE, W_FLY, W_FLD, W_FLDB, W_VR, W_VG, W_VB };
typedef struct { int dc, w, pp; } Rd;
static const Rd good[NTP] = {
 { 1600, W_RIP, 80 }, { 1150, W_RIP, 2 }, { 120, W_RIP, 1 }, { 58, W_SQ, 110 }, { -4, W_BASE, 60 }, { 1150, W_FLY, 9500 }, { 2000, W_RIP, 20 },
 { 240, W_RIP, 5 }, { 120, W_FLD, 460 }, { 1050, W_VR, 850 }, { 1050, W_VG, 850 }, { 1050, W_VB, 850 }, { 63, W_FLY, 210 } };
static const char *sheet_v[NTP] = { "160 V", "115 V", "12 V", "5.8 V, 11 Vpp", "-0.4 V, 6 Vpp", "950 V PEAK", "200 V", "24 V", "12 V, 46 Vpp", "105 V, 85 Vpp", "105 V, 85 Vpp", "105 V, 85 Vpp", "6.3 V" };
static const char *tells[NTP] = {
 "Mains, fuse, transformer and bridge are doing their work.", "The regulator is good. Everything up to here is good.", "The small stages have their supply.",
 "The oscillator runs. Follow the drive onward.", "The line output transistor is being driven.", "The line stage is running, and hard at it.",
 "The flyback works: this rail is made from its pulses.", "The field stage has its supply. If the field is dead, it is dead here.", "The field output does what it should.",
 "Red drive is right. Low voltage is bright here: a cathode works upside down.", "Green drive is right. Low voltage is bright.", "Blue drive is right. Low voltage is bright.",
 "The heater is lit. Pulses fool a meter a little: the orange glow is the real test." };

/* ---------------- resistances with the power off ---------------- */
typedef struct { int good, bad; const char *unit, *gnote, *bnote; } Om;    /* tenths; -1 = open */
static const Om om[NN] = {
 { 470, 0, "kohm", "TP1 to chassis. No short here.", "" }, { 82, 15, "kohm", "B+ to chassis. No short on the main supply.", "B+ to chassis: nearly a dead short, through the flyback winding. Go on to Q4." },
 { 12, 0, "kohm", "12 V rail to chassis. No short.", "" }, { 22, 0, "kohm", "To chassis. Nothing odd.", "" }, { 220, 0, "ohm", "Low, because the driver transformer winding is across it.", "" },
 { 84, 3, "kohm", "Collector to chassis. No short.", "Collector to chassis: a dead short. That is Q4." }, { 1200, 0, "kohm", "200 V rail to chassis. No short.", "" }, { 33, 0, "kohm", "24 V rail to chassis. No short.", "" },
 { 47, 0, "kohm", "To chassis. Nothing odd.", "" }, { 1500, 0, "kohm", "To chassis. Nothing odd.", "" }, { 1500, 0, "kohm", "To chassis. Nothing odd.", "" }, { 1500, 0, "kohm", "To chassis. Nothing odd.", "" },
 { 15, 0, "ohm", "The heater is whole. It reads low when it is cold.", "" }, { -1, 0, "ohm", "", "" },
 { 1, -1, "ohm", "The fuse is whole.", "Open. The fuse has blown. Something made it." },
 { 62, 0, "ohm", "The winding is whole.", "" }, { 6000, 2, "ohm", "600 ohm one way, open the other. Healthy diodes.", "0.2 ohm, whichever way round. A diode in the bridge has shorted." },
 { 1, 140, "ohm ESR", "ESR 0.1 ohm on Ed's home-made tester. A good capacitor.", "ESR 14 ohm. A good one is near 0.1. This one has dried out." },
 { 6000, -1, "ohm", "Base to emitter 600 ohm, one way only. Healthy.", "Base to emitter is open, both ways. The transistor has gone open." },
 { 2700, 0, "ohm", "270 ohm, as marked.", "" }, { 4, 0, "ohm ESR", "ESR 0.4 ohm. Fine for its size.", "" }, { 8500, 0, "ohm", "Input to chassis. Nothing odd.", "" }, { 12, 0, "kohm", "Supply pin to chassis. Nothing odd.", "" },
 { 6000, 0, "ohm", "Base to emitter 600 ohm, one way only. Healthy.", "" }, { 450, -1, "ohm", "45 ohm, track to track. Winding and joints are whole.", "Pin to pin 45 ohm, but track to track OPEN. The part is good. Its joint is not." },
 { 6000, 3, "ohm", "Collector to emitter 600 ohm one way: the damper diode inside. Healthy.", "0.3 ohm collector to emitter, both ways. Shorted right through." },
 { -1, 0, "ohm", "Open, as a small capacitor should be.", "" }, { 18, 0, "ohm", "The primary winding is whole.", "" }, { 22, -1, "ohm", "2.2 ohm, as marked.", "Open. A 2.2 ohm resistor should not read like fresh air." },
 { 9000, 0, "ohm", "Output to chassis. No short.", "" }, { 6, 380, "ohm ESR", "ESR 0.6 ohm. Fine for its size.", "ESR 38 ohm. A good one is under 1. The heat sink next door has cooked it." }, { 2, 0, "ohm ESR", "ESR 0.2 ohm. A good capacitor.", "" },
 { 6000, -1, "ohm", "Base to emitter 600 ohm, one way only. Healthy.", "600 ohm at the pins, OPEN from the emitter track. The part is good. Its joint is not." },
 { 6000, 0, "ohm", "Base to emitter 600 ohm, one way only. Healthy.", "" }, { 6000, 0, "ohm", "Base to emitter 600 ohm, one way only. Healthy.", "" } };

/* ---------------- the jobs ---------------- */
typedef struct { int node, off; const char *say; } Hint;     /* off = with the power off */
typedef struct { const char *name, *line[3]; int part, kind, fuse; Hint h[4]; const char *what, *why, *how; } Fault;
#define NF 8
static const Fault fl[NF] = {
 { "CHARGEMASTER C14", { "It went pop during the news. I assumed it was a protest.", "Dead: no sound, no glow, no picture. The fuse F1 has blown.", "Fuses do not blow for fun. Find what blew it before you fit a new one." },
   P_BR, SHORT_, 1, { { N_TP1, 0, "Power first. Switch on and read the raw DC at TP1: is the mains getting in at all?" }, { P_F1, 1, "No raw DC. Power off, and put the meter across the fuse F1." },
   { N_TP2, 1, "The fuse was killed by something. Read ohms from B+ (TP2) to chassis: is the short beyond the regulator?" }, { P_BR, 1, "B+ is not shorted, so the culprit sits before it. Read across the bridge BR1." } },
   "One diode in the bridge rectifier shorted. On every other half cycle the transformer was then shorted through it, and the fuse did its job.",
   "Rectifiers take a surge each time the set is switched on, when the big capacitor is empty, and every spike the mains brings in. In the end one breaks down, and a silicon junction that breaks down nearly always goes short, not open.",
   "A dead set with a blown fuse means a short, close to the mains. Ohms from B+ to chassis split the set in half: no short there, so it had to be the bridge or the main capacitor." },
 { "CHARGEMASTER C19", { "It shows one bright line. My son has watched it for two days.", "A single bright line across the middle: field collapse.", "Turn the brightness down while you work, or the line burns the phosphor." },
   P_R12, OPEN_, 0, { { N_TP7, 0, "There is light, so line stage and high voltage work. Prove it: read the 200 V rail at TP7." }, { N_TP8, 0, "Only the field stage is out. Does it have its supply? Read TP8." },
   { P_R12, 1, "No 24 V at TP8, but the flyback runs. What sits between them? Power off, read R12." }, { P_IC3, 1, "Check that the field chip IC3 has not shorted and killed R12." } },
   "R12, the 2.2 ohm resistor that feeds the field output stage, went open. No supply, no vertical scan: every line of the picture was drawn on top of the others.",
   "It is a fusible resistor: it is there to burn out if the field output shorts. After years of running warm it can also give up by itself, as this one did. Always read the output chip before you fit a new one.",
   "A bright line needs high voltage, video and horizontal scan, so four of the six blocks were proved good before you opened the back. That left the field stage, and TP8 showed it had no supply." },
 { "CHARGEMASTER C19 TAVERN", { "The picture wobbles like jelly. The regulars blame the beer.", "Narrow picture, wavy sides, two dark bars drifting slowly up.", "Bars that keep pace with the mains come from the mains." },
   P_C1, DRY_, 0, { { N_TP2, 0, "Everything works, but badly. Suspect the supply they share. Look at B+ on TP2 with the scope." }, { N_TP1, 0, "B+ dips 120 times a second. Is it the regulator, or what feeds it? Scope on TP1." },
   { P_C1, 1, "70 V of ripple on the raw DC. The part that should smooth it is C1. Power off, read its ESR." }, { P_C1, 1, "You have it. C1 has dried out." } },
   "The main filter capacitor C1 dried out. It should hold the supply up between the peaks of the mains. It could not, and 120 times a second the raw DC fell below what the regulator needs.",
   "An electrolytic capacitor is wet inside. Heat drives the liquid out through the seal, year by year. The capacity falls and the internal resistance (ESR) rises, which warms it further. This one stood next to a hot transformer in a bar.",
   "Two bars per picture: the bridge gives 120 pulses a second and the picture runs at 60. The sides waved and the picture was narrow because the scan follows B+. One fault that touches everything points at the supply." },
 { "CHARGEMASTER C13 HOME", { "Everyone on it looks seasick. Even the man with the weather.", "No red anywhere: white has turned cyan, red has turned black.", "One colour gone and the rest good: that is a small part of the set." },
   P_Q6, JOINT_, 0, { { N_TP11, 0, "Green works, so see what good looks like: scope on the green cathode, TP11." }, { N_TP10, 0, "Now the same on the red cathode, TP10. Compare." },
   { P_Q6, 1, "Red sits at the full 200 V: Q6 passes no current, so the gun is cut off. Power off, read Q6." }, { P_Q6, 1, "The transistor is good and its joint is cracked. Discharge the tube (C), then solder (S)." } },
   "A dry joint at the emitter of Q6, the red drive transistor. The transistor was good but no longer connected, so its collector, and the red cathode, stayed up at the 200 V supply and the red gun was cut off.",
   "The neck board hangs on the tube. It warms up, cools down and gets pulled about. Solder is soft and does not like it: a fine ring cracks round the pin. A minute with the iron mends it.",
   "Cyan is white without red. Green and blue were perfect, so every supply was good. Comparing red with green on the same board, point for point, gave the answer: the working channel is your service manual." },
 { "CHARGEMASTER C19 ARCADE", { "It ate a fuse. I gave it another. It ate that too. It has had nine.", "Dead, and the fuse F1 has blown. Again.", "Do not feed it a tenth. Something behind the fuse is shorted." },
   P_Q4, SHORT_, 1, { { P_F1, 1, "Power off. Read the fuse F1 first, though nine fuses have already told you." }, { P_BR, 1, "Now what killed it? Start at the front: read the bridge BR1." },
   { N_TP2, 1, "The bridge is good. Jump to the middle of the set: ohms from B+ (TP2) to chassis." }, { P_Q4, 1, "B+ is shorted to chassis. The usual suspect hangs on it: read Q4." } },
   "The line output transistor Q4 shorted from collector to emitter. That tied B+ to the chassis through the flyback winding, and the fuse went before anything caught fire.",
   "No part of the set works harder. Q4 switches the full scan current 15 700 times a second and stands off about 950 V each time. Poor drive, a weak tuning capacitor or a tired flyback makes it hot, and then it goes short in an instant.",
   "Both a shorted bridge and a shorted Q4 blow the fuse. Ohms from B+ to chassis tell them apart in ten seconds, with the power off and no more dead fuses. Replaced alone, the fuse only gives you another bang." },
 { "CHARGEMASTER C25 CONSOLE", { "Some days it works if I hit it. Today I hurt my hand.", "Dead, but the fuse is good. No glow in the neck, no high voltage.", "A set that answers to a slap usually has a bad joint." },
   P_T2, JOINT_, 0, { { N_TP2, 0, "The fuse is good, so read the middle of the set: B+ at TP2." }, { N_TP4, 0, "B+ is there but the flyback is asleep. Is anyone telling it to work? Scope on TP4." },
   { N_TP5, 0, "The oscillator runs. Does the drive reach the line output transistor? Scope on TP5." }, { P_T2, 1, "Drive goes into T2 and does not come out. Power off, read T2." } },
   "A cracked solder joint on the line driver transformer T2. The oscillator ran, but its drive never reached Q4. With no line scan there is no flyback pulse: no high voltage, no 200 V, no 24 V and no heater.",
   "Heavy parts that run warm work their joints loose. The metal and the board grow by different amounts each time the set heats up, and after some thousand evenings the solder has a crack round the pin.",
   "B+ was good and every rail made by the flyback was dead, so the fault lay between the two. Two looks with the scope found the exact place where the signal stopped. The slap was a clue as well, but not a repair." },
 { "CHARGEMASTER C19 CAFE", { "The top of every head is folded over. The newsreader has two foreheads.", "The top of the picture folds over itself, with a few bright lines.", "The rest of the picture is good." },
   P_C12, DRY_, 0, { { N_TP8, 0, "The field stage works, but not all of it. Supply first: read TP8." }, { N_TP9, 0, "The supply is good. Look at the field output on TP9 with the scope and compare the pulse." },
   { P_C12, 1, "The pulse is low and slow. C12 lifts it above 24 V. Power off, read its ESR." }, { P_C12, 1, "You have it. C12 has dried out." } },
   "C12, the boost capacitor of the field output, dried out. During the flight back to the top it lifts the chip's supply to about twice 24 V. Without the lift the beam came back late, and the first lines were drawn on the way.",
   "It is a small electrolytic, and the designer put it beside a heat sink. Small ones dry out first: they have less liquid to lose. Fit one rated for 105 degrees and it will outlast the next three owners.",
   "Only the top was wrong, and the top is drawn just after the beam flies back. So the return was too slow. The scope showed it: the pulse on TP9 was half as tall and three times as wide as it should be." },
 { "CHARGEMASTER C13 SCHOOL", { "The picture shrinks when anything exciting happens. So do the pupils.", "Small and dim. It swells and fades when the scene is bright.", "The whole picture is weak, in all colours and all directions." },
   P_Q1, OPEN_, 0, { { N_TP7, 0, "All of it is weak, so suspect a supply. Read the 200 V rail at TP7." }, { N_TP2, 0, "Every rail made by the flyback is low. What feeds the flyback? Read B+ at TP2." },
   { N_TP1, 0, "B+ is low. Is the raw DC low too, or is the regulator to blame? Read TP1." }, { P_Q1, 1, "Plenty goes in and too little comes out. Power off, read Q1." } },
   "The regulator transistor Q1 went open. All the current then had to go through R2, the bypass resistor beside it. B+ fell from 115 V to 82 V, and it moved with every bright scene.",
   "Q1 turns spare voltage into heat all day, and dried-out paste between it and its heat sink cooks it. R2 is there to share that heat. It kept the set alive, but a resistor cannot regulate.",
   "With low B+ the scan is small, and the high voltage falls too. More beam current pulls it down further, the beam gets easier to bend, and the picture swells and goes dim: blooming. TP1 was high, TP2 was low, so the fault lay between." } };
const int fault_count = NF;
const char *fault_name(int n) { return fl[n < 0 || n >= NF ? 0 : n].name; }
const char *fault_line(int n, int i) { return fl[n < 0 || n >= NF ? 0 : n].line[i < 0 || i > 2 ? 0 : i]; }

/* ---------------- state of the job ---------------- */
static int bad[NN], seen[NN];
static int power, charged, cur, lastcur, tool, fn, lvl_, hints, slips, cost, mins, meter_on;
static u32 t_power;
static char msg[260];
static int msgcol;
static u8 *base;                                  /* the picture without the moving parts */
static u8 card[104][152];                         /* test card, as colour numbers */
static u8 shade[2][11][8][16];                    /* [red gone][colour][level][Bayer cell] */
static int needle, needle_v;
#define PX 466
#define PY 36
#define PW 152
#define PH 104
#define IX 452
#define IY 158
#define IW 180
#define IH 226

static void say(const char *s, int c) { strncpy(msg, s, 259); msg[259] = 0; msgcol = c; }
static int faulty(void) { int i; for (i = P_F1; i < NN; i++) if (bad[i]) return 1; return 0; }
static int hot_short(void) { return bad[P_BR] == SHORT_ || bad[P_Q4] == SHORT_; }
static int live(void) { return power && !bad[P_F1]; }
static int line_runs(void) { return live() && !bad[P_T2] && !hot_short(); }

/* what a test point gives now */
static void tp_read(int i, Rd *r)
{
    *r = good[i];
    if (!live()) { r->dc = r->pp = 0; return; }
    if (bad[P_T2]) {                               /* no line drive: nothing the flyback makes is there */
        if (i == N_TP1) { r->dc = 1660; r->pp = 15; }
        if (i == N_TP5) r->dc = r->pp = 0;
        if (i == N_TP6) r->pp = 0;                 /* the collector just sits at B+ */
        if (i >= N_TP7) r->dc = r->pp = 0;
        return;
    }
    if (bad[P_C1]) {                               /* 120 Hz ripple goes through everything that hangs on B+ */
        static const Rd c1[NTP] = { { 1250, W_RIP, 700 }, { 1070, W_RIP, 250 }, { 120, W_RIP, 2 }, { 58, W_SQ, 110 }, { -4, W_BASE, 57 }, { 1070, W_FLY, 8900 }, { 1860, W_RIP, 430 },
            { 223, W_RIP, 50 }, { 112, W_FLD, 430 }, { 980, W_VR, 800 }, { 980, W_VG, 800 }, { 980, W_VB, 800 }, { 59, W_FLY, 196 } };
        *r = c1[i];
    }
    if (bad[P_Q1]) {
        static const Rd q1[NTP] = { { 1700, W_RIP, 50 }, { 820, W_RIP, 40 }, { 120, W_RIP, 1 }, { 58, W_SQ, 110 }, { -4, W_BASE, 50 }, { 820, W_FLY, 6800 }, { 1430, W_RIP, 60 },
            { 171, W_RIP, 10 }, { 86, W_FLD, 330 }, { 750, W_VR, 610 }, { 750, W_VG, 610 }, { 750, W_VB, 610 }, { 45, W_FLY, 150 } };
        *r = q1[i];
    }
    if (bad[P_R12] && (i == N_TP8 || i == N_TP9)) r->dc = r->pp = 0;
    if (bad[P_C12] && i == N_TP9) { r->w = W_FLDB; r->pp = 260; r->dc = 112; }
    if (bad[P_Q6] && i == N_TP10) { r->dc = 1980; r->pp = 0; }
}
/* ohms with the power off: tenths, -1 = open; unit and remark */
static int ohm_read(int i, const char **unit, const char **note, int *wrong)
{
    int b = bad[i];
    if ((i == N_TP2 || i == N_TP6) && bad[P_Q4] == SHORT_) b = 1;
    *wrong = b != 0; *unit = om[i].unit; *note = b ? om[i].bnote : om[i].gnote;
    if (b && i < NTP) *unit = "ohm";
    return b ? om[i].bad : om[i].good;
}

/* ---------------- drawing the parts, lit from the upper left ---------------- */
static void px(int x, int y, int r, int g, int b) { pset(x, y, dith(x, y, r, g, b)); }
static void ball(int cx, int cy, int r, int cr, int cg, int cb, int k)
{
    int x, y, l;
    for (y = -r; y <= r; y++) for (x = -r; x <= r; x++) if (x * x + y * y <= r * r + r / 2) { l = 128 - (x + y) * k / r; px(cx + x, cy + y, cr * l >> 7, cg * l >> 7, cb * l >> 7); }
}
static void slab(int x, int y, int w, int h, int r, int g, int b)       /* a block with lit top and left edges and its shadow */
{
    dfill(x + 3, y + 3, w, h, 44, 28, 14, 40, 24, 12);
    dfill(x, y, w, h, r * 5 / 4, g * 5 / 4, b * 5 / 4, r * 3 / 4, g * 3 / 4, b * 3 / 4);
    hline(x, x + w - 1, y, dith(0, 0, r * 7 / 4 + 20, g * 7 / 4 + 20, b * 7 / 4 + 20)); vline(x, y, y + h - 1, dith(0, 0, r * 3 / 2 + 14, g * 3 / 2 + 14, b * 3 / 2 + 14));
    hline(x, x + w - 1, y + h - 1, dith(1, 1, r / 2, g / 2, b / 2)); vline(x + w - 1, y, y + h - 1, dith(1, 1, r / 2, g / 2, b / 2));
}
static void can(int x, int y, int r, int cr, int cg, int cb)            /* an electrolytic from above: sleeve, aluminium top, vent cross */
{
    int i, q = r * 6 / 10;
    ball(x + 4, y + 4, r, 44, 28, 14, 0);
    ball(x, y, r, cr, cg, cb, 60);
    for (i = -q / 2; i <= q / 2; i++) { px(x + r - 2, y + i, 210, 210, 200); px(x + r - 3, y + i, 210, 210, 200); }   /* minus stripe */
    ball(x, y, r - (r > 12 ? 4 : 3), 172, 176, 180, 44);
    line(x - q, y, x + q, y, GRAY(7)); line(x, y - q, x, y + q, GRAY(7)); line(x - q, y + 1, x + q, y + 1, GRAY(20)); line(x + 1, y - q, x + 1, y + q, GRAY(20));
}
static void resistor(int x, int y, int w, int r, int g, int b, int b1, int b2, int b3)
{
    int i, j; static const int sh[9] = { 80, 116, 142, 152, 140, 124, 106, 88, 66 };
    hline(x - w / 2 - 8, x + w / 2 + 8, y, GRAY(17)); hline(x - w / 2 - 8, x + w / 2 + 8, y + 1, GRAY(9));
    for (j = 0; j < 9; j++) for (i = -w / 2; i <= w / 2; i++) {
        int k = i + w / 2, cr = r, cg = g, cb = b, c = k > 4 && k < 8 ? b1 : k > 10 && k < 14 ? b2 : k > 16 && k < 20 ? b3 : k > w - 6 && k < w - 2 ? 0xC8A030 : -1;
        if (c >= 0) { cr = c >> 16; cg = (c >> 8) & 255; cb = c & 255; }
        px(x + i, y - 4 + j, cr * sh[j] >> 7, cg * sh[j] >> 7, cb * sh[j] >> 7);
    }
}
static void sink(int x, int y, int w, int h)                            /* finned aluminium */
{
    int i, j;
    dfill(x + 5, y + 5, w, h, 40, 26, 12, 36, 22, 10);
    for (i = 0; i < w; i++) { static const int f[6] = { 205, 170, 120, 62, 54, 92 }; int v = f[i % 6]; for (j = 0; j < h; j++) px(x + i, y + j, v - j / 3, v - j / 3, v + 6 - j / 3); }
    box(x, y, w, h, GRAY(6));
}
static void to3(int x, int y)                                           /* a power transistor in a metal can */
{
    int i; for (i = -10; i <= 10; i++) { int w = 24 - (i < 0 ? -i : i) * 3 / 2; hline(x - w, x + w, y + i, i < -6 ? GRAY(17) : GRAY(12)); }
    disc(x - 18, y, 2, GRAY(3)); disc(x + 18, y, 2, GRAY(3)); ball(x + 1, y + 1, 12, 60, 60, 64, 0); ball(x, y, 11, 168, 170, 176, 62);
}
static void small_q(int x, int y) { slab(x - 10, y - 6, 20, 13, 40, 40, 44); fill(x - 10, y - 9, 20, 3, GRAY(16)); hline(x - 10, x + 9, y - 9, GRAY(21)); disc(x, y - 7, 1, GRAY(4)); }
static void chip(int x, int y, int w, int h)
{
    int i; for (i = 0; i < w - 4; i += 6) { fill(x - w / 2 + 3 + i, y - h / 2 - 4, 3, h + 8, GRAY(18)); }
    slab(x - w / 2, y - h / 2, w, h, 38, 38, 42); disc(x - w / 2 + 4, y, 2, GRAY(2));
}
static void legend(int x, int y, const char *s) { text8(x + 1, y + 1, s, rgbc(51, 51, 0)); text8(x, y, s, GRAY(21)); }
static void track(int a, int b)                                         /* copper under the board, seen faintly through it */
{
    int x0 = nd[a].x, y0 = nd[a].y, x1 = nd[b].x, y1 = nd[b].y, i, j, t;
    if (x0 > x1) { t = x0; x0 = x1; x1 = t; t = y0; y0 = y1; y1 = t; }
    for (j = -2; j <= 2; j++) { for (i = x0; i <= x1; i++) px(i, y0 + j, 102, 70, 30); for (i = y0 < y1 ? y0 : y1; i <= (y0 < y1 ? y1 : y0); i++) px(x1 + j, i, 102, 70, 30); }
}
static void fuse_draw(void)
{
    int x = nd[P_F1].x, y = nd[P_F1].y, i, j;
    slab(x - 21, y - 7, 42, 15, 60, 60, 66);
    for (j = -4; j <= 4; j++) for (i = -10; i <= 10; i++) { int v = 190 - j * j * 5; if (bad[P_F1]) v = v * (i > -5 && i < 5 ? 2 : 5) / 8; px(x + i, y + j, v, v, v); }
    fill(x - 18, y - 5, 8, 11, GRAY(18)); fill(x + 10, y - 5, 8, 11, GRAY(18)); vline(x - 11, y - 5, y + 5, GRAY(8)); vline(x + 10, y - 5, y + 5, GRAY(8));
    if (bad[P_F1]) { line(x - 10, y, x - 6, y + 2, GRAY(4)); line(x + 6, y + 2, x + 10, y, GRAY(4)); } else hline(x - 10, x + 10, y, GRAY(5));
}
static void board(void)
{
    static const u8 tr[][2] = { { P_F1, P_T1 }, { P_T1, P_BR }, { P_BR, N_TP1 }, { P_C1, N_TP1 }, { N_TP1, P_Q1 }, { P_Q1, P_R2 }, { P_R2, N_TP2 }, { P_C3, P_R2 }, { P_IC1, N_TP3 }, { P_IC2, N_TP4 }, { N_TP4, P_Q3 }, { P_Q3, P_T2 }, { P_T2, N_TP5 },
        { N_TP5, P_Q4 }, { P_Q4, N_TP6 }, { N_TP6, P_T3 }, { P_C8, P_Q4 }, { P_T3, N_TP7 }, { P_R12, N_TP8 }, { N_TP8, P_IC3 }, { P_IC3, P_C12 }, { P_IC3, N_TP9 }, { N_TP9, P_C13 } };
    int i, j, x, y;
    dfill(4, 24, 440, 310, 70, 74, 84, 40, 42, 50);                      /* steel chassis */
    for (y = 28; y < 330; y++) for (x = 8; x < 440; x++) {               /* phenolic paper board: brown, with a grain */
        int n = ((x * 7 + (y / 2) * 131) * 31 >> 4) & 15, s = (x + y) / 14;
        if (y > 231 && x > 210) px(x, y, 34 + n / 2, 84 - s / 3 + n, 52);  /* the neck board is a separate, green one */
        else px(x, y, 158 - s + n, 104 - s + n, 52 - s / 2 + n / 2);
    }
    hline(8, 439, 28, rgbc(204, 153, 102)); hline(210, 439, 231, GRAY(2)); vline(210, 231, 329, GRAY(2));
    for (i = 0; i < (int)(sizeof tr / 2); i++) track(tr[i][0], tr[i][1]);
    for (i = 0; i < 7; i++) line(196 + i * 3, 226, 222 + i * 3, 240, i & 1 ? rgbc(204, 51, 51) : i & 2 ? rgbc(255, 204, 51) : GRAY(16));   /* ribbon to the neck board */
    for (i = 0; i < NBLK; i++) {                                         /* printed outlines */
        const Blk *b = &blk[i];
        for (x = b->x; x < b->x + b->w; x++) if ((x / 5) & 1) { pset(x, b->y, GRAY(18)); pset(x, b->y + b->h - 1, GRAY(18)); }
        for (y = b->y; y < b->y + b->h; y++) if ((y / 5) & 1) { pset(b->x, y, GRAY(18)); pset(b->x + b->w - 1, y, GRAY(18)); }
        legend(b->x + 6, b->y + 4, b->name);
    }
    /* mains */
    fuse_draw(); legend(30, 74, "F1");
    slab(48, 78, 60, 44, 96, 98, 104); for (i = 0; i < 60; i += 2) vline(48 + i, 79, 120, GRAY(7 + (i & 2))); slab(60, 84, 36, 32, 176, 120, 50);
    for (i = 0; i < 32; i += 3) hline(61, 94, 85 + i, dith(i, i, 120, 74, 24)); text8(70, 96, "T1", C_WHITE);
    slab(113, 51, 23, 23, 46, 46, 50); text8(116, 54, "~", GRAY(20)); text8(125, 54, "+", GRAY(20)); text8(116, 64, "-", GRAY(20)); text8(125, 64, "~", GRAY(20)); legend(142, 54, "BR1");
    can(164, 98, 24, 40, 64, 130); legend(192, 110, "C1");
    /* regulator */
    sink(238, 64, 64, 46); to3(270, 87); legend(262, 114, "Q1");
    slab(313, 51, 50, 15, 196, 190, 176); text8(318, 55, "270R", GRAY(4)); legend(334, 70, "R2");
    can(330, 98, 13, 30, 90, 70); legend(322, 114, "C3");
    sink(363, 88, 28, 14); slab(366, 98, 22, 10, 40, 40, 44); legend(366, 114, "IC1");
    /* line oscillator and driver */
    chip(52, 184, 50, 18); text8(38, 180, "IC2", GRAY(18)); resistor(40, 212, 24, 200, 170, 120, 0xC02020, 0x8020A0, 0xE07020); can(78, 212, 7, 60, 60, 66);
    small_q(100, 200); legend(92, 212, "Q3");
    slab(127, 162, 38, 36, 70, 72, 80); slab(133, 167, 26, 26, 188, 150, 60); for (i = 0; i < 26; i += 3) hline(134, 157, 168 + i, dith(i, 1, 130, 90, 30)); legend(136, 202, "T2");
    /* line output */
    sink(212, 164, 66, 50); to3(244, 190); legend(236, 218, "Q4");
    slab(290, 196, 25, 16, 150, 74, 30); text8(294, 200, "C8", GRAY(20));
    slab(330, 152, 62, 62, 56, 56, 62); ball(364, 187, 28, 40, 24, 12, 0); ball(360, 183, 27, 150, 60, 34, 70);
    for (i = 0; i < 3; i++) circle(360, 183, 22 - i * 5, dith(i, i, 110, 40, 22)); ball(360, 183, 7, 74, 74, 80, 50); legend(334, 218, "T3 FLYBACK");
    for (i = -2; i <= 2; i++) { line(382, 166 + i, 404, 156 + i, i < 0 ? rgbc(255, 102, 102) : rgbc(204, 0, 0)); line(404, 156 + i, 438, 158 + i, i < 0 ? rgbc(255, 102, 102) : rgbc(204, 0, 0)); }   /* the anode lead */
    ball(420, 158, 9, 60, 20, 20, 60); text8(417, 154, "!", C_SEL); legend(394, 172, "ANODE");
    /* field */
    resistor(40, 264, 24, 110, 160, 190, 0xC02020, 0xC02020, 0xC8A030); legend(28, 274, "R12");
    sink(104, 268, 56, 16); chip(132, 294, 48, 16); text8(120, 290, "IC3", GRAY(18)); can(62, 304, 11, 40, 64, 130); legend(26, 304, "C12"); can(184, 300, 14, 40, 64, 130); legend(172, 316, "C13");
    /* neck board */
    for (i = 0; i < 3; i++) { static const int cc[3] = { 0xE03030, 0x30D040, 0x4070FF }; small_q(246 + i * 52, 270); legend(238 + i * 52, 280, i == 0 ? "Q6" : i == 1 ? "Q7" : "Q8");
        fill(226 + i * 52, 262, 5, 26, rgbc(cc[i] >> 16, (cc[i] >> 8) & 255, cc[i] & 255)); }
    ball(406, 270, 23, 24, 24, 26, 0); ball(404, 268, 22, 200, 192, 170, 40); ball(404, 268, 8, 40, 40, 40, 30); for (i = 0; i < 9; i++) disc(404 + COS(i * 28) * 15 / 127, 268 + SIN(i * 28) * 15 / 127, 2, GRAY(4));
    /* test points */
    for (i = 0; i < NTP; i++) { x = nd[i].x; y = nd[i].y; disc(x + 1, y + 1, 6, rgbc(51, 51, 0)); ball(x, y, 5, 222, 176, 60, 50); disc(x, y, 2, i == N_TP6 ? C_LEDR : GRAY(2));
        j = (int)strlen(nd[i].tag) * 4; legend(i == N_TP5 ? x - 34 : i == N_TP7 ? x - 30 : x - j, i == N_TP5 || i == N_TP7 ? y - 3 : y + 8, nd[i].tag); }
    if (lvl_ == 0) { const Blk *b = &blk[nd[fl[fn].part].blk]; for (i = 0; i < 2; i++) box(b->x - 1 + i, b->y - 1 + i, b->w + 2 - 2 * i, b->h + 2 - 2 * i, C_AMBER); fill(b->x + b->w - 28, b->y + 1, 26, 11, C_AMBER); text8(b->x + b->w - 24, b->y + 3, "ED", C_BLACK); }
}

/* ---------------- the customer's picture, live ---------------- */
static void card_make(void)                                              /* drawn once into the back buffer as colour numbers, then taken away */
{
    int i, x, y, r; static const u8 rgb[11][3] = { { 0, 0, 0 }, { 70, 72, 78 }, { 150, 150, 150 }, { 255, 255, 255 }, { 240, 230, 40 }, { 40, 220, 230 }, { 40, 210, 60 }, { 220, 50, 210 }, { 225, 40, 30 }, { 50, 60, 230 }, { 34, 36, 42 } };
    static const u8 bars[8] = { 3, 4, 5, 6, 7, 8, 9, 0 };
    fill(0, 0, PW, PH, 1);
    for (x = 0; x < PW; x += 19) vline(x, 0, PH - 1, 2);
    for (y = 0; y < PH; y += 13) hline(0, PW - 1, y, 2);
    for (i = 0; i < 8; i++) fill(i * 19, 39, 19, 26, bars[i]);
    fill(28, 68, 96, 10, 0); for (i = 0; i < 5; i++) { static const u8 st[5] = { 0, 10, 1, 2, 3 }; fill(28 + i * 19, 68, 19, 10, st[i]); }
    circle(PW / 2, PH / 2, 48, 3); circle(PW / 2, PH / 2, 47, 3); fill(26, 20, 100, 13, 0); text8(28, 23, "CHARGEMASTER", 3); fill(44, 82, 64, 11, 0); text8(48, 84, "GOOD DAY", 4);
    for (y = 0; y < PH; y++) memcpy(card[y], back + (u32)y * SW, PW);
    for (r = 0; r < 2; r++) for (i = 0; i < 11; i++) for (x = 0; x < 8; x++) dith16(r ? 0 : rgb[i][0] * (x + 1) / 8, rgb[i][1] * (x + 1) / 8, rgb[i][2] * (x + 1) / 8, shade[r][i][x]);
}
static void set_case(void)
{
    dfill(452, 26, 180, 128, 204, 192, 164, 128, 116, 92); bevel(452, 26, 180, 128, C_BEIGE0 + 6, C_BEIGE0);
    fill(PX - 6, PY - 5, PW + 12, PH + 10, GRAY(3)); bevel(PX - 6, PY - 5, PW + 12, PH + 10, GRAY(1), C_BEIGE0 + 5);
    text8(460, 144, "CHARGEMASTER", GRAY(5)); text8(566, 144, "MAINS", GRAY(5));
}
static void picture(u32 now)
{
    int y, x, ramp = 7, run = line_runs(), nored = bad[P_Q6] != 0, ph = (int)(now / 24);
    disc(620, 147, 3, power ? (bad[P_F1] ? rgbc(102, 0, 0) : C_LEDR) : rgbc(51, 0, 0));
    if (run && now - t_power < 900) ramp = (int)(now - t_power) / 128;     /* the tube warms up; quicker than life */
    for (y = 0; y < PH; y++) {
        int d = y < PH - 1 - y ? y : PH - 1 - y, ins = d < 6 ? (6 - d) * (6 - d) / 6 + 1 : 0, sy = y, lv = ramp, off = 0, sc = 256, sxf, sl;
        u8 *p = back + (u32)(PY + y) * SW + PX; const u8 *src;
        hline(PX, PX + PW - 1, PY + y, C_BLACK);
        if (!run) { sl = 26 - y / 6; for (x = ins; x < PW - ins; x++) p[x] = (u8)dith(PX + x, PY + y, sl / 2, sl * 2 / 3, sl * 2 / 3); 
            if (y > 8 && y < 34) for (x = 14 + y / 4; x < 40 + y / 4; x++) p[x] = (u8)dith(x, y, 34, 42, 48);    /* a window, mirrored in dark glass */
            continue; }
        if (bad[P_R12] || bad[P_IC3]) { d = y - PH / 2; if (d < 0) d = -d; if (d > 7) continue; for (x = ins; x < PW - ins; x++) p[x] = (u8)(d < 2 ? C_WHITE : dith(x, y, 120 / d, 140 / d, 150 / d)); continue; }
        if (bad[P_C12]) { if (y < 22) { sy = 44 - y - y / 3; lv = ramp; if (y % 6 == 2) { for (x = ins; x < PW - ins; x++) p[x] = shade[0][3][lv < 0 ? 0 : lv][(((PY + y) & 3) << 2) | ((PX + x) & 3)]; continue; } } }
        if (bad[P_C1]) { int w = SIN(y * 512 / PH + ph); off = w * 5 / 127; sc = 296 + w * 12 / 127; lv = ramp - (w > 40 ? (w - 40) / 22 : 0); }
        if (bad[P_Q1]) { int b = SIN(ph) * 16 / 127; sc = 336 - b; sy = PH / 2 + (y - PH / 2) * (330 - b) / 256; lv = 3 - (b > 6); if (lv > ramp) lv = ramp; }
        if (sy < 0 || sy >= PH) continue;
        if (lv < 0) lv = 0;
        src = card[sy]; sxf = (PW / 2 << 8) - (PW / 2 + off) * sc;
        for (x = 0; x < PW; x++, sxf += sc) { int s = sxf >> 8; if (x >= ins && x < PW - ins && s >= 0 && s < PW) p[x] = shade[nored][src[s]][lv][(((PY + y) & 3) << 2) | ((PX + x) & 3)]; }
    }
}

/* ---------------- instruments ---------------- */
static void seg7(int x, int y, int c)                                    /* one LED digit, 14 x 24 */
{
    static const u8 m[13] = { 0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F, 0x40, 0x38, 0x00 }; int i, on;
    static const u8 s[7][4] = { { 2, 0, 10, 3 }, { 11, 2, 3, 9 }, { 11, 13, 3, 9 }, { 2, 21, 10, 3 }, { 0, 13, 3, 9 }, { 0, 2, 3, 9 }, { 2, 11, 10, 3 } };
    for (i = 0; i < 7; i++) { on = m[c] >> i & 1; fill(x + s[i][0], y + s[i][1], s[i][2], s[i][3], on ? C_LEDR : rgbc(51, 0, 0)); }
}
static void digits(int x, int y, int v, int blank)                       /* v in tenths; -1 = open line */
{
    int d[4], i, neg = 0; char t[12];
    if (blank) { for (i = 0; i < 5; i++) seg7(x + i * 19, y, 10); return; }
    if (v == -1) { seg7(x, y, 12); seg7(x + 19, y, 12); seg7(x + 38, y, 0); seg7(x + 57, y, 11); seg7(x + 76, y, 12); return; }
    if (v < 0) { neg = 1; v = -v; }
    sprintf(t, "%4d", v / 10);
    for (i = 0; i < 4; i++) d[i] = t[i] == ' ' ? 12 : t[i] - '0';
    if (neg) d[2] = 10;
    for (i = 0; i < 4; i++) seg7(x + i * 19, y, d[i]);
    fill(x + 72, y + 21, 3, 3, C_LEDR); seg7(x + 77, y, v % 10);
}
static void instrument_case(void)
{
    int i;
    dfill(IX, IY, IW, IH, 62, 70, 92, 30, 34, 48); bevel(IX, IY, IW, IH, C_PANELH, C_PANELL);
    if (tool == 0) {
        fill(IX + 10, IY + 10, 160, 90, rgbc(255, 255, 204)); dfill(IX + 10, IY + 10, 160, 90, 246, 240, 214, 214, 204, 170); box(IX + 9, IY + 9, 162, 92, C_BLACK);
        for (i = 0; i <= 20; i++) { int a = 156 + i * 72 / 20, r = i % 5 ? 74 : 69; line(IX + 90 + COS(a) * r / 127, IY + 104 + SIN(a) * r / 127, IX + 90 + COS(a) * 80 / 127, IY + 104 + SIN(a) * 80 / 127, i > 17 && 0 ? C_LEDR : GRAY(2)); }
        text8(IX + 76, IY + 52, "V  R", GRAY(6)); fill(IX + 10, IY + 106, 160, 34, rgbc(0, 0, 0)); box(IX + 9, IY + 105, 162, 36, C_PANELL);
    } else {
        fill(IX + 9, IY + 9, 162, 114, C_BLACK); dfill(IX + 10, IY + 10, 160, 112, 6, 34, 20, 2, 18, 12);
        for (i = 0; i <= 10; i++) vline(IX + 10 + i * 16 - (i == 10), IY + 10, IY + 121, rgbc(0, 51, 51)); for (i = 0; i <= 8; i++) hline(IX + 10, IX + 169, IY + 10 + i * 14 - (i == 8), rgbc(0, 51, 51));
        for (i = 0; i < 80; i++) { pset(IX + 10 + i * 2, IY + 66, rgbc(51, 102, 102)); if (i < 56) pset(IX + 90, IY + 10 + i * 2, rgbc(51, 102, 102)); }
    }
}
static int wave(int w, int p)                                            /* one period, p = 0..255; -128..127 */
{
    static const u8 bits[3] = { 0x33, 0x0F, 0x55 }; int q;
    p &= 255;
    switch (w) {
    case W_RIP: return p < 56 ? SIN(p * 128 / 56 - 64) : 127 - (p - 56) * 255 / 200;
    case W_SQ: return p < 128 ? 110 + (p < 6 ? 16 : 0) : -110;
    case W_BASE: return p < 140 ? 70 - p / 6 : p < 156 ? -128 : p < 236 ? -128 + (p - 156) * 80 / 80 : -40;
    case W_FLY: return p < 48 ? -110 + SIN(p * 128 / 48) * 237 / 127 : -110;
    case W_FLD: return p < 14 ? 127 : -10 - (p - 14) * 118 / 242;
    case W_FLDB: return p < 44 ? 127 - (p > 30 ? (p - 30) * 6 : 0) : 44 - (p - 44) * 172 / 212;
    default: if (p < 44) return 127; q = (p - 44) * 8 / 212; return (bits[w - W_VR] >> q & 1) ? -120 : 96;   /* bright is LOW at a cathode */
    }
}
static void trace(const Rd *r, int perdiv, int ph, int dim)
{
    int x, y, py = 0, k = r->w <= W_RIP ? 38 : r->w == W_FLD || r->w == W_FLDB ? 48 : 50;
    for (x = 0; x < 160; x++) {
        int v = wave(r->w, x * k * 16 / 160 + ph);
        y = IY + 66 - (r->pp * 14 / perdiv) * v / 255;
        if (y < IY + 11) y = IY + 11;
        if (y > IY + 120) y = IY + 120;
        if (x) {
            if (dim) { if (x & 1) line(IX + 9 + x, py, IX + 10 + x, y, rgbc(0, 102, 51)); }
            else { line(IX + 9 + x, py, IX + 10 + x, y, rgbc(153, 255, 153)); addrgb(IX + 10 + x, y - 1, 0, 150, 40); addrgb(IX + 10 + x, y + 1, 0, 150, 40); addrgb(IX + 10 + x, y - 2, 0, 60, 20); addrgb(IX + 10 + x, y + 2, 0, 60, 20); }
        }
        py = y;
    }
}
static void tline(int row, const char *s, int c) { text8(IX + 10, IY + 148 + row * 12, s, c); }
static void volts(char *o, int v) { const char *s = v < 0 ? "-" : ""; if (v < 0) v = -v; if (v >= 1000 || v % 10 == 0) sprintf(o, "%s%d V", s, v / 10); else sprintf(o, "%s%d.%d V", s, v / 10, v % 10); }
/* one frame of the instrument; reads what the cursor is on */
static void instrument(u32 now)
{
    char t[60], u[20]; Rd r; int target = 0;
    if (tool == 0) {
        const char *unit = "", *note = ""; int v = 0, wrong = 0, blank = 1;
        if (meter_on && cur != N_HV) {
            if (!power) { v = ohm_read(cur, &unit, &note, &wrong); blank = 0; target = v < 0 ? 0 : !strcmp(unit, "kohm") ? 200 : v > 1000 ? 420 : 1000 - v / 2; }
            else if (cur < NTP && cur != N_TP6) { static const int rg[6] = { 30, 100, 300, 1000, 3000, 10000 }; int i = 0, a; tp_read(cur, &r); v = r.dc; blank = 0; unit = cur == N_TP13 ? "V AC" : "V DC"; a = v < 0 ? 0 : v; while (i < 5 && good[cur].dc > rg[i]) i++; target = a * 1000 / rg[i]; if (target > 1000) target = 1000; }
        }
        needle_v += (target - needle) / 4; needle_v = needle_v * 5 / 8; needle += needle_v;
        { int a = 156 + needle * 72 / 1000, i; for (i = 0; i < 2; i++) line(IX + 90 + i + COS(a) * 14 / 127, IY + 99, IX + 90 + i + COS(a) * 76 / 127, IY + 104 + SIN(a) * 76 / 127, i ? rgbc(153, 0, 0) : rgbc(204, 0, 0)); }
        disc(IX + 90, IY + 100, 5, GRAY(3)); fill(IX + 78, IY + 101, 26, 4, C_PANEL);
        digits(IX + 16, IY + 111, v, blank); text8(IX + 114, IY + 119, unit, C_LEDR);
        sprintf(t, "METER    %s", power ? "VOLTS" : "OHMS"); tline(0, t, C_WHITE);
        if (!meter_on) tline(1, "M puts it to work", GRAY(16));
        else if (blank) { tline(1, cur == N_TP6 || cur == N_HV ? "KEPT WELL AWAY" : "NEEDS POWER OFF", C_LEDR); tline(2, cur == N_TP6 ? "scope and 100:1 probe" : cur == N_HV ? "needs an HV probe" : "or a test point (TP)", GRAY(16)); }
        else {
            sprintf(t, "%s%s", nd[cur].tag, !power ? cur < NTP ? " to chassis" : " across it" : " to chassis"); tline(1, t, C_AMBER);
            if (lvl_ == 0 && power) { sprintf(t, "SHEET %s", sheet_v[cur]); tline(2, t, C_SEL); }
            if (lvl_ == 0 && !power) { int g = om[cur].good; if (g < 0) strcpy(t, "GOOD open"); else if (g % 10) sprintf(t, "GOOD %d.%d %s", g / 10, g % 10, om[cur].unit); else sprintf(t, "GOOD %d %s", g / 10, om[cur].unit);
                tline(2, t, C_SEL); }
        }
    } else {
        static const int vd[13] = { 5, 10, 20, 50, 100, 200, 500, 1000, 2000, 5000, 10000, 20000, 50000 }; int i = 0, m;
        tline(0, "OSCILLOSCOPE", C_WHITE);
        if (cur >= NTP) { hline(IX + 10, IX + 169, IY + 66, rgbc(102, 255, 102)); tline(1, "Probe on a test point", GRAY(16)); tline(2, "(TP), not on a part.", GRAY(16)); return; }
        tp_read(cur, &r); m = r.pp > good[cur].pp ? r.pp : good[cur].pp; while (i < 12 && vd[i] * 6 < m) i++;
        if (lvl_ < 2) trace(&good[cur], vd[i], 0, 1);
        trace(&r, vd[i], (int)(now / 90) & 3, 0);
        volts(u, vd[i]); sprintf(t, "%s %s/DIV", nd[cur].tag, u); tline(1, t, C_AMBER);
        tline(2, r.w == W_RIP ? "2 ms/DIV" : r.w == W_FLD || r.w == W_FLDB ? "5 ms/DIV" : "20 us/DIV", C_AMBER);
        volts(u, r.pp); sprintf(t, "%s peak-peak", u); tline(3, t, C_WHITE);
        if (lvl_ == 0) { volts(u, good[cur].pp); sprintf(t, "GOOD %s", u); tline(4, t, C_SEL); } else if (lvl_ == 1) tline(4, "dim: a good set", GRAY(13));
        if (cur == N_TP6) tline(5, "100:1 PROBE", C_LEDR);
    }
}

/* ---------------- words ---------------- */
static int wrap(int x, int y, int w, int dy, int maxl, const char *s, int c)   /* returns the lines used */
{
    char t[82]; int n = 0, i, k;
    while (*s && n < maxl) {
        for (i = 0, k = -1; s[i] && i <= w; i++) if (s[i] == ' ') k = i;
        if (!s[i] && i <= w) k = i;
        if (k < 1) k = i > w ? w : i;
        memcpy(t, s, k); t[k] = 0; text8(x, y + n * dy, t, c); n++; s += k; while (*s == ' ') s++;
    }
    return n;
}
static void status(void)
{
    char t[80];
    fill(4, 336, 440, 50, C_INK); box(4, 336, 440, 50, C_PANELH);
    text8(12, 341, fl[fn].name, C_AMBER); wrap(12, 352, 52, 10, 2, fl[fn].line[0], GRAY(18));
    sprintf(t, "PARTS $%d.%02d  TIME %d:%02d  HINTS %d  SLIPS %d", cost / 100, cost % 100, mins / 60, mins % 60, hints, slips); text8(12, 375, t, C_WHITE);
}
static void words(void)
{
    char t[90];
    fill(4, 390, 632, 88, C_INK); box(4, 390, 632, 88, C_AMBER);
    sprintf(t, "%s  %s", nd[cur].tag, nd[cur].what); text8(12, 395, t, C_SEL);
    if (cur >= P_F1) { sprintf(t, "$%d.%02d", nd[cur].cents / 100, nd[cur].cents % 100); text8(624 - (int)strlen(t) * 8, 395, t, GRAY(16)); }
    wrap(12, 410, 76, 11, 3, msg, msgcol);
    hline(5, 634, 447, C_PANELH);
    text8(12, 452, "ARROWS move   M meter   O scope   P mains switch   C discharge the tube", GRAY(19));
    text8(12, 464, lvl_ < 2 ? "R replace     S solder  H hint    TAB service sheet   ESC give up" : "R replace     S solder  TAB service sheet   ESC give up", GRAY(19));
}
static void cursor(u32 now)
{
    const Node *n = &nd[cur]; int c = (now / 200) & 1 ? C_SEL : C_WHITE, x0 = n->x - n->rx - 3, y0 = n->y - n->ry - 3, x1 = n->x + n->rx + 3, y1 = n->y + n->ry + 3, i;
    for (i = 0; i < 2; i++) { hline(x0, x0 + 7, y0 + i, c); hline(x1 - 7, x1, y0 + i, c); hline(x0, x0 + 7, y1 - i, c); hline(x1 - 7, x1, y1 - i, c); vline(x0 + i, y0, y0 + 7, c); vline(x1 - i, y0, y0 + 7, c); vline(x0 + i, y1 - 7, y1, c); vline(x1 - i, y1 - 7, y1, c); }
}
static void restore(int x, int y, int w, int h) { int j; if (!base) return; for (j = 0; j < h; j++) memcpy(back + (u32)(y + j) * SW + x, base + (u32)(y + j) * SW + x, w); }
static void keep(int x, int y, int w, int h) { int j; if (!base) return; for (j = 0; j < h; j++) memcpy(base + (u32)(y + j) * SW + x, back + (u32)(y + j) * SW + x, w); }
static void scene(void)                                                  /* the whole bench, into the copy */
{
    unclip(); fill(0, 0, SW, SH, C_BLACK); if (!card[0][3] && !card[1][0]) { card_make(); fill(0, 0, PW, PH, C_BLACK); }
    dfill(0, 0, SW, SH, 26, 28, 36, 12, 12, 18); dfill(0, 0, SW, 22, 44, 52, 80, 24, 28, 44);
    text8(12, 7, "FAULT FINDING", C_AMBER); text8(136, 7, "look, power, B+, drive, output: divide the set in half", GRAY(17)); text8(600, 7, lvl_ == 0 ? "EASY" : lvl_ == 1 ? "MID" : "HARD", GRAY(13));
    board(); set_case(); instrument_case(); keep(0, 0, SW, SH);
}
static void frame(int all)
{
    u32 now = ms_now(); const Node *n = &nd[lastcur];
    restore(n->x - n->rx - 3, n->y - n->ry - 3, 2 * n->rx + 7, 2 * n->ry + 7);
    restore(IX, IY, IW, IH);
    picture(now); instrument(now); cursor(now); lastcur = cur;
    if (all) { status(); words(); }
    vid_vsync(); vid_present();
}
static void flash(int r, int g, int b)                                   /* a comic jolt or a bang: two lit frames */
{
    int i, x, y;
    for (i = 0; i < 2; i++) { for (y = i; y < SH; y += 2) hline(0, SW - 1, y, rgbc(r, g, b)); vid_present(); for (x = 0; x < 4; x++) vid_vsync(); }
    if (base) memcpy(back, base, (u32)SW * SH); 
    frame(1);
}

/* ---------------- the service sheet and the last page ---------------- */
static void blueprint(const char *title)
{
    int x, y, c = rgbc(204, 230, 255);
    unclip(); fill(0, 0, SW, SH, rgbc(0, 51, 102));
    for (x = 0; x < SW; x += 16) for (y = 0; y < SH; y += 16) { hline(x, x + 1, y, rgbc(51, 102, 153)); pset(x, y + 1, rgbc(51, 102, 153)); }
    box(10, 10, SW - 20, SH - 20, c); box(13, 13, SW - 26, SH - 26, c); textbig(28, 22, title, C_WHITE, 2); hline(28, SW - 29, 58, c);
}
static void arrow(int x0, int y0, int x1, int y1)
{
    int c = rgbc(204, 230, 255), i; line(x0, y0, x1, y1, c);
    for (i = 1; i < 6; i++) { if (y0 == y1) vline(x1 - (x1 > x0 ? i : -i), y1 - i / 2, y1 + i / 2, c); else hline(x1 - i / 2, x1 + i / 2, y1 - (y1 > y0 ? i : -i), c); }
}
static void bbox(int x, int y, int w, const char *a, const char *b, const char *p)
{ fill(x, y, w, 52, rgbc(0, 51, 153)); box(x, y, w, 52, C_WHITE); text8(x + 6, y + 8, a, C_WHITE); text8(x + 6, y + 20, b, C_WHITE); text8(x + 6, y + 37, p, rgbc(153, 204, 255)); }
static void vlabel(int x, int y, int tp) { text8(x, y, nd[tp].tag, C_SEL); if (lvl_ < 2) text8(x, y + 11, sheet_v[tp], C_WHITE); }
static void wait_key(const char *shot) { int k; vid_vsync(); vid_present(); for (;;) { k = key_get(); if (!k) { vid_vsync(); continue; } if (k == K_F12) vid_shot(shot); else if (k == K_ENTER || k == K_ESC || k == K_TAB || k == ' ') return; } }
static void sheet(void)
{
    blueprint("SERVICE SHEET");
    text8(300, 30, "CHARGEMASTER colour chassis, 115 V 60 Hz", rgbc(204, 230, 255));
    bbox(28, 84, 128, "MAINS AND", "RECTIFIER", "F1 T1 BR1 C1"); arrow(156, 110, 256, 110); vlabel(168, 118, N_TP1);
    bbox(256, 84, 128, "B+", "REGULATOR", "Q1 R2 C3 IC1"); arrow(384, 110, 484, 110); vlabel(396, 118, N_TP2);
    bbox(484, 84, 128, "LINE OUTPUT", "AND FLYBACK", "Q4 C8 T3"); arrow(300, 136, 300, 196); vlabel(308, 156, N_TP3);
    bbox(256, 196, 128, "LINE OSCILLATOR", "AND DRIVER", "IC2 Q3 T2"); line(384, 222, 510, 222, rgbc(204, 230, 255)); arrow(510, 222, 510, 136); vlabel(392, 196, N_TP4); vlabel(392, 230, N_TP5);
    vlabel(520, 146, N_TP6); line(594, 136, 594, 284, rgbc(204, 230, 255)); vlabel(530, 190, N_TP7); vlabel(530, 252, N_TP13);
    line(594, 284, 104, 284, rgbc(204, 230, 255)); arrow(104, 284, 104, 312); arrow(320, 284, 320, 312); arrow(540, 284, 540, 312); vlabel(112, 262, N_TP8);
    bbox(28, 312, 160, "FIELD OUTPUT", "60 Hz to the yoke", "R12 IC3 C12 C13"); vlabel(28, 372, N_TP9);
    bbox(236, 312, 168, "VIDEO, NECK BOARD", "red, green, blue", "Q6 Q7 Q8"); text8(236, 372, "TP10 TP11 TP12", C_SEL); if (lvl_ < 2) text8(236, 383, sheet_v[N_TP10], C_WHITE);
    bbox(452, 312, 160, "TUBE", "anode 25 kV", "HV probe only"); text8(452, 372, "Holds its charge for", rgbc(255, 204, 153)); text8(452, 383, "days. Discharge it (C).", rgbc(255, 204, 153));
    text8(28, 404, "Look first. Then power, B+, drive, output. Each reading should cut the set in half:", C_WHITE);
    text8(28, 417, "a good one clears all that comes before it, a bad one clears all that comes after.", C_WHITE);
    text8(28, 432, lvl_ < 2 ? "Volts: mains on, to chassis. Ohms: mains off, always." : "Somebody has spilt tea on the voltages. Ed says you know them by now.", rgbc(204, 230, 255));
    text8(28, 450, "TAB  back to the bench", C_SEL); wait_key("SHEET.BMP");
}
static void stars_draw(int x, int y, int n)
{
    int i, a, s; for (s = 0; s < 3; s++) for (i = 0; i < 5; i++) for (a = 0; a <= 12; a++) {
        int b = 192 + i * 256 / 5, cx = x + s * 40, lx = cx + COS(b - 25) * 7 * a / (127 * 12) + COS(b + 25) * 7 * (12 - a) / (127 * 12), ly = y + SIN(b - 25) * 7 * a / (127 * 12) + SIN(b + 25) * 7 * (12 - a) / (127 * 12);
        line(lx, ly, cx + COS(b) * 16 / 127, y + SIN(b) * 16 / 127, s < n ? C_AMBER : rgbc(51, 102, 153)); line(cx, y, lx, ly, s < n ? C_AMBER : rgbc(51, 102, 153)); }
}
static void lesson(int stars)
{
    const Fault *f = &fl[fn]; char t[90]; int y, c = rgbc(204, 230, 255);
    blueprint("WHAT IT WAS"); stars_draw(500, 38, stars);
    sprintf(t, "%s:  %s, %s", f->name, nd[f->part].tag, nd[f->part].what); text8(28, 70, t, C_SEL);
    y = 92; text(28, y, "WHAT FAILED", C_AMBER); y += 20; y += wrap(28, y, 72, 13, 6, f->what, C_WHITE) * 13 + 12;
    text(28, y, "WHY IT FAILS", C_AMBER); y += 20; y += wrap(28, y, 72, 13, 6, f->why, C_WHITE) * 13 + 12;
    text(28, y, "HOW THE SYMPTOM POINTED TO IT", C_AMBER); y += 20; y += wrap(28, y, 72, 13, 6, f->how, C_WHITE) * 13 + 14;
    sprintf(t, "Parts $%d.%02d, bench time %d:%02d, hints %d, slips %d.", cost / 100, cost % 100, mins / 60, mins % 60, hints, slips); text8(28, 420, t, c);
    text8(28, 433, stars == 3 ? "Ed looks at the ticket, nods once, and goes back to his tea. That is a medal." : stars == 2 ? "Ed says one slip is how you learn. He says it twice." : "It works, the customer is happy, and the parts drawer is lighter.", c);
    text8(28, 452, "ENTER  give the set back", C_SEL); wait_key("LESSON.BMP");
}

/* ---------------- moves ---------------- */
static int step_to(int from, int dx, int dy)                             /* the nearest thing in that direction */
{
    int i, best = from, bs = 1 << 30, pass;
    for (pass = 0; pass < 2 && best == from; pass++) for (i = 0; i < NN; i++) {
        int ax = nd[i].x - nd[from].x, ay = nd[i].y - nd[from].y, p = ax * dx + ay * dy, q = dx ? ay : ax, s;
        if (q < 0) q = -q;
        if (i == from || p < 4 || (!pass && q > p + 6)) continue;
        s = p + q * 2; if (s < bs) { bs = s; best = i; }
    }
    return best;
}
/* after any change: what does the instrument say, and has it been looked at properly */
static void look(int pressed)
{
    const char *u, *nt; int w; Rd r;
    if (tool == 0 && !meter_on) return;
    if (cur == N_HV) { say("25 000 V. An ordinary meter stops being a meter there, and so do you. If TP7 is right, the high voltage is most likely right too.", C_SEL); return; }
    if (tool == 1) {
        if (cur >= NTP) { if (pressed) say("The scope wants a test point, a brass pin marked TP. Parts are read with the meter, power off.", GRAY(19)); return; }
        if (!power) { say("A flat line. The set is off: P is the mains switch.", GRAY(19)); return; }
        if (cur == N_TP6) say("Ed hands you the 100:1 probe without being asked. An ordinary probe dies at 950 V.", C_SEL);
    } else {
        if (power && cur == N_TP6) { say("950 V peaks, 15 700 times a second. The meter would not survive it. Use the scope (O) with the 100:1 probe, or read the 200 V rail at TP7: it is made from these pulses.", C_SEL); return; }
        if (power && cur >= P_F1) { if (pressed) { mins += 1; say("Ohms on a live set tell you nothing, once, and then the meter tells you nothing for ever. P first.", C_SEL); } return; }
        if (!power) { if (!(seen[cur] & 2)) mins += 1; seen[cur] |= 2; ohm_read(cur, &u, &nt, &w); say(lvl_ == 2 && !w ? "Nothing jumps out." : nt, w ? C_AMBER : rgbc(153, 255, 153)); return; }
    }
    if (!(seen[cur] & 1)) mins += 1;
    seen[cur] |= 1; tp_read(cur, &r);
    if (lvl_ == 2) { if (cur != N_TP6) say("You know what it ought to be.", GRAY(19)); return; }
    w = r.dc - good[cur].dc; if (w < 0) w = -w;
    if (w * 25 > (good[cur].dc < 0 ? 10 : good[cur].dc) || r.w != good[cur].w || r.pp > good[cur].pp * 3 + 5 || r.pp * 2 < good[cur].pp) {
        if (!r.dc && !r.pp) say("Nothing at all. Either this stage is dead or nobody feeds it: look at what comes before.", C_AMBER);
        else say(r.pp > good[cur].pp * 3 + 5 ? tool ? "Far too much ripple. It should be smooth. Where does it come from?" : "Not right, and the needle trembles. Look at it with the scope (O)." : "Not right. Is it bad because of this stage, or because of what feeds it? Look one step back.", C_AMBER);
    } else if (cur != N_TP6) say(tells[cur], rgbc(153, 255, 153));
}
static int replace(void)                                                 /* R; 1 = redraw the board */
{
    const Node *n = &nd[cur]; char t[200];
    if (cur < P_F1) { say(cur == N_HV ? "That is the tube's lead. The tube is good. It is the most expensive thing here, so keep it good." : "A test point is a brass pin. It has never failed anybody. Choose a part.", GRAY(19)); return 0; }
    if (power) { mins += 1; snd_sfx(SFX_BUZZ); say("Ed coughs. The mains is still on. The iron is earthed, the set is not and you are in between. P first.", C_SEL); return 0; }
    if (n->anode && charged) {
        slips++; charged = 0; mins += 3; snd_sfx(SFX_BUZZ); flash(153, 204, 255);
        say("ZZAP. The tube has kept its charge and you have found it. You are fine; your hair needs a minute. The tube is discharged now. Next time: C first.", C_LEDR); return 0; }
    cost += n->cents; mins += n->mins; snd_sfx(SFX_CLICK);
    if (bad[cur] == JOINT_) { bad[cur] = 0; snd_sfx(SFX_OK); say("New part in. The old one tests perfect: it was the joint that had cracked, and you soldered that as well. Now switch on.", rgbc(153, 255, 153)); }
    else if (bad[cur]) { bad[cur] = 0; snd_sfx(SFX_OK);
        sprintf(t, "%s is new. The old one goes in the bin. %s", n->tag, cur == P_F1 ? hot_short() ? "A fuse is a messenger, though. Has anyone read the message?" : "Switch on." : bad[P_F1] ? "The fuse F1 still needs replacing." : "Switch on and look."); say(t, rgbc(153, 255, 153)); }
    else { slips++; sprintf(t, "%s is new now. The old one tests perfect. It goes in the drawer with the others, the one Ed does not talk about.", n->tag); say(t, C_AMBER); }
    return cur == P_F1;
}
static void solder(void)
{
    if (cur < P_F1) { say("Nothing to solder there. Choose a part.", GRAY(19)); return; }
    if (power) { mins += 1; snd_sfx(SFX_BUZZ); say("Not with the mains on. The iron has an opinion about this and so has Ed. P first.", C_SEL); return; }
    if (nd[cur].anode && charged) { replace(); return; }                  /* same hands, same place, same jolt */
    mins += 3; snd_sfx(SFX_CLICK);
    if (bad[cur] == JOINT_) { bad[cur] = 0; snd_sfx(SFX_OK); say("There was a fine grey ring round one pin. A touch of the iron, a little solder, and it shines. No parts needed. Switch on.", rgbc(153, 255, 153)); }
    else say("The joints were good. Now they are good and shiny.", GRAY(19));
}
static void hint(void)
{
    const Fault *f = &fl[fn]; int i;
    if (lvl_ == 2) { say("Ed is out buying tea. No hints on this one.", GRAY(19)); return; }
    hints++; mins += 1;
    if (!power && !f->h[0].off && !seen[f->h[0].node] ) { say("Start with your eyes: switch on (P) and look at the picture. It tells you which half of the set is well.", C_SEL); return; }
    if (!faulty()) { say("It is mended, I think. Switch on (P) and see.", C_SEL); return; }
    if (!bad[f->part] && bad[P_F1]) { say("The cause is gone. Now a new fuse, F1, and switch on.", C_SEL); return; }
    for (i = 0; i < 4; i++) if (!(seen[f->h[i].node] & (f->h[i].off ? 2 : 1))) { say(f->h[i].say, C_SEL); return; }
    say(bad[f->part] == JOINT_ ? "You have found it: a cracked joint. Power off (P), tube discharged (C), then solder it (S)." : "You have found it. The part that reads wrong is the part to change (R), power off and tube discharged.", C_SEL);
}
static void mains(void)
{
    power = !power; snd_sfx(SFX_CLICK); t_power = ms_now();
    if (!power) { say("Mains off. The big capacitor and the tube still hold a charge.", GRAY(19)); return; }
    if (!bad[P_F1] && hot_short()) {
        bad[P_F1] = OPEN_; slips++; snd_sfx(SFX_THUNK); flash(255, 255, 204); fuse_draw(); keep(10, 50, 60, 26);
        say("BANG. The new fuse has gone as well. It did its job. What it was protecting is still shorted.", C_LEDR); return; }
    if (line_runs()) { charged = 1; if (faulty()) say(fl[fn].line[1], C_WHITE); return; }
    say(bad[P_F1] ? "Nothing. Not a hum, not a glow. Is anything getting in at all?" : "Dark. No rustle of high voltage, no glow in the neck. But the fuse holds.", C_WHITE);
}
int fault_job(int n, int level)
{
    int k, nk, dirty = 1, i, sure = 0, stars; u32 tl = 0, t0;
    if (n < 0 || n >= NF) n = 0;
    fn = n; lvl_ = level < 0 ? 0 : level > 2 ? 2 : level;
    memset(bad, 0, sizeof bad); memset(seen, 0, sizeof seen);
    bad[fl[n].part] = fl[n].kind; if (fl[n].fuse) bad[P_F1] = OPEN_;
    power = 0; charged = 1; cur = lastcur = N_TP1; tool = 0; hints = slips = cost = mins = meter_on = needle = needle_v = 0;
    if (!base) base = (u8 *)malloc((u32)SW * SH);
    say("Look first: P switches the mains on. Then measure from test point to test point (TP), find the bad part, and change it with the power off.", C_WHITE);
    scene(); pal_apply(64, 7);
    for (;;) {
        if (!base) { scene(); dirty = 1; }                               /* no memory for a copy: slow but right */
        if (dirty || ms_now() - tl > 60) { tl = ms_now(); frame(dirty); dirty = 0; }
        k = key_get(); if (!k) { vid_vsync(); continue; }
        if (k == K_F12) { vid_shot("FAULTS.BMP"); continue; }
        if (sure) {                                                      /* asked: really give up? */
            sure = 0; dirty = 1; if (k == 'y' || k == 'Y' || k == K_ENTER) return -1;
            say("Good. The set has not beaten you yet.", C_WHITE); continue; }
        dirty = 1; nk = cur;
        switch (k) {
        case K_LEFT: nk = step_to(cur, -1, 0); break;
        case K_RIGHT: nk = step_to(cur, 1, 0); break;
        case K_UP: nk = step_to(cur, 0, -1); break;
        case K_DOWN: nk = step_to(cur, 0, 1); break;
        case 'm': case 'M': i = tool; tool = 0; meter_on = 1; if (i) { unclip(); instrument_case(); keep(IX, IY, IW, IH); } snd_sfx(SFX_TICK); look(1); break;
        case 'o': case 'O': i = tool; tool = 1; if (!i) { instrument_case(); keep(IX, IY, IW, IH); } snd_sfx(SFX_TICK); look(1); break;
        case 'p': case 'P': mains(); if (power && !bad[P_F1] && !line_runs()) charged = 1; break;
        case 'c': case 'C':
            if (power) { mins += 1; say("Discharge it while it is being charged? That could take all day. P first.", C_SEL); }
            else if (charged) { charged = 0; mins += 1; snd_sfx(SFX_THUNK); flash(204, 204, 255); say("Clip lead to the chassis, screwdriver under the rubber cap: CRACK. 25 000 V gone. One hand in your pocket, as Ed taught you.", rgbc(153, 255, 153)); }
            else say("Not even a tick. It is empty. A good habit all the same.", GRAY(19));
            break;
        case 'r': case 'R': if (replace()) { restore(nd[P_F1].x - 24, nd[P_F1].y - 13, 49, 27); fuse_draw(); keep(10, 50, 60, 26); } break;
        case 's': case 'S': solder(); break;
        case 'h': case 'H': hint(); break;
        case K_TAB: sheet(); if (base) memcpy(back, base, (u32)SW * SH); break;
        case K_ESC: sure = 1; say("Give up on this set? The customer will have to look out of the window instead.  Y yes   any other key: no", C_LEDR); break;
        default: dirty = 0;
        }
        if (nk != cur) { cur = nk; snd_sfx(SFX_TICK); look(0); }
        if (power && !faulty()) break;                                   /* mended, and proved by switching on */
    }
    stars = 3 - slips - (hints > 1); if (stars < 1) stars = 1;
    snd_jingle(JING_WIN); say("There it is. A steady picture, the right colours and nobody hurt. That is the whole trade.     ENTER", rgbc(153, 255, 153));
    t0 = ms_now(); frame(1);
    for (;;) { if (ms_now() - tl > 60) { tl = ms_now(); frame(0); } k = key_get(); if (!k) { vid_vsync(); continue; } if (k == K_F12) { vid_shot("FAULTS.BMP"); continue; } if (ms_now() - t0 > 700 && (k == K_ENTER || k == ' ' || k == K_ESC)) break; }
    lesson(stars);
    return stars;
}
