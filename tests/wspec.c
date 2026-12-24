/* WASM/CMS: runs the scripts that spec2txt.py makes from the official
   tests. Usage: wspec script [directory/]
   On CMS: wspec name type mode [HI]: HI, with the memories over the 16 MB */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "wasm.h"
typedef struct { u8 *s; int n; Inst *in; } Nam;
static Nam nam[400], reg[400]; static int nnam, nreg;
static Inst *cur; static Thr *th;
static char line[300000], *tok; static int lno, good, badn, verb = 20;
static char *dir = "";
static Type stt[7]; static Fn *sfn[7]; static Glo sgl[4];
static Tab *stb; static Mem *smm, *shm;
static char *spn[] = { "7072696e74", "7072696e745f693332",
    "7072696e745f693634", "7072696e745f663332", "7072696e745f663634",
    "7072696e745f6933325f663332", "7072696e745f6636345f663634",
    "676c6f62616c5f693332", "676c6f62616c5f693634",
    "676c6f62616c5f663332", "676c6f62616c5f663634",
    "7461626c65", "6d656d6f7279", "7368617265645f6d656d6f7279" };
static u8 spt[7][2] = { {0,0}, {T_I32,0}, {T_I64,0}, {T_F32,0}, {T_F64,0},
    {T_I32,T_F32}, {T_F64,T_F64} };
static int noop(Thr *t, Fn *f, cell *a) { (void)t; (void)f; (void)a;
                                          return 0; }
static void fail(char *s)
{ badn++; if (badn <= verb) printf("  line %d: %s\n", lno, s); }
static int hv(int c)
{ char *d = "0123456789abcdefABCDEF", *p = strchr(d, c);
  int i = p ? (int)(p - d) : 0; return i > 15 ? i - 6 : i; }
static u8 *hex(char *s, int *n)
{
    int i; u8 *r;
    if (*s == '.') s++;
    *n = (int)strlen(s) / 2; r = (u8 *)malloc(*n + 1);
    for (i = 0; i < *n; i++) r[i] = (u8)(hv(s[2*i]) * 16 + hv(s[2*i+1]));
    return r;
}
static char *next(void)
{
    char *p = tok, *q;
    while (*p == ' ') p++;
    if (!*p) return 0;
    q = p; while (*q && *q != ' ') q++;
    if (*q) *q++ = 0;
    tok = q; return p;
}
static void spec(void)
{
    int i;
    for (i = 0; i < 7; i++) {
        stt[i].np = spt[i][0] ? spt[i][1] ? 2 : 1 : 0; stt[i].p = spt[i];
        stt[i].pc = (spt[i][0] ? CELLS(spt[i][0]) : 0) +
                    (spt[i][1] ? CELLS(spt[i][1]) : 0);
        stt[i].r = spt[i]; sfn[i] = wfnew(stt + i, noop, 0);
    }
    for (i = 0; i < 4; i++) sgl[i].ty = (u8)(T_I32 - i);
    sgl[0].v[0] = 666; sgl[1].v[1] = 666; sgl[2].v[0] = 0x4426A666u;
    sgl[3].v[0] = 0x4084D4CCu; sgl[3].v[1] = 0xCCCCCCCDu;
    stb = tnew(10, 20, T_FUN); smm = mnew(1, 2);
    shm = mnew(1, 2); shm->shared = 1;
}
static int res(Imp *p, Ext *x)
{
    int i, n; u8 *h;
    h = hex("7370656374657374", &n);
    memset(x, 0, sizeof *x);
    if (p->mod.n == (u32)n && !memcmp(h, p->mod.s, n)) {
        for (i = 0; i < 14; i++) {
            h = hex(spn[i], &n);
            if (p->nam.n == (u32)n && !memcmp(h, p->nam.s, n)) {
                if (i < 7) { x->kind = K_FUN; x->f = sfn[i]; }
                else if (i < 11) { x->kind = K_GLO; x->g = sgl + i - 7; }
                else if (i == 11) { x->kind = K_TAB; x->t = stb; }
                else { x->kind = K_MEM; x->m = i == 12 ? smm : shm; }
                return 1;
            }
        }
        return 0;
    }
    for (i = nreg - 1; i >= 0; i--)
        if (reg[i].in &&
            p->mod.n == (u32)reg[i].n && !memcmp(reg[i].s, p->mod.s,
            p->mod.n)) return wexport(reg[i].in, p->nam.s, p->nam.n, x);
    return 0;
}
/* a line; one that ends in a backslash goes on in the next */
static int getln(FILE *f)
{
    char *p = line, *e; int any = 0;
    while (fgets(p, (int)(line + sizeof line - p), f)) {
        any = 1; e = p + strlen(p);
        while (e > p && (e[-1] == '\n' || e[-1] == ' ')) *--e = 0;
        if (e == p || e[-1] != '\\') break;
        p = e - 1; *p = 0;
    }
    return any;
}
static u8 *slurp(char *n, u32 *len)      /* a file, or # and hex */
{
    char b[300]; FILE *f; u8 *p; u32 k = 0, c = 65536, g;
    if (*n == '#') { int i; p = hex(n + 1, &i); *len = i; return p; }
    sprintf(b, "%s%s", dir, n);
    f = fopen(b, "rb");
    if (!f) { printf("cannot open %s\n", b); exit(16); }
    p = (u8 *)malloc(c);
    while ((g = (u32)fread(p + k, 1, c - k, f)) > 0) {
        k += g; if (k == c) { c *= 2; p = (u8 *)realloc(p, c); }
    }
    fclose(f); *len = k; return p;
}
static Inst *find(char *s)
{
    int i, n; u8 *h;
    if (*s == '-') return cur;
    h = hex(s, &n);
    for (i = nnam - 1; i >= 0; i--)
        if (nam[i].n == n && !memcmp(nam[i].s, h, n)) return nam[i].in;
    return 0;
}
static u32 h32(char *s)
{ u32 v = 0; int i; for (i = 0; i < 8; i++) v = v * 16 + hv(s[i]); return v; }
static int arg(char *s, cell *v)         /* cells written */
{
    char *p = strchr(s, ':') + 1;
    if (*s == 'f' && s[1] == 'u') { v[0] = 0; return 1; }
    if (*s == 'e') { v[0] = *p == 'n' ? 0 : h32(p) + 1; return 1; }
    v[0] = h32(p);
    if (s[1] == '6') { v[1] = h32(p + 8); return 2; }
    return 1;
}
static int same(char *s, cell *v, int *used)
{
    char *p = strchr(s, ':') + 1; cell w[2]; u32 m; int two;
    if (*s == 'f' && s[1] == 'u') {
        *used = 1; return *p == 'n' ? !v[0] : v[0] != 0;
    }
    if (*s == 'e' && *p == 'a') { *used = 1; return v[0] != 0; }
    two = s[1] == '6'; *used = two ? 2 : 1;
    if (*s == 'f' && p[1] == 'n') {
        m = v[0] & 0x7FFFFFFFu;
        if (*p == 'c') return two ? m == 0x7FF80000u && !v[1]
                                  : m == 0x7FC00000u;
        return two ? (m & 0x7FF80000u) == 0x7FF80000u
                   : (m & 0x7FC00000u) == 0x7FC00000u;
    }
    *used = arg(s, w);
    return w[0] == v[0] && (*used == 1 || w[1] == v[1]);
}
static void check(int rc, cell *r)
{
    char *k = next(), *s, b[200]; int n, u;
    if (*k == '*') { if (rc) fail(th->msg); else good++; return; }
    if (*k == '^') { if (rc == R_THROW) good++; else fail("no exception");
                     return; }
    if (*k == '!') { if (rc == R_TRAP) good++; else fail("no trap"); return; }
    if (rc) { fail(th->msg); return; }
    n = atoi(next());
    while (n--) {
        s = next();
        if (!same(s, r, &u)) {
            sprintf(b, "%.40s, got %08X %08X", s, r[0], u == 2 ? r[1] : 0);
            fail(b); return;
        }
        r += u;
    }
    good++;
}
int main(int argc, char **argv)
{
    FILE *f; u32 n; u8 *p; Mod *m; Inst *in; int rc, k, i; char *s, *q;
    Ext x; static cell a[4000], r[4000]; cell *c;
    static char fn[300];
    if (argc < 2) return 16;
#if HI
    whi = (argc > 4 && argv[4][0] == 'H') || getenv("WHI");
    if (argc > 5) wheat = atoi(argv[5]);  /* name type mode HI|LO 1 */
#endif
    strcpy(fn, argv[1]);
    if (argc > 3) sprintf(fn, "%s %s %s", argv[1], argv[2], argv[3]);
    else if (argc > 2) dir = argv[2];    /* CMS: name type mode */
    f = fopen(fn, "r"); if (!f) { printf("no script\n"); return 16; }
    th = wthr(200000u, 5000); spec();
    while (getln(f)) {
        tok = line; s = next(); if (!s) continue;
        switch (*s) {
        case 'L': lno = atoi(next()); break;
        case 'M':
            p = slurp(next(), &n); cur = 0; m = wload(p, n, 1);
            if (!m) { fail(werr); break; }
            cur = winst(m, res, th, &rc);
            if (!cur) fail(werr); else good++;
            break;
        case 'N': s = next(); nam[nnam].s = hex(s, &nam[nnam].n);
                  nam[nnam++].in = cur; break;
        case 'R': s = next(); in = find(s);
                  s = next(); reg[nreg].s = hex(s, &reg[nreg].n);
                  reg[nreg++].in = in; break;
        case 'B':
            p = slurp(next(), &n); s = next(); m = wload(p, n, 1);
            if (*s == 'm' || *s == 'i') {
                if (m) fail(*s == 'm' ? "not malformed" : "not invalid");
                else good++;
                break;
            }
            if (!m) { fail(werr); break; }
            in = winst(m, res, th, &rc);
            if (rc == (s[3] == 'i' && s[2] == 'l' ? 1 : 2)) good++;
            else fail("wrong kind of failure");
            break;
        case 'G':
            in = find(next()); p = hex(next(), &k);
            if (!in || !wexport(in, p, k, &x) || x.kind != K_GLO) {
                fail("no such global"); break; }
            check(0, x.g->v); break;
        case 'I':
            in = find(next()); p = hex(next(), &k);
            k = !in || !wexport(in, p, k, &x) || x.kind != K_FUN;
            if (k) { fail("no such function"); break; }
            i = atoi(next()); c = a;
            while (i--) { q = next(); c += arg(q, c); }
            rc = wcall(th, x.f, a, r); check(rc, r); break;
        }
    }
    printf("%s: %d good, %d bad\n", fn, good, badn);
    return badn ? 4 : 0;
}
