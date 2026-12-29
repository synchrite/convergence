/* The chassis on the bench: repairs done on the parts themselves.
   The Chargemaster is invented, but its parts sit where the Electrohome G07 (1982) has them. The positions in nd[] were
   measured from the component layout drawings in its service manual, 00-18025-05 (main board) and 00-18025-06 (19 inch
   neck board), scaled to this screen; g07[] names the part each one stands for. Parts bolted to the frame are not on those
   drawings: their height along the frame is a guess from the manual's photograph.
   Every reading comes from volts_at() and the table, which look only at the state of the parts. */
#include "g.h"

enum { OK_, SHORT_, OPEN_, DRY_, JOINT_ };
enum { K_CAN, K_RES, K_Q, K_TO3, K_BR, K_FUSE, K_XF, K_CHIP, K_FLY, K_COIL, K_CAP, K_POT, K_SOCK, K_ANODE };
enum { P_F1, P_F2, P_BR, P_C1, P_Q1, P_R2, P_BP, P_C3, P_IC1, P_Q3, P_T2, P_Q4, P_C8, P_T3, P_L1, P_R12, P_C10, P_Q5, P_C12, P_C13,
       P_HH, P_VH, P_VS, P_VC, P_HC, P_FOC, P_AN,
       P_SK, P_C9, P_Q7, P_Q8, P_Q9, P_R7, P_R8, P_R9, P_KR, P_KG, P_KB, NN };
#define FIRST_NB P_SK
/* extra controls beside those of crt.c */
enum { AX_BP = 100, AX_HH, AX_VH, AX_KR, AX_KG, AX_KB };
typedef struct { short x, y, rx, ry; u8 kind, legs; short ctl; const char *tag, *what; int dc, w, pp, og, ob; const char *ou, *fit[3]; } Node;
enum { W_RIP, W_SQ, W_BASE, W_FLY, W_FLD, W_FLDB, W_VR, W_VG, W_VB, W_AC };
/* dc and pp: tenths of a volt in a good set at the part's working end. og, ob: tenths of the unit ou, good and bad, power off; -1 open.
   fit: the three parts Ed holds out; the first is right. */
static const Node nd[NN] = {
 { 101, 298, 20, 9, K_FUSE, 2, 0, "F1", "mains fuse, 3 A: before the rectifier", 1200, W_AC, 3400, 1, -1, "ohm", { "3 A 250 V", "15 A 250 V", "a bit of wire" } },
 { 160, 204, 9, 20, K_FUSE, 2, 0, "F2", "supply fuse, 1.25 A: after the rectifier", 1600, W_RIP, 80, 1, -1, "ohm", { "1.25 A 250 V", "10 A 250 V", "a bit of wire" } },
 { 78, 214, 15, 19, K_BR, 4, 0, "BR1", "bridge rectifier, four diodes: mains into rough DC", 1600, W_RIP, 80, 5500, 0, "ohm", { "power diodes, 600 V", "power diodes, 50 V", "small signal diodes" } },
 { 122, 218, 27, 27, K_CAN, 2, 0, "C1", "main filter capacitor, 600 uF 200 V", 1600, W_RIP, 80, 1, 140, "ohm ESR", { "600 uF 200 V", "600 uF 63 V", "10 uF 200 V" } },
 { 17, 258, 14, 25, K_TO3, 3, 0, "Q1", "B+ regulator transistor, bolted to the frame", 1200, W_RIP, 3, 5500, -1, "ohm", { "power type, 300 V", "small type, 300 V", "power type, 60 V" } },
 { 17, 110, 11, 42, K_RES, 2, 0, "R2", "220 ohm 25 W on the frame, beside the regulator. B+ here", 1200, W_RIP, 3, 2200, -1, "ohm", { "220 ohm 25 W", "220 ohm 1/4 W", "22 ohm 25 W" } },
 { 176, 274, 11, 11, K_POT, 3, AX_BP, "VR1", "B+ ADJUST. Turn it with the meter on B+", 1200, W_RIP, 3, 0, 0, "", { 0, 0, 0 } },
 { 186, 198, 12, 12, K_CAN, 2, 0, "C3", "steadies the regulator, 10 uF 250 V", 1210, W_RIP, 3, 40, 300, "ohm ESR", { "10 uF 250 V", "10 uF 25 V", "0.1 uF 250 V" } },
 { 242, 256, 13, 25, K_CHIP, 4, 0, "IC1", "sync, horizontal and vertical oscillators", 120, W_SQ, 110, 12, 0, "kohm", { "the same type", "one that fits", "another socket" } },
 { 222, 94, 13, 13, K_Q, 3, 0, "Q3", "horizontal driver transistor", 600, W_SQ, 1500, 5500, -1, "ohm", { "driver, 300 V", "driver, 30 V", "same, PNP" } },
 { 272, 52, 22, 20, K_XF, 4, 0, "T2", "horizontal driver transformer", -4, W_BASE, 60, 450, -1, "ohm", { "driver transformer", "audio transformer", "bell transformer" } },
 { 430, 124, 14, 25, K_TO3, 3, 0, "Q4", "horizontal output transistor, bolted to the frame", 1200, W_FLY, 9500, 5500, 0, "ohm", { "1500 V type", "400 V type", "same, PNP" } },
 { 384, 90, 16, 25, K_CAP, 2, 0, "C8", "tuning capacitors, five in parallel, 1500 V", 1200, W_FLY, 9500, -1, 0, "ohm", { "same value 1500 V", "same value 400 V", "half the value" } },
 { 363, 217, 38, 38, K_FLY, 4, 0, "T3", "flyback: makes 25,000 V and most other supplies", 1200, W_FLY, 9500, 18, 0, "ohm", { "the same type", "", "" } },
 { 346, 95, 15, 20, K_COIL, 2, CT_HS, "L1", "WIDTH COIL. The core is brittle: plastic tool only", 0, W_FLY, 9500, 6, -1, "ohm", { 0, 0, 0 } },
 { 276, 122, 8, 23, K_RES, 2, 0, "R12", "feeds the vertical output from B+, 68 ohm fusible", 1180, W_RIP, 5, 680, -1, "ohm", { "68 ohm 2 W fusible", "68 kilohm 2 W", "68 ohm wirewound" } },
 { 249, 112, 11, 11, K_CAN, 2, 0, "C10", "filter behind R12 for the vertical stage, 3.3 uF 160 V", 1180, W_RIP, 5, 60, 400, "ohm ESR", { "3.3 uF 160 V", "3.3 uF 25 V", "0.1 uF 160 V" } },
 { 256, 188, 30, 19, K_Q, 3, 0, "Q5", "vertical output pair, each on its own heat sink", 600, W_FLD, 460, 5500, 0, "ohm", { "a matched pair", "two odd ones", "one new, one old" } },
 { 240, 150, 10, 10, K_CAN, 2, 0, "C12", "lifts the vertical output, 4.7 uF 50 V", 1000, W_FLDB, 200, 50, 380, "ohm ESR", { "4.7 uF 50 V 105 C", "4.7 uF 10 V", "0.1 uF 50 V" } },
 { 305, 283, 14, 14, K_CAN, 2, 0, "C13", "couples the vertical output to the yoke, 100 uF 160 V", 600, W_FLD, 460, 4, 160, "ohm ESR", { "100 uF 160 V", "100 uF 16 V", "2.2 uF 160 V" } },
 { 264, 306, 11, 11, K_POT, 3, AX_HH, "VR4", "HORIZONTAL HOLD", 60, W_SQ, 40, 0, 0, "", { 0, 0, 0 } },
 { 186, 306, 11, 11, K_POT, 3, AX_VH, "VR2", "VERTICAL HOLD", 60, W_FLD, 40, 0, 0, "", { 0, 0, 0 } },
 { 234, 306, 11, 11, K_POT, 3, CT_VS, "VR3", "HEIGHT", 60, W_FLD, 40, 0, 0, "", { 0, 0, 0 } },
 { 324, 306, 11, 11, K_POT, 3, CT_VC, "VR6", "VERTICAL CENTRE", 0, W_RIP, 2, 0, 0, "", { 0, 0, 0 } },
 { 294, 306, 11, 11, K_POT, 3, CT_HC, "VR5", "HORIZONTAL CENTRE", 0, W_RIP, 2, 0, 0, "", { 0, 0, 0 } },
 { 430, 216, 12, 11, K_POT, 3, CT_FOCUS, "FOCUS", "FOCUS, on the frame by the flyback: several thousand volts", 0, W_RIP, 2, 0, 0, "", { 0, 0, 0 } },
 { 396, 168, 9, 9, K_ANODE, 0, 0, "ANODE", "the red lead to the tube: 25,000 V", 0, W_RIP, 0, 0, 0, "", { 0, 0, 0 } },
 /* the neck board, from the component side */
 { 239, 188, 44, 44, K_SOCK, 8, 0, "SOCKET", "tube socket. Look down it: is the heater orange?", 63, W_FLY, 210, 15, 0, "ohm", { 0, 0, 0 } },
 { 299, 60, 14, 14, K_CAN, 2, 0, "C9", "180 V supply for the three drives, 10 uF 250 V", 1800, W_RIP, 20, 40, 300, "ohm ESR", { "10 uF 250 V", "10 uF 50 V", "0.1 uF 250 V" } },
 { 98, 248, 24, 24, K_Q, 3, 0, "Q7", "red drive transistor", 1050, W_VR, 850, 5500, -1, "ohm", { "video type, 300 V", "video type, 40 V", "same, PNP" } },
 { 98, 182, 24, 24, K_Q, 3, 0, "Q8", "green drive transistor", 1050, W_VG, 850, 5500, 0, "ohm", { "video type, 300 V", "video type, 40 V", "same, PNP" } },
 { 98, 116, 24, 24, K_Q, 3, 0, "Q9", "blue drive transistor", 1050, W_VB, 850, 5500, 0, "ohm", { "video type, 300 V", "video type, 40 V", "same, PNP" } },
 { 340, 240, 30, 10, K_RES, 2, 0, "R7", "red load resistor, 10 kilohm 2 W", 1800, W_RIP, 20, 100, -1, "kohm", { "10 kilohm 2 W", "10 kilohm 1/8 W", "100 ohm 2 W" } },
 { 360, 132, 30, 10, K_RES, 2, 0, "R8", "green load resistor, 10 kilohm 2 W", 1800, W_RIP, 20, 100, -1, "kohm", { "10 kilohm 2 W", "10 kilohm 1/8 W", "100 ohm 2 W" } },
 { 360, 98, 30, 10, K_RES, 2, 0, "R9", "blue load resistor, 10 kilohm 2 W", 1800, W_RIP, 20, 100, -1, "kohm", { "10 kilohm 2 W", "10 kilohm 1/8 W", "100 ohm 2 W" } },
 { 122, 60, 15, 15, K_POT, 3, AX_KR, "VR7", "RED CUTOFF: where red just goes out", 60, W_RIP, 2, 0, 0, "", { 0, 0, 0 } },
 { 178, 60, 15, 15, K_POT, 3, AX_KG, "VR8", "GREEN CUTOFF: where green just goes out", 60, W_RIP, 2, 0, 0, "", { 0, 0, 0 } },
 { 234, 60, 15, 15, K_POT, 3, AX_KB, "VR9", "BLUE CUTOFF: where blue just goes out", 60, W_RIP, 2, 0, 0, "", { 0, 0, 0 } } };
static const char *g07[NN] = { "F902", "F901", "D901 to D904", "C904", "X04, power regulator", "R01, 220 ohm 25 W", "R909", "C905", "IC501", "X501", "T501", "X01", "C512 to C514, C531, C532", "T502", "L503", "FR401", "C412", "X401 and X402",
    "C408", "C411", "R504", "R422", "R408", "the V.CENT tabs", "the H.CENT tabs", "R11", "the EHT lead", "the tube socket", "C107", "X102", "X103", "X101", "R117", "R118", "R116", "R114", "R115", "R113" };
#define VERT(p) ((p) == P_F2 || (p) == P_R2 || (p) == P_R12 || (p) == P_IC1)       /* standing the other way on the board */

/* ---------------- the sets ---------------- */
typedef struct { short p, st; } Bad;
typedef struct { short ctl, by; } Off;
typedef struct { const char *name, *line[3]; Bad bad[4]; Off off[6]; int mag; const char *hint[4], *why[3]; } Fault;
static const Fault fl[] = {
 { "CHARGEMASTER C14", { "It went pop during the news. I assumed it was a protest.", "Dead. No light, no crackle from the tube. The fuse has blown.", "A fuse is the witness. Find what killed it." },
   { { P_BR, SHORT_ }, { P_F1, OPEN_ } }, { { 0, 0 } }, 0,
   { "There are two fuses. F1 is at the rear left, before the rectifier. F2 comes after it.", "F1 has gone and F2 has not. So the short lies between them: power off, meter across BR1.", "BR1 conducts both ways. Take it out, fit a new one, stripe to stripe.", "Now a new F1. Same value as the old one." },
   { "A diode in the bridge went short, so the mains was tied together through it.", "The fuse blew to stop the wiring catching fire. Change both, bridge first.", 0 } },
 { "CHARGEMASTER C19", { "It shows one bright line. My son has watched it for two days.", "One bright line: the vertical scan is dead, the horizontal is fine.", "Work quickly or turn it down: that line burns the phosphor." },
   { { P_R12, OPEN_ } }, { { CT_VS, 2 } }, 0,
   { "The vertical part is mid-board: two transistors, each with its own heat sink.", "Does it get its supply? It comes from B+ through one small resistor, R12.", "R12 is scorched and open. Check Q5 is not shorted before you fit a new one.", "Fit R12, then trim the height at the rear edge." },
   { "R12 is a fuse and a resistor in one, and it is meant to go first.", "With no supply there is no vertical scan: every line on top of the last.", 0 } },
 { "CHARGEMASTER C19 TAVERN", { "The picture wobbles like jelly. The regulars blame the beer.", "Wavy sides, two dark bars drifting up. Bars that follow the mains.", "Look at the biggest can on the board." },
   { { P_C1, DRY_ } }, { { AX_BP, -2 } }, 0,
   { "Two bars means the ripple of the bridge: 120 a second. The filter is C1.", "Look at C1. A flat top is good. A domed one has boiled.", "Discharge, take C1 out, and mind the stripe: that is minus.", "With a good filter, set B+ back to 120 volts at VR1." },
   { "C1 fills on each hump of the mains and carries the set across the gap.", "Dried out by heat, it could not. Everything on the B+ then breathed with the mains.", 0 } },
 { "CHARGEMASTER C13 HOME", { "Everyone on it looks seasick. Even the man with the weather.", "No red at all: white has turned cyan. Shape and size are perfect.", "One colour gone is a small fault, near the tube." },
   { { P_Q7, JOINT_ } }, { { AX_KR, 2 } }, 0,
   { "TAB takes you to the neck board, where red, green and blue are side by side.", "Compare: measure Q7, then Q8. The green one shows you what good looks like.", "The transistor itself is fine. Turn the board over with F and look at its joints.", "Resolder the cracked one, then set the red cutoff until the grey is grey." },
   { "A ring had cracked round one leg of the red drive transistor.", "The neck board hangs on the tube, gets hot and gets pulled. Joints there go first.", 0 } },
 { "CHARGEMASTER C19 ARCADE", { "It ate a fuse. I gave it another. It ate that too. It has had nine.", "Dead, and the fuse has blown. Again.", "Do not feed it a tenth." },
   { { P_Q4, SHORT_ }, { P_F2, OPEN_ } }, { { AX_BP, 2 } }, 0,
   { "Which fuse? F1 is whole and F2 has gone. So the short comes AFTER F2.", "Nearly always the same part: meter across Q4, on the right side of the frame.", "Q4 is shorted. Discharge the tube first: the flyback is right beside it.", "New Q4 with its washer and paste, a new F2, then set B+ to 120 volts." },
   { "Q4 switches the whole supply over fifteen thousand times a second and takes a", "900 volt kick each time. When it gives up it goes short, and takes the fuse along.", 0 } },
 { "CHARGEMASTER C25 CONSOLE", { "Some days it works if I hit it. Today I hurt my hand.", "Dead, but the fuse is good. No glow, no high voltage.", "A set that answers to a slap has a bad joint." },
   { { P_T2, JOINT_ } }, { { CT_HC, 3 } }, 0,
   { "B+ is there. Measure Q3: the drive arrives. Measure Q4: it does not.", "Between those two sits the driver transformer T2.", "Turn the board over with F. Heavy, warm parts crack their joints.", "Resolder T2, then put the picture back in the middle." },
   { "T2 is heavy and runs warm. Every evening it swelled and shrank, and in the end the", "solder cracked in a ring. No drive, no flyback, no high voltage: a dead set.", 0 } },
 { "CHARGEMASTER C19 CAFE", { "The top of every head is folded over. The newsreader has two foreheads.", "The top of the picture folds back on itself. The rest is good.", "Only the top: that is where the beam lands after flying back." },
   { { P_C12, DRY_ } }, { { CT_VS, -2 } }, 0,
   { "The beam comes back to the top too slowly. What gives it the extra push?", "C12, the boost capacitor beside the hot vertical transistors.", "Look at it, and measure its ESR. Then fit a 105 degree type.", "Set the height afterwards." },
   { "For the flight back to the top C12 lifts the supply to nearly double.", "Cooked by the heat sink beside it, it could not, and the top lines folded over.", 0 } },
 { "CHARGEMASTER C13 SCHOOL", { "The picture shrinks when anything exciting happens. So do the pupils.", "Small and dim. It swells and fades when the scene is bright.", "Everything is weak at once, so suspect what everything shares." },
   { { P_Q1, OPEN_ } }, { { AX_BP, -3 } }, 0,
   { "Measure B+ at R2, on the left of the frame. It should be 120 volts.", "The rough supply at C1 is fine. The regulator between them is not.", "Q1, bolted to the left side of the frame. New washer, new paste.", "Then set B+ at VR1, with the meter telling you when." },
   { "With Q1 open, all the current squeezed through R2 beside it. B+ sagged to 82 volts", "and moved with the picture. Low B+: small, dim and soft, all at once.", 0 } },
 /* the hard ones: more than one part, and the settings they knocked out */
 { "BUS STATION, 11 YEARS ON", { "It has never been switched off. Not once. Until Tuesday.", "Hum bars, a folded top, soft, off centre. Not broken, just old.", "Heat and time. Think which parts mind that most." },
   { { P_C1, DRY_ }, { P_C12, DRY_ }, { P_C10, DRY_ } }, { { AX_BP, -3 }, { CT_VS, 3 }, { CT_FOCUS, 7 }, { CT_VC, -3 } }, 0,
   { "Three capacitors have dried out. The picture names two of them.", "Bars: C1. Folded top: C12. And look at C10, which feeds the same corner.", "B+ first, at VR1. Everything else hangs on it.", "Then height, centre, and focus last." },
   { "Old sets fail by the calendar. Technicians change every electrolytic in one go,", "because the next one is only a month behind. Then everything needs setting again.", 0 } },
 { "THE GREEN GLOW", { "It turned green. Not the picture. The room.", "A screen of bright green with thin slanting lines. Too bright to watch.", "Too MUCH of one colour. Remember: a cathode works upside down." },
   { { P_Q8, SHORT_ }, { P_R8, OPEN_ } }, { { AX_KG, -4 }, { AX_KR, 2 }, { AX_KB, -2 } }, 0,
   { "Green flat out means its cathode has been pulled to the floor.", "On the neck board, measure Q8 and compare it with Q7 and Q9.", "Q8 is shorted, and the load resistor R8 burnt trying to feed it.", "Fit both, then set the three cutoffs until the dark grey has no colour." },
   { "Shorted, Q8 held the green cathode near zero, and the green gun gave all it had.", "R8 cooked for it. After that the three guns no longer agree on black: set the cutoffs.", 0 } },
 { "TWICE BITTEN", { "Another shop has fixed this twice. It lasts about a week.", "Dead again. It has had a new fuse and output transistor, twice.", "Do not only ask what died. Ask what keeps killing it." },
   { { P_Q4, SHORT_ }, { P_F2, OPEN_ }, { P_C8, OPEN_ } }, { { AX_BP, 6 }, { CT_HS, -4 }, { CT_HC, 3 } }, 0,
   { "Q4 is shorted and F2 is gone. You know that dance by now.", "But why every week? Look at C8, the five tuning capacitors near it.", "One of the five has split. Now the kick rises too high, and Q4 cannot stand it.", "Fit all three. Then B+: someone turned it up. Back to 120, then width and centre." },
   { "C8 sets how high the flyback pulse rises. With it failing, and B+ turned up to 132,", "every kick was over the limit. Q4 was the victim both times. So was the customer.", 0 } },
 { "IT FELL OFF THE COUNTER", { "The cat did it. I am told that is not covered.", "No blue, picture leaning, colour stains, and red has left home.", "Nothing is dead in here. It has been shaken." },
   { { P_Q9, JOINT_ } }, { { CT_TILT, 5 }, { CT_P4S, 5 }, { CT_PURS, 4 }, { AX_KB, 3 } }, 1,
   { "Blue first: neck board, turn it over, look for the cracked ring at Q9.", "Then level the picture at the yoke. TAB again takes you to the neck of the tube.", "Degauss with D, then purity, then the four-pole rings. In that order.", "And blue cutoff, back on the neck board." },
   { "A knock moves things: joints, the yoke, the rings. No part had failed at all.", "The order did the work. Colour before position would have sent you round twice.", 0 } },
 { "ED'S OWN SET", { "Under the stairs since 1974. It was the first one I ever gave up on.", "Dead. Beyond that, nobody knows.", "Not a wreck. Just everything you have learned, in one box." },
   { { P_Q4, SHORT_ }, { P_F2, OPEN_ }, { P_R12, OPEN_ }, { P_Q7, JOINT_ } }, { { AX_BP, 4 }, { CT_VS, 4 }, { CT_TILT, -4 }, { CT_PURS, 4 }, { CT_P4S, 5 }, { AX_KR, 3 } }, 1,
   { "Bring it to life first: what blew the fuse?", "Now it lights, look at the screen: one line. Then, once it opens up, one colour short.", "All the parts are in. B+ next, then height, then level the yoke.", "Degauss, purity, red cutoff, four-pole rings. Then let Ed look." },
   { "Four parts, seven adjustments, and not one guess. That is the trade.", 0, 0 } } };
#define TURNS(p) (nd[p].kind == K_POT || nd[p].kind == K_COIL)      /* the width coil is control 0, so the number alone does not tell */
#define NF ((int)(sizeof fl / sizeof fl[0]))
const int fault_count = NF - 1;          /* the last one is Ed's own and never comes to the open shop */
const char *fault_name(int n) { return fl[n < 0 || n >= NF ? 0 : n].name; }
const char *fault_line(int n, int i) { return fl[n < 0 || n >= NF ? 0 : n].line[i < 0 || i > 2 ? 0 : i]; }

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
static void small_q(int x, int y) { slab(x - 10, y - 6, 20, 13, 40, 40, 44); fill(x - 10, y - 9, 20, 3, GRAY(16)); hline(x - 10, x + 9, y - 9, GRAY(21)); disc(x, y - 7, 1, GRAY(4)); }
static void legend(int x, int y, const char *s) { text8(x + 1, y + 1, s, rgbc(51, 51, 0)); text8(x, y, s, GRAY(21)); }
#define IX 452
#define IY 196
#define IW 180
#define IH 138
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
static int iabs_(int a) { return a < 0 ? -a : a; }

/* ---------------- state of the job ---------------- */
static int st[NN], axv[6], axi[6];
static int power, charged, cur, view, flip, tool, fn, lvl_, hints, slips, cost, mins, hold, face, meas, tubec, popups;
static u32 t_power; static char msg[260]; static int msgcol;
static u8 *base, *full; static u8 small_[104][138]; static u8 lut[256][16]; static int picdirty, basekey = -1;
#define PX 473
#define PY 34
#define PW 138
#define PH 104
#define AX_(c) ((c) - AX_BP)
static int is_ax(int c) { return c >= AX_BP; }
static int axe(int c) { return axv[AX_(c)] - axi[AX_(c)]; }
static int ctl_get(int c) { return is_ax(c) ? axv[AX_(c)] : val[c]; }
static void say(const char *s, int c) { strncpy(msg, s, 259); msg[259] = 0; msgcol = c; }
static int nx(int p) { return flip ? 448 - nd[p].x : nd[p].x; }
static int in_view(int p) { return view == 1 ? p >= FIRST_NB : view == 0 && p < FIRST_NB; }
static int faulty(void) { int i; for (i = 0; i < NN; i++) if (st[i]) return 1; return 0; }
static int raw_(void) { return power && !st[P_F1] && st[P_BR] != SHORT_; }        /* rough DC on the big capacitor */
static int live(void) { return raw_() && !st[P_F2] && st[P_Q4] != SHORT_; }       /* and past the second fuse */
static int runs(void) { return live() && !st[P_T2] && !st[P_Q3] && !st[P_Q4] && !st[P_IC1]; }
static int bplus(void) { int v = st[P_Q1] ? 820 : 1200 + axe(AX_BP) * 20; if (st[P_C1]) v = v * 9 / 10; return v; }       /* tenths of a volt */
typedef struct { int dc, w, pp; } Rd;
static void volts_at(int p, Rd *r)
{
    int b = bplus(), L = live(), R = runs();
    r->dc = nd[p].dc; r->w = nd[p].w; r->pp = nd[p].pp;
    if (!power || (!L && p != P_F1 && p != P_BR && p != P_C1)) { r->dc = r->pp = 0; return; }
    if (p == P_F1) { if (st[P_F1]) r->dc = r->pp = 0; return; }
    if (!raw_()) { r->dc = r->pp = 0; return; }
    if (p == P_F2) return;
    if (p == P_BR || p == P_C1) { if (st[P_C1]) { r->dc = 1250; r->pp = 700; } else if (!R) r->dc = 1660; return; }
    if (p == P_Q1 || p == P_R2 || p == P_BP || p == P_C3) { r->dc = b; if (st[P_C1]) r->pp = 250; return; }
    if (p == P_IC1 || p == P_Q3) return;
    if (!R) { r->dc = p == P_Q4 || p == P_C8 || p == P_T3 ? b : 0; r->pp = 0; return; }
    if (p == P_Q4 || p == P_C8 || p == P_T3 || p == P_L1) { r->pp = 9500 * b / 1200; if (st[P_C8]) r->pp = r->pp * 13 / 10; return; }
    if (p == P_C9 || (p >= P_R7 && p <= P_R9)) { r->dc = 1800 * b / 1200; return; }
    if (p == P_C10) { r->dc = st[P_R12] ? 0 : 1180 * b / 1200; if (st[P_R12]) r->pp = 0; else if (st[p]) r->pp = 90; return; }
    if (p == P_R12) { r->dc = st[p] ? 0 : 1180 * b / 1200; if (st[p]) r->pp = 0; return; }
    if (p == P_Q5 || p == P_C13 || p == P_C12) { if (st[P_R12] || st[P_Q5]) r->dc = r->pp = 0; else if (p == P_C12 && st[P_C12]) r->pp = 60; return; }
    if (p >= P_Q7 && p <= P_Q9) { int q = p - P_Q7; if (st[p] == SHORT_ || st[P_R7 + q]) { r->dc = 5; r->pp = 0; } else if (st[p]) { r->dc = 1780; r->pp = 0; } }
}

/* ---------------- the picture ---------------- */
static void lut_make(void)
{
    int i, g, b = bplus(), c[3]; static const int kc[3] = { AX_KR, AX_KG, AX_KB };
    for (i = 0; i < 256; i++) {
        for (g = 0; g < 3; g++) {
            int v = (pal[i * 3 + g] * 5 + 31) / 63 * 51, q = P_Q7 + g, e = axe(kc[g]);
            v = v * (b < 1000 ? 170 : 256) >> 8; v += e * 9 + (e > 0 ? 6 : 0); if (v < 0) v = 0; if (v > 255) v = 255;
            if (st[q] == SHORT_ || (st[P_R7 + g] && st[q] != JOINT_)) v = 255; else if (st[q]) v = 0;
            c[g] = v;
        }
        dith16(c[0], c[1], c[2], lut[i]);
    }
}
static int animated(void) { return runs() && (st[P_C1] || st[P_Q1] || axe(AX_HH) || axe(AX_VH) || (st[P_Q8] == SHORT_)); }
static void pic_make(void)       /* the adjustments are worked out by the same tube as on the alignment bench */
{
    int x, y, i, j; static u8 dr[256], dg[256], db[256];
    picdirty = 0; lut_make(); if (!full) full = (u8 *)malloc((u32)FW * FH); if (!full) return;
    if (!dr[C_WHITE]) for (i = 0; i < 256; i++) { dr[i] = (u8)((pal[i * 3] * 5 + 31) / 63); dg[i] = (u8)((pal[i * 3 + 1] * 5 + 31) / 63); db[i] = (u8)((pal[i * 3 + 2] * 5 + 31) / 63); }
    crt_draw(); for (y = 0; y < FH; y++) memcpy(full + (u32)y * FW, back + (u32)(FY + y) * SW + FX, FW);
    for (y = 0; y < PH; y++) for (x = 0; x < PW; x++) {
        const u8 *p = full + (u32)(y * 3) * FW + x * 3; int r = 0, g = 0, b = 0;
        for (j = 0; j < 3; j++, p += FW) for (i = 0; i < 3; i++) { int c = p[i]; if (dr[c] > r) r = dr[c]; if (dg[c] > g) g = dg[c]; if (db[c] > b) b = db[c]; }
        small_[y][PW - 1 - x] = (u8)(r * 36 + g * 6 + b);       /* reversed: it is a mirror */
    }
}
/* Put a picture on the screen with whatever the bad parts do to it. */
static void pic_show(const u8 *src, int w, int h, int X, int Y, u32 now)
{
    int y, x, R = runs(), ph = (int)(now / 24), b = bplus(), roll = axe(AX_VH) ? (int)(now / 14) * axe(AX_VH) % h : 0;
    for (y = 0; y < h; y++) {
        int sy = y, off = 0, sc = 256, sxf, d; u8 *p = back + (u32)(Y + y) * SW + X; const u8 *s;
        memset(p, C_BLACK, w);
        if (!R) { if (y > h / 12 && y < h / 3) for (x = w / 10 + y / 4; x < w / 4 + y / 4; x++) p[x] = (u8)dith(x, y, 26, 34, 42); continue; }       /* the room, in dark glass */
        if (st[P_R12] || st[P_Q5]) { d = abs(y - h / 2) * 104 / h; if (d > 3) continue; for (x = w / 20; x < w - w / 20; x++) p[x] = (u8)(d < 1 ? C_WHITE : dith(x, y, 90, 100, 110)); continue; }
        if (st[P_C12] && y < h / 5) sy = h * 2 / 5 - y - y / 3;
        if (st[P_C10]) sy = h / 2 + (sy - h / 2) * 300 / 256;
        if (st[P_C1]) { int q = SIN(y * 512 / h + ph); off = q * w / 3400; sc = 296 + q * 12 / 127; if (q > 70) sc += 4; }
        if (b < 1000 || b > 1240) { int z = 256 * 1200 / b; if (b < 1000) z += SIN(ph) * 10 / 127; sc = sc * z >> 8; sy = h / 2 + (sy - h / 2) * z / 256; }
        if (axe(AX_HH)) off += ((y * axe(AX_HH) / 2 + ph) % (w / 3)) - w / 6;
        if (axe(AX_VH)) { sy = (sy + roll + h * 8) % h; if (sy < h / 14) continue; }
        if (sy < 0 || sy >= h) continue;
        s = src + (u32)sy * w; sxf = (w / 2 << 8) - (w / 2 + off) * sc;
        for (x = 0; x < w; x++, sxf += sc) { int q = sxf >> 8; if (q >= 0 && q < w) p[x] = lut[s[q]][(((Y + y) & 3) << 2) | ((X + x) & 3)]; }
    }
    if (R && st[P_Q8] == SHORT_) for (x = 0; x < 9; x++) line(X, Y + x * h / 9 + h / 9, X + w - 1, Y + x * h / 9 + 2, rgbc(204, 255, 204));     /* flyback lines: the beam is never switched off */
}

/* ---------------- the board, both sides ---------------- */
static const u8 wire[][2] = { { P_F1, P_BR }, { P_BR, P_C1 }, { P_C1, P_F2 }, { P_F2, P_C3 }, { P_C3, P_BP }, { P_C3, P_C10 }, { P_IC1, P_Q3 }, { P_Q3, P_T2 }, { P_T2, P_C8 }, { P_C8, P_T3 }, { P_L1, P_C8 }, { P_C10, P_R12 }, { P_R12, P_Q5 },
    { P_C12, P_Q5 }, { P_Q5, P_C13 }, { P_IC1, P_VH }, { P_IC1, P_VS }, { P_IC1, P_HH }, { P_C13, P_HC }, { P_C13, P_VC },
    { P_SK, P_Q7 }, { P_SK, P_Q8 }, { P_SK, P_Q9 }, { P_R7, P_SK }, { P_R8, P_SK }, { P_R9, P_C9 }, { P_Q9, P_KR }, { P_Q9, P_KG }, { P_Q9, P_KB } };
static int leg(int p, int i, int *x, int *y)       /* where leg i comes through the board */
{
    const Node *n = &nd[p]; int k = n->legs, r = n->rx < 16 ? n->rx - 3 : n->rx * 3 / 4;
    if (i >= k) return 0;
    if (VERT(p)) { *x = nx(p) + (k == 4 ? (i & 1 ? 10 : -10) : 0); *y = n->y + (k == 4 ? (i & 2 ? 16 : -16) : i ? n->ry - 4 : 4 - n->ry); }
    else if (k == 2) { *x = nx(p) + (i ? r : -r); *y = n->y; }
    else if (k == 3) { *x = nx(p) + (i - 1) * r * 3 / 4; *y = n->y + (i == 1 ? -6 : 5); }
    else if (k == 4) { *x = nx(p) + (i & 1 ? r : -r) * 3 / 4; *y = n->y + (i & 2 ? 8 : -8); }
    else { *x = nx(p) + COS(i * 32) * 24 / 127; *y = n->y + SIN(i * 32) * 24 / 127; }
    return 1;
}
static void pot(int x, int y, int r, int v)
{
    int a = v * 9 - 64; ball(x + 2, y + 2, r, 44, 28, 14, 0); ball(x, y, r, 60, 110, 190, 50); ball(x, y, r - 4, 210, 210, 200, 40);
    line(x - COS(a) * (r - 5) / 127, y - SIN(a) * (r - 5) / 127, x + COS(a) * (r - 5) / 127, y + SIN(a) * (r - 5) / 127, C_BLACK); line(x - COS(a) * (r - 5) / 127 + 1, y - SIN(a) * (r - 5) / 127, x + COS(a) * (r - 5) / 127 + 1, y + SIN(a) * (r - 5) / 127, C_BLACK);
}
static void name_at(int p)
{
    const Node *n = &nd[p]; int w = (int)strlen(n->tag) * 4, y = n->y + n->ry + 2;
    if (n->kind == K_ANODE || n->kind == K_SOCK) return;
    switch (p) {
    case P_FOC: legend(406, 201, "FOCUS"); return; case P_Q1: legend(9, 224, "Q1"); return; case P_Q4: legend(422, 90, "Q4"); return; case P_BP: legend(139, 270, "VR1"); return;
    case P_F2: legend(152, 176, "F2"); return; case P_BR: legend(64, 186, "BR1"); return; case P_C12: legend(204, 146, "C12"); return; case P_IC1: legend(258, 252, "IC1"); return; case P_C10: legend(238, 92, "C10"); return;
    case P_C8: legend(376, 56, "C8"); return; case P_F1: legend(124, 294, "F1"); return; case P_C13: legend(324, 279, "C13"); return; case P_T3: legend(355, 259, "T3"); return; }
    if (y > 322) y = n->y - n->ry - 10;
    legend(n->x - w, y, n->tag);
}
/* parts that stand the other way */
static void vbody(int x, int y, int hw, int hh, int r, int g, int b)
{
    int i, j; for (j = -hh; j <= hh; j++) for (i = -hw; i <= hw; i++) { int l = 120 - iabs_(i + hw / 3) * 70 / hw; px(x + i + 2, y + j + 2, 30, 20, 12); px(x + i, y + j, r * l / 100, g * l / 100, b * l / 100); }
}
/* what else is on the real board: not to be worked on, only to be recognised */
static void scenery(void)
{
    int i, j;
    if (view) { vbody(104, 296, 14, 5, 90, 160, 200); vbody(164, 296, 14, 5, 90, 160, 200); text8(86, 306, "R DRIVE", GRAY(16)); text8(148, 306, "G DRIVE", GRAY(16)); vbody(366, 296, 12, 6, 90, 160, 200); text8(342, 306, "SCREEN", GRAY(16)); return; }
    slab(46, 180, 15, 54, 214, 208, 190); slab(48, 246, 24, 20, 90, 96, 90); ball(60, 296, 16, 60, 60, 66, 40); ball(60, 296, 6, 24, 24, 26, 0);        /* surge resistor, degauss thermistor, mains choke */
    slab(322, 130, 32, 38, 200, 160, 70); slab(330, 137, 16, 24, 90, 92, 100); for (i = 0; i < 24; i += 3) hline(331, 345, 138 + i, GRAY(9));                      /* side pin transformer */
    can(330, 62, 10, 40, 64, 130); can(304, 74, 9, 40, 64, 130); slab(346, 34, 40, 11, 60, 90, 150);
    for (j = 0; j < 3; j++) for (i = 0; i < 2; i++) { int x = 74 + j * 36, y = 126 + i * 24; slab(x - 5, y - 4, 10, 7, 44, 44, 48); resistor(x + 14, y + 4, 12, 200, 170, 120, 0x804010, 0xC02020, 0xE07020); }       /* video amplifiers, blue green red */
    slab(92, 98, 40, 9, 226, 224, 214); for (i = 0; i < 6; i++) disc(97 + i * 6, 102, 1, GRAY(6));                                                                          /* the plug from the game */
    vbody(430, 244, 9, 9, 60, 110, 190); ball(430, 244, 7, 210, 210, 200, 40); line(426, 244, 434, 244, C_BLACK);                                                                 /* the screen control */
    for (i = 0; i < 3; i++) { static const u8 wc[3][3] = { { 230, 200, 40 }, { 40, 120, 230 }, { 230, 230, 230 } }; int c = rgbc(wc[i][0], wc[i][1], wc[i][2]); line(28, 246 + i * 8, 52, 272 + i * 4, c); line(416, 118 + i * 6, 398, 66 + i * 3, c); }        /* leads to the frame */
}
static void part_draw(int p)
{
    const Node *n = &nd[p]; int x = n->x, y = n->y, i, bad = st[p];
    switch (n->kind) {
    case K_CAN: if (n->rx > 20) can(x, y, 24, 40, 64, 130); else can(x, y, n->rx - 2, p == P_C9 ? 120 : 40, p == P_C9 ? 60 : 64, p == P_C9 ? 40 : 130); if (bad == DRY_) { ball(x, y, n->rx / 2, 226, 214, 170, 90); disc(x + 2, y + 1, 2, rgbc(102, 51, 0)); } break;
    case K_RES: { int col = p == P_R2 ? 0xC8C0B0 : p >= P_R7 ? 0x90A8C0 : 0x6EA0BE; if (bad) col = 0x50382A; if (VERT(p)) { int hh = n->ry - 7, k; vline(x, y - n->ry + 1, y + n->ry - 1, GRAY(18)); vbody(x, y, p == P_R2 ? 8 : 5, hh, bad && p == P_R12 ? 70 : p == P_R2 ? 226 : 110, bad && p == P_R12 ? 48 : p == P_R2 ? 222 : 160, bad && p == P_R12 ? 36 : p == P_R2 ? 206 : 190); if (p == P_R12 && !bad) for (k = 0; k < 3; k++) fill(x - 5, y - 9 + k * 7, 11, 3, k == 0 ? rgbc(51, 51, 204) : k == 1 ? GRAY(13) : C_BLACK); if (p == P_R2) { text8(x - 4, y - 12, "2", C_BLACK); text8(x - 4, y - 3, "2", C_BLACK); text8(x - 4, y + 6, "0", C_BLACK); } break; }
        resistor(x, y, n->rx * 3 / 2, col >> 16, (col >> 8) & 255, col & 255, p == P_R12 ? 0xC02020 : 0x804010, 0xC02020, p == P_R12 ? 0xC8A030 : 0xE07020); if (bad) for (i = 0; i < 26; i++) px(x - 14 + (i * 7) % 28, y - 3 + (i * 5) % 7, 24, 18, 14); } break;
    case K_TO3: { int fx = p == P_Q1 ? 4 : 417; dfill(fx, y - 34, 26, 68, 150, 154, 164, 84, 88, 98); for (i = 0; i < 68; i += 6) hline(fx, fx + 25, y - 34 + i, GRAY(5)); disc(x, y - 18, 3, GRAY(4)); disc(x, y + 18, 3, GRAY(4)); for (i = -17; i <= 17; i++) hline(x - 11 + abs(i) / 3, x + 11 - abs(i) / 3, y + i, GRAY(14)); disc(x, y - 18, 2, GRAY(3)); disc(x, y + 18, 2, GRAY(3)); ball(x, y, 10, 168, 170, 176, 62); if (bad == SHORT_) { disc(x + 3, y - 2, 2, rgbc(102, 51, 0)); } } break;
    case K_Q: if (p == P_Q5) { sink(x - 29, y - 18, 25, 34); sink(x + 4, y - 18, 25, 34); slab(x - 24, y - 6, 15, 15, 44, 44, 48); slab(x + 9, y - 6, 15, 15, 44, 44, 48); } else if (p >= FIRST_NB) { sink(x - 22, y - 22, 44, 20); slab(x - 14, y - 6, 28, 24, 40, 40, 44); fill(x - 34, y - 14, 6, 30, p == P_Q7 ? rgbc(230, 40, 40) : p == P_Q8 ? rgbc(40, 210, 60) : rgbc(60, 110, 255)); if (bad == SHORT_) { disc(x + 4, y + 6, 4, rgbc(51, 0, 0)); disc(x + 4, y + 6, 2, C_BLACK); } } else small_q(x, y); break;
    case K_BR: { int j; for (j = 0; j < 4; j++) { int yy = y - 14 + j * 9 + (j > 1); hline(x - 13, x + 13, yy, GRAY(18)); slab(x - 7, yy - 3, 14, 6, bad ? 70 : 50, bad ? 40 : 50, bad ? 30 : 54); fill(x + (j < 2 ? 4 : -7), yy - 3, 3, 6, GRAY(19)); } if (bad) disc(x, y - 5, 2, rgbc(153, 51, 0)); } break;
    case K_FUSE: { int j, vv = VERT(p); slab(x - (vv ? 7 : 20), y - (vv ? 19 : 7), vv ? 15 : 40, vv ? 38 : 15, 60, 60, 66); for (j = -4; j <= 4; j++) for (i = -9; i <= 9; i++) { int v = 190 - j * j * 5; if (bad) v = v * (i > -5 && i < 5 ? 1 : 4) / 8; if (vv) px(x + j, y + i, v, v, v); else px(x + i, y + j, v, v, v); }
        if (vv) { fill(x - 5, y - 16, 11, 8, GRAY(18)); fill(x - 5, y + 9, 11, 8, GRAY(18)); if (!bad) vline(x, y - 9, y + 9, GRAY(5)); } else { fill(x - 17, y - 5, 8, 11, GRAY(18)); fill(x + 10, y - 5, 8, 11, GRAY(18)); if (!bad) hline(x - 9, x + 9, y, GRAY(5)); } } break;
    case K_XF: slab(x - 20, y - 18, 40, 36, 70, 72, 80); slab(x - 13, y - 12, 26, 24, 188, 150, 60); for (i = 0; i < 24; i += 3) hline(x - 12, x + 11, y - 11 + i, dith(i, 1, 130, 90, 30)); break;
    case K_CHIP: slab(x - 9, y - 23, 18, 46, 44, 44, 48); for (i = 0; i < 8; i++) { fill(x - 12, y - 21 + i * 6, 3, 2, GRAY(18)); fill(x + 9, y - 21 + i * 6, 3, 2, GRAY(18)); } disc(x, y - 19, 2, GRAY(3)); break;
    case K_FLY: ball(x + 4, y + 4, 38, 40, 24, 12, 0); ball(x, y, 37, 150, 60, 34, 70); for (i = 0; i < 4; i++) circle(x, y, 32 - i * 6, dith(i, i, 110, 40, 22)); slab(x - 34, y - 6, 26, 12, 70, 72, 80); ball(x, y, 9, 74, 74, 80, 50); break;
    case K_COIL: ball(x + 3, y + 3, 16, 44, 28, 14, 0); ball(x, y, 16, 232, 228, 214, 40); for (i = 0; i < 3; i++) circle(x, y, 13 - i * 2, rgbc(204, 102, 51)); ball(x, y, 6, 60, 60, 66, 40); line(x - 4, y, x + 4, y, GRAY(20)); break;
    case K_CAP: for (i = 0; i < 5; i++) slab(x - 14, y - 23 + i * 9, 28, 7, 150, 74, 30); if (bad) { line(x - 6, y - 5, x + 1, y + 2, C_BLACK); line(x - 5, y - 5, x + 2, y + 2, C_BLACK); line(x - 7, y - 4, x + 4, y - 2, C_BLACK); } break;
    case K_POT: pot(x, y, n->rx, ctl_get(n->ctl)); break;
    case K_ANODE: { int j; for (j = -3; j <= 3; j++) { line(x - 30, y + 42 + j, x, y + j, j < 0 ? rgbc(255, 102, 102) : rgbc(204, 0, 0)); line(x, y + j, x + 16, 30 + j, j < 0 ? rgbc(255, 102, 102) : rgbc(204, 0, 0)); }  } break;
    case K_SOCK: ball(x + 4, y + 4, 40, 24, 24, 26, 0); ball(x, y, 40, 200, 192, 170, 40); ball(x, y, 14, 60, 58, 54, 30); for (i = 0; i < 9; i++) disc(x + COS(i * 28 + 14) * 27 / 127, y + SIN(i * 28 + 14) * 27 / 127, 3, GRAY(4)); if (runs()) { ball(x, y, 7, 255, 150, 40, 90); } else ball(x, y, 7, 40, 30, 30, 20); break;
    }
}
static void joint(int x, int y, int r, int cracked)
{
    ball(x, y, r + 2, 190, 120, 50, 20); ball(x, y, r, 196, 200, 210, 70); disc(x, y, r / 3, GRAY(9));
    if (cracked) { circle(x, y, r - 1, C_BLACK); circle(x, y, r - 2, rgbc(51, 51, 51)); disc(x, y, r / 3 + 1, GRAY(5)); }
    else disc(x - r / 3, y - r / 3, r > 5 ? 2 : 1, C_WHITE);
}
static void board_paint(void)
{
    int i, x, y, green = view == 1, x0, y0, x1, y1;
    dfill(0, 24, 448, 314, 116, 120, 132, 60, 62, 72);                    /* the steel frame */
    {   /* the board itself: 60 shades by 16 grains worked out first, then one look-up a dot */
        static u8 tx[60][16][16]; int s, g; x0 = green ? 40 : 36; x1 = green ? 408 : 412;
        for (s = 0; s < 60; s++) for (g = 0; g < 16; g++) {
            int R, G, B; if (green) { R = 32 + g / 2; G = (flip ? 96 : 84) - s / 3 + g; B = flip ? 60 : 52; } else if (flip) { R = 150 - s + g; G = 128 - s + g; B = 70 - s / 2; } else { R = 158 - s + g; G = 104 - s + g; B = 52 - s / 2 + g / 2; }
            dith16(R, G, B, tx[s][g]); }
        for (y = green ? 34 : 28; y < (green ? 324 : 332); y++) { u8 *p = back + (u32)y * SW + x0; int row = (y & 3) << 2, z = (y / 2) * 131, m = (x0 + y) % 14; s = (x0 + y) / 14; for (x = x0; x < x1; x++) { *p++ = tx[s][((x * 7 + z) * 31 >> 4) & 15][row | (x & 3)]; if (++m == 14) { m = 0; s++; } } }
    }
    for (i = 0; i < (int)(sizeof wire / 2); i++) if (in_view(wire[i][0])) {        /* copper: plain on the solder side, a shadow through the board on this one */
        int w = flip ? 4 : 2, j, t; x0 = nx(wire[i][0]); y0 = nd[wire[i][0]].y; x1 = nx(wire[i][1]); y1 = nd[wire[i][1]].y;
        for (j = -w; j <= w; j++) { t = flip ? rgbc(204, 102, 51) : 0; { int a = x0 < x1 ? x0 : x1, b = x0 < x1 ? x1 : x0, q; for (q = a; q <= b; q++) if (flip) pset(q, y0 + j, j == -w ? rgbc(255, 153, 102) : t); else if (green) px(q, y0 + j, 24, 62, 40); else px(q, y0 + j, 112, 76, 34);
            a = y0 < y1 ? y0 : y1; b = y0 < y1 ? y1 : y0; for (q = a; q <= b; q++) if (flip) pset(x1 + j, q, j == -w ? rgbc(255, 153, 102) : t); else if (green) px(x1 + j, q, 24, 62, 40); else px(x1 + j, q, 112, 76, 34); } }
    }
    if (flip) { for (i = 0; i < NN; i++) if (in_view(i)) { int k; for (k = 0; leg(i, k, &x, &y); k++) joint(x, y, 5, st[i] == JOINT_ && k == 1); if (i == P_R12) legend(nx(i) - 38, nd[i].y - 4, nd[i].tag); else if ((VERT(i) && i != P_R2) || i == P_BP) legend(nx(i) + 14, nd[i].y - 4, nd[i].tag); else if (nd[i].kind != K_ANODE) { int lx = nx(i) - (int)strlen(nd[i].tag) * 4; legend(lx < 2 ? 2 : lx, nd[i].y + (nd[i].y > 280 ? -19 : 13), nd[i].tag); } } legend(150, 316 + (green ? 0 : 4), "SOLDER SIDE: LEFT IS RIGHT"); }
    else {
        scenery(); for (i = 0; i < NN; i++) if (in_view(i)) part_draw(i);
        for (i = 0; i < NN; i++) if (in_view(i)) name_at(i);
        if (!green) { legend(96, 44, "TUBE THIS WAY"); }
    }
}
static void cache_put(void) { int y; if (base) for (y = 24; y < 338; y++) memcpy(base + (u32)(y - 24) * 448, back + (u32)y * SW, 448); }
static void cache_get(int x, int y, int w, int h) { int j; if (!base) return; if (x < 0) { w += x; x = 0; } if (x + w > 448) w = 448 - x; for (j = y < 24 ? 24 : y; j < y + h && j < 338; j++) memcpy(back + (u32)j * SW + x, base + (u32)(j - 24) * 448 + x, w); }
static int tubelist[8], ntube;
static void left_draw(void)
{
    int k;
    if (view == 2) { cu_back_draw(tubelist[tubec], val[tubelist[tubec]]); basekey = -1; return; }
    k = view * 2 + flip; if (k != basekey) { board_paint(); cache_put(); basekey = k; } else cache_get(0, 24, 448, 314);
}
static void fresh(void) { basekey = -1; }       /* a part or a setting has changed: paint the board again */

/* ---------------- the right-hand side ---------------- */
static int shape_ok(void) { return grp_ok(G_GEO) && ctl_ok(CT_FOCUS); }
static int colour_ok(void) { return !axe(AX_KR) && !axe(AX_KG) && !axe(AX_KB) && ctl_ok(CT_PURA) && !magnetized; }
static int beams_ok(void) { return ctl_ok(CT_P4A) && ctl_ok(CT_P6A); }
static int all_ok(void) { return !faulty() && !axe(AX_BP) && !axe(AX_HH) && !axe(AX_VH) && shape_ok() && colour_ok() && beams_ok(); }
static void column_paint(void)
{
    int i; dfill(448, 24, 192, 314, 40, 46, 66, 18, 20, 30);
    fill(PX - 9, PY - 8, PW + 18, PH + 16, rgbc(102, 51, 0)); for (i = 0; i < 3; i++) bevel(PX - 9 + i, PY - 8 + i, PW + 18 - 2 * i, PH + 16 - 2 * i, rgbc(204, 153, 102), rgbc(51, 0, 0));
    dfill(IX, IY, IW, IH, 62, 70, 92, 30, 34, 48); bevel(IX, IY, IW, IH, C_PANELH, C_PANELL);
}
static void lamps(void)
{
    static const char *nm[5] = { "ALIVE", "B+ 120", "SHAPE", "COLOUR", "BEAMS" }; int i, ok[5];
    ok[0] = runs() && !faulty(); ok[1] = !axe(AX_BP) && !st[P_Q1] && !st[P_C1]; ok[2] = shape_ok(); ok[3] = colour_ok() && !st[P_Q7] && !st[P_Q8] && !st[P_Q9]; ok[4] = beams_ok();
    fill(452, 150, 180, 42, C_INK); box(452, 150, 180, 42, GRAY(6));
    if (lvl_ == 2) { text8(470, 166, "TRUST YOUR EYES", GRAY(12)); return; }
    for (i = 0; i < 5; i++) { int x = 460 + (i % 2) * 88, y = 154 + i / 2 * 12, lit = ok[i] && (i < 1 || runs()); fill(x, y, 8, 8, lit ? C_LEDG : rgbc(102, 0, 0)); text8(x + 13, y, nm[i], lit ? C_WHITE : GRAY(13)); }
}
static void vtext(char *o, int v) { const char *s = v < 0 ? "-" : ""; v = abs(v); if (v >= 1000 && v % 10 == 0) sprintf(o, "%s%d V", s, v / 10); else sprintf(o, "%s%d.%d V", s, v / 10, v % 10); }
static void scope_trace(const Rd *r, int max, int dim)
{
    int x, y, py = 0; for (x = 0; x < 160; x++) { int v = wave(r->w == W_AC ? W_FLD : r->w, x * 5); if (r->w == W_AC) v = SIN(x * 5); y = IY + 62 - (max ? r->pp * 30 / max : 0) * v / 128; if (x) line(IX + 9 + x, py, IX + 10 + x, y, dim ? rgbc(0, 102, 51) : rgbc(153, 255, 153)); py = y; }
}
static void instrument(void)
{
    Rd r, g; char t[60], u[20]; int p = meas; const Node *n;
    fill(IX + 4, IY + 4, IW - 8, IH - 8, C_INK);
    if (p < 0) { text8(IX + 12, IY + 12, tool ? "OSCILLOSCOPE" : "METER", C_WHITE); text8(IX + 12, IY + 30, "M measures the part", GRAY(14)); text8(IX + 12, IY + 42, "under the cursor.", GRAY(14)); text8(IX + 12, IY + 62, "O swaps meter and", GRAY(12)); text8(IX + 12, IY + 74, "oscilloscope.", GRAY(12)); return; }
    n = &nd[p]; volts_at(p, &r); g.dc = n->dc; g.w = n->w; g.pp = n->pp;
    sprintf(t, "%s %s", tool ? "SCOPE" : power ? "VOLTS" : "OHMS", n->tag); text8(IX + 12, IY + 10, t, C_AMBER);
    if (tool) {
        int m = r.pp > g.pp ? r.pp : g.pp, i; fill(IX + 10, IY + 24, 160, 76, rgbc(0, 26, 13)); for (i = 0; i <= 8; i++) vline(IX + 10 + i * 20 - (i == 8), IY + 24, IY + 99, rgbc(0, 51, 51)); for (i = 0; i < 5; i++) hline(IX + 10, IX + 169, IY + 24 + i * 19, rgbc(0, 51, 51));
        if (!power) { text8(IX + 34, IY + 58, "NO POWER", GRAY(14)); return; }
        if (lvl_ < 2) scope_trace(&g, m, 1); scope_trace(&r, m, 0); vtext(u, r.pp); sprintf(t, "%s p-p", u); text8(IX + 12, IY + 106, t, C_WHITE); if (lvl_ < 2) { vtext(u, g.pp); sprintf(t, "good: %s", u); text8(IX + 12, IY + 118, t, C_SEL); }
        return;
    }
    if (power) {
        if (p == P_Q4 || p == P_C8 || p == P_T3 || p == P_L1 || n->kind == K_ANODE || p == P_FOC) { text8(IX + 12, IY + 34, "NOT WITH THIS METER", C_LEDR); text8(IX + 12, IY + 50, "Pulses of 900 V.", C_WHITE); text8(IX + 12, IY + 62, "Scope, 100:1 probe.", C_WHITE); return; }
        digits(IX + 14, IY + 30, r.dc, 0); text8(IX + 122, IY + 46, p == P_F1 || p == P_SK ? "V AC" : "V DC", C_LEDR);
        if (lvl_ < 2) { vtext(u, g.dc); sprintf(t, "good set: %s", u); text8(IX + 12, IY + 72, t, C_SEL); }
    } else if (!n->ou[0]) { text8(IX + 12, IY + 34, "Nothing to learn", GRAY(14)); text8(IX + 12, IY + 46, "from that in ohms.", GRAY(14)); }
    else {
        int b = st[p] && st[p] != JOINT_, v = b ? n->ob : n->og;
        digits(IX + 14, IY + 30, v, 0); text8(IX + 122, IY + 46, n->ou, C_LEDR);
        if (lvl_ < 2) { if (n->og < 0) strcpy(t, "good part: open"); else sprintf(t, "good part: %d.%d", n->og / 10, n->og % 10); text8(IX + 12, IY + 72, t, C_SEL); }
        text8(IX + 12, IY + 90, b ? v == 0 ? "A dead short." : v < 0 ? "Open. Nothing passes." : "Dried out." : st[p] == JOINT_ ? "Part good, but it is" : "This part is healthy.", b || st[p] == JOINT_ ? C_LEDR : C_LEDG);
        if (st[p] == JOINT_) text8(IX + 12, IY + 102, "cut off from its track", C_LEDR);
    }
}
static void words(void)
{
    char t[90]; const Node *n = &nd[cur]; int x = 12, y = 460;
    fill(0, 338, SW, 142, C_INK); hline(0, SW - 1, 338, C_AMBER);
    if (view == 2) { sprintf(t, "%s", ctl[tubelist[tubec]].name); text(12, 344, t, C_AMBER); text8(12, 408, cu_part(tubelist[tubec]), GRAY(17)); }
    else { sprintf(t, "%s", n->tag); text(12, 344, t, C_AMBER); text8(12 + (int)strlen(t) * 8 + 16, 349, n->what, C_WHITE); }
    wrap(12, 368, 76, 12, 4, msg, msgcol);
    if (!msg[0]) wrap(12, 368, 76, 12, 2, fl[fn].line[1], GRAY(15));
    sprintf(t, "PARTS $%d.%02d   HINTS %d   SLIPS %d", cost / 100, cost % 100, hints, slips); text8(SW - 12 - (int)strlen(t) * 8, 424, t, GRAY(12));
    hline(0, SW - 1, 438, GRAY(6));
#define ACT(s, on) { text8(x, y, s, on); x += ((int)strlen(s) + 2) * 8; }
    y = 444; if (hold || view == 2) { ACT("\x1B \x1A TURN IT", C_SEL); if (view == 2) ACT("\x18 \x19 WHICH", C_WHITE) else ACT("ENTER LET GO", C_WHITE); }
    else { ACT(TURNS(cur) ? "ENTER TURN" : "ENTER LOOK", C_SEL); ACT("M MEASURE", C_WHITE); if (n->fit[0]) ACT("R REPLACE", C_WHITE); ACT("S SOLDER", C_WHITE); }
    ACT("SPACE SEE THE SCREEN", C_WHITE); x = 12; y = 460;
    ACT(power ? "P SWITCH OFF" : "P SWITCH ON", power ? C_LEDR : C_LEDG); if (view != 2) ACT(flip ? "F TURN BACK" : "F TURN OVER", GRAY(17)); ACT(view == 0 ? "TAB NECK BOARD" : view == 1 && ntube ? "TAB YOKE, RINGS" : "TAB MAIN BOARD", GRAY(17)); ACT("C DISCHARGE", charged && !power ? C_SEL : GRAY(17)); if (view == 2 || fl[fn].mag) ACT("D DEGAUSS", GRAY(17)); if (lvl_ < 2) ACT("H HINT", GRAY(17));
#undef ACT
}
static void cursor(u32 now)
{
    const Node *n = &nd[cur]; int c = hold ? C_LEDG : (now / 220) & 1 ? C_SEL : C_WHITE, x0 = nx(cur) - n->rx - 4, y0 = n->y - n->ry - 4, x1 = nx(cur) + n->rx + 4, y1 = n->y + n->ry + 4, i;
    if (view == 2) return;
    for (i = 0; i < 2; i++) { hline(x0, x0 + 7, y0 + i, c); hline(x1 - 7, x1, y0 + i, c); hline(x0, x0 + 7, y1 - i, c); hline(x1 - 7, x1, y1 - i, c); vline(x0 + i, y0, y0 + 7, c); vline(x1 - i, y0, y0 + 7, c); vline(x0 + i, y1 - 7, y1, c); vline(x1 - i, y1 - 7, y1, c); }
    if (hold) { int x = nx(cur), y = n->y, k; for (k = -2; k <= 2; k++) { line(x + k, y - 4, x + 50 + k, y - 44, k < 0 ? rgbc(255, 153, 102) : rgbc(204, 51, 0)); } disc(x, y - 3, 3, GRAY(20)); }       /* the insulated trimmer */
}
static void face_draw(u32 now)
{
    char t[90];
    fill(0, 24, SW, 456, C_INK); fill(FX - 14, 30, FW + 28, FH + 34, C_BEIGE0 + 4); bevel(FX - 14, 30, FW + 28, FH + 34, C_BEIGE0 + 6, C_BEIGE0 + 1); fill(FX - 3, FY - 3, FW + 6, FH + 6, C_BLACK);
    if (full) pic_show(full, FW, FH, FX, FY, now);
    text8(470, 60, "You lean round and", GRAY(16)); text8(470, 72, "look at the screen.", GRAY(16)); if (hold || view == 2) { text8(470, 96, "Your hand stays on", GRAY(16)); text8(470, 108, view == 2 ? ctl[tubelist[tubec]].name : cur == P_BP ? "B+ ADJUST" : cur == P_L1 ? "WIDTH COIL" : cur == P_FOC ? "FOCUS" : nd[cur].kind == K_POT ? nd[cur].tag : "", C_AMBER); text8(470, 126, "\x1B \x1A turn it", C_SEL); }
    text8(470, 156, "F1 crosshatch", GRAY(15)); text8(470, 168, "F2 dots", GRAY(15)); text8(470, 180, "F3 red field", GRAY(15)); text8(470, 192, "F4 white field", GRAY(15)); text8(470, 204, "F5 PLUGE (cutoffs)", GRAY(15));
    text8(470, 234, "SPACE back to work", C_SEL);
    sprintf(t, "%s", fl[fn].line[1]); wrap(28, 412, 72, 12, 2, t, C_WHITE);
}
static u8 *colbg;
static int col_key(void)       /* everything the right-hand side shows */
{
    int i; u32 h = (u32)(meas + 1) * 7 + tool * 3 + power * 5 + magnetized * 11 + 1;
    for (i = 0; i < NN; i++) h = h * 31 + st[i]; for (i = 0; i < 6; i++) h = h * 31 + axv[i] + 16; for (i = 0; i < NCTL; i++) h = h * 31 + val[i] + 64;
    return (int)(h & 0x7FFFFFFF);
}
static void column(void)
{
    int y, k = col_key(); static int seen = -2; if (!colbg) { colbg = (u8 *)malloc((u32)192 * 314); if (!colbg) { column_paint(); lamps(); instrument(); return; } }
    if (k != seen) { column_paint(); lamps(); instrument(); for (y = 0; y < 314; y++) memcpy(colbg + y * 192, back + (u32)(24 + y) * SW + 448, 192); seen = k; }
    else for (y = 0; y < 314; y++) memcpy(back + (u32)(24 + y) * SW + 448, colbg + y * 192, 192);
}
static void frame(int all)
{
    u32 now = ms_now();
    if (picdirty) { pic_make(); all = 1; }
    if (face) { if (all) face_draw(now); else if (animated() && full) pic_show(full, FW, FH, FX, FY, now); if (all || animated()) { vid_vsync(); vid_present(); } return; }
    if (all) { left_draw(); column(); words(); }
    else if (view != 2) cache_get(nx(cur) - nd[cur].rx - 6, nd[cur].y - 50, nd[cur].rx * 2 + 70, nd[cur].ry * 2 + 60);
    cursor(now); if (all || animated()) pic_show(&small_[0][0], PW, PH, PX, PY, now);
    vid_vsync(); vid_present();
}

/* ---------------- hands on: a closer look ---------------- */
static void panel_open(const char *title)
{
    dfill(40, 40, 560, 380, 40, 46, 66, 14, 16, 26); bevel(40, 40, 560, 380, C_PANELH, C_BLACK); box(43, 43, 554, 374, C_AMBER); textc(320, 52, title, C_AMBER);
}
static int wait_enter(void) { int k; for (;;) { k = key_wait(); if (k == K_F12) vid_shot("CHASSIS.BMP"); else if (k == K_ENTER || k == ' ' || k == K_ESC) return k; } }
static void big_can(int x, int y, int bad, int turned)
{
    int i, j, w = 42; for (j = 0; j < 120; j++) for (i = -w; i <= w; i++) { int l = 150 - iabs_(i + 14) * 2; if (l < 30) l = 30; px(x + i, y + j, 30 * l / 100, 52 * l / 100, 120 * l / 100); }
    for (j = 0; j < 120; j++) for (i = 0; i < 14; i++) px(x + (turned ? -w + 4 : w - 18) + i, y + j, 200 - i * 4, 200 - i * 4, 190); for (i = 0; i < 4; i++) hline(x + (turned ? -w + 7 : w - 15), x + (turned ? -w + 14 : w - 8), y + 16 + i * 26, C_BLACK);
    for (j = -10; j <= 10; j++) { int q = 42 - j * j * 4 / 10; hline(x - q, x + q, y + j - (bad ? 0 : 0), dith(0, j & 3, 190 - j * 4, 194 - j * 4, 200 - j * 4)); }
    if (bad) { for (j = 0; j < 16; j++) { int q = 34 - j * j / 9; hline(x - q, x + q, y - 4 - j, dith(1, j & 3, 214 - j * 2, 206 - j * 2, 180)); } for (i = 0; i < 40; i++) disc(x - 16 + (i * 13) % 34, y - 14 + (i * 7) % 12, 2, rgbc(102, 51 + (i & 1) * 51, 0)); }
    else { line(x - 24, y, x + 24, y, GRAY(9)); line(x, y - 7, x, y + 7, GRAY(9)); }
    vline(x - 16, y + 120, y + 150, GRAY(19)); vline(x + 16, y + 120, y + 150, GRAY(19)); vline(x - 15, y + 120, y + 150, GRAY(12)); vline(x + 17, y + 120, y + 150, GRAY(12));
}
static void look(void)
{
    const Node *n = &nd[cur]; const char *s; int x = 320, y = 130, i, j, b = st[cur]; char t[80];
    sprintf(t, "%s   %s", n->tag, n->what); panel_open(t); mins++;
    if (flip) {
        joint(230, 200, 44, 0); joint(410, 200, 44, b == JOINT_); fill(180, 330, 0, 0, 0);
        s = b == JOINT_ ? "There. A fine dark ring all the way round the leg. It touches, most days. That is the fault." : "Shiny, smooth, and it climbs up the leg like a little volcano. A good joint.";
    } else switch (n->kind) {
        case K_CAN: big_can(x, y + 10, b, 0); s = b ? "The top has domed, and brown crust has come out of the vent. It has boiled dry." : "Flat top, clean vent. That looks healthy. Looks are not proof: the meter knows better."; break;
        case K_RES: for (i = -90; i <= 90; i++) for (j = -22; j <= 22; j++) { int l = 140 - iabs_(j + 6) * 4, r = b ? 60 : 110, g = b ? 44 : 160, bl = b ? 34 : 190; px(x + i, y + 70 + j, r * l / 100, g * l / 100, bl * l / 100); } if (!b) for (i = 0; i < 4; i++) fill(x - 60 + i * 34, y + 48, 12, 45, i == 3 ? rgbc(204, 153, 51) : i == 2 ? rgbc(255, 102, 0) : rgbc(204, 0, 0)); else for (i = 0; i < 200; i++) disc(x - 70 + (i * 37) % 140, y + 52 + (i * 17) % 38, 1 + i % 3, i & 1 ? C_BLACK : rgbc(51, 26, 0)); hline(x - 140, x - 91, y + 70, GRAY(18)); hline(x + 91, x + 140, y + 70, GRAY(18));
            s = b ? "Scorched black, and the colour bands have gone. It smells like it, too." : "Clean paint, bright bands. No sign of heat."; break;
        case K_FUSE: for (i = -100; i <= 100; i++) for (j = -20; j <= 20; j++) { int l = 230 - j * j / 3; if (b) l = l * (iabs_(i) < 60 ? 20 + iabs_(i) : 90) / 100; px(x + i, y + 70 + j, l, l, l); } fill(x - 120, y + 46, 34, 49, GRAY(17)); fill(x + 86, y + 46, 34, 49, GRAY(17)); if (!b) hline(x - 86, x + 86, y + 70, C_BLACK); else { line(x - 86, y + 70, x - 60, y + 78, GRAY(4)); line(x + 60, y + 78, x + 86, y + 70, GRAY(4)); }
            s = b ? "Black and silver inside the glass. That was not a tired fuse: it went with a bang, on a short." : "The wire is whole. A fuse like this never died of anything."; break;
        case K_SOCK: ball(x, y + 70, 66, 200, 192, 170, 40); ball(x, y + 70, 24, 60, 58, 54, 30); if (runs()) { ball(x, y + 70, 15, 255, 150, 40, 100); s = "Down the neck, a steady orange glow. The heater runs, so the flyback runs."; } else s = "Dark. The heater is fed by the flyback, so no glow means no horizontal output."; break;
        case K_TO3: for (i = -70; i <= 70; i++) hline(x - 40 + iabs_(i) / 3, x + 40 - iabs_(i) / 3, y + 70 + i, GRAY(14)); disc(x, y + 14, 8, GRAY(3)); disc(x, y + 126, 8, GRAY(3)); ball(x, y + 70, 36, 168, 170, 176, 62); s = b ? "Nothing to see. They nearly always die without a mark. Ask the meter, with the power off." : "A metal can and two screws. It keeps its secrets: ask the meter."; break;
        case K_Q: case K_BR: slab(x - 46, y + 20, 92, 90, 44, 44, 48); for (i = -1; i <= 1; i++) { vline(x + i * 28, y + 110, y + 150, GRAY(19)); vline(x + i * 28 + 1, y + 110, y + 150, GRAY(12)); } if (b == SHORT_) { ball(x + 10, y + 60, 12, 60, 30, 20, 60); disc(x + 10, y + 60, 6, C_BLACK); line(x + 10, y + 60, x + 34, y + 34, C_BLACK); s = "A small crater in the case, with a crack running from it. That one is finished."; } else s = b == OPEN_ ? "Dull and discoloured, but whole. The meter will tell you more." : b == JOINT_ ? "It looks new. Whatever is wrong here is not inside this part." : "Clean and flat. Nothing wrong that the eye can find."; break;
        case K_CAP: slab(x - 60, y + 30, 120, 76, 150, 74, 30); if (b) { for (i = 0; i < 4; i++) line(x - 20 + i, y + 32, x + 14 + i, y + 104, C_BLACK); s = "Split from top to bottom. A cracked tuning capacitor lets the high voltage run away."; } else s = "Whole, with 1600 V printed on the side. The number that matters most on it."; break;
        case K_FLY: ball(x, y + 70, 70, 150, 60, 34, 70); for (i = 0; i < 6; i++) circle(x, y + 70, 60 - i * 9, rgbc(102, 51, 0)); ball(x, y + 70, 16, 74, 74, 80, 50); s = "No cracks, no burnt spot, no smell of fish. This is the one part you never want to need."; break;
        case K_ANODE: ball(x, y + 70, 40, 180, 30, 30, 60); s = charged ? "The rubber cap goes to the tube. The tube is a glass capacitor, and it is still full. C empties it." : "Empty. It creeps back up by itself, so do it again if you go for lunch."; break;
        default: slab(x - 60, y + 20, 120, 90, 60, 60, 66); s = b == JOINT_ ? "It sits a little loose. Parts do not come loose. Joints do: F turns the board over." : "Nothing burnt, nothing cracked, nothing loose on this side."; }
    wrap(76, 322, 60, 14, 3, s, C_WHITE); { char q[70]; sprintf(q, "On an Electrohome G07 this is %s.", g07[cur]); text8(320 - (int)strlen(q) * 4, 374, q, GRAY(14)); } textc(320, 392, "ENTER", C_SEL); vid_vsync(); vid_present(); wait_enter();
}

/* ---------------- hands on: the iron ---------------- */
static int joints(int count, int taking, const char *title)       /* 1 when all are done, 0 for ESC */
{
    int i = 0, on = 0, h = 0, k, done[4], j; u32 last = ms_now(), now; const char *m = "ENTER puts the iron on. ENTER again lifts it, when the solder shines."; int mc = C_WHITE;
    memset(done, 0, sizeof done); if (count > 4) count = 4;
    while (i < count) {
        k = key_get(); now = ms_now(); if (now - last > 90) last = now - 90;
        if (k == K_ESC) return 0; if (k == K_F12) vid_shot("IRON.BMP");
        if (k == '`' && auto_mode) return 1;
        if (on) h += (int)(now - last) * 2 / 3; else if (h > 0) h -= (int)(now - last); if (h < 0) h = 0; last = now;
        if ((k == K_ENTER || k == ' ') && !on && h < 250) { on = 1; snd_sfx(SFX_TICK); }
        else if ((k == K_ENTER || k == ' ') && on) {
            on = 0;
            if (h < 520) { m = "Too soon: grey and lumpy. That is how dry joints are made. Again."; mc = C_SEL; snd_sfx(SFX_BUZZ); }
            else { done[i++] = 1; h = 0; m = taking ? "It runs, the sucker takes it, and the leg is free." : "Bright, and it flowed up the leg. Do not breathe on it."; mc = C_LEDG; snd_sfx(SFX_OK); }
        }
        if (on && h > 900) { on = 0; m = "Too long: the copper starts to lift from the board. Let it cool."; mc = C_LEDR; snd_sfx(SFX_BUZZ); }
        panel_open(title);
        for (j = 0; j < count; j++) { int x = 320 + (2 * j - count + 1) * 62, y = 190, hot = j == i ? h : 0; ball(x, y, 36, 190, 120, 50, 20);
            if (taking && done[j]) { ball(x, y, 14, 40, 26, 14, 10); } else if (!taking && !done[j] && hot < 520) { ball(x, y, 14, 40, 26, 14, 10); disc(x, y, 9, GRAY(16)); if (hot > 300) ball(x, y, 20, 150, 150, 150, 20); } else { ball(x, y, 27, hot > 520 || done[j] ? 226 : 150, hot > 520 || done[j] ? 230 : 152, hot > 520 || done[j] ? 240 : 156, hot > 520 || done[j] ? 100 : 30); disc(x, y, 9, GRAY(9)); }
            if (j == i) { int q, L = on ? 0 : 26; for (q = -5; q <= 5; q++) line(x + 12 + L + q / 2, y - 12 - L + q / 2, x + 120 + L + q, y - 90 - L + q, q < 0 ? GRAY(20) : GRAY(12)); if (on) for (q = 0; q < 3; q++) { int s = (int)(now / 30 + q * 21) % 60; circle(x - 6 + SIN(s * 8) * 6 / 127, y - 30 - s, 2 + s / 16, GRAY(14 - s / 6)); } } }
        fill(160, 268, 320, 18, GRAY(3)); fill(160 + 520 * 320 / 1000, 268, 380 * 320 / 1000, 18, rgbc(0, 102, 0)); box(159, 267, 322, 20, GRAY(14)); fill(160, 272, h * 320 / 1000, 10, h < 520 ? C_AMBER : C_LEDG);
        text8(160, 292, "cold", GRAY(14)); text8(350, 292, "it flows", C_LEDG); text8(444, 292, "burnt", C_LEDR);
        wrap(80, 330, 60, 14, 2, m, mc); textc(320, 388, "ENTER", C_SEL); vid_vsync(); vid_present();
    }
    return 1;
}
static int choose(const char *title, const char *const *o, int n, const char *q)       /* shuffled; returns the original number, -1 for ESC */
{
    int ord[3], i, j, t, s = 0, k; for (i = 0; i < n; i++) ord[i] = i; for (i = n - 1; i > 0; i--) { j = rand() % (i + 1); t = ord[i]; ord[i] = ord[j]; ord[j] = t; }
    for (;;) {
        panel_open(title); textc(320, 100, q, C_WHITE);
        for (i = 0; i < n; i++) { int y = 140 + i * 56; fill(150, y, 340, 42, i == s ? C_PANELL : C_PANEL); bevel(150, y, 340, 42, i == s ? C_SEL : C_PANELH, C_BLACK); textc(320, y + 13, o[ord[i]], i == s ? C_WHITE : GRAY(15)); }
        vid_vsync(); vid_present(); k = key_wait();
        if (k == K_UP) s = (s + n - 1) % n; if (k == K_DOWN) s = (s + 1) % n; if (k == K_ESC) return -1; if (k == K_F12) vid_shot("PARTS.BMP"); if (k == K_ENTER || k == ' ') return ord[s]; if (k == '`' && auto_mode) return 0;
        snd_sfx(SFX_TICK);
    }
}
static int which_way(void)       /* polarity: 1 right, 0 ESC */
{
    int turned = rand() & 1, k, i;
    for (;;) {
        panel_open("WHICH WAY ROUND?"); fill(210, 330, 220, 14, rgbc(153, 102, 51)); textbig(232, 344, "+", C_WHITE, 2); textbig(392, 344, "-", C_WHITE, 2);
        big_can(320, 120, 0, turned); wrap(76, 100, 18, 12, 4, "The board is marked. The stripe on the can is minus.", GRAY(18));
        for (i = 0; i < 1; i++) textc(320, 388, "\x1B \x1A turn it    ENTER push it in", C_SEL); vid_vsync(); vid_present(); k = key_wait();
        if (k == K_LEFT || k == K_RIGHT) { turned ^= 1; snd_sfx(SFX_TICK); } if (k == K_ESC) return 0; if (k == K_F12) vid_shot("POLARITY.BMP"); if (k == '`' && auto_mode) return 1;
        if (k == K_ENTER || k == ' ') { if (!turned) return 1; slips++; snd_sfx(SFX_BUZZ); panel_open("STOP"); wrap(100, 150, 54, 16, 4, "Ed's hand is on your wrist. \"Backwards, that one boils in ten seconds and then it goes off like a pistol. Stripe to minus.\"", C_SEL); textc(320, 388, "ENTER", C_SEL); vid_present(); wait_enter(); }
    }
}
static int guard(void)       /* safe to touch it? */
{
    if (power) { say("Ed clears his throat. \"Off. At the switch. Then we talk.\"", C_LEDR); snd_sfx(SFX_BUZZ); return 0; }
    if (charged && (cur == P_Q4 || cur == P_C8 || cur == P_T3 || cur == P_L1 || cur == P_FOC || cur == P_AN || cur >= FIRST_NB)) {
        int i; for (i = 0; i < 24; i++) line(rand() % SW, rand() % 330, nx(cur), nd[cur].y, i & 1 ? C_WHITE : rgbc(153, 204, 255)); vid_present(); snd_sfx(SFX_BUZZ); for (i = 0; i < 12; i++) vid_vsync();
        charged = 0; slips++; say("CRACK. Your elbow has hit the shelf. The tube was still charged: 25,000 volts. It is empty now. Next time, C first.", C_LEDR); return 0; }
    return 1;
}
static void swap_part(void)
{
    const Node *n = &nd[cur]; char t[70]; int c, k = n->legs > 3 ? 3 : n->legs; static const char *ws[3] = { "mica washer, paste on both sides", "paste, no washer", "nothing, screw it straight on" };
    if (!n->fit[0]) { say("That is an adjustment, not a spare part. ENTER to turn it.", GRAY(18)); return; }
    if (cur == P_T3) { say("The flyback costs more than the set is worth, and nothing says it is bad. Leave it.", GRAY(18)); return; }
    if (!guard()) return;
    if (n->kind == K_FUSE) { sprintf(t, "%s is marked %s. What do you put in?", n->tag, n->fit[0]); c = choose("A NEW FUSE", n->fit, 3, t); if (c < 0) return; if (c) { slips++; snd_sfx(SFX_BUZZ); say(c == 1 ? "\"That many amps? Then the wiring is the fuse,\" says Ed, and takes it back." : "Ed says nothing. He puts the bit of wire in the bin, and looks at you until you pick another.", C_SEL); return; } st[cur] = OK_; cost += 45; mins += 2; snd_sfx(SFX_CLICK); say("A new fuse, the same value. If it blows, it is telling you something.", C_LEDG); fresh(); return; }
    sprintf(t, "TAKE OUT %s", n->tag); if (popups > 2 && k > 2) k = 2;
    if (!joints(k, 1, t)) { say("You leave it where it is.", GRAY(16)); return; }
    sprintf(t, "%s: FROM THE PARTS DRAWER", n->tag); 
    for (;;) { c = choose(t, n->fit, 3, n->what); if (c < 0) c = 0; if (!c) break; slips++; snd_sfx(SFX_BUZZ); panel_open("NOT THAT ONE");
        wrap(100, 150, 54, 16, 5, n->kind == K_CAN ? "Capacity as marked or a little more, voltage as marked or higher. Never lower: a capacitor does not forgive that." : n->kind == K_RES ? "The ohms must match, and so must the watts. Too small a body and it burns where it stands." : "It must stand the same voltage and the same power, and be the same way inside. Close is not the same.", C_SEL); textc(320, 388, "ENTER", C_SEL); vid_present(); wait_enter(); }
    if (n->kind == K_TO3) while ((c = choose("BETWEEN IT AND THE FRAME", ws, 3, "The metal can carries the supply. The frame is earth.")) != 0) { if (c < 0) break; slips++; snd_sfx(SFX_BUZZ); panel_open("BANG, NEARLY"); wrap(100, 150, 54, 16, 4, "Without the mica washer the can touches the frame, and you have built a short yourself. Without paste the heat stays in and it dies by Friday.", C_SEL); textc(320, 388, "ENTER", C_SEL); vid_present(); wait_enter(); }
    if (n->kind == K_CAN) which_way();
    sprintf(t, "SOLDER %s IN", n->tag); joints(k, 0, t);
    popups++; mins += 10; cost += n->kind == K_CAN ? 180 : n->kind == K_TO3 ? 640 : n->kind == K_BR ? 220 : 90;
    if (st[cur] == JOINT_) say("New part, new joints, and it is cured. The old part tests perfect: it was only the solder.", C_LEDG); else if (st[cur]) say("Out with the old. The new one sits flat and shines. Did anything else suffer with it?", C_LEDG); else { slips++; say("The old one tests perfect on the bench. That was a guess. Measure first.", C_SEL); }
    st[cur] = OK_; fresh();
}
static void solder(void)
{
    if (!guard()) return;
    if (!joints(2, 0, "RESOLDER THE JOINTS")) return;
    mins += 5; if (st[cur] == JOINT_) { st[cur] = OK_; say("Old solder off, fresh solder on. The ring is gone, and so is the fault.", C_LEDG); } else say("Good joints made fresh. No harm done, and nothing cured.", GRAY(18));
    fresh();
}
static void mains(void)
{
    int i; power ^= 1; snd_sfx(SFX_THUNK); t_power = ms_now(); mins++; picdirty = 1; if (view == 1) fresh();
    if (!power) { say("Off. The rough supply drains by itself. The tube does not: C, before you touch anything near it.", GRAY(18)); return; }
    if (st[P_F1]) { say("Click. Nothing. No hum, no crackle.", C_WHITE); return; }
    if (st[P_F2] && st[P_BR] != SHORT_) { say("A faint hum, and that is all. Something is alive in there, but not much.", C_WHITE); return; }
    if (st[P_BR] == SHORT_ || st[P_Q4] == SHORT_) { st[st[P_BR] == SHORT_ ? P_F1 : P_F2] = OPEN_; fresh(); slips++; for (i = 0; i < 3; i++) { fill(0, 24, SW, 314, C_WHITE); vid_present(); vid_vsync(); vid_vsync(); } snd_sfx(SFX_BUZZ); say("BANG. There goes the fuse. Whatever killed the last one is still in there.", C_LEDR); return; }
    if (st[P_C8] && !st[P_Q4]) { st[P_Q4] = SHORT_; st[P_F2] = OPEN_; fresh(); slips++; snd_sfx(SFX_BUZZ); charged = 1; say("It lives! For one second. Then BANG: the kick ran far over the limit and took the new Q4 with it. Look at what SETS that kick, beside it.", C_LEDR); return; }
    if (runs()) { charged = 1; say(faulty() ? "It lights. Look at the screen before you touch anything: what does it tell you?" : all_ok() ? "It lives." : "It lives. Every part is good now. What is left is adjustment.", faulty() ? C_WHITE : C_LEDG); }
    else say("The fuse holds, but the tube stays dark. The supply is there. Something after it is not working.", C_WHITE);
}
static void turn(int c, int by)
{
    if (is_ax(c)) { int v = axv[AX_(c)] + by; if (v < -10 || v > 10) return; axv[AX_(c)] = v; if (!axe(c)) snd_sfx(SFX_OK); else snd_sfx(SFX_TICK); if (c == AX_BP && !tool) meas = P_R2; }
    else { int v = val[c] + by, was = ctl_ok(c); if (ctl[c].wrap) { int q = ctl[c].hi + 1; v = (v % q + q) % q; } if (v < ctl[c].lo || v > ctl[c].hi) return; val[c] = v; if (!was && ctl_ok(c)) snd_sfx(SFX_OK); else snd_sfx(SFX_TICK); }
    picdirty = 1;
    if (view < 2 && basekey == view * 2 && !flip) { int y, x0 = nd[cur].x - nd[cur].rx - 3, w = nd[cur].rx * 2 + 8; part_draw(cur); if (x0 + w > 448) w = 448 - x0; for (y = nd[cur].y - nd[cur].ry - 3; y < nd[cur].y + nd[cur].ry + 5; y++) if (y >= 24 && y < 338) memcpy(base + (u32)(y - 24) * 448 + x0, back + (u32)y * SW + x0, w); }     /* only the slot has moved */
}
static void hint(void)
{
    int i = 0, f = 0; const Fault *q = &fl[fn];
    hints++; while (f < 4 && q->bad[f].st) { if (!st[q->bad[f].p]) i++; f++; }
    if (!faulty()) { say(!axe(AX_BP) ? !shape_ok() ? "Size, centre, tilt and focus come next. The controls are along the rear edge, and the yoke is on the neck." : !colour_ok() ? "Now colour: degauss (D), purity on the red field, and the cutoffs on the neck board with PLUGE (F5)." : !beams_ok() ? "Convergence last: the four-pole rings, on the crosshatch." : "Everything is right. Switch it on and look." : "B+ first. VR1, with the meter on R2, until it reads 120.0 volts.", C_SEL); return; }
    say(q->hint[hints > 3 ? 3 : hints - 1 < i ? (i < 3 ? i : 3) : hints - 1], C_SEL);
}
static int step_to(int from, int dx, int dy)
{
    int i, best = from, bs = 1 << 30, x0 = nx(from), y0 = nd[from].y;
    for (i = 0; i < NN; i++) if (i != from && in_view(i)) { int a = (nx(i) - x0) * dx + (nd[i].y - y0) * dy, c = abs((nx(i) - x0) * dy) + abs((nd[i].y - y0) * dx), s; if (a <= 4) continue; s = a + c * 2; if (c > a * 3) continue; if (s < bs) { bs = s; best = i; } }
    return best;
}
static void ending(int stars)
{
    int i, y = 150; panel_open("IT GOES HOME TODAY"); for (i = 0; i < 3; i++) if (fl[fn].why[i]) y += 14 * wrap(76, y, 60, 14, 3, fl[fn].why[i], C_WHITE) + 4;
    for (i = 0; i < 3; i++) { int j, x = 270 + i * 50; for (j = 0; j < 5; j++) { int a = j * 256 / 5 - 64, b = a + 102; line(x + COS(a) * 18 / 127, 110 + SIN(a) * 18 / 127, x + COS(b) * 18 / 127, 110 + SIN(b) * 18 / 127, i < stars ? C_SEL : GRAY(7)); } if (i < stars) disc(x, 110, 6, C_SEL); }
    { char t[60]; sprintf(t, "Parts $%d.%02d    hints %d    slips %d", cost / 100, cost % 100, hints, slips); textc(320, 340, t, C_AMBER); } textc(320, 388, "ENTER", C_SEL); vid_vsync(); vid_present(); snd_jingle(JING_WIN); wait_enter();
}
int fault_job(int n, int level)
{
    int k, dirty = 1, i, sure = 0, stars, nk, won = 0; u32 tl = 0, tw = 0; const Fault *q;
    if (n < 0 || n >= NF) n = 0;
    fn = n; q = &fl[n]; lvl_ = level < 0 ? 0 : level > 2 ? 2 : level;
    memset(st, 0, sizeof st); memset(axv, 0, sizeof axv); memset(axi, 0, sizeof axi); memset(val, 0, sizeof(int) * NCTL); memset(ideal, 0, sizeof(int) * NCTL);
    for (i = 0; i < 4 && q->bad[i].st; i++) st[q->bad[i].p] = q->bad[i].st;
    ntube = 0;
    for (i = 0; i < 6 && q->off[i].by; i++) { int c = q->off[i].ctl, by = q->off[i].by; if (is_ax(c)) axi[AX_(c)] = -by; else { ideal[c] = ctl[c].wrap || c >= CT_PURA ? abs(by) : -by; if (c == CT_TILT) tubelist[ntube++] = c; if (c == CT_PURS || c == CT_P4S) { ideal[c - 1] = 2 + rand() % 20; tubelist[ntube++] = c - 1; tubelist[ntube++] = c; } } }
    magnetized = q->mag; blot_u = 110; blot_v = -90; jitter_x = jitter_y = jitter_k = 0; pattern = PAT_HATCH;
    power = 0; charged = 1; cur = P_F1; view = flip = tool = hints = slips = cost = mins = hold = face = tubec = popups = 0; meas = -1; basekey = -1; picdirty = 1;
    if (!base) base = (u8 *)malloc((u32)448 * 314);
    unclip(); pal_apply(64, 7); fill(0, 0, SW, SH, C_INK); dfill(0, 0, SW, 24, 44, 52, 80, 24, 28, 44); text8(12, 8, q->name, C_AMBER); text8(20 + (int)strlen(q->name) * 8, 8, "THE CHASSIS, FROM ABOVE. YOU ARE AT THE BACK.", GRAY(16));
    say(q->line[1], C_WHITE);
    for (;;) {
        if (dirty || ms_now() - tl > 90) { tl = ms_now(); frame(dirty); dirty = 0; }
        if (!won && power && all_ok()) { won = 1; tw = ms_now(); hold = 0; face = 1; pattern = PAT_HATCH; picdirty = dirty = 1; snd_jingle(JING_STAR); }
        if (won && ms_now() - tw > 1600) break;
        k = key_get(); if (!k) { vid_vsync(); continue; }
        if (won) continue;
        if (k == K_F12) { vid_shot("CHASSIS.BMP"); continue; }
        if (sure) { sure = 0; dirty = 1; if (k == 'y' || k == 'Y' || k == K_ENTER) return -1; say("Good. It has not beaten you yet.", C_WHITE); continue; }
        dirty = 1;
        if (k >= K_F1 && k <= K_F5) { pattern = (k - K_F1) >> 8; picdirty = 1; continue; }
        if (k == ' ') { face ^= 1; basekey = -1; continue; }
        if (k == '`' && auto_mode) { memset(st, 0, sizeof st); memcpy(axv, axi, sizeof axv); memcpy(val, ideal, sizeof(int) * NCTL); magnetized = 0; power = 1; picdirty = 1; continue; }     /* test hook */
        if (hold || view == 2) {
            int c = view == 2 ? tubelist[tubec] : nd[cur].ctl;
            if (k == K_LEFT || k == K_RIGHT) { turn(c, k == K_RIGHT ? 1 : -1); if (view != 2 && !face) dirty = 1; continue; }
            if (view == 2 && (k == K_UP || k == K_DOWN)) { tubec = (tubec + (k == K_UP ? ntube - 1 : 1)) % ntube; snd_sfx(SFX_TICK); continue; }
            if (view != 2 && (k == K_ENTER || k == K_ESC || k == K_UP || k == K_DOWN)) { hold = 0; say("", C_WHITE); continue; }
        }
        nk = cur;
        switch (k) {
        case K_LEFT: nk = step_to(cur, -1, 0); break; case K_RIGHT: nk = step_to(cur, 1, 0); break; case K_UP: nk = step_to(cur, 0, -1); break; case K_DOWN: nk = step_to(cur, 0, 1); break;
        case K_ENTER: if (view == 2) break; if (TURNS(cur) && !flip) { hold = 1; snd_sfx(SFX_CLICK); say(nd[cur].ctl == AX_BP ? "The insulated trimmer is in the slot. Watch the meter: 120.0 volts." : cur == P_L1 ? "Plastic tool in the core. A steel one would change the coil while you look." : "The insulated trimmer is in the slot. SPACE shows you the whole screen while you turn.", C_WHITE); if (nd[cur].ctl == AX_BP) { meas = P_R2; tool = 0; } } else { look(); fresh(); } break;
        case 'm': case 'M': if (view == 2) break; meas = cur; snd_sfx(SFX_CLICK); mins++; if (cur == P_AN) say("Twenty-five thousand volts? Not with that meter, and not with that arm.", C_LEDR); else say("", C_WHITE); break;
        case 'o': case 'O': tool ^= 1; if (view != 2) meas = cur; snd_sfx(SFX_CLICK); break;
        case 'p': case 'P': mains(); break;
        case 'c': case 'C': if (power) say("Discharge it while it is being charged? That could take all day.", C_SEL); else if (charged) { charged = 0; mins++; snd_sfx(SFX_THUNK); say("Clip lead to the frame, screwdriver under the rubber cap: CRACK. Empty. One hand in your pocket, as taught.", C_LEDG); } else say("Not even a tick. It is empty. A good habit all the same.", GRAY(18)); break;
        case 'd': case 'D': if (!power) { say("The coil needs a set that is running, or you cannot see what you are doing.", GRAY(18)); break; } snd_sfx(SFX_DEGAUSS); for (i = 0; i < 6; i++) { jitter_x = (i & 1 ? 1 : -1) * (6 - i) * 40; pic_make(); left_draw(); column(); pic_show(&small_[0][0], PW, PH, PX, PY, ms_now()); vid_present(); } jitter_x = 0; picdirty = 1; say(magnetized ? "The colours swirl, settle, and the stain is gone." : "The colours swirl and come back as they were. It was not magnetised.", magnetized ? C_LEDG : GRAY(18)); magnetized = 0; break;
        case 'f': case 'F': if (view == 2) break; if (power) { say("Turn it over with the power on? Off first.", C_LEDR); break; } flip ^= 1; snd_sfx(SFX_THUNK); say(flip ? "The solder side. Everything is mirrored now: left is right." : "", GRAY(18)); break;
        case K_TAB: view = view == 0 ? 1 : view == 1 && ntube ? 2 : 0; flip = 0; if (view == 1) cur = P_SK; if (view == 0) cur = P_IC1; nk = cur; say("", C_WHITE); snd_sfx(SFX_CLICK); break;
        case 'r': case 'R': if (view == 2) break; swap_part(); break;
        case 's': case 'S': if (view == 2) break; solder(); break;
        case 'h': case 'H': if (lvl_ < 2) hint(); break;
        case K_ESC: sure = 1; say("Give up on this set?   Y yes    any other key: no", C_LEDR); break;
        default: dirty = 0; }
        if (nk != cur) { cur = nk; snd_sfx(SFX_TICK); say("", C_WHITE); }
    }
    stars = 3 - (slips > 0) - (slips > 2 || hints > 3); if (stars < 1) stars = 1;
    ending(stars); return stars;
}

/* /BENCH */
void chassis_bench(u32 *t)
{
    int i; u32 a; memset(st, 0, sizeof st); memset(axv, 0, sizeof axv); memset(axi, 0, sizeof axi); memcpy(val, ideal, sizeof(int) * NCTL); if (!base) base = (u8 *)malloc((u32)448 * 314);
    power = 1; view = flip = face = hold = 0; meas = P_C1; cur = P_VS; fn = 2; st[P_C1] = DRY_; pattern = PAT_HATCH; magnetized = 0;
    a = ms_now(); board_paint(); cache_put(); basekey = 0; t[0] = ms_now() - a;
    a = ms_now(); for (i = 0; i < 4; i++) pic_make(); t[1] = (ms_now() - a) / 4;
    frame(1); a = ms_now(); for (i = 0; i < 4; i++) frame(1); t[2] = (ms_now() - a) / 4;
    a = ms_now(); for (i = 0; i < 4; i++) frame(0); t[3] = (ms_now() - a) / 4;
    face = 1; frame(1); a = ms_now(); for (i = 0; i < 4; i++) frame(0); t[4] = (ms_now() - a) / 4; face = 0; st[P_C1] = 0; power = 0;
}
