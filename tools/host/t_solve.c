/* Every chassis job solved the way a person would: walks to the part with the arrow keys, replaces or resolders it,
   switches on, turns the settings back. Each must end with three stars. Also: every part can be reached from every other. */
#include "g.h"
static int sol_get(const char *f); static int sol_wait(const char *f);
#define key_get() sol_get(__func__)
#define key_wait() sol_wait(__func__)
#include "../../dos/src/chassis.c"
#undef key_get
#undef key_wait
static int moves;
static int sol_wait(const char *f) { return strcmp(f, "wait_enter") ? '`' : K_ENTER; }
static int toward(int t)
{
    static const int dk[4] = { K_LEFT, K_RIGHT, K_UP, K_DOWN }, dx[4] = { -1, 1, 0, 0 }, dy[4] = { 0, 0, -1, 1 }; int from[NN], how[NN], q[NN], h = 0, n = 0, i, j;
    for (i = 0; i < NN; i++) from[i] = -1; q[n++] = cur; from[cur] = cur;
    while (h < n) { i = q[h++]; for (j = 0; j < 4; j++) { int k = step_to(i, dx[j], dy[j]); if (from[k] < 0) { from[k] = i; how[k] = dk[j]; q[n++] = k; } } }
    if (from[t] < 0) { fprintf(stderr, "UNREACHABLE %s from %s\n", nd[t].tag, nd[cur].tag); exit(1); }
    while (from[t] != cur) t = from[t]; return how[t];
}
static int go(int p) { int v = p >= FIRST_NB; if (view != v) return K_TAB; if (cur != p) return toward(p); return 0; }
static int sol_get(const char *f)
{
    int i, k; if (!strcmp(f, "joints")) return '`'; if (++moves > 900) { { int z; fprintf(stderr, "STUCK job %d cur %s msg %s faulty %d ax %d %d %d shape %d col %d beams %d mag %d power %d\n", fn, nd[cur].tag, msg, faulty(), axe(AX_BP), axe(AX_HH), axe(AX_VH), shape_ok(), colour_ok(), beams_ok(), magnetized, power); for (z = 0; z < NCTL; z++) if (val[z] != ideal[z]) fprintf(stderr, "ctl %d %d %d\n", z, val[z], ideal[z]); } exit(1); }
    if (faulty()) { if (hold) return K_ENTER; if (power) return 'p'; if (charged) return 'c'; for (i = NN - 1; i >= 0; i--) if (st[i]) { if ((k = go(i)) != 0) return k; return st[i] == JOINT_ ? 's' : 'r'; } }
    if (!power) return 'p'; if (all_ok()) return 0;
    for (i = 0; i < NN; i++) if (TURNS(i)) { int c = nd[i].ctl, e = is_ax(c) ? axe(c) : val[c] - ideal[c]; if (hold && cur == i && !e) return K_ENTER; if (e) { if (hold && cur != i) return K_ENTER; if ((k = go(i)) != 0) return k; if (!hold) return K_ENTER; return e > 0 ? K_LEFT : K_RIGHT; } }
    if (magnetized) return 'd'; if (view != 2) return K_TAB;
    for (i = 0; i < ntube; i++) if (val[tubelist[i]] != ideal[tubelist[i]]) { if (tubec != i) return K_DOWN; return val[tubelist[i]] > ideal[tubelist[i]] ? K_LEFT : K_RIGHT; }
    return 0;
}
void host_test(void)
{
    int n, s, a, bad = 0; auto_mode = 1;
    for (n = 0; n < NF; n++) { moves = 0; s = fault_job(n, 0); fprintf(stderr, "%-28s stars %d, %d keys, slips %d, $%d.%02d\n", fl[n].name, s, moves, slips, cost / 100, cost % 100); if (s != 3) bad = 1; }
    for (view = 0; view < 2; view++) for (flip = 0; flip < 2; flip++) for (cur = 0; cur < NN; cur++) if (in_view(cur)) for (a = 0; a < NN; a++) if (a != cur && in_view(a)) toward(a);
    fprintf(stderr, bad ? "FAILED\n" : "all solved, all parts within reach\n");
}
