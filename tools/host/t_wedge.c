/* the yoke tilted each way, on the face and from behind */
#include "g.h"
void host_test(void)
{
    static const int e[4][2] = { { 7, 0 }, { -7, 0 }, { 0, 6 }, { 5, -5 } }; int i; char t[20];
    memset(val, 0, sizeof(int) * NCTL); memset(ideal, 0, sizeof(int) * NCTL); pattern = PAT_HATCH;
    for (i = 0; i < 4; i++) { fill(0, 0, SW, SH, C_BLACK); val[CT_WV] = e[i][0]; val[CT_WH] = e[i][1]; crt_draw(); sprintf(t, "F%d.BMP", i); vid_shot(t); fill(0, 0, SW, SH, C_BLACK); cu_back_draw(i < 2 ? CT_WV : CT_WH, val[i < 2 ? CT_WV : CT_WH]); sprintf(t, "Z%d.BMP", i); vid_shot(t); }
}
