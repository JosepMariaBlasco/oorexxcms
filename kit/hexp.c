/* HEXP fn ft fm: a file of cards in hexadecimal, to HEXP OUT A */
#include <stdio.h>
#include <string.h>
int main(int argc, char **argv)
{
    static char x[] = "0123456789ABCDEF"; unsigned char b[80];
    char o[82], n[40]; FILE *f, *g; int i, k, r;
    sprintf(n, "%s %s %s", argv[1], argv[2], argv[3]);
    f = fopen(n, "rb"); if (!f) return 28;
    g = fopen("HEXP OUT A", argc > 4 ? "a" : "w");
    while ((r = fread(b, 1, 80, f)) == 80)
        for (k = 0; k < 80; k += 40) {
            for (i = 0; i < 40; i++) { o[2*i] = x[b[k+i] >> 4];
                                       o[2*i+1] = x[b[k+i] & 15]; }
            o[80] = '\n'; o[81] = 0; fputs(o, g);
        }
    fclose(f); fclose(g); return r;
}
