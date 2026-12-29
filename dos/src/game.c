/* Menus, the service bench, scoring. */
#include "g.h"

static int diff;                 /* 0 apprentice, 1 journeyman, 2 master */
#define NSTEP 30                 /* steps of the year: alignment jobs and electronic faults, in order */
static u8 stars[NSTEP];
static u8 *bgcache;
static u32 faultmask;
static const char *diffname[3] = { "APPRENTICE", "JOURNEYMAN", "MASTER" };

/* ---------------- save file ---------------- */
static void save(void)
{
    FILE *f = fopen("CONVERGE.SAV", "wb");
    if (!f) return;
    fputc('C', f); fputc('5', f); fputc(diff, f); fputc(snd_music_on, f); fputc(snd_sfx_on, f);
    fwrite(stars, 1, NSTEP, f); openshop_save(f); fclose(f);
}
static void load(void)
{
    static const u8 old_step[10] = { 0, 1, 2, 4, 6, 7, 9, 10, 12, 26 };     /* where the ten jobs of the older game are now */
    u8 o[10]; int i, ver; FILE *f = fopen("CONVERGE.SAV", "rb");
    if (!f) return;
    if (fgetc(f) == 'C' && ((ver = fgetc(f)) >= '1' && ver <= '5')) {
        diff = (fgetc(f) & 255) % 3; snd_music_on = fgetc(f) & 1; snd_sfx_on = fgetc(f) & 1;
        if (ver == '5') { if (fread(stars, 1, NSTEP, f) == NSTEP) openshop_load(f); }
        else if (ver == '4') { if (fread(stars, 1, 29, f) == 29) { memmove(stars + 15, stars + 14, 15); stars[14] = 0; openshop_load(f); } }        /* before the job with the wedge */
        else if (ver == '3') { if (fread(stars, 1, 22, f) == 22) { stars[26] = stars[21]; stars[25] = stars[20]; memmove(stars + 15, stars + 14, 6); stars[14] = stars[21] = 0; openshop_load(f); } }     /* the year of 22 tickets */
        else if (fread(o, 1, 10, f) == 10) for (i = 0; i < 10; i++) stars[old_step[i]] = o[i];
        for (i = 0; i < NSTEP; i++) if (stars[i] > 3) stars[i] = 3;
    }
    fclose(f);
}

/* ---------------- shared drawing ---------------- */
static void panel(int x, int y, int w, int h)
{
    fill(x, y, w, h, C_PANEL); bevel(x, y, w, h, C_PANELH, C_PANELL); bevel(x + 1, y + 1, w - 2, h - 2, C_PANELH, C_PANELL);
}
static void workshop(void)   /* background: a dark wall with a pegboard */
{
    int x, y;
    dfill(0, 0, SW, SH, 30, 40, 62, 8, 11, 22);
    for (y = 12; y < SH; y += 16) for (x = 12 + ((y / 16) & 1) * 8; x < SW; x += 16) { pset(x, y, 0); pset(x + 1, y, 0); pset(x, y + 1, 0); pset(x + 1, y + 1, rgbc(60, 75, 105)); }
}
static void cache_bg(void) { if (!bgcache) bgcache = (u8 *)malloc((u32)640 * 480); if (bgcache) memcpy(bgcache, back, (u32)640 * 480); }
static void restore(int x, int y, int w, int h)
{
    int j;
    if (!bgcache) { fill(x, y, w, h, C_PANEL); return; }
    for (j = 0; j < h; j++) memcpy(back + (u32)(y + j) * SW + x, bgcache + (u32)(y + j) * SW + x, w);
}
static void star(int cx, int cy, int on)
{
    int i, c = on ? C_SEL : GRAY(6);
    for (i = 0; i < 5; i++) {
        int a = i * 256 / 5 - 64, b = a + 102;
        line(cx + COS(a) * 9 / 127, cy + SIN(a) * 9 / 127, cx + COS(b) * 9 / 127, cy + SIN(b) * 9 / 127, c);
    }
    if (on) disc(cx, cy, 3, c);
}
static void present(void) { vid_vsync(); vid_present(); }

/* ---------------- title and menus ---------------- */
static int title_scene;            /* the title picture, with its own palette, is on the screen */
static int sc_r, sc_b;
static void end_scene(void) { if (title_scene) { title_scene = 0; scene_leave(); } }
static void shade(int x, int y, int w, int h)     /* darken a box of the picture to a quarter: a table of the nearest darker colours */
{
    static u8 dk[256]; int i, j;
    for (i = 0; i < 256; i++) dk[i] = (u8)(i < 216 ? scene_rgb(pal[i * 3], pal[i * 3 + 1], pal[i * 3 + 2]) : C_INK);     /* 6-bit values taken as 8-bit: a quarter */
    for (j = y; j < y + h; j++) { u8 *p = back + (u32)j * SW + x; for (i = 0; i < w; i++) p[i] = dk[p[i]]; }
}
static void logo(int d)
{
    restore(100, 30, 440, 118);
    clip(100, 30, 539, 147);
    if (title_scene) {         /* opaque letters: red to one side, blue to the other, white where they meet */
        textbig(264, 36, "CHARGE!", C_AMBER, 2);
        textbig(147, 79, "CONVERGENCE", C_INK, 4);
        if (d) { textbig(144 - d, 76 - d / 2, "CONVERGENCE", sc_r, 4); textbig(144 + d, 76 + d / 2, "CONVERGENCE", sc_b, 4); }
        textbig(144, 76, "CONVERGENCE", C_WHITE, 4);
        unclip(); return;
    }
    textbig(264, 36, "CHARGE!", C_AMBER, 2);
    textadd(144 - d, 76 - d / 2, "CONVERGENCE", 4, 255, 0, 0);
    textadd(144, 76, "CONVERGENCE", 4, 0, 255, 0);
    textadd(144 + d, 76 + d / 2, "CONVERGENCE", 4, 0, 0, 255);
    unclip();
}
static void menu_bg(void)
{
    int x, y;
    unclip(); fill(0, 0, SW, SH, GRAY(0)); vid_present();
    title_scene = scene_load(SCN_TITLE) == 0;
    if (title_scene) {
        sc_r = scene_rgb(255, 40, 40); sc_b = scene_rgb(60, 90, 255);
        shade(150, 186, 340, 222); box(150, 186, 340, 222, GRAY(9)); box(152, 188, 336, 218, GRAY(5));
        fill(0, 442, 640, 38, C_INK);
        cache_bg(); return;
    }
    workshop();
    fill(100, 30, 440, 130, 0);
    for (y = 30; y < 160; y++) for (x = 100; x < 540; x++) if ((x % 3) == 0) addrgb(x, y, 12, 0, 0); else if ((x % 3) == 1) addrgb(x, y, 0, 12, 0); else addrgb(x, y, 0, 0, 16);
    for (y = -1; y <= 1; y++) { addline(0, 40 + y, 99, 95 + y, y ? 90 : 255, 0, 0); addline(0, 95 + y, 99, 95 + y, 0, y ? 90 : 255, 0); addline(0, 150 + y, 99, 95 + y, 0, 0, y ? 110 : 255); }
    for (y = -1; y <= 1; y++) for (x = 540; x < 640; x++) addrgb(x, 95 + y, y ? 70 : 220, y ? 70 : 220, y ? 70 : 220);
    { static const u8 bc[8][3] = { {255,255,255},{255,255,0},{0,255,255},{0,255,0},{255,0,255},{255,0,0},{0,0,255},{60,60,60} };
      for (x = 0; x < 8; x++) fill(104 + x * 54, 150, 54, 6, rgbc(bc[x][0], bc[x][1], bc[x][2])); }
    for (x = 0; x < 3; x++) bevel(97 + x, 27 + x, 446 - 2 * x, 136 - 2 * x, C_BEIGE0 + 6 - x * 2, C_BEIGE0 + x);
    cache_bg();
}
static int menu(const char *title, const char **items, int n, int sel, const char *foot)
{
    int k, i, dirty = 1;
    for (;;) {
        if (dirty) {
            restore(120, 170, 400, 250);
            if (title) textc(320, 174, title, C_AMBER);
            for (i = 0; i < n; i++) {
                int y = 200 + i * 28;
                if (i == sel && title_scene) { fill(170, y - 4, 300, 24, C_PANEL); bevel(170, y - 4, 300, 24, C_PANELH, C_PANELL); fill(176, y + 2, 4, 12, C_LEDR); fill(182, y + 2, 4, 12, C_LEDG); fill(188, y + 2, 4, 12, sc_b); }
                else if (i == sel) { fill(170, y - 4, 300, 24, rgbc(20, 40, 110)); bevel(170, y - 4, 300, 24, rgbc(90, 130, 255), rgbc(10, 20, 60));
                    fill(176, y + 2, 4, 12, rgbc(255, 0, 0)); fill(182, y + 2, 4, 12, rgbc(0, 255, 0)); fill(188, y + 2, 4, 12, rgbc(0, 0, 255)); }
                textc(320, y, items[i], i == sel ? C_WHITE : GRAY(15));
            }
            if (foot) { restore(0, 440, 640, 40); text8(320 - (int)strlen(foot) * 4, 462, foot, GRAY(13)); }
            present(); dirty = 0;
        }
        k = key_wait(); dirty = 1;
        if (k == K_UP) { sel = (sel + n - 1) % n; snd_sfx(SFX_TICK); }
        else if (k == K_DOWN) { sel = (sel + 1) % n; snd_sfx(SFX_TICK); }
        else if (k == K_ENTER || k == ' ') { snd_sfx(SFX_CLICK); return sel; }
        else if (k == K_ESC) return -1;
        else if (k == K_F12) vid_shot("MENU.BMP");
    }
}
static void status_line(char *t)
{
    char sb[60];
    if (snd_sb) sprintf(sb, "Sound Blaster %d.%02d A%X I%d D%d", sb_ver >> 8, sb_ver & 255, sb_base, sb_irq, sb_dma); else strcpy(sb, "no Sound Blaster");
    sprintf(t, "%s  VESA %s  %s  %s", __DATE__, vid_lfb ? "linear" : "banked", snd_adlib ? "AdLib FM" : "no AdLib", sb);
}

/* ---------------- handbook ---------------- */
static void page_text(int x, int y, const char *s, int c0)
{
    char ln[100]; int n, first = 1;
    while (*s) {
        n = 0; while (*s && *s != '\n' && n < 99) ln[n++] = *s++;
        ln[n] = 0; if (*s == '\n') s++;
        text(x, y, ln, first ? c0 : C_WHITE); first = 0; y += 16;
    }
}
static void handbook_view(void)
{
    int p = 0, k; char t[60];
    for (;;) {
        workshop(); panel(8, 8, 624, 464);
        page_text(24, 22, handbook[p], C_AMBER);
        sprintf(t, "Page %d of %d    \x1B \x1A turn page    ESC back", p + 1, handbook_pages);
        text8(24, 454, t, C_SEL);
        present();
        k = key_wait();
        if (k == K_ESC) return;
        if (k == K_RIGHT || k == K_PGDN || k == K_ENTER || k == ' ') p = (p + 1) % handbook_pages;
        if (k == K_LEFT || k == K_PGUP) p = (p + handbook_pages - 1) % handbook_pages;
        if (k == K_F12) vid_shot("HANDBOOK.BMP");
        snd_sfx(SFX_TICK);
    }
}

/* ---------------- job setup ---------------- */
int grp_used(int g)
{
    switch (g) {
    case G_GEO: return (faultmask & (F_HS | F_VS | F_HC | F_VC | F_TILT | F_PIN | F_TRAP)) != 0;
    case G_PIC: return (faultmask & (F_FOCUS | F_BRIGHT)) != 0;
    case G_MAG: return (faultmask & (F_MAGNET | F_PUR | F_P4 | F_P6)) != 0;
    default: return (faultmask & (F_STRIP1 | F_STRIP2 | F_STRIP3 | F_WEDGE)) != 0;
    }
}
static int rsign(void) { return (rand() & 1) ? 1 : -1; }
/* Some customers say which way it is wrong; then the fault has to agree. For each control up to CT_BRIGHT: 0 either way,
   1 the set starts low (narrow, short, dark), -1 it starts high (wide, tall and low on the screen, black gone grey). */
static signed char told[CT_BRIGHT + 1];
static int fsign(int c) { return told[c] ? told[c] : rsign(); }
static void setup_job(u32 m)
{
    int i, n;
    faultmask = m;
    memset(val, 0, sizeof val); memset(ideal, 0, sizeof ideal);
    for (i = 0; i < 7; i++) if (m & (1ul << i)) ideal[CT_HS + i] = fsign(CT_HS + i) * (3 + rand() % 7);
    if (m & F_FOCUS) ideal[CT_FOCUS] = rsign() * (6 + rand() % 9);
    if (m & F_BRIGHT) ideal[CT_BRIGHT] = fsign(CT_BRIGHT) * (3 + rand() % 5);
    if (m & F_PUR) { ideal[CT_PURA] = rand() % 24; ideal[CT_PURS] = 3 + rand() % 6; }
    if (m & F_P4) { ideal[CT_P4A] = rand() % 24; ideal[CT_P4S] = 3 + rand() % 6; }
    if (m & F_P6) { ideal[CT_P6A] = rand() % 24; ideal[CT_P6S] = 3 + rand() % 6; }
    if (m & F_WEDGE) { ideal[CT_WV] = rsign() * (4 + rand() % 5); ideal[CT_WH] = rsign() * (3 + rand() % 5); }
    n = (m & F_STRIP3) ? 3 : (m & F_STRIP2) ? 2 : (m & F_STRIP1) ? 1 : 0;
    while (n > 0) { i = rand() % 8; if (!ideal[CT_ST0 + i]) { ideal[CT_ST0 + i] = rsign() * (1 + rand() % 3); n--; } }
    magnetized = (m & F_MAGNET) != 0;
    blot_u = rsign() * (60 + rand() % 120); blot_v = rsign() * (40 + rand() % 120);
    jitter_x = jitter_y = jitter_k = 0;
}

/* ---------------- the bench ---------------- */
static int sel, grp, face_dirty, panel_dirty, hints, inspects, strip_sel;
static int info_key; static char info_msg[100];   /* what the words below the picture were last drawn for */
static int returns;               /* times Ed turned the set back at the door */
static int bview, loupe;         /* view: 0 the face, 1 from behind with a mirror, 2 the phosphor under a microscope; loupe on the glass */
/* Only the controls a job needs are put on the panel, in one list. grp is 0 for that list, G_STRIP for the strips. */
static int clist[NCTL], ncl, has_strips;
static void build_list(void)
{
    int i; u32 m = faultmask;
    ncl = 0;
    for (i = 0; i < 7; i++) if (m & (1ul << i)) clist[ncl++] = CT_HS + i;
    if (m & F_FOCUS) clist[ncl++] = CT_FOCUS;
    if (m & F_BRIGHT) clist[ncl++] = CT_BRIGHT;
    if (m & F_PUR) { clist[ncl++] = CT_PURA; clist[ncl++] = CT_PURS; }
    if (m & F_P4) { clist[ncl++] = CT_P4A; clist[ncl++] = CT_P4S; }
    if (m & F_P6) { clist[ncl++] = CT_P6A; clist[ncl++] = CT_P6S; }
    if (m & F_WEDGE) { clist[ncl++] = CT_WV; clist[ncl++] = CT_WH; }
    has_strips = (m & (F_STRIP1 | F_STRIP2 | F_STRIP3)) != 0;
    grp = (ncl || !has_strips) ? 0 : G_STRIP; sel = ncl ? clist[0] : CT_HS; strip_sel = 0;
}
static int in_job(int i) { int k; if (i >= CT_ST0) return has_strips; for (k = 0; k < ncl; k++) if (clist[k] == i) return 1; return 0; }
static u32 t_start, msg_until, inspect_until, degauss_at;
static char msg[100];
static const char *jobtitle;
static int par;

static void say(const char *s) { strncpy(msg, s, 99); msg[99] = 0; msg_until = ms_now() + 6000; panel_dirty = 1; }

static void bezel(void)
{
    int i;
    /* cabinet */
    fill(8, 30, 456, 354, C_BEIGE0 + 4);
    for (i = 0; i < 3; i++) bevel(8 + i, 30 + i, 456 - 2 * i, 354 - 2 * i, C_BEIGE0 + 6, C_BEIGE0 + 1);
    /* recess round the glass */
    fill(FX - 10, FY - 10, FW + 20, FH + 20, C_BEIGE0 + 2);
    for (i = 0; i < 3; i++) bevel(FX - 10 + i, FY - 10 + i, FW + 20 - 2 * i, FH + 20 - 2 * i, C_BEIGE0 + 0, C_BEIGE0 + 5);
    fill(FX - 2, FY - 2, FW + 4, FH + 4, 0);
    /* controls strip */
    text8(24, 372, "CHARGEMASTER 14", C_BEIGE0 + 1);
    disc(440, 375, 3, C_LEDG); pset(439, 374, C_WHITE);
    for (i = 0; i < 4; i++) { fill(300 + i * 26, 371, 16, 8, C_BEIGE0 + 3); bevel(300 + i * 26, 371, 16, 8, C_BEIGE0 + 6, C_BEIGE0 + 0); }
}
static void corners(void)   /* round the corners of the glass */
{
    int r = 14, x, y;
    for (y = 0; y < r; y++) for (x = 0; x < r; x++) if ((r - x) * (r - x) + (r - y) * (r - y) > r * r) {
        pset(FX + x, FY + y, C_BEIGE0 + 2); pset(FX + FW - 1 - x, FY + y, C_BEIGE0 + 2);
        pset(FX + x, FY + FH - 1 - y, C_BEIGE0 + 2); pset(FX + FW - 1 - x, FY + FH - 1 - y, C_BEIGE0 + 2);
    }
}
static int show_lamps(void) { return diff == 0 || (diff == 1 && ms_now() < inspect_until); }

#define PX 470
#define PY 30
#define PW 162
#define PH 354
static void slider(int x, int y, int i)
{
    int w = 34, k = (val[i] - ctl[i].lo) * (w - 6) / (ctl[i].hi - ctl[i].lo);
    fill(x, y + 6, w, 4, C_BLACK); bevel(x, y + 6, w, 4, C_PANELL, C_PANELH);
    fill(x + k, y + 2, 6, 12, C_BEIGE0 + 5); bevel(x + k, y + 2, 6, 12, C_WHITE, C_BEIGE0 + 0);
}
static void neck_diagram(int cx, int cy)
{
    static const int ringc[3][3] = { {255,220,60}, {255,80,255}, {60,230,255} };
    int r, i, x, y;
    disc(cx, cy, 44, GRAY(3)); circle(cx, cy, 44, GRAY(14)); circle(cx, cy, 45, GRAY(8));
    for (r = 0; r < 3; r++) {
        int a = CT_PURA + r * 2, rad = 52 + r * 8, ang = val[a] * 32 / 3 - 64, d = val[a + 1] * 64 / 10;
        int c = rgbc(ringc[r][0], ringc[r][1], ringc[r][2]), on = (sel == a || sel == a + 1);
        circle(cx, cy, rad, on ? c : GRAY(7));
        for (i = -1; i <= 1; i += 2) {
            x = cx + COS(ang + i * d) * rad / 127; y = cy + SIN(ang + i * d) * rad / 127;
            fill(x - 3, y - 3, 7, 7, c); box(x - 3, y - 3, 7, 7, on ? C_WHITE : C_BLACK);
        }
    }
    if (diff < 2) {      /* where the three beams sit; the master works without it */
        int px, py, x4, y4, x6, y6;
        vec_res(CT_PURA, &px, &py); vec_res(CT_P4A, &x4, &y4); vec_res(CT_P6A, &x6, &y6);
        circle(cx - 16, cy, 5, GRAY(9)); circle(cx, cy, 5, GRAY(9)); circle(cx + 16, cy, 5, GRAY(9));
        disc(cx + (px) / 60, cy + (py) / 60, 3, rgbc(0, 255, 0));
        disc(cx + 16 + (px + x4 + x6) / 60, cy + (py + y4 + y6) / 60, 3, rgbc(255, 0, 0));
        disc(cx - 16 + (px - x4 + x6) / 60, cy + (py - y4 + y6) / 60, 3, rgbc(0, 0, 255));
        text8(cx - 60, cy + 82, "BEAMS IN THE NECK", GRAY(13));
    } else text8(cx - 60, cy + 82, "RING TABS", GRAY(13));
}
static void yoke_diagram(int cx, int cy)
{
    static const signed char dx[8] = { 0, 71, 100, 71, 0, -71, -100, -71 }, dy[8] = { -100, -71, 0, 71, 100, 71, 0, -71 };
    int i, j, used = 0;
    disc(cx, cy, 44, rgbc(150, 90, 40)); disc(cx, cy, 30, GRAY(3)); circle(cx, cy, 44, rgbc(255, 170, 90)); circle(cx, cy, 30, C_BLACK);
    for (i = 0; i < 16; i++) line(cx + COS(i * 16) * 31 / 127, cy + SIN(i * 16) * 31 / 127, cx + COS(i * 16) * 43 / 127, cy + SIN(i * 16) * 43 / 127, rgbc(100, 60, 20));
    text8(cx - 16, cy - 4, "YOKE", GRAY(12));
    for (i = 0; i < 8; i++) {
        int x = cx + dx[i] * 62 / 100, y = cy + dy[i] * 62 / 100, v = val[CT_ST0 + i], n = abs(v);
        used += n;
        fill(x - 9, y - 9, 19, 19, C_INK); box(x - 9, y - 9, 19, 19, i == strip_sel ? C_SEL : GRAY(8));
        if (i == strip_sel) box(x - 10, y - 10, 21, 21, C_SEL);
        for (j = 0; j < n; j++) fill(x - 6, y + 4 - j * 5, 13, 3, v > 0 ? C_LEDR : rgbc(60, 120, 255));
        if (!n) pset(x, y, GRAY(8));
    }
    { char t[30]; sprintf(t, "STRIPS USED %d/8", used); text8(cx - 60, cy + 84, t, used >= 8 ? C_LEDR : GRAY(14)); }
    text8(cx - 68, cy + 96, "RED +   BLUE -", GRAY(11));
}
/* where the hand is: a piece of the view behind the set, kept until another control is picked */
#define HW 142
#define HH 116
static u8 *hand_; static int hand_ctl = -1;
static void hand_view(int x, int y)
{
    int j; static u8 *keep;
    if (!hand_) hand_ = (u8 *)malloc(HW * HH); if (!keep) keep = (u8 *)malloc((u32)460 * SH); if (!hand_ || !keep) return;
    if (hand_ctl != sel) {
        int hx, hy; for (j = 0; j < SH; j++) memcpy(keep + (u32)j * 460, back + (u32)j * SW, 460);
        cu_back_draw(sel, 0); cu_hand(&hx, &hy); hx -= HW / 2; hy -= HH / 2; if (hx < FX) hx = FX; if (hy < FY) hy = FY; if (hx > FX + FW - HW) hx = FX + FW - HW; if (hy > FY + FH - HH) hy = FY + FH - HH;
        for (j = 0; j < HH; j++) memcpy(hand_ + j * HW, back + (u32)(hy + j) * SW + hx, HW);
        for (j = 0; j < SH; j++) memcpy(back + (u32)j * SW, keep + (u32)j * 460, 460);
        hand_ctl = sel;
    }
    for (j = 0; j < HH; j++) memcpy(back + (u32)(y + j) * SW + x, hand_ + j * HW, HW);
    box(x - 1, y - 1, HW + 2, HH + 2, C_BLACK); text8(x, y - 11, "WHAT YOU TURN (B)", GRAY(14));
}
static void draw_panel(void)
{
    int i, n = 0, y; char t[40];
    restore(PX, PY, PW, PH);
    panel(PX, PY, PW, PH);
    fill(PX + 4, PY + 4, PW - 8, 18, C_INK);
    text(PX + 8, PY + 5, grp == G_STRIP ? grpname[G_STRIP] : "ON THIS JOB", C_AMBER);
    if (grp == G_STRIP) {
        yoke_diagram(PX + PW / 2, PY + 120);
        text8(PX + 8, PY + 232, "UP/DOWN:  position", GRAY(14));
        text8(PX + 8, PY + 244, "LEFT/RIGHT: strips", GRAY(14));
        if (ncl) text8(PX + 8, PY + 278, "TAB  OTHER CONTROLS", C_WHITE);
        sprintf(t, "AT %s", ctl[CT_ST0 + strip_sel].name + 6); text(PX + 8, PY + 262, t, C_WHITE);
    } else {
        int k;
        for (k = 0; k < ncl; k++) {
            i = clist[k]; y = PY + 30 + n * 22;
            if (i == sel) { fill(PX + 4, y - 2, PW - 8, 20, rgbc(20, 40, 110)); bevel(PX + 4, y - 2, PW - 8, 20, rgbc(90, 130, 255), rgbc(10, 20, 60)); }
            text8(PX + 8, y + 4, ctl[i].name, i == sel ? C_WHITE : GRAY(16));
            slider(PX + 122, y, i);
            if (diff == 0) { fill(PX + 114, y + 5, 5, 5, ctl_ok(i) ? C_LEDG : C_LEDR); box(PX + 113, y + 4, 7, 7, C_BLACK); }
            n++;
        }
        if (sel >= CT_PURA && sel <= CT_P6S && ncl <= 6) neck_diagram(PX + PW / 2, PY + 232);
        else if (ncl <= 8) {
            y = PY + 40 + ncl * 22;
            text8(PX + 8, y, "D  DEGAUSS", (faultmask & F_MAGNET) ? C_WHITE : GRAY(11));
            text8(PX + 8, y + 12, magnetized && diff == 0 ? "   mask magnetised" : "", C_LEDR);
            if (has_strips) text8(PX + 8, y + 24, "TAB  STRIPS", C_WHITE);
            if (ncl && ncl <= 4 && bview == 0) hand_view(PX + (PW - HW) / 2, PY + PH - 50 - HH);
        }
    }
    /* quality control lamps */
    fill(PX + 4, PY + PH - 44, PW - 8, 40, C_INK);
    if (show_lamps()) { int ok = 1; for (i = 0; i < NGRP; i++) if (!grp_ok(i)) ok = 0;
        fill(PX + 12, PY + PH - 30, 10, 10, ok ? C_LEDG : C_LEDR); box(PX + 11, PY + PH - 31, 12, 12, C_BLACK);
        text8(PX + 30, PY + PH - 29, ok ? "READY TO SHIP" : "NOT RIGHT YET", ok ? C_LEDG : GRAY(14)); }
    else text8(PX + 12, PY + PH - 29, "TRUST YOUR EYES", GRAY(11));
}
static void draw_info(void)
{
    int i, c = grp == G_STRIP ? CT_ST0 + strip_sel : sel; char t[100];
    restore(8, 388, 624, 90);
    panel(8, 388, 624, 90);
    clip(10, 390, 629, 475);
    sprintf(t, "%s  -  %s", ctl[c].name, ctl[c].what); text(16, 392, t, C_AMBER);
    text8(640 - 16 - (int)strlen(patname[pattern]) * 8, 396, patname[pattern], C_SEL);
    if (!ncl && !has_strips) {        /* nothing to turn: the whole job is the degauss coil */
        static const char *dg[4] = { "The shadow mask is a thin steel sheet a little behind the glass. A magnet near", "the screen leaves it magnetised, and it then bends the beams on to the wrong",
            "phosphor. The coil's field swings to and fro and dies away slowly, which leaves", "the steel with no magnetism of its own. Look at a red field (F3), then press D." };
        fill(12, 391, 500, 16, C_PANEL); text(16, 392, "DEGAUSS  -  The coil round the tube", C_AMBER);
        for (i = 0; i < 4; i++) text8(16, 411 + i * 11, dg[i], C_WHITE);
    } else {
        for (i = 0; i < 4; i++) text8(16, 411 + i * 11, ctl[c].help[i], C_WHITE);
        if (bview == 1) { fill(12, 443, 616, 10, C_PANEL); text8(16, 444, cu_part(c), C_SEL); }
    }
    if (ms_now() < msg_until) {
        char l1[80]; int n = (int)strlen(msg), cut = n;
        if (n > 75) { cut = 75; while (cut > 40 && msg[cut] != ' ') cut--; }
        memcpy(l1, msg, cut); l1[cut] = 0;
        fill(12, 453, 616, 22, rgbc(90, 20, 0)); bevel(12, 453, 616, 22, rgbc(255, 120, 40), C_BLACK);
        text8(16, 455, l1, C_SEL); if (cut < n) text8(16, 465, msg + cut + 1, C_SEL);
    }
    else text8(16, 464, bview == 2 || loupe ? "8 2 4 6 move the glass  Z loupe  X microscope  B behind  ENTER ship  ESC quit" : "\x18\x19 pick  \x1B\x1A turn  F1-F5 pattern  B behind  Z loupe  H hint  ENTER ship  ESC", GRAY(13));
    unclip();
}
static void draw_header(void)
{
    int s = (int)((ms_now() - t_start) / 1000); char t[90];
    fill(0, 0, 640, 26, C_INK); hline(0, 639, 26, C_PANELH);
    text(8, 5, "SERVICE BENCH", C_AMBER);
    text(128, 5, jobtitle, C_WHITE);
    sprintf(t, "%s   %d:%02d  PAR %d:%02d", diffname[diff], s / 60, s % 60, par / 60, par % 60);
    text(640 - 8 - (int)strlen(t) * 8, 5, t, s > par ? C_LEDR : C_LEDG);
}
/* Three ways to look at the set: 0 the face, 1 from behind with a mirror, 2 the phosphor under a microscope. */
static int lx = 300, ly = 100, last_view = -1;
static u8 *facebuf, *mirbuf;
#define MIW 138
#define MIH 104
static int cur_ctl(void) { return grp == G_STRIP ? CT_ST0 + strip_sel : sel; }
static void mirror_grab(void)      /* the face at a third of its size and reversed, as a mirror in front of the set shows it */
{
    static u8 dr[256], dg[256], db[256]; static int made; int x, y, i, j;
    if (!mirbuf) mirbuf = (u8 *)malloc(MIW * MIH);
    if (!mirbuf) return;
    if (!made) { for (i = 0; i < 256; i++) { dr[i] = (u8)((pal[i * 3] * 5 + 31) / 63); dg[i] = (u8)((pal[i * 3 + 1] * 5 + 31) / 63); db[i] = (u8)((pal[i * 3 + 2] * 5 + 31) / 63); } made = 1; }
    for (y = 0; y < MIH; y++) for (x = 0; x < MIW; x++) {
        const u8 *p = back + (u32)(FY + y * 3) * SW + FX + x * 3; int r = 0, g = 0, b = 0;
        for (j = 0; j < 3; j++, p += SW) for (i = 0; i < 3; i++) { int c = p[i]; if (dr[c] > r) r = dr[c]; if (dg[c] > g) g = dg[c]; if (db[c] > b) b = db[c]; }
        mirbuf[(u32)y * MIW + MIW - 1 - x] = (u8)(r * 36 + g * 6 + b);
    }
}
static void mirror_draw(int x, int y)
{
    int j, i;
    fill(x - 7, y - 7, MIW + 14, MIH + 14, rgbc(60, 40, 24)); for (i = 0; i < 3; i++) bevel(x - 7 + i, y - 7 + i, MIW + 14 - 2 * i, MIH + 14 - 2 * i, rgbc(190, 140, 80), rgbc(70, 45, 25));
    if (mirbuf) for (j = 0; j < MIH; j++) memcpy(back + (u32)(y + j) * SW + x, mirbuf + (u32)j * MIW, MIW);
    for (i = 0; i < 22; i++) addline(x + 8 + i, y + 2, x + 2, y + 8 + i, 26, 30, 36);
    fill(x, y + MIH - 10, 76, 10, C_INK); text8(x + 2, y + MIH - 9, "IN MIRROR", GRAY(17));
}
static void draw_face_part(int full)
{
    int y;
    if (bview != last_view) { restore(8, 30, 456, 354); last_view = bview; full = 1; }
    if (bview == 2) { cu_phosphor(lx, ly); return; }
    if (!facebuf) facebuf = (u8 *)malloc((u32)FW * FH);
    if (full || !facebuf) {
        crt_draw(); corners();
        if (facebuf) for (y = 0; y < FH; y++) memcpy(facebuf + (u32)y * FW, back + (u32)(FY + y) * SW + FX, FW);
    } else for (y = 0; y < FH; y++) memcpy(back + (u32)(FY + y) * SW + FX, facebuf + (u32)y * FW, FW);
    if (bview == 1) { mirror_grab(); cu_back_draw(cur_ctl(), val[cur_ctl()]); mirror_draw(22, 44); }
    else if (loupe) { clip(8, 30, 463, 383); cu_loupe_draw(lx, ly); unclip(); }
}
static void draw_face(void) { draw_face_part(1); }

static void degauss(void)
{
    int f; u32 now = ms_now();
    if (degauss_at && now - degauss_at < 15000) { say("The degauss thermistor is still hot. It needs 15 seconds to cool."); snd_sfx(SFX_BUZZ); return; }
    degauss_at = now; snd_sfx(SFX_DEGAUSS);
    for (f = 0; f < 7; f++) {
        jitter_x = ((f & 1) ? 1 : -1) * (7 - f) * 40; jitter_y = ((f & 2) ? 1 : -1) * (7 - f) * 24; jitter_k = (7 - f) * 28;
        draw_face(); present();
    }
    jitter_x = jitter_y = jitter_k = 0;
    if (magnetized) { magnetized = 0; say("The cloud is gone: the shadow mask was magnetised. Degauss comes first, always."); }
    else say("Degaussed. Nothing changed, so the mask was not magnetised.");
    face_dirty = 1;
}
static void hint(void)
{
    int i, best = -1, bv = 0;
    hints++;
    if (magnetized) { say("Look at a field pattern (F3, F4): a coloured cloud. Press D to degauss."); return; }
    for (i = 0; i < NCTL; i++) if (!ctl_ok(i)) {
        int v = ctl_err(i) * 100 / (ctl[i].hi - ctl[i].lo + 1) + 1;
        if (i >= CT_ST0) v = 2;                       /* strips last */
        if (i >= CT_PURA && i < CT_ST0) v = 3 + (CT_P6S - i);   /* purity before four-pole before six-pole */
        if (ctl[i].grp == G_GEO) v += 40;
        if (ctl[i].grp == G_PIC) v += 20;
        if (v > bv) { bv = v; best = i; }
    }
    if (best < 0) say("Everything is within tolerance. Press ENTER to ship it.");
    else say(ctl[best].hint);
}
static void adjust(int c, int d)
{
    int v = val[c] + d;
    if (ctl[c].wrap) { int n = ctl[c].hi + 1; v = ((v % n) + n) % n; }
    if (v < ctl[c].lo) v = ctl[c].lo;
    if (v > ctl[c].hi) v = ctl[c].hi;
    if (c >= CT_ST0) {
        int i, used = 0;
        for (i = 0; i < 8; i++) used += abs(i == c - CT_ST0 ? v : val[CT_ST0 + i]);
        if (used > 8) { say("You only have eight strips. Remove one somewhere else first."); snd_sfx(SFX_BUZZ); return; }
    }
    if (v == val[c]) return;
    { int was = ctl_ok(c), i, all = 1;
      val[c] = v; face_dirty = 1; panel_dirty = 1;
      if (!was && ctl_ok(c) && diff == 0) {        /* the apprentice hears it click into place */
          snd_sfx(SFX_OK);
          for (i = 0; i < NGRP; i++) if (!grp_ok(i)) all = 0;
          if (all) say("That is it: everything is within tolerance. ENTER ships it.");
      } else snd_sfx(c >= CT_ST0 ? SFX_CLICK : SFX_TICK); }
}
static int confirm(const char *q)
{
    int k;
    fill(170, 200, 300, 70, C_INK); bevel(170, 200, 300, 70, C_PANELH, C_BLACK); box(172, 202, 296, 66, C_AMBER);
    textc(320, 214, q, C_WHITE); textc(320, 240, "Y = yes     N = no", C_SEL);
    present();
    for (;;) { k = key_wait(); if (k == 'y' || k == 'Y' || k == K_ENTER) return 1; if (k == 'n' || k == 'N' || k == K_ESC) return 0; }
}

/* Report card. Returns stars earned (0 = not passed). */
static int report(int secs)
{
    static const char *fail[NGRP] = {
        "\"The picture still does not fit the screen properly.\"",
        "\"It is still soft, or the blacks are wrong.\"",
        "\"The colours are still wrong in the middle of the screen.\"",
        "\"There are still colour fringes at the edges.\"" };
    int g, i, ok = 0, tot = 0, pass = 1, score, st = 0, y = 130; char t[90];
    for (i = 0; i < NCTL; i++) if (in_job(i)) { tot++; if (ctl_ok(i)) ok++; }
    for (g = 0; g < NGRP; g++) if (!grp_ok(g)) pass = 0;
    score = tot ? 1000 * ok / tot : 1000;
    if (secs > par) score -= (secs - par) * 2;
    score -= hints * 50 + inspects * 15 + returns * 100;
    if (pass && secs <= par) score += 250;
    score = score * (2 + diff) / 2;
    if (score < 0) score = 0;
    if (pass) { st = 3 - (secs > par) - (hints + returns > 0); if (st < 1) st = 1; }
    workshop();
    fill(54, 44, 540, 400, 0); fill(50, 40, 540, 400, C_BEIGE0 + 6); bevel(50, 40, 540, 400, C_WHITE, C_BEIGE0 + 2);
    textbig(248, 56, "JOB SHEET", C_INK, 2); hline(70, 570, 96, C_INK);
    text(70, 104, jobtitle, C_INK);
    for (g = 0; g < NGRP; g++) {
        int good = grp_ok(g);
        if (good && !grp_used(g)) continue;
        sprintf(t, "%-20s %s", grpname[g], good ? "PASS" : "FAIL");
        text(70, y, t, good ? rgbc(0, 110, 0) : rgbc(190, 0, 0)); y += 18;
        if (!good) { text8(78, y, fail[g], C_INK); y += 14; }
    }
    y += 8;
    sprintf(t, "Time %d:%02d   par %d:%02d", secs / 60, secs % 60, par / 60, par % 60); text(70, y, t, C_INK); y += 18;
    sprintf(t, "Hints %d   Inspections %d   Turned back %d   Level %s", hints, inspects, returns, diffname[diff]); text(70, y, t, C_INK); y += 18;
    sprintf(t, "SCORE %d", score); textbig(70, y + 6, t, C_INK, 2);
    for (i = 0; i < 3; i++) star(330 + i * 34, y + 22, i < st);
    /* rubber stamp */
    { int sx = 360, sy = 360, c = pass ? rgbc(0, 130, 40) : rgbc(200, 20, 20); const char *w = pass ? "PASSED" : "RETURNED";
      box(sx - 8, sy - 8, (int)strlen(w) * 24 + 16, 64, c); box(sx - 6, sy - 6, (int)strlen(w) * 24 + 12, 60, c); textbig(sx, sy, w, c, 3); }
    textc(320, 448, "ENTER to continue", C_WHITE);
    pal_apply(64, 7); present();
    snd_sfx(SFX_THUNK); snd_jingle(pass ? JING_WIN : JING_FAIL);
    for (;;) { int k = key_wait(); if (k == K_ENTER || k == K_ESC || k == ' ') break; if (k == K_F12) vid_shot("REPORT.BMP"); }
    return st;
}
/* The mended set on the air: the shop's own test card, on the customer's screen, before the job sheet. */
static void test_card(int cx, int cy, int r)
{
    static const u8 bc[6][3] = { {255,255,0},{0,255,255},{0,255,0},{255,0,255},{255,0,0},{0,0,255} };
    static const u8 gap[6] = { 12, 8, 6, 4, 3, 2 };
    int x, y, w = 0, i;
    fill(FX, FY, FW, FH, GRAY(8));
    for (x = FX + 13; x < FX + FW; x += 26) vline(x, FY, FY + FH - 1, GRAY(19));
    for (y = FY + 13; y < FY + FH; y += 26) hline(FX, FX + FW - 1, y, GRAY(19));
    for (i = 0; i < 16; i++) { fill(FX + i * 26, FY, 13, 8, i & 1 ? C_WHITE : C_BLACK); fill(FX + i * 26, FY + FH - 8, 13, 8, i & 1 ? C_BLACK : C_WHITE); }
    for (i = 0; i < 12; i++) { fill(FX, FY + i * 26, 8, 13, i & 1 ? rgbc(255, 0, 0) : C_WHITE); fill(FX + FW - 8, FY + i * 26, 8, 13, i & 1 ? C_WHITE : rgbc(0, 0, 255)); }
    for (y = -r; y <= r; y++) {
        int band = (y + r) * 9 / (2 * r + 1);
        while (w > 0 && w * w + y * y > r * r) w--;
        while ((w + 1) * (w + 1) + y * y <= r * r) w++;
        if (band <= 1) hline(cx - w, cx + w, cy + y, band ? C_BLACK : C_WHITE);
        else if (band <= 4) for (i = 0; i < 6; i++) {
            int a = cx - r + i * (2 * r + 1) / 6, b = cx - r + (i + 1) * (2 * r + 1) / 6 - 1;
            if (a < cx - w) a = cx - w; if (b > cx + w) b = cx + w;
            if (a <= b) hline(a, b, cy + y, rgbc(bc[i][0], bc[i][1], bc[i][2]));
        }
        else if (band == 5) hline(cx - w, cx + w, cy + y, C_BLACK);
        else if (band == 6) for (x = cx - w; x <= cx + w; x++) { i = (x - cx + r) * 6 / (2 * r + 1); back[(u32)(cy + y) * SW + x] = (u8)((x - cx + r) % gap[i] < gap[i] / 2 ? C_WHITE : C_BLACK); }
        else if (band == 7) for (i = 0; i < 6; i++) {
            int a = cx - r + i * (2 * r + 1) / 6, b = cx - r + (i + 1) * (2 * r + 1) / 6 - 1;
            if (a < cx - w) a = cx - w; if (b > cx + w) b = cx + w;
            if (a <= b) hline(a, b, cy + y, GRAY(i * 23 / 5));
        }
        else hline(cx - w, cx + w, cy + y, C_BLACK);
    }
    circle(cx, cy, r, C_WHITE); circle(cx, cy, r + 1, C_WHITE);
    vline(cx, cy - 14, cy + 14, C_WHITE); hline(cx - 14, cx + 14, cy, C_WHITE);
    text(cx - 32, cy - r + 34, "ED'S SHOP", C_AMBER);
    text(cx - 36, cy + r * 11 / 90 + 3, "CHANNEL 8", C_WHITE);
    text8(cx - 28, cy + r - 22, "ON AIR", C_LEDR);
}
static void on_air(void)
{
    u32 t0; int k = 0;
    bview = loupe = 0; restore(8, 30, 456, 354);
    test_card(FX + FW / 2, FY + FH / 2, 134); corners();
    fill(8, 388, 624, 90, C_INK); bevel(8, 388, 624, 90, C_PANELH, C_BLACK);
    textc(320, 402, "ON THE AIR", C_LEDG); textc(320, 426, "Round circle, white lines, black blacks. A good evening's viewing.", C_WHITE);
    textc(320, 452, "ENTER", C_SEL);
    present(); snd_jingle(JING_STAR);
    for (t0 = ms_now(); ms_now() - t0 < 6000; ) { k = key_get(); if (k == K_F12) vid_shot("ONAIR.BMP"); else if (k) break; vid_vsync(); }
}
/* Run one job. Returns stars, or -1 if abandoned. */
static int bench(const char *title, u32 mask, int partime, int startpat)
{
    int k, lastsec = -1; u32 lastmsg = 0;
    setup_job(mask);
    jobtitle = title; par = partime; pattern = startpat;
    info_key = hand_ctl = -1; build_list(); bview = loupe = 0; last_view = -1; hints = inspects = returns = 0; msg_until = 0; inspect_until = 0; degauss_at = 0;
    workshop(); bezel(); cache_bg();
    snd_song(SONG_BENCH);
    t_start = ms_now(); face_dirty = panel_dirty = 1;
    for (;;) {
        u32 now = ms_now(); int s = (int)((now - t_start) / 1000);
        if ((now < msg_until) != (lastmsg != 0)) { lastmsg = now < msg_until; panel_dirty = 1; }
        if (diff == 1 && inspect_until && now > inspect_until) { inspect_until = 0; panel_dirty = 1; }
        if (face_dirty && !key_more()) { draw_face_part(face_dirty != 2); face_dirty = 0; panel_dirty = 1; }
        if (panel_dirty) {         /* the words below change far less often than the sliders */
            int key = cur_ctl() + 64 * bview + 256 * loupe + 512 * pattern + 8192 * (now < msg_until);
            draw_panel(); if (key != info_key || strcmp(info_msg, msg)) { draw_info(); info_key = key; strcpy(info_msg, msg); }
            panel_dirty = 0; lastsec = -1;
        }
        if (s != lastsec) { draw_header(); lastsec = s; present(); }
        k = key_get();
        if (!k) { vid_vsync(); continue; }
        if (k == K_ESC) { if (confirm("Give up this job?")) return -1; face_dirty = 1; last_view = -1; restore(0, 27, 640, 453); bezel(); info_key = -1; }
        else if (k == K_TAB) { if (has_strips && ncl) { grp = grp == G_STRIP ? 0 : G_STRIP; panel_dirty = 1; if (bview == 1) face_dirty = 1; snd_sfx(SFX_CLICK); } }
        else if (k == K_UP || k == K_DOWN) {
            int d = k == K_UP ? -1 : 1;
            if (grp == G_STRIP) strip_sel = (strip_sel + 8 + d) % 8;
            else if (ncl) { int i = 0; while (i < ncl && clist[i] != sel) i++; sel = clist[(i + ncl + d) % ncl]; }
            panel_dirty = 1; if (bview == 1) face_dirty = 1; snd_sfx(SFX_TICK);
        }
        else if (k == K_LEFT || k == K_RIGHT || k == K_PGUP || k == K_PGDN) {
            int d = k == K_LEFT ? -1 : k == K_RIGHT ? 1 : k == K_PGDN ? -4 : 4;
            adjust(grp == G_STRIP ? CT_ST0 + strip_sel : sel, d);
        }
        else if (k >= K_F1 && k <= K_F5 && ((k - K_F1) >> 8) < NPAT) { pattern = (k - K_F1) >> 8; face_dirty = 1; say(pathelp[pattern]); snd_sfx(SFX_CLICK); }
        else if (k == '`' && auto_mode) { memcpy(val, ideal, sizeof val); magnetized = 0; face_dirty = 1; }   /* test hook */
        else if (k == 'd' || k == 'D') degauss();
        else if (k == 'h' || k == 'H') hint();
        else if (k == 'b' || k == 'B') { bview = bview == 1 ? 0 : 1; face_dirty = 1; snd_sfx(SFX_CLICK); if (bview) say("Behind the set. The mirror shows the picture reversed, as it does on a real bench."); }
        else if (k == 'z' || k == 'Z') { if (bview) { bview = 0; loupe = 1; } else loupe ^= 1; face_dirty = 1; snd_sfx(SFX_CLICK); if (loupe) say("Loupe on the glass. 8 2 4 6 move it; X puts the place under the microscope."); }
        else if (k == 'x' || k == 'X') { bview = bview == 2 ? 0 : 2; face_dirty = 1; snd_sfx(SFX_CLICK); }
        else if ((bview == 2 || loupe) && (k == '8' || k == '2' || k == '4' || k == '6')) {
            if (k == '8') ly -= 16; if (k == '2') ly += 16; if (k == '4') lx -= 16; if (k == '6') lx += 16;
            if (lx < 20) lx = 20; if (lx > FW - 20) lx = FW - 20; if (ly < 20) ly = 20; if (ly > FH - 20) ly = FH - 20;
            if (!face_dirty) face_dirty = 2;
        }
        else if ((k == 'i' || k == 'I') && diff == 1) { inspects++; inspect_until = now + 4000; panel_dirty = 1; snd_sfx(SFX_OK); }
        else if (k == 'm' || k == 'M') { snd_music_on ^= 1; snd_song(SONG_NONE); snd_song(SONG_BENCH); say(snd_music_on ? "Music on." : "Music off."); }
        else if (k == K_F12) { vid_shot("BENCH.BMP"); say("Saved BENCH.BMP."); }
        else if (k == K_ENTER) {
            int g, bad = -1;
            static const char *back_line[NGRP] = { "Ed, at the door: \"The picture does not sit right yet. Look at the edges of the grid.\"",
                "Ed, at the door: \"Soft, or the blacks are wrong. Try the PLUGE pattern, F5.\"",
                "Ed, at the door: \"The colours are wrong in the middle. Red field, then crosshatch.\"",
                "Ed, at the door: \"Fringes at the edge still. Look round the edges, not at the middle.\"" };
            for (g = NGRP - 1; g >= 0; g--) if (!grp_ok(g)) bad = g;
            if (confirm("Ship it to the customer?")) {
                if (bad < 0) { on_air(); return report(s); }
                returns++; snd_sfx(SFX_BUZZ); say(back_line[bad]);      /* not the end of the job: back to the bench, one star lighter */
            }
            face_dirty = 1; last_view = -1; restore(0, 27, 640, 453); bezel(); info_key = -1;
        }
    }
}
int run_bench_job(const char *title, u32 faults, int par_seconds, int pattern_) { return bench(title, faults, par_seconds, pattern_); }

/* ---------------- the year: tickets on a pegboard ---------------- */
typedef struct { u8 kind, idx, week, chap; } Step;        /* kind 0: alignment job idx; 1: electronic fault idx */
static const Step steps[NSTEP] = {
    { 0, 0, 1, 0 }, { 0, 1, 2, 0 }, { 0, 2, 4, 0 }, { 0, 3, 5, 0 },
    { 0, 4, 7, 1 }, { 0, 5, 9, 1 },
    { 0, 6, 11, 2 }, { 0, 7, 12, 2 }, { 0, 8, 14, 2 },
    { 0, 9, 16, 3 }, { 0, 10, 17, 3 }, { 0, 11, 19, 3 },
    { 0, 12, 20, 4 }, { 0, 13, 22, 4 }, { 0, 16, 23, 4 },
    { 1, 0, 25, 5 }, { 1, 1, 27, 5 }, { 1, 2, 28, 5 }, { 1, 3, 30, 5 }, { 1, 4, 32, 5 }, { 1, 5, 33, 5 },
    { 1, 6, 35, 6 }, { 1, 7, 37, 6 }, { 1, 8, 39, 6 }, { 1, 9, 41, 6 },
    { 0, 14, 43, 7 }, { 0, 15, 45, 7 }, { 1, 10, 47, 7 }, { 1, 11, 49, 7 }, { 1, 12, 52, 7 } };
/* the principle each job stands on, played before it; -1: this job combines what came before */
static const signed char step_mini[NSTEP] = { MG_SAW, MG_YOKE, MG_PIN, -1, MG_FOCUS, MG_CUT, MG_DEGAUSS, MG_SLOT, -1, MG_RING4, MG_RING6, -1, MG_STRIP, -1, -1,
    MG_SHORT, MG_SCREEN, MG_BUCKET, MG_RGB, MG_KICK, MG_HALVE, -1, -1, -1, MG_CATHODE, MG_ORDER, -1, -1, -1, -1 };
#define NCHAP 8
static const char *chap_name[NCHAP] = { "1 GEOMETRY", "2 PICTURE", "3 PURITY", "4 STATIC CONV.", "5 DYNAMIC CONV.", "6 THE CHASSIS", "7 HARD CASES", "THE EXAM" };
static int step_open(int i) { return i == 0 || stars[i - 1] || stars[i] || auto_mode; }
static const char *step_name(int i) { return steps[i].kind ? fault_name(steps[i].idx) : jobs[steps[i].idx].name; }
static const char *step_line(int i, int n) { return steps[i].kind ? fault_line(steps[i].idx, n) : jobs[steps[i].idx].ticket[n]; }
static void star_r(int cx, int cy, int r, int on)
{
    int i, c = on ? C_LEDR : C_BEIGE0 + 3;
    for (i = 0; i < 5; i++) { int a = i * 256 / 5 - 64, b = a + 102; line(cx + COS(a) * r / 127, cy + SIN(a) * r / 127, cx + COS(b) * r / 127, cy + SIN(b) * r / 127, c); }
    if (on) disc(cx, cy, r / 3, c);
}
/* a small screen on each ticket shows the complaint; once the set is mended it shows the colour bars */
static void mini_tv(int x, int y, int i)
{
    static const u8 bc[7][3] = { {255,255,255},{255,255,0},{0,255,255},{0,255,0},{255,0,255},{255,0,0},{0,0,255} };
    int j, w = C_WHITE; u32 f = steps[i].kind ? 0 : jobs[steps[i].idx].faults;
    fill(x, y, 32, 24, C_BEIGE0 + 0); bevel(x, y, 32, 24, C_BEIGE0 + 5, C_BEIGE0 + 1); fill(x + 2, y + 2, 28, 20, C_BLACK);
    if (stars[i]) { for (j = 0; j < 7; j++) fill(x + 2 + j * 4, y + 2, 4, 20, rgbc(bc[j][0], bc[j][1], bc[j][2])); return; }
    clip(x + 2, y + 2, x + 29, y + 21);
    if (steps[i].kind) switch (steps[i].idx) {
        case 0: break;
        case 1: hline(x + 2, x + 29, y + 11, w); hline(x + 2, x + 29, y + 12, GRAY(14)); break;
        case 2: for (j = 0; j < 20; j++) { int o = SIN(j * 22) * 2 / 127; hline(x + 7 + o, x + 24 + o, y + 2 + j, GRAY(j > 7 && j < 13 ? 5 : 15)); } break;
        case 3: fill(x + 2, y + 2, 28, 20, rgbc(0, 200, 200)); break;
        case 6: for (j = 0; j < 5; j++) hline(x + 2, x + 29, y + 3 + j, GRAY(j & 1 ? 20 : 12)); box(x + 5, y + 6, 22, 18, w); break;
        case 7: case 8: fill(x + 8, y + 7, 16, 10, GRAY(8)); box(x + 7, y + 6, 18, 12, GRAY(12)); break;
        case 9: fill(x + 2, y + 2, 28, 20, rgbc(0, 255, 0)); for (j = 0; j < 4; j++) line(x + 2, y + 6 + j * 5, x + 29, y + 3 + j * 5, rgbc(204, 255, 204)); break;
        case 11: line(x + 4, y + 7, x + 27, y + 3, rgbc(255, 255, 0)); line(x + 4, y + 20, x + 27, y + 16, rgbc(255, 255, 0)); break;
        case 4: line(x + 14, y + 6, x + 18, y + 11, C_AMBER); line(x + 18, y + 11, x + 13, y + 13, C_AMBER); line(x + 13, y + 13, x + 17, y + 19, C_AMBER); break;
        default: text8(x + 12, y + 8, "?", GRAY(9)); break; }
    else if (f & (F_MAGNET | F_PUR)) { fill(x + 2, y + 2, 28, 20, rgbc(255, 0, 0)); if (f & F_PUR) dfill(x + 2, y + 2, 12, 20, 255, 120, 0, 200, 90, 60); if (f & F_MAGNET) disc(x + 23, y + 8, 6, rgbc(170, 0, 200)); }
    else if (f & F_P6) { hline(x + 2, x + 29, y + 9, rgbc(255, 0, 255)); hline(x + 2, x + 29, y + 12, rgbc(0, 255, 0)); vline(x + 13, y + 2, y + 21, rgbc(255, 0, 255)); vline(x + 16, y + 2, y + 21, rgbc(0, 255, 0)); }
    else if (f & F_P4) { hline(x + 2, x + 29, y + 9, rgbc(255, 0, 0)); hline(x + 2, x + 29, y + 11, rgbc(0, 255, 0)); hline(x + 2, x + 29, y + 13, rgbc(0, 0, 255)); vline(x + 13, y + 2, y + 21, rgbc(255, 0, 0)); vline(x + 15, y + 2, y + 21, rgbc(0, 255, 0)); vline(x + 17, y + 2, y + 21, rgbc(0, 0, 255)); }
    else if (f & F_WEDGE) { box(x + 5, y + 4, 22, 16, rgbc(255, 0, 0)); box(x + 8, y + 7, 16, 10, rgbc(0, 0, 255)); }
    else if (f & F_STRIP1) { box(x + 5, y + 5, 22, 14, w); line(x + 20, y + 4, x + 28, y + 4, rgbc(255, 0, 0)); line(x + 20, y + 6, x + 28, y + 6, rgbc(0, 0, 255)); }
    else if (f & F_TILT) { line(x + 4, y + 7, x + 27, y + 3, w); line(x + 4, y + 20, x + 27, y + 16, w); line(x + 4, y + 7, x + 4, y + 20, w); line(x + 27, y + 3, x + 27, y + 16, w); }
    else if (f & F_PIN) { line(x + 8, y + 4, x + 11, y + 12, w); line(x + 11, y + 12, x + 8, y + 20, w); line(x + 24, y + 4, x + 21, y + 12, w); line(x + 21, y + 12, x + 24, y + 20, w); hline(x + 8, x + 24, y + 4, w); hline(x + 8, x + 24, y + 20, w); }
    else if (f & (F_FOCUS | F_BRIGHT)) { fill(x + 2, y + 2, 28, 20, GRAY(7)); if (f & F_FOCUS) { disc(x + 16, y + 12, 6, GRAY(11)); disc(x + 16, y + 12, 3, GRAY(15)); } }
    else if (f & F_VC) { box(x + 8, y + 7, 16, 20, w); }
    else if (f & F_HC) { box(x + 13, y + 4, 22, 16, w); }
    unclip();
}
static void ticket_card(int i, int x, int y, int seld)
{
    int open = step_open(i), s; char t[20];
    line(x + 36, y - 7, x + 28, y, GRAY(15)); line(x + 36, y - 7, x + 44, y, GRAY(15)); disc(x + 36, y - 8, 2, GRAY(21));
    fill(x + (seld ? 5 : 2), y + (seld ? 6 : 3), 72, 38, rgbc(20, 12, 8));
    if (seld) { x -= 2; y -= 3; }
    fill(x, y, 72, 38, open ? C_BEIGE0 + 6 : C_BEIGE0 + 2); bevel(x, y, 72, 38, open ? C_WHITE : C_BEIGE0 + 3, C_BEIGE0 + 1);
    if (open) {
        mini_tv(x + 4, y + 7, i);
        sprintf(t, "%2d", steps[i].week); text8(x + 40, y + 5, "WK", C_BEIGE0 + 1); text8(x + 54, y + 5, t, C_INK);
        for (s = 0; s < 3; s++) star_r(x + 44 + s * 10, y + 25, 5, s < stars[i]);
    } else { text8(x + 32, y + 15, "?", C_BEIGE0 + 0); }
    if (seld) { box(x - 1, y - 1, 74, 40, C_SEL); box(x - 2, y - 2, 76, 42, C_SEL); }
}
/* a clean gradient between two exact palette colours, by ordered dither: no odd tints from the colour cube */
static void mixfill(int x, int y, int w, int h, int c0, int c1)
{
    static const u8 bay[16] = { 0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5 };
    int i, j;
    for (j = 0; j < h; j++) { int t = j * 17 / h; u8 *p = back + (u32)(y + j) * SW + x; for (i = 0; i < w; i++) p[i] = (u8)(bay[((j & 3) << 2) | (i & 3)] < t ? c1 : c0); }
}
static void board_draw(int cur)
{
    int i, r = -1, c = 0, y, tot = 0; char t[90];
    if (cur < 0) {                    /* the whole board once, every ticket hanging; after that only the chosen one is drawn */
        mixfill(0, 0, SW, SH, rgbc(153, 102, 51), rgbc(102, 51, 0));
        for (y = 8; y < SH; y += 16) for (i = 8; i < SW; i += 16) { fill(i, y, 3, 3, rgbc(40, 25, 15)); hline(i, i + 2, y + 3, rgbc(160, 120, 80)); }
        for (i = 0; i < NCHAP; i++) { y = 62 + i * 43; fill(11, y + 9, 126, 17, rgbc(40, 20, 12)); fill(9, y + 7, 126, 17, i == 7 ? rgbc(30, 60, 150) : i >= 5 ? rgbc(30, 110, 60) : rgbc(170, 25, 35)); hline(9, 134, y + 7, rgbc(255, 160, 160)); text8(14, y + 12, chap_name[i], C_WHITE); }
        for (i = 0; i < NSTEP; i++) tot += stars[i];
        textbig(17, 11, "THE YEAR 1982", rgbc(40, 20, 10), 2); textbig(15, 9, "THE YEAR 1982", C_AMBER, 2);
        sprintf(t, "STARS %d OF %d", tot, NSTEP * 3); text(SW - 12 - (int)strlen(t) * 8, 8, t, C_WHITE);
        sprintf(t, "LEVEL: %s", diffname[diff]); text8(SW - 12 - (int)strlen(t) * 8, 27, t, C_BEIGE0 + 5);
        for (i = 0; i < NSTEP; i++) { if (steps[i].chap != r) { r = steps[i].chap; c = 0; } ticket_card(i, 150 + c++ * 80, 58 + r * 43, 0); }
        cache_bg(); return;
    }
    restore(0, 0, SW, SH);
    r = steps[cur].chap; for (c = 0, i = cur; i > 0 && steps[i - 1].chap == r; i--) c++;
    ticket_card(cur, 150 + c * 80, 58 + r * 43, 1);
    fill(10, 406, 620, 68, C_INK); bevel(10, 406, 620, 68, C_PANELH, C_BLACK);
    if (step_open(cur)) {
        sprintf(t, "WEEK %d   %s", steps[cur].week, step_name(cur)); text(20, 411, t, C_AMBER);
        text8(20, 430, step_line(cur, 0), C_WHITE); text8(20, 442, step_line(cur, 1), GRAY(16));
    } else { text(20, 411, "Not in yet", C_AMBER); text8(20, 430, "Finish the ticket before it and this one comes in.", C_WHITE); }
    text8(20, 460, "Arrow keys choose a ticket    ENTER  open it    ESC  back", C_SEL);
}
/* a picture with two lines under it, until a key or five seconds */
static void interlude(int id, const char *a, const char *b)
{
    u32 t0;
    unclip(); fill(0, 0, SW, SH, GRAY(0)); vid_present();
    if (scene_load(id)) return;
    fill(0, 392, SW, 88, C_INK); hline(0, SW - 1, 392, C_AMBER);
    textc(320, 408, a, C_AMBER); textc(320, 434, b, C_WHITE);
    pal_apply(0, 7); vid_vsync(); vid_present(); pal_fade(0, 64);
    for (t0 = ms_now(); ms_now() - t0 < 5000; ) { int k = key_get(); if (k == K_F12) vid_shot("PICTURE.BMP"); else if (k) break; vid_vsync(); }
    pal_fade(64, 0); scene_leave();
}
static void career(void)
{
    int cur = 0, k, i, st, r, c, tot; char t[80];
    while (cur + 1 < NSTEP && stars[cur]) cur++;
    snd_song(SONG_SHOP);
    interlude(SCN_SHOP, "1982. ED'S SHOP, AFTER DARK.", stars[0] ? "The kettle is on. There are tickets on the board." : "You start tonight. Ed says the first one is easy. Ed always says that.");
    board_draw(-1);
    for (;;) {
        board_draw(cur); present();
        k = key_wait();
        if (k == K_ESC) return;
        if (k == K_LEFT && cur > 0) { cur--; snd_sfx(SFX_TICK); }
        if (k == K_RIGHT && cur + 1 < NSTEP) { cur++; snd_sfx(SFX_TICK); }
        if (k == K_UP || k == K_DOWN) {          /* same place in the row above or below, or its last ticket */
            r = steps[cur].chap; for (c = 0, i = cur; i > 0 && steps[i - 1].chap == r; i--) c++;
            r += k == K_UP ? -1 : 1;
            if (r >= 0 && r < NCHAP) { for (i = 0; steps[i].chap != r; i++) ; while (c > 0 && i + 1 < NSTEP && steps[i + 1].chap == r) { i++; c--; } cur = i; snd_sfx(SFX_TICK); }
        }
        if (k == K_F12) vid_shot("BOARD.BMP");
        if (k == K_ENTER) {
            if (!step_open(cur)) { snd_sfx(SFX_BUZZ); continue; }
            snd_sfx(SFX_CLICK);
            if (story_before(cur, steps[cur].week, step_name(cur))) {
                if (step_mini[cur] >= 0 && !stars[cur]) mini_play(step_mini[cur]);
                if (steps[cur].kind) { snd_song(SONG_FAULT); st = fault_job(steps[cur].idx, diff); }
                else { sprintf(t, "%d. %s", cur + 1, step_name(cur)); memset(told, 0, sizeof told);
                    if (cur == 2) told[CT_HS] = 1; if (cur == 3) told[CT_VS] = told[CT_VC] = -1; if (cur == 4) told[CT_BRIGHT] = -1; if (cur == 5) told[CT_BRIGHT] = 1;
                    st = bench(t, jobs[steps[cur].idx].faults, jobs[steps[cur].idx].par, jobs[steps[cur].idx].pat); memset(told, 0, sizeof told); }
                snd_song(SONG_SHOP); pal_apply(64, 7);
                if (st >= 0) story_after(cur, st);
                if (st > stars[cur]) { stars[cur] = (u8)st; save(); }
                if (st > 0 && cur == NSTEP - 1) { for (tot = 0, i = 0; i < NSTEP; i++) tot += stars[i]; year_end(tot, NSTEP * 3); }
                if (st > 0 && cur + 1 < NSTEP) cur++;
            }
            unclip(); board_draw(-1); vid_invalidate();
        }
    }
}
static void freebench(void)
{
    static const u32 pool[13] = { F_HS, F_VS, F_HC, F_VC, F_TILT, F_PIN, F_TRAP, F_FOCUS, F_BRIGHT, F_MAGNET, F_PUR, F_P4, F_P6 };
    u32 m = 0; int n = 1 + diff + rand() % 2, i;       /* one or two faults for an apprentice, three or four for a master */
    for (i = 0; i < n; i++) m |= pool[rand() % 13];
    if (diff == 2 && rand() % 2) m |= F_STRIP1;
    bench("FREE BENCH: UNKNOWN SET", m, 90 + n * 45, PAT_HATCH);
}
static void setup(void)
{
    const char *it[4]; char a[40], b[40], c[40]; int s = 0;
    for (;;) {
        sprintf(a, "LEVEL: %s", diffname[diff]); sprintf(b, "MUSIC: %s", snd_music_on ? "ON" : "OFF"); sprintf(c, "SOUND EFFECTS: %s", snd_sfx_on ? "ON" : "OFF");
        it[0] = a; it[1] = b; it[2] = c; it[3] = "BACK";
        s = menu("SETUP", it, 4, s, diff == 0 ? "Apprentice: every control shows a pass lamp." : diff == 1 ? "Journeyman: press I to inspect. Each look costs points." : "Master: no lamps, no beam display. Trust your eyes.");
        if (s < 0 || s == 3) break;
        if (s == 0) diff = (diff + 1) % 3;
        if (s == 1) { snd_music_on ^= 1; snd_song(SONG_NONE); snd_song(SONG_TITLE); }
        if (s == 2) snd_sfx_on ^= 1;
    }
    save();
}
static void handbook_menu(void)
{
    static const char *it[4] = { "READ THE HANDBOOK", "ED'S NOTES, SIX PAGES", "THE SMALL GAMES", "BACK" }; int s = 0, i;
    for (;;) {
        menu_bg(); cache_bg(); pal_apply(64, 7);
        s = menu("HANDBOOK", it, 4, s, "What it all rests on: to read, or to play with.");
        if (s < 0 || s == 3) return;
        if (s == 0) handbook_view(); else if (s == 1) for (i = 0; i < 6; i++) manual_page(i); else mini_menu();
    }
}
void game_main(void)
{
    static const char *items[7] = { "THE YEAR 1982", "THE OPEN SHOP", "FREE BENCH", "TEST PATTERNS FOR YOUR MONITOR", "HANDBOOK", "SETUP", "EXIT TO DOS" };
    int s = 0, f; char st[120];
    load();
    srand((unsigned)ms_now());
    for (;;) {
        snd_song(SONG_TITLE);
        menu_bg(); pal_apply(0, 7); logo(0); status_line(st);
        text8(320 - (int)strlen(st) * 4, 448, st, GRAY(11));
        cache_bg(); vid_present(); pal_fade(0, 64);
        if (!auto_mode) for (f = 24; f >= 0; f--) { logo(f * 2); present(); if (key_get()) { logo(0); break; } }
        logo(0); cache_bg();
        s = menu(0, items, 7, s, "A learning tool and game about CRT repair.  F12 saves a screenshot.");
        if (s < 0 || s == 6) break;
        if (s == 5) { setup(); continue; }
        if (s == 1 && !stars[NSTEP - 1] && !auto_mode && !confirm("Year not finished. Open anyway?")) continue;
        end_scene();
        if (s == 0) career();
        else if (s == 1) { snd_song(SONG_SHOP); interlude(SCN_COUNTER, "THE SHOP IS YOURS.", "Turn the sign round. Somebody is already at the door."); open_shop(diff); save(); }
        else if (s == 2) freebench();
        else if (s == 3) testpatterns();
        else if (s == 4) handbook_menu();
    }
    end_scene();
    pal_fade(64, 0);
}

/* /BENCH: milliseconds for one redraw of each part of the service bench */
void game_bench(u32 *t)
{
    int p, i; u32 t0;
    setup_job(F_HS | F_P4 | F_PUR | F_MAGNET | F_FOCUS); jobtitle = "BENCH"; par = 60; build_list();
    workshop(); bezel(); cache_bg(); pal_apply(64, 7);
    for (p = 0; p < NPAT; p++) { pattern = p; t0 = ms_now(); for (i = 0; i < 4; i++) draw_face(); t[p] = (ms_now() - t0) / 4; }
    t0 = ms_now(); for (i = 0; i < 4; i++) { draw_panel(); draw_info(); } t[5] = (ms_now() - t0) / 4;
    t0 = ms_now(); for (i = 0; i < 4; i++) { vid_invalidate(); vid_present(); } t[6] = (ms_now() - t0) / 4;
    t0 = ms_now(); for (i = 0; i < 4; i++) vid_present(); t[7] = (ms_now() - t0) / 4;
    val[CT_FOCUS] = ideal[CT_FOCUS]; pattern = PAT_HATCH; t0 = ms_now(); for (i = 0; i < 4; i++) draw_face(); t[8] = (ms_now() - t0) / 4;
    cu_back_draw(CT_FOCUS, 0);       /* the first one also paints the picture it keeps */
    t0 = ms_now(); for (i = 0; i < 4; i++) cu_back_draw(CT_P4A, i); t[9] = (ms_now() - t0) / 4;
    t0 = ms_now(); for (i = 0; i < 4; i++) cu_phosphor(200 + i, 100); t[10] = (ms_now() - t0) / 4;
    t0 = ms_now(); for (i = 0; i < 4; i++) cu_loupe_draw(200 + i, 100); t[11] = (ms_now() - t0) / 4;
    board_draw(-1); t0 = ms_now(); for (i = 0; i < 4; i++) board_draw(i); t[12] = (ms_now() - t0) / 4;
}
