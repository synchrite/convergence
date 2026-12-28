/* the chassis alone. FAULT=n chooses the set, LEVEL the level */
#include "g.h"
void host_test(void) { const char *e = getenv("FAULT"), *l = getenv("LEVEL"); fprintf(stderr, "stars %d\n", fault_job(e ? atoi(e) : 0, l ? atoi(l) : 0)); }
