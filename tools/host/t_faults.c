/* Check of faults.c: every set solved with real key presses. The test finds its way with the same arrow keys as the player.
   run.sh OUT "s:X.BMP" -- tools/host/t_faults.c      (faults.c is included here, do not link it as well) */
#include "g.h"
static int bot_key(void);
#define key_get bot_key
#include "../../dos/src/faults.c"
#undef key_get
static int q[400], qn, qp, pend, wait_;            /* keys to press; 1000+n = go to node n; 2000+n = picture n; 3000+n = wait */
static int route(int to)                           /* first arrow on the shortest way, 0 = there, -1 = no way */
{
    static const int dx[4] = { -1, 1, 0, 0 }, dy[4] = { 0, 0, -1, 1 }, kk[4] = { K_LEFT, K_RIGHT, K_UP, K_DOWN };
    int from[NN], first[NN], fifo[NN], h = 0, t = 0, i, d;
    if (cur == to) return 0;
    for (i = 0; i < NN; i++) from[i] = -1;
    from[cur] = cur; first[cur] = 0; fifo[t++] = cur;
    while (h < t) { int a = fifo[h++]; for (d = 0; d < 4; d++) { int b = step_to(a, dx[d], dy[d]); if (from[b] < 0) { from[b] = a; first[b] = a == cur ? kk[d] : first[a]; if (b == to) return first[b]; fifo[t++] = b; } } }
    return -1;
}
extern u32 ms_now(void);
static int bot_key(void)
{
    int k; char nm[24];
    vid_vsync();
    if (wait_ > 0) { wait_--; return 0; }
    if (qp >= qn) { printf("  keys used up, bad=%d power=%d\n", faulty(), power); exit(1); }
    k = q[qp];
    if (k >= 3000 && k < 4000) { wait_ = k - 3000; qp++; return 0; }
    if (k >= 2000 && k < 3000) { sprintf(nm, "F%03d.BMP", k - 2000); vid_shot(nm); qp++; return 0; }
    if (k >= 1000 && k < 1000 + NN) { k = route(k - 1000); if (k == 0) { qp++; return 0; } if (k < 0) { printf("  no way to %s from %s\n", nd[q[qp] - 1000].tag, nd[cur].tag); exit(1); } wait_ = 1; return k; }
    qp++; wait_ = 3; return k;
}
static void add(int k) { q[qn++] = k; }
static void go(int n) { add(1000 + n); }
static void shot(int n) { add(3012); add(2000 + n); }
static void lens(void)
{
    int i, j; for (i = 0; i < NF; i++) { if (strlen(fault_name(i)) > 24) printf("name %d too long\n", i); for (j = 0; j < 3; j++) if (strlen(fault_line(i, j)) > 74) printf("line %d/%d too long: %d\n", i, j, (int)strlen(fault_line(i, j))); 
        for (j = 0; j < 4; j++) if (strlen(fl[i].h[j].say) > 200) printf("hint %d/%d long\n", i, j); }
}
void host_test(void)
{
    int n, i, r, lv; Rd rd; static int back_ok[NN];
    lens();
    for (n = 0; n < NN; n++) { int m; cur = n; for (m = 0; m < NN; m++) { cur = n; if (route(m) < 0) printf("%s cannot reach %s\n", nd[n].tag, nd[m].tag); } }
    for (n = 0; n < NF; n++) {
        lv = n % 3; qn = qp = 0; wait_ = 0;
        add('p'); shot(n * 10); add('o'); go(fl[n].part == P_C1 ? N_TP1 : fl[n].part == P_C12 ? N_TP9 : fl[n].part == P_Q6 ? N_TP10 : fl[n].part == P_Q4 ? N_TP2 : N_TP5); shot(n * 10 + 1);
        go(N_TP2); add('m'); add(3020); shot(n * 10 + 2);
        if (n == 0) { add(K_TAB); shot(n * 10 + 3); add(K_TAB); }
        add('h'); shot(n * 10 + 4);
        add('p'); go(fl[n].part); add('m'); add(3030); shot(n * 10 + 5);
        if (n == 3) { add('r'); shot(n * 10 + 6); } else add('c');
        if (n == 4) { go(P_F1); add('r'); add('p'); shot(n * 10 + 6); add('p'); go(P_Q4); add('c'); }
        add(fl[n].kind == JOINT_ ? 's' : 'r');
        if (fl[n].fuse) { go(P_F1); add('r'); }
        add('p'); add(3120); shot(n * 10 + 7); add(K_ENTER); shot(n * 10 + 8); add(K_ENTER);
        r = fault_job(n, lv); printf("job %d level %d: stars %d hints %d slips %d cost %d mins %d keys %d/%d\n", n, lv, r, hints, slips, cost, mins, qp, qn);
    }
    qn = qp = 0; add(K_ESC); add('n'); add(K_ESC); add('y'); printf("give up: %d\n", fault_job(1, 1));
    (void)i; (void)rd; (void)back_ok;
}
