/* The open shop alone, with the bench and the electronic faults stubbed.
   Environment: OS_RICH=1 starts with money, tools and a name; OS_SETS, OS_REP, OS_MONEY, OS_OWN set single values. */
#include "g.h"
static int calls;
static const char *fl[4] = { "One bright line across the middle and nothing else.", "It clicks, thinks about it, and clicks again. No picture at all.", "The picture rolls like a slot machine and never pays out.", "It smells warm. The picture shrank first, then the sound went as well." };
static const char *fn[4] = { "COLLAPSED FRAME", "TICKING SUPPLY", "ROLLING PICTURE", "SHRINKING TELEVISION SET" };
const int fault_count = 4;
const char *fault_name(int n) { return fn[n & 3]; }
const char *fault_line(int n, int i) { (void)i; return fl[n & 3]; }
int fault_job(int n, int level) { fprintf(stderr, "fault_job %d level %d\n", n, level); return 3; }
int run_bench_job(const char *title, u32 faults, int par, int pat)
{
    static const int r[8] = { 3, 2, 3, 0, 1, 3, -1, 2 };
    fprintf(stderr, "bench job %s faults %lx par %d pat %d\n", title, (unsigned long)faults, par, pat);
    return getenv("OS_WIN") ? 3 : r[calls++ & 7];
}
static void p4(u8 *b, int at, int v) { b[at] = (u8)v; b[at + 1] = (u8)(v >> 8); b[at + 2] = (u8)(v >> 16); b[at + 3] = (u8)(v >> 24); }
static int env(const char *n, int d) { const char *e = getenv(n); return e ? (int)strtol(e, 0, 0) : d; }
void host_test(void)
{
    FILE *f; static u8 a[400], b[400]; int n, m, i;
    f = fopen("EMPTY.SAV", "wb"); fclose(f); f = fopen("EMPTY.SAV", "rb"); openshop_load(f); fclose(f);      /* an old save: nothing there */
    for (i = 0; i < 60; i++) {                                                                               /* damaged files must not crash */
        for (n = 0; n < 200; n++) a[n] = (u8)rand();
        a[0] = 1; f = fopen("BAD.SAV", "wb"); fwrite(a, 1, i < 50 ? 200 : 20 + i, f); fclose(f);
        f = fopen("BAD.SAV", "rb"); openshop_load(f); fclose(f);
    }
    f = fopen("EMPTY.SAV", "rb"); openshop_load(f); fclose(f);
    if (getenv("OS_RICH") || getenv("OS_SETS") || getenv("OS_REP") || getenv("OS_MONEY") || getenv("OS_OWN")) {
        int rich = getenv("OS_RICH") != 0;
        f = fopen("S.SAV", "wb"); openshop_save(f); fclose(f); f = fopen("S.SAV", "rb"); n = (int)fread(a, 1, 400, f); fclose(f);
        p4(a, 1, env("OS_MONEY", rich ? 1240 : 60)); p4(a, 9, env("OS_DAY", 1)); p4(a, 13, env("OS_SETS", rich ? 47 : 0)); p4(a, 25, env("OS_OWN", rich ? 0x2fff : 0)); a[33] = (u8)env("OS_REP", rich ? 78 : 30);
        f = fopen("S.SAV", "wb"); fwrite(a, 1, n, f); fclose(f); f = fopen("S.SAV", "rb"); openshop_load(f); fclose(f);
    }
    open_shop(1);
    f = fopen("A.SAV", "wb"); openshop_save(f); fclose(f); f = fopen("A.SAV", "rb"); n = (int)fread(a, 1, 400, f); fclose(f);
    f = fopen("A.SAV", "rb"); openshop_load(f); fclose(f); f = fopen("B.SAV", "wb"); openshop_save(f); fclose(f);
    f = fopen("B.SAV", "rb"); m = (int)fread(b, 1, 400, f); fclose(f);
    fprintf(stderr, "save %d bytes, load and save again: %s\n", n, n == m && !memcmp(a, b, n) ? "same" : "DIFFERENT");
}
