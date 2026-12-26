#include <stdio.h>
#include <stdlib.h>
#define W(a) (*(unsigned *)(a))
static unsigned pl[3], ans;
static int gm(int n, int svc)
{
    register int r1 __asm__("1"); register int rf __asm__("15");
    pl[0] = (unsigned)n; pl[1] = (unsigned)&ans;
    pl[2] = svc == 4 ? 0x20000000 : 0;
    r1 = (int)pl; rf = 0;
    if (svc == 4)
      __asm__ __volatile__(" SVC 4" : "+r"(r1), "+r"(rf) :: "0","14","memory");
    else
      __asm__ __volatile__(" SVC 5" : "+r"(r1), "+r"(rf) :: "0","14","memory");
    return rf;
}
int main(void)
{
    int lo = 0, hi = 2048, m; unsigned at = 0; 
    while (lo < hi - 1) {
        m = (lo + hi) / 2;
        if (!gm(m * 8192, 4)) { lo = m; at = ans; gm(m * 8192, 5); }
        else hi = m;
    }
    printf("GETMAIN: %d KB at %06X\n", lo * 8, at);
    return 0;
}
