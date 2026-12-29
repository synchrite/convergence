/* Game declarations: the simulated monitor and its controls. */
#ifndef G_H
#define G_H
#include "cc.h"

enum { CT_HS, CT_VS, CT_HC, CT_VC, CT_TILT, CT_PIN, CT_TRAP,
       CT_FOCUS, CT_BRIGHT,
       CT_PURA, CT_PURS, CT_P4A, CT_P4S, CT_P6A, CT_P6S,
       CT_WV, CT_WH,                      /* tilt of the yoke against the glass, held by rubber wedges: up and down, sideways */
       CT_ST0, CT_ST1, CT_ST2, CT_ST3, CT_ST4, CT_ST5, CT_ST6, CT_ST7, NCTL };
enum { G_GEO, G_PIC, G_MAG, G_STRIP, NGRP };
enum { PAT_HATCH, PAT_DOTS, PAT_RED, PAT_WHITE, PAT_PLUGE, NPAT };

typedef struct { const char *name; int grp, lo, hi, wrap; const char *what; const char *help[4]; const char *hint; } Ctl;
extern const Ctl ctl[NCTL];
extern const char *grpname[NGRP];
extern const char *patname[NPAT];
extern const char *pathelp[NPAT];

extern int val[NCTL], ideal[NCTL];
extern int magnetized, blot_u, blot_v;   /* stray magnetisation of the shadow mask */
extern int pattern;
extern int jitter_x, jitter_y, jitter_k; /* degauss wobble */

/* the tube face on the bench screen */
#define FX 28
#define FY 46
#define FW 416
#define FH 312

void crt_draw(void);                 /* draw the picture into the face rectangle */
int  ctl_err(int i);                 /* error of one control, 0 = exact; vector controls report on the angle index */
int  ctl_ok(int i);
int  grp_ok(int g);
int  grp_used(int g);                /* does this job have a fault in the group */
void vec_res(int a, int *x, int *y); /* residual of a ring pair, 127 = one spread unit */

/* text.c */
typedef struct { const char *name; const char *ticket[3]; u32 faults; int par; int pat; } Job;
#define NJOB 17
extern const Job jobs[NJOB];
extern const char *handbook[]; extern const int handbook_pages;
extern const char *tp_name[]; extern const char *tp_help[][6]; extern const int tp_count;
#define F_HS 1
#define F_VS 2
#define F_HC 4
#define F_VC 8
#define F_TILT 16
#define F_PIN 32
#define F_TRAP 64
#define F_FOCUS 128
#define F_BRIGHT 256
#define F_MAGNET 512
#define F_PUR 1024
#define F_P4 2048
#define F_P6 4096
#define F_STRIP1 8192
#define F_STRIP2 16384
#define F_STRIP3 32768
#define F_WEDGE 65536ul

/* shop.c */
int shop_scene(int week, const char *name, const char *cust, const char *note1, const char *note2, int par, const char *level);
void manual_page(int ch);

/* closeup.c: the workbench close-up. Drawn into the left part of the bench screen, x 8..463, y 30..383. */
void cu_back_draw(int control, int turn);      /* the set from behind, the right tool on the part that CT_xxx adjusts; turn = its val, so the tool turns */
const char *cu_part(int control);              /* what is being touched, and with which tool: one line, 74 characters at most */
void cu_loupe_draw(int fx, int fy);            /* a loupe on the glass at face position fx, fy: phosphor stripes, slots and beam landing, from val and ideal */
void cu_phosphor(int fx, int fy);              /* full left area: the phosphor under a microscope at that place */

/* chassis.c: repairs on the parts of a real layout */
extern const int fault_count;
const char *fault_name(int n);                 /* short name of the set, 24 characters at most */
const char *fault_line(int n, int i);          /* i 0: what the customer says, 1 and 2: workshop notes; 74 characters at most */
int fault_job(int n, int level);               /* level 0..2. Returns stars 1..3, 0 = failed, -1 = given up */

/* openshop.c: the open shop after the year */
void open_shop(int level);
void openshop_save(FILE *f);
void openshop_load(FILE *f);
/* provided by game.c for it: run one alignment job on the service bench; stars 1..3, 0 failed, -1 given up */
int run_bench_job(const char *title, u32 faults, int par_seconds, int pattern_);

/* people.c: customers, Ed, and what they say */
void person_draw(int who, int mood, int x, int y);   /* a 128 x 160 portrait; mood 0 neutral, 1 worried, 2 delighted, 3 annoyed */
int  story_before(int step, int week, const char *setname);   /* the counter scene when a set comes in. 1 = take it, 0 = back */
void story_after(int step, int stars);               /* the customer collects the set */
void year_end(int stars_got, int stars_max);         /* the end of the year */

/* mini.c: short games before a job, one principle each */
enum { MG_SAW, MG_YOKE, MG_PIN, MG_FOCUS, MG_CUT, MG_DEGAUSS, MG_SLOT, MG_RING4, MG_RING6, MG_STRIP, MG_BUCKET, MG_SCREEN, MG_RGB, MG_KICK, MG_HALVE, MG_SHORT, MG_CATHODE, MG_ORDER, NMINI };
void mini_play(int id);
void mini_menu(void);
void cu_hand(int *x, int *y);          /* closeup.c: where the last cu_back_draw put the hand */

/* scenes.c: pre-rendered pictures. Colours 0..215 are the picture's own palette while one is shown. */
int  scene_load(int id);                       /* unpack picture id into back and leave the screen dark: draw, present, pal_fade(0, 64). 0 = ok, 1 = no such picture */
void scene_leave(void);                        /* put the normal palette back (call before drawing anything else) */
int  scene_rgb(int r, int g, int b);           /* nearest colour in the picture's palette, for drawing on top */
enum { SCN_TITLE, SCN_SHOP, SCN_COUNTER, NSCENE };

/* patterns.c */
void testpatterns(void);
#endif
