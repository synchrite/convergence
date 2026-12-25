/* the workbench close-up: every picture with a few faults set */
#include "g.h"
static void shot(const char *n) { char t[40]; sprintf(t, "%s.BMP", n); vid_shot(t); }
void host_test(void)
{
    int i; char n[20];
    static const int show[] = { CT_HS, CT_VS, CT_TRAP, CT_BRIGHT, CT_TILT, CT_FOCUS, CT_PURA, CT_PURS, CT_P4A, CT_P6S, CT_ST1, CT_ST6 };
    for (i = 0; i < NCTL; i++) if (strlen(cu_part(i)) > 74) printf("TOO LONG %d: %d\n", i, (int)strlen(cu_part(i)));
    fill(0, 0, 640, 480, C_PANEL);
    val[CT_PURA] = 3; val[CT_PURS] = 4; val[CT_P4A] = 10; val[CT_P4S] = 3; val[CT_P6A] = 18; val[CT_P6S] = 5;
    for (i = 0; i < 12; i++) {
        if (show[i] == CT_TILT) val[CT_TILT] = 8;
        if (show[i] == CT_ST1) { val[CT_ST0 + 3] = 2; val[CT_ST0 + 6] = -1; val[CT_TILT] = 0; }
        cu_back_draw(show[i], val[show[i]] ? val[show[i]] : 5); sprintf(n, "B%d", i); shot(n);
    }
    memset(val, 0, sizeof val);
    pattern = PAT_WHITE; cu_phosphor(208, 156); shot("P0");
    val[CT_PURS] = 7; cu_phosphor(208, 156); shot("P1");
    val[CT_PURA] = 6; cu_phosphor(300, 156); shot("P2");
    val[CT_PURS] = 0; magnetized = 1; blot_u = 80; blot_v = 60; pattern = PAT_RED; cu_phosphor(266, 190); shot("P3");
    crt_draw(); cu_loupe_draw(266, 190); shot("L0");
    pattern = PAT_WHITE; crt_draw(); cu_loupe_draw(60, 40); shot("L1");
    for (i = 0; i < 40; i++) { cu_loupe_draw((i * 97) % FW, (i * 71) % FH); cu_phosphor((i * 97) % FW, (i * 71) % FH); }
}
