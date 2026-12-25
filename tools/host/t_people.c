/* people.c: a sheet of every portrait in every mood, then the scenes */
#include "../../dos/src/people.c"
void host_test(void)
{
    int m, w; char t[16];
    for (m = 0; m < 4; m++) {
        fill(0, 0, SW, SH, 0);
        for (w = 0; w < NWHO; w++) person_draw(w, m, (w % 5) * 128, (w / 5) * 160);
        vid_present(); sprintf(t, "MOOD%d.BMP", m); vid_shot(t);
    }
}
