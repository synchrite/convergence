/* every principle game: a picture at the start, one after a few keys, one solved. MG=n for one only */
#include "g.h"
void host_test(void) { const char *e = getenv("MG"); int i; for (i = e ? atoi(e) : 0; i < (e ? atoi(e) + 1 : NMINI); i++) mini_play(i); }
