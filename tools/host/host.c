/* Run the DOS game's own C on this machine, without DOS: the drawing code is the real one, the hardware
   is not there. Keys come from a script; s:NAME writes a picture. For checking screens, not speed.
   Script tokens: UP DOWN LEFT RIGHT ENTER ESC TAB SPACE PGUP PGDN HOME END F1..F6, any single character,
   w:N wait N polls, s:NAME save NAME (a .BMP in the current directory). The program ends with the script. */
#include <ctype.h>
#define vid_init dos_vid_init
#define vid_present dos_vid_present
#define vid_vsync dos_vid_vsync
#define vid_done dos_vid_done
#define vid_mode_ok dos_vid_mode_ok
#include "../../dos/src/vid.c"
#undef vid_init
#undef vid_present
#undef vid_vsync
#undef vid_done
#undef vid_mode_ok
int auto_mode = 1;
static u32 clock_ms = 1000;
static char *script, *sp;
static int auto_wait;
int host_frames;                      /* how many times the screen was presented */
int vid_init(int w, int h)
{
    const char *fn = getenv("HOSTFONT"); FILE *f = fopen(fn ? fn : "vgafont.bin", "rb");
    free(back); back = (u8 *)calloc(1, (size_t)w * h); SW = w; SH = h;
    if (f) { if (fread(font16, 1, 4096, f) != 4096 || fread(font8, 1, 2048, f) != 2048) fprintf(stderr, "short font file\n"); fclose(f); }
    else fprintf(stderr, "no font file: text will not show (run tools/host/run.sh)\n");
    unclip(); pal_build(); return 0;
}
int vid_mode_ok(int w, int h) { (void)w; (void)h; return 1; }
void vid_done(void) { }
void vid_present(void) { host_frames++; }
void vid_vsync(void) { clock_ms += 14; }
void sys_init(void) { }
void sys_done(void) { }
void sys_idle(void) { }
u32 ms_now(void) { return clock_ms; }
int key_more(void) { return 0; }
void auto_load(const char *file)
{
    FILE *f = fopen(file, "rb"); long n;
    if (!f) { fprintf(stderr, "no script %s\n", file); exit(1); }
    fseek(f, 0, SEEK_END); n = ftell(f); fseek(f, 0, SEEK_SET);
    script = (char *)malloc(n + 1); n = (long)fread(script, 1, n, f); script[n] = 0; fclose(f); sp = script;
}
int key_get(void)
{
    static const struct { const char *n; int k; } names[] = {
        {"UP", K_UP}, {"DOWN", K_DOWN}, {"LEFT", K_LEFT}, {"RIGHT", K_RIGHT}, {"ENTER", K_ENTER}, {"ESC", K_ESC}, {"TAB", K_TAB}, {"PGUP", K_PGUP}, {"PGDN", K_PGDN},
        {"HOME", K_HOME}, {"END", K_END}, {"F1", K_F1}, {"F2", K_F2}, {"F3", K_F3}, {"F4", K_F4}, {"F5", K_F5}, {"F6", K_F6}, {"SPACE", ' '}, {0, 0} };
    char tok[80]; int i;
    clock_ms += 8;
    if (!sp) { fprintf(stderr, "no script loaded\n"); exit(1); }
    if (auto_wait > 0) { auto_wait--; return 0; }
    for (;;) {
        while (*sp && isspace((u8)*sp)) sp++;
        if (!*sp) { fprintf(stderr, "script done, %d frames\n", host_frames); exit(0); }
        for (i = 0; *sp && !isspace((u8)*sp) && i < 79; i++) tok[i] = *sp++;
        tok[i] = 0;
        if (tok[0] == 's' && tok[1] == ':') { vid_shot(tok + 2); continue; }
        if (tok[0] == 'w' && tok[1] == ':') { auto_wait = atoi(tok + 2); return 0; }
        auto_wait = 2;
        for (i = 0; names[i].n; i++) if (!strcmp(tok, names[i].n)) return names[i].k;
        return (u8)tok[0];
    }
}
int key_wait(void) { int k; for (;;) { k = key_get(); if (k) return k; vid_vsync(); } }
/* sound: silent */
int snd_adlib = 1, snd_sb = 1, snd_music_on = 1, snd_sfx_on = 1, snd_no_adlib, snd_no_sb, sb_base = 0x220, sb_irq = 5, sb_dma = 1, sb_ver = 0x405;
volatile int snd_ready;
void snd_init(void) { }
void snd_done(void) { }
void snd_poll(u32 now) { (void)now; }
void snd_song(int n) { (void)n; }
void snd_jingle(int n) { (void)n; }
void snd_sfx(int n) { (void)n; }
void host_test(void);                 /* the test, or the whole game */
int main(int argc, char **argv)
{
    if (argc < 2) { fprintf(stderr, "usage: %s script\n", argv[0]); return 1; }
    auto_load(argv[1]); vid_init(640, 480); srand(argc > 2 ? atoi(argv[2]) : 1);
    host_test(); fprintf(stderr, "returned, %d frames\n", host_frames); return 0;
}
