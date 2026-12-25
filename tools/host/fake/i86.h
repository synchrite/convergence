/* Host stand-ins for Open Watcom's <i86.h>, <conio.h> and <dos.h>: nothing happens. */
#ifndef FAKE_I86_H
#define FAKE_I86_H
#include <string.h>
union REGS {
    struct { unsigned eax, ebx, ecx, edx, esi, edi, cflag; } x;
    struct { unsigned short ax, _1, bx, _2, cx, _3, dx, _4, si, _5, di, _6; unsigned cflag; } w;
    struct { unsigned char al, ah, _1[2], bl, bh, _2[2], cl, ch, _3[2], dl, dh, _4[2]; } h;
};
struct SREGS { unsigned short es, cs, ss, ds, fs, gs; };
static int int386(int n, union REGS *i, union REGS *o) { (void)n; (void)i; (void)o; return 0; }
static int int386x(int n, union REGS *i, union REGS *o, struct SREGS *s) { (void)n; (void)i; (void)o; (void)s; return 0; }
static void segread(struct SREGS *s) { memset(s, 0, sizeof *s); }
#define FP_SEG(p) 0
#define FP_OFF(p) 0
static int inp(int p) { static int t; (void)p; return t ^= 0xFF; }
static int outp(int p, int v) { (void)p; return v; }
#define _disable()
#define _enable()
#endif
