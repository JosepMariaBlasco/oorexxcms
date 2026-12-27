/* Files in pieces (src/wfile.c), against a plain array: tfile SEED ROUNDS, in an empty directory.
   gcc -g -fsanitize=address,undefined -fno-sanitize=alignment -Isrc -DBIGB=0x3000u -DPIECE=0x2000u -DLEASTP=0x1000u
       -o tfile tests/tfile.c $(ls src/*.c | grep -v -e wmain -e wfile)
   Pieces of a few KB, and one in FAIL requests of storage of a page or more is refused (0: none). */
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
static unsigned long long rs = 88172645463325252ULL; static int fail;
static unsigned rn(unsigned n) { rs ^= rs << 13; rs ^= rs >> 7; rs ^= rs << 17; return (unsigned)(rs >> 9) % n; }
static void *tmalloc(size_t n) { return fail && n >= 4096 && !rn((unsigned)fail) ? 0 : malloc(n); }
static void *treall(void *p, size_t n) { return fail && n >= 4096 && !rn((unsigned)fail) ? 0 : realloc(p, n); }
#define malloc tmalloc
#define realloc treall
#include "../src/wfile.c"
#undef malloc
#undef realloc
#define MAX 400000u
static u8 mo[MAX + 1], bf[MAX + 1]; static u32 ml;           /* what there has to be */
static long np, nf;
static void bad(char *s, u32 a, u32 b) { printf("BAD %s %u %u\n", s, a, b); exit(1); }
static void all(int fd, Mem *m)          /* the whole file is right? */
{
    u32 n; Piece *q; u32 c = 0;
    if (fils[fd].d->len != ml) bad("length", fils[fd].d->len, ml);
    fils[fd].pos = 0; n = wfread(fd, m, 8, MAX); if (n != ml) bad("read", n, ml);
    mget(m, 8, bf, n); if (memcmp(bf, mo, n)) bad("contents", n, 0);
    for (q = &fils[fd].d->p; q; q = q->next) { if (q->at != c) bad("at", q->at, c); c += q->cap; np++; }
    if (c != fils[fd].d->cap) bad("cap", c, fils[fd].d->cap);
}
int main(int ac, char **av)
{
    int r, i, fd, e, text, k; u32 n, p, j; Mem *m = mnew(16, 16); char id[20];
    rs += (unsigned long long)atoi(av[1]) * 1000003; for (i = 0; i < 9; i++) rn(2);
    for (r = 0; r < atoi(av[2]) && ac > 2; r++) {
        text = (int)rn(2); strcpy(id, text ? "TFILE   DAT     A1" : "TFILE   BIN     A1");
        fail = 0; ml = 0; remove("tfile.dat"); remove("tfile.bin");
        if (wfopen(id, O_CRE | O_RD | O_WR, &fd)) bad("open", 0, 0);
        fail = (int)rn(3) * 4;
        for (i = 0, k = 1 + (int)rn(60); i < k; i++) {
            if (rn(9) == 0 && !text) p = rn(MAX / 2); else p = rn(4) ? ml : rn(ml + 1);  /* a hole; the end; anywhere */
            n = rn(5) ? rn(300) : rn(60000); if (p + n > MAX) continue;
            for (j = 0; j < n; j++) bf[j] = text ? (u8)(rn(40) ? 32 + rn(95) : 10) : (u8)rn(256);
            mput(m, 100, bf, n); fils[fd].pos = p;
            e = wfwrit(fd, m, 100, n); if (e) { if (!fail || e != E_NOSPC) bad("write", (u32)e, n); nf++; continue; }
            if (p > ml) memset(mo + ml, 0, p - ml);
            memcpy(mo + p, bf, n); if (n || p > ml) ml = p + n > ml ? p + n : ml;
            if (rn(12) == 0) { int f = fail; fail = 0; if (wfsync()) bad("sync", 0, 0); fail = f; }
        }
        all(fd, m); fail = 0;
        if (text) {                      /* the last line has its end, and blanks are not cut in V */
            for (j = 0; j < ml; j++) if (mo[j] > 126) bad("not text", j, 0);
            if (ml && mo[ml - 1] != 10) mo[ml++] = 10;
        }
        if (wfclos(fd)) bad("close", 0, 0);
        if (!ml) continue;
        if (kept) { drop(kept); kept = 0; }
        fail = (int)rn(2) * 3;
        for (i = 0; ; i++) {             /* with no storage, again */
            strcpy(id, text ? "TFILE   DAT     A1" : "TFILE   BIN     A1");
            e = wfopen(id, O_RD, &fd); if (!e) break;
            if (!fail || (e != E_NOMEM)) bad("open again", (u32)e, ml); nf++;
            if (i == 40) fail = 0;
        }
        if (text) for (p = j = 0; j < ml; j++) {        /* a line with one blank is an empty one */
            if (mo[j] == 32 && (!j || mo[j - 1] == 10) && mo[j + 1] == 10) p = 1;
        } else p = 0;
        if (!p) all(fd, m);
        wfclos(fd);
    }
    printf("good, %d rounds, %ld pieces, %ld times with no storage\n", r, np, nf); return 0;
}
