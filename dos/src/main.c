/* Charge! Convergence, DOS edition. Entry point and command line. */
#include <ctype.h>
#include "cc.h"

static void upper(char *s) { for (; *s; s++) *s = (char)toupper((unsigned char)*s); }

int main(int argc, char **argv)
{
    int i, e, nosound = 0, bench = 0;
    for (i = 1; i < argc; i++) {
        char a[40]; strncpy(a, argv[i], 39); a[39] = 0; upper(a);
        if (!strcmp(a, "/BANK")) vid_force_bank = 1;
        else if (!strcmp(a, "/NOSOUND")) nosound = 1;
        else if (!strcmp(a, "/NOSB")) snd_no_sb = 1;
        else if (!strcmp(a, "/NOADLIB")) snd_no_adlib = 1;
        else if (!strncmp(a, "/AUTO:", 6)) auto_load(argv[i] + 6);
        else if (!strcmp(a, "/BENCH")) bench = 1;
        else {
            printf("CHARGE! CONVERGENCE, DOS edition\n\n"
                   "CONVERGE [/BANK] [/NOSOUND] [/NOSB] [/NOADLIB]\n\n"
                   "  /BANK     use VESA bank switching even if a linear frame buffer exists\n"
                   "  /NOSOUND  no sound\n  /NOSB     do not use the Sound Blaster\n  /NOADLIB  do not use AdLib FM\n\n"
                   "Needs a 486 or better, a VESA SVGA card (640x480, 256 colours) and 4 MB of RAM.\n");
            return 1;
        }
    }
    if (nosound) snd_no_sb = snd_no_adlib = 1;
    sys_init();
    snd_init();
    if (nosound) snd_music_on = snd_sfx_on = 0;
    e = vid_init(640, 480);
    if (e) {
        snd_done(); sys_done();
        printf("CHARGE! CONVERGENCE cannot start.\n\n%s\n", vid_error(e));
        return 2;
    }
    if (bench) {     /* time the drawing code: CONVERGE /BENCH > OUT.TXT */
        extern void game_bench(u32 *t);
        u32 t[13]; game_bench(t);
        { extern void people_bench(u32 *t); extern void shop_bench(u32 *t); extern void chassis_bench(u32 *t); u32 v[6], c[5]; people_bench(v); shop_bench(v + 4); chassis_bench(c);
          vid_done();
          printf("ms per frame: hatch %lu  dots %lu  red %lu  white %lu  pluge %lu  panel %lu  present(full) %lu  present(same) %lu  hatch in focus %lu\n", t[0], t[1], t[2], t[3], t[4], t[5], t[6], t[7], t[8]);
          printf("portrait first %lu again %lu  counter %lu  picture %lu  open shop first %lu again %lu\n", v[0], v[1], v[2], v[3], v[4], v[5]);
          printf("chassis: board %lu  picture %lu  redraw %lu  tick %lu  whole screen %lu\n", c[0], c[1], c[2], c[3], c[4]); }
        printf("behind the set %lu  microscope %lu  loupe %lu  job board %lu\n", t[9], t[10], t[11], t[12]);
        snd_done(); sys_done();
        return 0;
    }
    game_main();
    vid_done(); snd_done(); sys_done();
    printf("CHARGE! CONVERGENCE. After CHARGE! by C. Anthony Ray, BYTE, December 1982.\n");
    return 0;
}
