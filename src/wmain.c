/* WASM/CMS: the WASM command. WASM [(types)] name [arguments] runs NAME
   WASM. TYPES: more filetypes of binary files, WASM (DAT PIC) NAME */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "wasm.h"
#include "wfile.h"
static u32 leb(u8 *p, u32 *i, u32 n)
{
    u32 v = 0; int s = 0;
    while (*i < n) {
        v |= (u32)(p[*i] & 127) << s; s += 7;
        if (!(p[(*i)++] & 128) || s > 28) break;
    }
    return v;
}
/* the true length: a file of cards ends with a filling of zeros or
   blanks, and no section has the number 0 and nothing inside */
static u32 truel(u8 *p, u32 n)
{
    u32 i = 8, k, at;
    while (i < n) {
        at = i++; k = leb(p, &i, n);
        if ((!p[at] && !k) || p[at] > 13 || k > n - i) return at;
        i += k;
    }
    return n;
}
static u8 *slurp(char *name, u32 *len)
{
#if ('A' & 255) == 0xC1
    return wfmod(name, len);
#else
    FILE *f; u8 *p; u32 c = 65536, n = 0, g;
    f = fopen(name, "rb"); if (!f) return 0;
    p = (u8 *)malloc(c);
    while (p && (g = (u32)fread(p + n, 1, c - n, f)) > 0) {
        n += g;
        if (n == c) { c *= 2; p = (u8 *)realloc(p, c); }
    }
    fclose(f); *len = n; return p;
#endif
}
/* 'SRCH REX D' ...: the first argument can be in quotes, and is one then */
static int quoted(int c, char **v)
{
    static char b[256]; int i, k, q; size_t n = 0, l;
    if (c < 3) return c;
    q = v[2][0]; if (q != '\'' && q != '"') return c;
    for (i = 2; i < c; i++) {
        l = strlen(v[i]); if (n + l + 2 > sizeof b) return c;
        if (n) b[n++] = ' ';
        memcpy(b + n, v[i], l); n += l;
        if (n > 1 && b[n - 1] == q) break;
    }
    if (i == c) return c;
    b[n - 1] = 0; v[2] = b + 1;
    for (k = 3, i++; i < c; ) v[k++] = v[i++];
    return k;
}
int main(int argc, char **argv)
{
    u8 *p; u32 n; Mod *m; Inst *in; Thr *t; int rc, e; Ext x; u32 i;
    if (argc > 1 && argv[1][0] == '(') {
        char *q = argv[1] + 1, *z; int i5 = 5, i4 = 4;
        for (;;) {
            char *y;
            z = strchr(q, ')'); if (z) *z = 0;
            for (y = q; *y; y++) *y = (char)wup(*y);
            if (!memcmp(q, "HEAT=", (size_t)i5))
                wheat = atoi(q + 5);         /* 0: only interpret */
            else if (!memcmp(q, "MEM=", (size_t)i4)) wmemk = (u32)atoi(q + 4);
            else wbinty(q);
            argc--; argv++;
            if (z || argc < 2) break;
            q = argv[1];
        }
    }
    if (argc < 2) {
        printf("WSM001E No module specified\n"); return 24;
    }
    argc = quoted(argc, argv); wenvir();
    p = slurp(argv[1], &n);
    if (!p) { printf("WSM002E %s WASM not found\n", argv[1]); return 28; }
    m = wload(p, truel(p, n), 0);
    if (!m) {
        printf("WSM003E Not a valid module: %s\n", werr); wcmend();
        return 32;
    }
    wonce = 1; wargc = argc - 1; wargv = argv + 1;
    t = wthr(65536u, 6000);
    in = winst(m, wasires, t, &rc);
#if ('A' & 255) == 0xC1
    if (in && m->img) wfmcut((u32)(m->img - p));
#endif
    if (!in) { printf("WSM004E %s\n", werr); wcmend(); return 36; }
    for (i = 0; i < m->nex; i++)
        if (sameas(m->ex[i].nam.s, m->ex[i].nam.n, "_start")) break;
    if (i == m->nex || m->ex[i].kind != K_FUN) {
        wcmend(); printf("WSM005E The module has no _start\n"); return 36;
    }
    wexport(in, m->ex[i].nam.s, m->ex[i].nam.n, &x);
    rc = wenter(t, x.f, 0);
    if (!rc) rc = wsched(t);
    e = wfend();
    if (e) printf("WSM007E A file could not be written: error %d\n", e);
    wcmend();
    if (rc == R_TRAP || rc == R_THROW) {
        printf("WSM006E Trap: %s\n", t->msg); return 40;
    }
    return e && !wexit ? 20 : wexit;
}
