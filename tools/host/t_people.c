/* people.c: every portrait in every mood, then each customer's two scenes, then the end of the year.
   Environment: STEP=n for one step only; SHEET=1 for the portraits. */
#include "../../dos/src/people.c"
void host_test(void)
{
    int m, w; char t[16]; const char *e = getenv("STEP"), *q = getenv("STARS");
    if (getenv("SHEET")) for (m = 0; m < 4; m++) {
        fill(0, 0, SW, SH, 0);
        for (w = 0; w < NWHO; w++) person_draw(w, m, (w % 5) * 128, (w / 5) * 160);
        vid_present(); sprintf(t, "MOOD%d.BMP", m); vid_shot(t);
    }
    if (e) { story_before(atoi(e), 1 + atoi(e) * 5 / 2, "SET"); story_after(atoi(e), q ? atoi(q) : 3); }
    if (getenv("YEAR")) year_end(61, 66);
}
