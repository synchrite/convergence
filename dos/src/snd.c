/* Sound: AdLib (OPL2) music and effects, Sound Blaster drums and effects, PC speaker fallback.
   The music is stepped from the timer interrupt (sys.c calls snd_tick 146 times a second), so the
   tempo does not depend on how long the screen takes to draw.
   With a Sound Blaster (DSP 2 or later) the drums are samples, mixed a little ahead of the card's place in a ring
   that it plays for ever; that leaves nine AdLib channels: 0 bass, 1 2 6 chord, 3 melody, 4 arpeggio, 5 effects,
   7 sub bass, 8 echo. Without one, channels 6 to 8 become the chip's own rhythm voices and the chord has two notes. */
#include <i86.h>
#include <conio.h>
#include <ctype.h>
#include "cc.h"

int snd_adlib, snd_sb, snd_music_on = 1, snd_sfx_on = 1;
int snd_no_adlib, snd_no_sb;
volatile int snd_ready;                /* the timer interrupt may call snd_tick */
int sb_base = 0x220, sb_irq = 5, sb_dma = 1, sb_ver;

/* ---------------- OPL2 ---------------- */
static volatile int in_tick;          /* set while the timer interrupt is using the chip */
static void opl(int reg, int val)
{
    int i, guard = !in_tick;
    if (guard) _disable();           /* an address and its data must not be split by the interrupt */
    outp(0x388, reg); for (i = 0; i < 6; i++) inp(0x388);
    outp(0x389, val); for (i = 0; i < 35; i++) inp(0x388);
    if (guard) _enable();
}
static int adlib_detect(void)
{
    int a, b, i;
    opl(4, 0x60); opl(4, 0x80); a = inp(0x388);
    opl(2, 0xFF); opl(4, 0x21);
    for (i = 0; i < 400; i++) inp(0x388);
    b = inp(0x388);
    opl(4, 0x60); opl(4, 0x80);
    return (a & 0xE0) == 0 && (b & 0xE0) == 0xC0;
}
typedef struct { u8 mc, cc, ml, cl, mad, cad, msr, csr, mw, cw, fb; } Ins;
enum { I_LEAD, I_BASS, I_PAD, I_PLUCK, I_TICK, I_CHIME, I_HUM, I_BUZZ, I_KICK, I_EBASS, I_SNARE, I_HAT, I_STAB, I_MEL,
    I_FATB, I_BRASS, I_HOOK, I_ROUND, I_UPRT, I_EPNO, I_HORN, I_REED, I_TOCK };
static const Ins ins[] = {
    {0x21, 0x21, 0x1A, 0x00, 0xF2, 0xF2, 0x53, 0x74, 0, 0, 0x0C},  /* lead */
    {0x01, 0x01, 0x10, 0x00, 0xF2, 0xF3, 0x66, 0x77, 0, 0, 0x08},  /* bass */
    {0x61, 0x21, 0x20, 0x06, 0x53, 0x64, 0x24, 0x25, 0, 0, 0x02},  /* pad */
    {0x02, 0x01, 0x18, 0x02, 0xF4, 0xF5, 0x34, 0x45, 0, 0, 0x06},  /* pluck */
    {0x04, 0x02, 0x08, 0x00, 0xF8, 0xF8, 0xF8, 0xF8, 0, 0, 0x04},  /* tick */
    {0x07, 0x01, 0x20, 0x00, 0xF3, 0xF3, 0x35, 0x36, 0, 0, 0x00},  /* chime */
    {0x21, 0x21, 0x08, 0x00, 0xF0, 0xF0, 0x0F, 0x0F, 1, 0, 0x0E},  /* hum */
    {0x21, 0x22, 0x00, 0x00, 0xF1, 0xF1, 0x0F, 0x0F, 2, 2, 0x0E},  /* buzz */
    {0x00, 0x00, 0x00, 0x00, 0xF7, 0xF6, 0xF7, 0xF6, 0, 0, 0x0A},  /* kick */
    {0x21, 0x21, 0x10, 0x00, 0xF3, 0xF2, 0x55, 0x67, 0, 0, 0x0C},  /* electro bass: strong feedback for the chunk */
    {0x0C, 0x01, 0x00, 0x00, 0xF8, 0xF7, 0xF7, 0xF7, 0, 0, 0x0E},  /* snare: heavy feedback for noise */
    {0x0F, 0x0C, 0x00, 0x0A, 0xF9, 0xFA, 0xF9, 0xFA, 0, 0, 0x0E},  /* hi-hat */
    {0x01, 0x01, 0x16, 0x02, 0xF4, 0xF4, 0x56, 0x67, 1, 0, 0x08},  /* stab: short, a little brassy */
    {0x62, 0x61, 0x1E, 0x04, 0x73, 0x74, 0x35, 0x46, 0, 0, 0x04},  /* melody: soft, hollow, with vibrato */
    {0x21, 0x21, 0x09, 0x00, 0xF7, 0xF4, 0x77, 0x38, 0, 0, 0x0A},  /* fat bass: bright bite that closes to a round note */
    {0x21, 0x21, 0x15, 0x00, 0xC5, 0xD4, 0x36, 0x47, 0, 0, 0x08},  /* brass: stabs, and holds if asked to */
    {0x22, 0x61, 0x19, 0x00, 0xA4, 0xC3, 0x25, 0x26, 0, 0, 0x06},  /* hook lead: reedy, a little vibrato */
    {0x21, 0x21, 0x1A, 0x00, 0xF5, 0xF3, 0x57, 0x47, 0, 0, 0x08},  /* round bass: less bite */
    {0x21, 0x01, 0x1B, 0x00, 0xF5, 0xE3, 0x86, 0x46, 0, 0, 0x04},  /* upright bass: thumbs down, then dies away */
    {0x01, 0x81, 0x1E, 0x00, 0xF4, 0xF3, 0x65, 0x46, 0, 0, 0x06},  /* electric piano, with tremolo */
    {0x21, 0x61, 0x20, 0x00, 0x73, 0x83, 0x14, 0x16, 0, 0, 0x08},  /* horn: speaks slowly, brightens, vibrato */
    {0x22, 0x61, 0x1B, 0x00, 0x83, 0x94, 0x15, 0x27, 0, 0, 0x02},  /* reed: hollow, odd harmonics */
    {0x05, 0x02, 0x14, 0x00, 0xF8, 0xF7, 0xF8, 0xF8, 0, 0, 0x04}   /* tock: a clock's wooden tick */
};
static const u8 opoff[9] = { 0, 1, 2, 8, 9, 10, 16, 17, 18 };
static const u16 fnum[12] = { 0x157, 0x16B, 0x181, 0x198, 0x1B0, 0x1CA, 0x1E5, 0x202, 0x220, 0x241, 0x263, 0x287 };
static u8 chb0[9];
static u8 nlo[128], nhi[128];         /* frequency registers for each MIDI note, so the interrupt need not divide */
static void opl_ins(int ch, int n, int att)
{
    const Ins *p = &ins[n]; int m = opoff[ch], c = m + 3, lv = (p->cl & 0x3F) + att;
    if (lv > 63) lv = 63;
    opl(0x20 + m, p->mc); opl(0x20 + c, p->cc);
    opl(0x40 + m, p->ml); opl(0x40 + c, (p->cl & 0xC0) | lv);
    opl(0x60 + m, p->mad); opl(0x60 + c, p->cad);
    opl(0x80 + m, p->msr); opl(0x80 + c, p->csr);
    opl(0xE0 + m, p->mw); opl(0xE0 + c, p->cw);
    opl(0xC0 + ch, p->fb);
}
static void opl_off(int ch) { chb0[ch] &= ~0x20; opl(0xB0 + ch, chb0[ch]); }
static void opl_on(int ch, int midi)
{
    opl(0xB0 + ch, chb0[ch] & ~0x20);
    opl(0xA0 + ch, nlo[midi]);
    chb0[ch] = nhi[midi];
    opl(0xB0 + ch, chb0[ch]);
}
static void opl_reset(void)
{
    int i;
    for (i = 1; i < 0xF6; i++) opl(i, 0);
    opl(1, 0x20);   /* enable waveform select */
    memset(chb0, 0, sizeof chb0);
    for (i = 0; i < 128; i++) {
        int blk = i / 12 - 1, f = fnum[i % 12];
        if (blk < 0) blk = 0;
        if (blk > 7) blk = 7;
        nlo[i] = (u8)(f & 255); nhi[i] = (u8)(0x20 | (blk << 2) | (f >> 8));
    }
}

/* ---------------- jingles: two voices, borrowed from the melody and arpeggio channels ---------------- */
#define MAXSTEP 16
typedef struct { int stepms, nch; const char *trk[2]; u8 in[2], att[2]; } Jing;
static const Jing jings[] = {
  { 90, 2, { "C5 E5 G5 C6 . G5 C6 . . . . -", "C4 . . G4 . . C5 . . . . -" }, { I_CHIME, I_PLUCK }, { 0, 6 } },
  { 130, 2, { "E4 . D#4 . D4 . C#4 . . . . -", "A2 . . . . . A1 . . . . -" }, { I_LEAD, I_BASS }, { 6, 4 } },
  { 70, 1, { "G5 C6 E6 . -", 0 }, { I_CHIME }, { 0 } }
};
static struct { const Jing *s; u8 note[2][MAXSTEP]; int len, pos, on; u32 acc; } jin;
/* ---------------- samples through the Sound Blaster ---------------- */
#include "song.h"
#define RING 2048                       /* about a tenth of a second */
#define LEAD 290                        /* how far ahead of the card to mix: two timer ticks */
static u8 *ring;                        /* the memory the card plays, 8 bit, 128 is silence */
static int ring_wp, ring_on;
typedef struct { const signed char *p; int left, vol, half, frac; } Voice;     /* vol 256 = as made; half: made at 11 kHz */
static Voice vo[4];                     /* kick and tom, snare, hat, effects */
static void smp_start(int v, const signed char *p, int n, int vol, int half) { vo[v].left = 0; vo[v].p = p; vo[v].vol = vol; vo[v].half = half; vo[v].frac = 0; vo[v].left = n; }
static int dma_pos(void)
{
    static const u8 cnt[4] = { 1, 3, 5, 7 }; int a, b, i;
    for (i = 0; i < 4; i++) {           /* read twice: the count can roll over between its two bytes */
        outp(0x0C, 0); a = inp(cnt[sb_dma]); a |= inp(cnt[sb_dma]) << 8;
        b = inp(cnt[sb_dma]); b |= inp(cnt[sb_dma]) << 8;
        if (a - b >= 0 && a - b < 32) break;
    }
    return (RING - 1 - b) & (RING - 1);
}
static void ring_mix(void)
{
    static short mix[RING]; int pos = dma_pos(), n, i, v, w;
    inp(sb_base + 0xE);                 /* acknowledge the block; its interrupt line is masked */
    n = (pos + LEAD - ring_wp) & (RING - 1);
    if (n > RING / 2) { ring_wp = pos; n = LEAD; }     /* fell behind: start again from where the card is */
    if (!n) return;
    memset(mix, 0, n * sizeof mix[0]);
    for (v = 0; v < 4; v++) if (vo[v].left > 0) {
        Voice *q = &vo[v]; const signed char *p = q->p; int k = q->vol;
        if (q->half) { for (i = 0; i < n && q->left > 0; i++) { mix[i] += (short)((*p * k) >> 8); if (q->frac ^= 1) ; else { p++; q->left--; } } }
        else { int m = n < q->left ? n : q->left; for (i = 0; i < m; i++) mix[i] += (short)((p[i] * k) >> 8); p += m; q->left -= m; }
        q->p = p;
    }
    for (i = 0; i < n; i++) { w = mix[i]; ring[(ring_wp + i) & (RING - 1)] = (u8)(w > 127 ? 255 : w < -127 ? 1 : w + 128); }
    ring_wp = (ring_wp + n) & (RING - 1);
    for (i = 0; i < 256; i += 4) *(int *)(ring + ((ring_wp + 3 + i) & (RING - 4))) = 0x80808080;     /* silence beyond, in case a tick is late */
}

/* ---------------- music ----------------
   A song is an order list of sections (song.h, made by tools/gen_song.py). A section names nine tracks of 64 steps
   and a kit of instruments. Step lengths are whole timer ticks, so the beat has no jitter; the four numbers are the
   four steps of one beat, and unequal numbers make the swing. A beat of 78 ticks is 112 beats a minute. */
typedef struct { u8 len[4]; int norder, loop; const u8 *order; } Song;
static const Song songs[] = {
  { { 0, 0, 0, 0 }, 0, 0, 0 },
  { { 22, 17, 22, 17 }, sizeof order_title, LOOP_TITLE, order_title },    /* 112 beats a minute, light swing */
  { { 23, 19, 23, 19 }, sizeof order_bench, LOOP_BENCH, order_bench },    /* 104 */
  { { 29, 25, 29, 25 }, sizeof order_shop, LOOP_SHOP, order_shop },       /* 81 */
  { { 24, 20, 24, 20 }, sizeof order_fault, LOOP_FAULT, order_fault }     /* 99 */
};
#define ACCENT 3                        /* an accented note is this much louder, in steps of 0.75 dB */
static const u8 vch[NVOICE] = { 0, 1, 2, 3, 4, 6, 7, 8 };       /* channel, and track number, of each voice */
static struct { const Song *s; const Kit *k; const u8 *t[9]; int oi, pos, on, left, nv; u8 lev[NVOICE], cur[NVOICE]; } mus;
static int bd_reg;
static int lim63(int v) { return v > 63 ? 63 : v; }
/* The chip's own drums, for a machine with no Sound Blaster: kept short and quiet, because its noise is harsh. */
static void rhythm_init(int dr)
{
    static const u8 d[5][5] = { { 0x10, 0x00, 0x0E, 0xF9, 0x88 }, { 0x13, 0x00, 0x02, 0xF7, 0x78 }, { 0x11, 0x01, 0x18, 0xFA, 0xFA }, { 0x14, 0x01, 0x0C, 0xF8, 0x88 }, { 0x12, 0x02, 0x0C, 0xF7, 0x78 } };
    int i, att = dr > 150 ? 0 : 6;
    for (i = 0; i < 5; i++) { opl(0x20 + d[i][0], d[i][1]); opl(0x40 + d[i][0], lim63(d[i][2] + (i ? att : 0))); opl(0x60 + d[i][0], d[i][3]); opl(0x80 + d[i][0], d[i][4]); opl(0xE0 + d[i][0], 0); }
    opl(0xC6, 0x08); opl(0xC7, 0x00); opl(0xC8, 0x00);
    opl(0xA6, 0x57); opl(0xB6, 0x0D); opl(0xA7, 0x00); opl(0xB7, 0x0A); opl(0xA8, 0xC0); opl(0xB8, 0x09);
    bd_reg = 0x20; opl(0xBD, bd_reg);
}
static void mus_ins(int v)
{
    const u8 *p = mus_inst[mus.k->in[v]]; int c = vch[v], m = opoff[c];
    opl(0x20 + m, p[0]); opl(0x23 + m, p[1]); opl(0x40 + m, p[2]); opl(0x43 + m, mus.k->att[v]);
    opl(0x60 + m, p[3]); opl(0x63 + m, p[4]); opl(0x80 + m, p[5]); opl(0x83 + m, p[6]);
    opl(0xE0 + m, 0); opl(0xE3 + m, 0); opl(0xC0 + c, p[7]);
    mus.lev[v] = mus.cur[v] = mus.k->att[v];
}
static void mus_sect(void)
{
    const u8 *p = song_sect[mus.s->order[mus.oi]]; const Kit *k = &song_kit[p[9]]; int v;
    for (v = 0; v < 9; v++) mus.t[v] = song_trk[p[v]];
    if (k == mus.k) return;
    mus.k = k;
    for (v = 0; v < mus.nv; v++) if (!jin.on || v < 3 || v > 4) mus_ins(v);
    if (!ring_on) rhythm_init(k->dr);
}
static void drum_hit(int m)
{
    int dr = mus.k->dr;
    if (!ring_on) { m &= 31; opl(0xBD, bd_reg & ~m); opl(0xBD, bd_reg | m); return; }
    if (m & 16) smp_start(0, dr_kick, sizeof dr_kick, dr, 0);
    if (m & 4) smp_start(0, dr_tom, sizeof dr_tom, dr, 0);
    if (m & 8) smp_start(1, dr_snare, sizeof dr_snare, m & 128 ? dr >> 1 : dr, 0);
    if (m & 1) { if (m & 64) smp_start(2, dr_open, sizeof dr_open, dr, 0); else smp_start(2, dr_hat, sizeof dr_hat, m & 32 ? (dr * 5) >> 3 : dr, 0); }
}
static void mus_start(const Song *s)
{
    int c;
    _disable(); mus.on = 0; _enable();
    for (c = 0; c < 9; c++) if (c != 5) opl_off(c);
    opl(0xBD, 0); bd_reg = 0;
    mus.s = s; mus.k = 0; mus.oi = 0; mus.pos = 0; mus.nv = ring_on ? NVOICE : 5;
    if (!s || !s->norder) return;
    mus_sect();
    mus.left = 1;                /* the first step sounds at once */
    mus.on = 1;
}
static void mus_step(void)
{
    int p = mus.pos, v;
    if (!p) mus_sect();
    mus.left = mus.s->len[p & 3];
    for (v = 0; v < mus.nv; v++) {
        int c = vch[v], n = mus.t[c][p], lv;
        if (!n || (jin.on && (v == 3 || v == 4))) continue;
        if (n == 1) { opl_off(c); continue; }
        lv = mus.lev[v]; if ((n & 128) && lv >= ACCENT) lv -= ACCENT;
        if (lv != mus.cur[v]) { mus.cur[v] = (u8)lv; opl(0x43 + opoff[c], lv); }
        opl_on(c, n & 127);
    }
    if (mus.t[5][p]) drum_hit(mus.t[5][p]);
    if (++mus.pos >= SONG_STEPS) { mus.pos = 0; if (++mus.oi >= mus.s->norder) mus.oi = mus.s->loop; }
}

static int parse(const char *t, u8 *out)
{
    int n = 0;
    while (*t && n < MAXSTEP) {
        while (*t == ' ') t++;
        if (!*t) break;
        if (*t == '.') { out[n++] = 0; t++; }
        else if (*t == '-') { out[n++] = 1; t++; }
        else {
            static const signed char sem[7] = { 9, 11, 0, 2, 4, 5, 7 };   /* A..G */
            int v = sem[toupper(*t) - 'A']; t++;
            if (*t == '#') { v++; t++; }
            v += (*t - '0' + 1) * 12; t++;
            out[n++] = (u8)v;
        }
    }
    return n;
}
static void jin_start(const Jing *s)
{
    int c, l;
    _disable(); jin.on = 0; _enable();
    opl_off(3); opl_off(4);
    jin.s = s; jin.pos = 0; jin.len = 0; memset(jin.note, 0, sizeof jin.note);
    for (c = 0; c < s->nch; c++) { l = parse(s->trk[c], jin.note[c]); if (l > jin.len) jin.len = l; opl_ins(3 + c, s->in[c], s->att[c]); }
    jin.acc = (u32)s->stepms * 1000; jin.on = 1;
}
/* Called 146 times a second from the timer interrupt. Keep it short. */
static int sfx_left, hum_t;
void snd_tick(void)
{
    int c;
    if (ring_on) ring_mix();
    if (!snd_adlib) return;
    in_tick = 1;
    if (mus.on && --mus.left <= 0) mus_step();
    if (jin.on) {
        jin.acc += 6866;
        while (jin.on && jin.acc >= (u32)jin.s->stepms * 1000) {
            jin.acc -= (u32)jin.s->stepms * 1000;
            for (c = 0; c < jin.s->nch; c++) { int v = jin.note[c][jin.pos]; if (v == 1) opl_off(3 + c); else if (v > 1) opl_on(3 + c, v); }
            if (++jin.pos >= jin.len) { jin.on = 0; opl_off(3); opl_off(4); if (mus.on) { mus_ins(3); mus_ins(4); } }
        }
    }
    if (sfx_left > 0) {
        sfx_left -= 7;
        if (hum_t > 0) { hum_t -= 7; opl(0x40 + opoff[5] + 3, 63 - (hum_t > 0 ? hum_t * 63 / 1300 : 0)); }
        if (sfx_left <= 0) { opl_off(5); hum_t = 0; }
    }
    in_tick = 0;
}

/* ---------------- PC speaker ---------------- */
static struct { u16 f, ms; } spq[8];
static int spn, spi, spt;
static void spk(int f)
{
    if (f <= 0) { outp(0x61, inp(0x61) & ~3); return; }
    f = 1193180 / f;
    outp(0x43, 0xB6); outp(0x42, f & 255); outp(0x42, f >> 8);
    outp(0x61, inp(0x61) | 3);
}
static void spk_seq(const u16 *fm, int n)
{
    int i;
    for (i = 0; i < n && i < 8; i++) { spq[i].f = fm[i * 2]; spq[i].ms = fm[i * 2 + 1]; }
    spn = n; spi = 0; spt = 0; spk(spq[0].f);
}

/* ---------------- Sound Blaster (8 bit, single cycle DMA, polled) ---------------- */
static u32 dmaphys;
static u8 picmask_old; static int pic_saved;
static signed char *smp[3]; static int smplen[3];
static void tiny_delay(int n) { while (n-- > 0) inp(0x388); }
static int dsp_write(int v)
{
    int n = 0;
    while ((inp(sb_base + 0xC) & 0x80) && ++n < 100000) ;
    if (n >= 100000) return 0;
    outp(sb_base + 0xC, v); return 1;
}
static int dsp_read(void)
{
    int n = 0;
    while (!(inp(sb_base + 0xE) & 0x80) && ++n < 100000) ;
    return n >= 100000 ? -1 : inp(sb_base + 0xA);
}
static int dsp_reset(void)
{
    outp(sb_base + 6, 1); tiny_delay(200); outp(sb_base + 6, 0); tiny_delay(200);
    return dsp_read() == 0xAA;
}
static int blaster_env(void)
{
    const char *e = getenv("BLASTER");
    if (!e) return 0;
    while (*e) {
        int c = toupper(*e++);
        if (c == 'A') sb_base = (int)strtol(e, 0, 16);
        else if (c == 'I') sb_irq = atoi(e);
        else if (c == 'D') sb_dma = atoi(e);
        while (*e && *e != ' ') e++;
        while (*e == ' ') e++;
    }
    return 1;
}
static u32 rng = 12345;
static int noise(void) { rng = rng * 1103515245u + 12345u; return (int)((rng >> 16) & 255) - 128; }
static void make_samples(void)
{
    int i, n; u16 p1 = 0, p2 = 0, p3 = 0;
    /* degauss: mains hum that swells and dies away, with a thump at the start */
    n = smplen[0] = 14000; smp[0] = (signed char *)malloc(n);
    for (i = 0; i < n; i++) {
        int env = (n - i) / 55, wob, s;                 /* 254..0 */
        p1 += 60 * 65536L / 11025; p2 += 120 * 65536L / 11025; p3 += 7 * 65536L / 11025;
        wob = 96 + SIN(p3 >> 8) / 4;
        s = (SIN(p1 >> 8) * 3 + SIN(p2 >> 8) * 2 + ((p1 >> 8) & 128 ? 40 : -40)) / 6;
        s = s * wob / 128 * env / 254;
        if (i < 700) s += noise() * (700 - i) / 1400;
        if (s > 127) s = 127;
        if (s < -127) s = -127;
        smp[0][i] = (signed char)s;
    }
    /* click: a relay or a pot detent */
    n = smplen[1] = 450; smp[1] = (signed char *)malloc(n);
    for (i = 0; i < n; i++) smp[1][i] = (signed char)(noise() * (n - i) / n * (n - i) / n / 2);
    /* thunk: rubber stamp */
    n = smplen[2] = 2600; smp[2] = (signed char *)malloc(n); p1 = 0;
    for (i = 0; i < n; i++) {
        int f = 120 - i * 80 / n, s;
        p1 += (u16)(f * 65536L / 11025);
        s = SIN(p1 >> 8) * (n - i) / n;
        if (i < 300) s += noise() * (300 - i) / 500;
        if (s > 127) s = 127;
        if (s < -127) s = -127;
        smp[2][i] = (signed char)s;
    }
}
static int sb_init(void)
{
    union REGS r; u32 a;
    if (!blaster_env()) return 0;      /* only touch the card where the BLASTER variable says it is */
    if (sb_dma > 3 || sb_dma == 2) return 0;
    if (!dsp_reset()) return 0;
    dsp_write(0xE1); sb_ver = dsp_read() << 8; sb_ver |= dsp_read() & 255;
    if (sb_ver < 0x200) return 0;      /* the first cards cannot play a ring; they still have the AdLib part */
    /* 4 KB of conventional memory: the ring must not cross a 64 KB page */
    r.w.ax = 0x100; r.w.bx = 0x100; int386(0x31, &r, &r);
    if (r.x.cflag) return 0;
    a = (u32)r.w.ax << 4;
    if ((a & 0xFFFF) + RING > 0x10000) a = (a + 0xFFFF) & ~0xFFFFul;
    dmaphys = a; ring = (u8 *)a; memset(ring, 128, RING);
    make_samples();
    /* keep the card's interrupt line masked: completion is polled */
    if (sb_irq < 8) { picmask_old = (u8)inp(0x21); outp(0x21, picmask_old | (1 << sb_irq)); pic_saved = 1; }
    dsp_write(0xD1);
    {   /* play the ring for ever: auto-initialised DMA, 22222 samples a second */
        static const u8 addr[4] = { 0, 2, 4, 6 }, cnt[4] = { 1, 3, 5, 7 }, page[4] = { 0x87, 0x83, 0x81, 0x82 };
        outp(0x0A, 4 | sb_dma); outp(0x0C, 0); outp(0x0B, 0x58 | sb_dma);
        outp(addr[sb_dma], dmaphys & 255); outp(addr[sb_dma], (dmaphys >> 8) & 255); outp(page[sb_dma], (dmaphys >> 16) & 255);
        outp(cnt[sb_dma], (RING - 1) & 255); outp(cnt[sb_dma], (RING - 1) >> 8);
        outp(0x0A, sb_dma);
        dsp_write(0x40); dsp_write(211);
        dsp_write(0x48); dsp_write((RING - 1) & 255); dsp_write((RING - 1) >> 8);
        dsp_write(0x1C);
    }
    ring_wp = 0; ring_on = 1;
    return 1;
}
static void sb_play(int n) { smp_start(3, smp[n], smplen[n], 256, 1); }

/* ---------------- effects ---------------- */
void snd_sfx(int n)
{
    static const u16 s_tick[] = { 1800, 12 }, s_click[] = { 900, 15 }, s_ok[] = { 1319, 60, 1760, 90 }, s_buzz[] = { 110, 250 },
        s_thunk[] = { 140, 40, 90, 60 }, s_deg[] = { 60, 200, 55, 200, 50, 300, 45, 300 };
    if (!snd_sfx_on) return;
    if (snd_sb && (n == SFX_DEGAUSS || n == SFX_CLICK || n == SFX_THUNK)) { sb_play(n == SFX_DEGAUSS ? 0 : n == SFX_CLICK ? 1 : 2); return; }
    if (snd_adlib) {
        _disable(); sfx_left = 0; _enable();
        switch (n) {
        case SFX_TICK:    opl_ins(5, I_TICK, 6); opl_on(5, 96); sfx_left = 30; break;
        case SFX_CLICK:   opl_ins(5, I_KICK, 0); opl_on(5, 60); sfx_left = 40; break;
        case SFX_OK:      opl_ins(5, I_CHIME, 0); opl_on(5, 88); sfx_left = 220; break;
        case SFX_BUZZ:    opl_ins(5, I_BUZZ, 2); opl_on(5, 33); sfx_left = 280; break;
        case SFX_THUNK:   opl_ins(5, I_KICK, 0); opl_on(5, 36); sfx_left = 120; break;
        case SFX_DEGAUSS: opl_ins(5, I_HUM, 0); opl_on(5, 35); sfx_left = 1300; hum_t = 1300; break;
        }
        return;
    }
    switch (n) {
    case SFX_TICK: spk_seq(s_tick, 1); break;
    case SFX_CLICK: spk_seq(s_click, 1); break;
    case SFX_OK: spk_seq(s_ok, 2); break;
    case SFX_BUZZ: spk_seq(s_buzz, 1); break;
    case SFX_THUNK: spk_seq(s_thunk, 2); break;
    case SFX_DEGAUSS: spk_seq(s_deg, 4); break;
    }
}
void snd_song(int n)
{
    static int cur = -1;
    if (n == cur) return;
    cur = n;
    if (snd_adlib) mus_start((snd_music_on && n) ? &songs[n] : 0);
}
void snd_jingle(int n)
{
    static const u16 w[] = { 523, 80, 659, 80, 784, 80, 1047, 200 }, f[] = { 330, 150, 294, 150, 262, 300 }, s[] = { 784, 60, 1047, 60, 1319, 120 };
    if (!snd_sfx_on) return;
    if (snd_adlib) { jin_start(&jings[n]); return; }
    if (n == JING_WIN) spk_seq(w, 4); else if (n == JING_FAIL) spk_seq(f, 3); else spk_seq(s, 3);
}
void snd_poll(u32 now)
{
    static u32 last; int dt = (int)(now - last);
    if (dt <= 0) { if (dt < -1000) last = now; return; }
    last = now;
    if (dt > 250) dt = 250;
    if (spn) {
        spt += dt;
        if (spt >= spq[spi].ms) { spt = 0; if (++spi >= spn) { spn = 0; spk(0); } else spk(spq[spi].f); }
    }
}
void snd_init(void)
{
    snd_adlib = !snd_no_adlib && adlib_detect();
    if (snd_adlib) opl_reset();
    snd_sb = !snd_no_sb && sb_init();
    snd_ready = 1;
}
void snd_done(void)
{
    snd_ready = 0; mus.on = 0; jin.on = 0; ring_on = 0;
    spk(0);
    if (snd_adlib) opl_reset();
    if (snd_sb) { dsp_write(0xDA); dsp_write(0xD0); dsp_write(0xD3); dsp_reset(); outp(0x0A, 4 | sb_dma); }
    if (pic_saved) outp(0x21, picmask_old);
}
