/* The pre-rendered pictures behind the title, the shop and the counter.
   tools/render_scenes.py makes them: rendered, reduced to 215 colours and black, and packed into the headers below.
   While a picture is shown, colours 0..215 are its own palette; 216..255 stay the game's fixed colours.

   Packing: LZ77 with Huffman codes. Pixels run left to right, top to bottom. One code table for each class of the
   pixel before (neighbours tell a lot about a pixel), holding the 216 colours and 32 match lengths; one more table for
   the distances, where the first 53 are places close by in two dimensions and the rest are plain distances in classes. */
#include "g.h"
#include "scn_title.h"
#include "scn_shop.h"
#include "scn_counter.h"

#define PW 640
#define PH 480
#define NCOL 216
#define NMAIN 248           /* colours and match lengths */
#define NNEAR 53
#define NDIST 91
#define MAXTAB 217

static const unsigned long *src;    /* 32 bits in each element, whatever the size of a long */
static const unsigned long *srcend;
static unsigned int bitbuf;
static int bitcnt;
static int shown = -1;              /* the picture on the screen, -1 = none */

static unsigned short tcount[MAXTAB + 1][16];   /* codes of each length */
static long tstart[MAXTAB + 1];                 /* where the table's symbols start in syms */
static unsigned char *syms;
static long nsyms, maxsyms;

static int bit1(void)
{
    int b;
    if (!bitcnt) { bitbuf = src < srcend ? (unsigned int)*src++ : 0u; bitcnt = 32; }
    b = (int)(bitbuf & 1u); bitbuf >>= 1; bitcnt--;
    return b;
}
static int bitsn(int n) { int v = 0, i; for (i = 0; i < n; i++) v |= bit1() << i; return v; }
static int gamma1(void)             /* 1, 2, 3 ... : short codes for small numbers */
{
    int n = 0;
    while (n < 12 && !bit1()) n++;
    return (1 << n) | bitsn(n);
}
/* Read the code lengths of one table and sort its symbols by length. */
static int read_table(int t, int n)
{
    static unsigned char ln[NMAIN]; int s, l, offs[16]; long at;
    memset(ln, 0, sizeof ln); memset(tcount[t], 0, sizeof tcount[t]);
    s = -1;
    for (;;) { s += gamma1(); if (s >= n) break; ln[s] = (unsigned char)bitsn(4); }
    for (s = 0; s < n; s++) tcount[t][ln[s]]++;
    tcount[t][0] = 0; offs[0] = offs[1] = 0;
    for (l = 1; l < 15; l++) offs[l + 1] = offs[l] + tcount[t][l];
    at = tstart[t] = nsyms; nsyms += offs[15] + tcount[t][15];
    if (nsyms > maxsyms) return 1;
    for (s = 0; s < n; s++) if (ln[s]) syms[at + offs[ln[s]]++] = (unsigned char)s;
    return 0;
}
static int symbol(int t)            /* canonical Huffman, one bit at a time: small, and quick enough */
{
    int code = 0, first = 0, index = 0, l, c; const unsigned short *cnt = tcount[t];
    for (l = 1; l < 16; l++) {
        if (!bitcnt) { bitbuf = src < srcend ? (unsigned int)*src++ : 0u; bitcnt = 32; }
        code |= (int)(bitbuf & 1u); bitbuf >>= 1; bitcnt--;
        c = cnt[l];
        if (code - c < first) return syms[tstart[t] + index + (code - first)];
        index += c; first = (first + c) << 1; code <<= 1;
    }
    return -1;
}
static int unpack(const unsigned long *data, long words, u8 *out)
{
    static int lbase[32], lext[32], ndist[NNEAR]; static u8 cls[NCOL];
    static const int rows[5] = { 1, 2, 3, 4, 8 };
    int i, j, k, s, prev = 0; long pos = 0, len, dist, total = (long)PW * PH, tick = 0;
    src = data; srcend = data + words; bitcnt = 0; nsyms = 0;
    for (i = 0, j = 2; i < 32; i++) { lbase[i] = j; lext[i] = i < 8 ? 0 : (i - 4) / 4; j += 1 << lext[i]; }
    for (i = 0; i < 8; i++) ndist[i] = i + 1;
    for (j = 0; j < 5; j++) for (i = -4; i <= 4; i++) ndist[8 + j * 9 + i + 4] = rows[j] * PW + i;
    k = bitsn(8);
    if (k < 1 || k > NCOL) return 1;
    for (i = 0; i < NCOL; i++) cls[i] = (u8)(i * k / NCOL);
    for (i = 0; i < k; i++) if (read_table(i, NMAIN)) return 1;
    if (read_table(k, NDIST)) return 1;
    while (pos < total) {
        if (pos >= tick) { sys_idle(); tick = pos + 8192; }      /* the music goes on while we unpack */
        s = symbol(cls[prev]);
        if (s < 0) return 1;
        if (s < NCOL) { out[pos++] = (u8)s; prev = s; continue; }
        s -= NCOL; len = lbase[s] + bitsn(lext[s]);
        s = symbol(k);
        if (s < 0) return 1;
        if (s < NNEAR) dist = ndist[s];
        else {
            s -= NNEAR;
            if (s < 2) dist = s + 1;
            else { j = s / 2; dist = ((long)(2 + (s & 1)) << (j - 1)) + bitsn(j - 1) + 1; }
        }
        if (dist > pos || len > total - pos) return 1;
        while (len--) { out[pos] = out[pos - dist]; pos++; }
        prev = out[pos - 1];
    }
    return 0;
}

int scene_load(int id)
{
    int bad;
    if (id < 0 || id >= NSCENE || !back || SW != PW || SH != PH) return 1;
    maxsyms = (long)MAXTAB * NMAIN + NDIST;
    syms = (unsigned char *)malloc(maxsyms);
    if (!syms) return 1;
    unclip();
    if (id == SCN_TITLE) bad = unpack(scn_title, SCN_TITLE_WORDS, back);
    else if (id == SCN_SHOP) bad = unpack(scn_shop, SCN_SHOP_WORDS, back);
    else bad = unpack(scn_counter, SCN_COUNTER_WORDS, back);
    free(syms); syms = 0;
    if (bad) { memset(back, 0, (u32)PW * PH); return 1; }
    pal_apply(0, 7);                    /* dark while the picture goes to the screen: the old one must not show in new colours */
    memcpy(pal, id == SCN_TITLE ? scn_title_pal : id == SCN_SHOP ? scn_shop_pal : scn_counter_pal, NCOL * 3);
    shown = id;
    vid_invalidate(); vid_present();
    pal_fade(0, 64);                    /* comes up like a tube warming; ends with pal_apply(64, 7) */
    return 0;
}

void scene_leave(void)
{
    if (shown < 0) return;
    shown = -1;
    if (back) memset(back, 0, (u32)SW * SH);        /* colour 0 is black in every palette */
    vid_invalidate(); vid_present();
    pal_build(); pal_apply(64, 7);
    vid_invalidate();
}

int scene_rgb(int r, int g, int b)
{
    static struct { int id; unsigned int key; int c; } last[8]; static int nx, ready;
    int i, best = 0; long d, bd = 0x7FFFFFFFL; unsigned int key;
    r = r < 0 ? 0 : r > 255 ? 255 : r; g = g < 0 ? 0 : g > 255 ? 255 : g; b = b < 0 ? 0 : b > 255 ? 255 : b;
    if (shown < 0) return rgbc(r, g, b);
    if (!ready) { for (i = 0; i < 8; i++) last[i].id = -1; ready = 1; }
    key = ((unsigned int)r << 16) | ((unsigned int)g << 8) | (unsigned int)b;
    for (i = 0; i < 8; i++) if (last[i].id == shown && last[i].key == key) return last[i].c;
    for (i = 0; i < 256; i++) {
        const u8 *p = pal + i * 3;
        long dr = (long)p[0] * 255 / 63 - r, dg = (long)p[1] * 255 / 63 - g, db = (long)p[2] * 255 / 63 - b;
        d = 3 * dr * dr + 6 * dg * dg + 2 * db * db;
        if (d < bd) { bd = d; best = i; }
    }
    last[nx].id = shown; last[nx].key = key; last[nx].c = best; nx = (nx + 1) & 7;
    return best;
}
