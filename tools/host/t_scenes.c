/* the three pre-rendered pictures, bare and with something drawn on top */
#include "g.h"
static void mark(int id)
{
    char t[64]; int i;
    if (id == SCN_TITLE) {
        fill(170, 196, 300, 174, C_INK); box(170, 196, 300, 174, C_AMBER);
        textbig(136, 40, "CHARGE!", scene_rgb(255, 180, 60), 6);
        for (i = 0; i < 6; i++) { sprintf(t, "Menu line number %d", i + 1); text(220, 210 + i * 25, t, i ? C_WHITE : C_SEL); }
    } else if (id == SCN_SHOP) {
        fill(20, 340, 600, 128, C_INK); box(20, 340, 600, 128, C_AMBER); text(32, 346, "WEEK 1, 1982.", C_AMBER);
    } else {
        fill(24, 60, 128, 160, C_PANEL); fill(488, 60, 128, 160, C_PANEL);
        fill(20, 340, 600, 128, C_INK); box(20, 340, 600, 128, C_AMBER); text(32, 346, "Good evening.", C_AMBER);
    }
}
void host_test(void)
{
    static const char *nm[3] = { "TITLE", "SHOP", "COUNTER" }; int id, i, j; char f[32]; u8 keep[120];
    memcpy(keep, pal + 216 * 3, 120);
    if (!scene_load(-1) || !scene_load(NSCENE)) printf("BAD: a wrong number was taken\n");
    for (id = 0; id < NSCENE; id++) {
        i = scene_load(id);
        printf("%s: load %d, fixed colours %s, black %d %d %d, white is %d, amber %d\n", nm[id], i,
            memcmp(keep, pal + 216 * 3, 120) ? "CHANGED" : "kept", pal[0], pal[1], pal[2], scene_rgb(255, 255, 255), scene_rgb(255, 178, 32));
        for (i = j = 0; i < SW * SH; i++) if (back[i] > 215) j++;
        if (j) printf("BAD: %d pixels in fixed colours\n", j);
        sprintf(f, "%s.BMP", nm[id]); vid_shot(f);
        mark(id); sprintf(f, "%s2.BMP", nm[id]); vid_shot(f);
    }
    scene_leave();
    for (i = j = 0; i < SW * SH; i++) if (back[i]) j++;
    printf("left: %d pixels not black, palette %s\n", j, pal[3] == 0 && pal[5] == 13 ? "normal" : "WRONG");
}
