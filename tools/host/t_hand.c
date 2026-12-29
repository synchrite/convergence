/* the view behind the set with the hand on every control */
#include "g.h"
void host_test(void)
{
    static const int c[12] = { CT_HS, CT_VS, CT_HC, CT_VC, CT_TILT, CT_FOCUS, CT_PURA, CT_PURS, CT_P4S, CT_P6A, CT_ST0, CT_ST0 + 3 }; int i; char t[20];
    memset(val, 0, sizeof(int) * NCTL); val[CT_PURS] = val[CT_P4S] = val[CT_P6S] = 3;
    for (i = 0; i < 12; i++) { fill(0, 0, SW, SH, C_BLACK); cu_back_draw(c[i], 1); sprintf(t, "H%02d.BMP", i); vid_shot(t); }
}
