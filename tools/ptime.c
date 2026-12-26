u32 pcpu(void)
{
    static double al[10]; char *t = (char *)(
     ((u32)al + 31) & ~31u);
    register int r2 __asm__("2");
    r2 = (int)t; __asm__ __volatile__(" DC X'8320000C'" : : "r"(r2)
        : "memory");
    return *(u32 *)(t + 20);
}
void ptime(char *w)
{
    static u32 o; u32 v = pcpu();
    printf("%-14s %8u us\n", w, (v - o)); o = v;
}
