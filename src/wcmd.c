/* WASM/CMS: commands of CMS and CP, for the module "wasmcms", as in the
   REXX of CMS (results/2026-12-23-native.txt). KIND 0, CMS: an EXEC, a
   CMS command, CP, in capitals, though an EXEC can see what was written;
   1, COMMAND: a CMS command as it is; 2, CMSMIXED: only four of them */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "wasm.h"
#include "wfile.h"
#if ('A' & 255) == 0xC1
#define CMS 1
#include <cmssys.h>
#else
#define CMS 0
#endif
#define NOTF (-3)
#define F_IN 1
#define F_OUT 2
#define CMAX 512
#define RMAX 8192
static u8 *cout; static u32 ncout;       /* UTF-8 */
static void outto(char *s, u32 n)        /* what CP answers */
{
    u32 i; int c;
    cout = (u8 *)malloc(n * 2 + 1); ncout = 0; if (!cout) return;
    for (i = 0; i < n; i++) {
        c = s[i] == '\n' || (CMS && (u8)s[i] == 0x15) ? 10
            : toasc((u8)s[i]);
        if (c < 128) cout[ncout++] = (u8)c;
        else { cout[ncout++] = (u8)(0xC0 | c >> 6);
               cout[ncout++] = (u8)(0x80 | (c & 63)); }
    }
}
#if CMS
/* DIAGNOSE 8. With B, the answer goes there and *LEN is its length */
static int diag8(char *cmd, char *b, int n, int *len)
{
    register int r2 __asm__("2"); register int r3 __asm__("3");
    register int r4 __asm__("4"); register int r5 __asm__("5");
    r2 = (int)cmd; r3 = (int)b; r5 = n;
    r4 = (int)strlen(cmd) | (b ? 0x40000000 : 0);
    __asm__ __volatile__(" DC X'83240008'"
        : "+r"(r4), "+r"(r5) : "r"(r2), "r"(r3) : "memory");
    if (len) *len = r5 < n ? r5 : n;
    return r4;
}
static int cp(char *s, int fl)
{
    char *b; int rc, n = 0;
    if (strlen(s) > 240) return NOTF;
    if (!(fl & F_OUT)) return diag8(s, 0, 0, 0);
    b = (char *)malloc(RMAX); if (!b) return NOTF;
    rc = diag8(s, b, RMAX, &n);
    outto(b, (u32)n); free(b); return rc;
}
static int isexec(char *s)
{
    char id[20]; int i; CMSFILEINFO *p;
    memset(id, ' ', 20); memcpy(id + 8, "EXEC    *", 9);
    for (i = 0; s[i] && s[i] != ' ' && s[i] != '('; i++)
        if (i < 8) id[i] = s[i];
    return i && id[0] != '*' && !CMSfileState(id, &p);
}
/* wsvc202, and not CMScommand, which makes capitals. T: tokens of 8 and
   a fence; EP: where the command, its arguments and their end are */
/* storage of the nucleus, and its key */
#define NW(a) (*(volatile u32 *)(a))
#define NH(a) (*(volatile u16 *)(a))
static int skey(int k)                   /* the storage key; the old one */
{
    register int r2 __asm__("2"); register int r3 __asm__("3");
    r3 = k;                              /* IPK; SPKA 0(3) */
    __asm__ __volatile__(" DC X'B20B0000'\n DC X'B20A3000'"
        : "=&r"(r2) : "r"(r3) : "memory");
    return r2 & 0xF0;
}
/* A fence. A command is loaded at X'20000', and for CMS all that is from
   its end to FREELOWE is free: also this program, which is in the middle.
   So, from the first command until we end, we have asked CMS for the pages
   where we are, and what is over them is in its list of free storage: from
   there it takes what a command leaves, as lines in the stack, and not from
   below us, where it would not let WASM be loaded again. If there is an
   abend, CMS takes our pages back. DMSFREE does not go below LOCCNT, the
   end of the last program loaded, nor below MAINHIGH, the end of what
   GETMAIN gave, which after LOAD and GENMOD is our own end: where we are
   nobody else has anything. DMSFREE and DMSFRET can write at the
   beginning of a block, which here is our first instructions. MODLO and
   MODHI: where we are, FRSTLOC and LASTLOC when WASM starts */
#define FREELOWE 0x514
#define LOCCNT 0x574
#define MAINHIGH 0x510
static u32 modlo, modhi, fen;            /* FEN: how much we have */
static void nucset(u32 a, u32 v)
{ int o = skey(0); NW(a) = v; skey(o); }
/* what is free over us, in one piece. It is counted, and not asked for:
   malloc does not come back when it cannot, and GETMAIN gives the place
   where we are, if another module ran before */
u32 wfree(void)
{
    u32 a = modhi, f = NW(FREELOWE);
    if (NW(MAINHIGH) > a) a = NW(MAINHIGH);
    if (NW(LOCCNT) > a) a = NW(LOCCNT);
    return f > a ? f - a : 0;
}
/* N bytes at AT, which is where what is free ends. DMSFREE looks first in
   its list, where there may be holes as big: we take them, and give them
   back when we have ours */
#define HOLES 40
static u8 *wsat(u8 *at, u32 n)
{
    u8 *h[HOLES], *p = 0; int i = 0;
    while (i < HOLES) {
        p = wsget(n); if (!p || p == at) break;
        h[i++] = p; if (p < at) break;
    }
    if (p != at) p = 0;
    while (i) wsput(h[--i], n);
    return p;
}
static void fence(void)
{
    char b[64]; u32 lo = modlo & ~4095u, hi = (modhi + 4095) & ~4095u;
    u32 f = NW(FREELOWE), g = NW(MAINHIGH); u8 *p = 0;
    if (wnewcm()) return;                /* there CMS does know it */
    if (fen || lo < 0x30000 || f < hi) return;
    memcpy(b, (char *)lo, 64); nucset(LOCCNT, 0x20000);
    if (g > lo && g <= hi) nucset(MAINHIGH, lo);
    if (f > hi) p = wsat((u8 *)hi, f - hi);    /* first what is over us */
    if ((f == hi || p) && wsat((u8 *)lo, hi - lo)) fen = hi - lo;
    if (p) wsput(p, f - hi);
    if (!fen) nucset(MAINHIGH, g);
    memcpy((char *)lo, b, 64);
}
/* is there so much over us, in one piece? After the fence, what is free is
   in the list of DMSFREE, and it is asked. What is below is for commands */
int whas(u32 n)
{
    u8 *p;
    if (!fen) return n <= wfree();
    n = (n + 4095) & ~4095u; p = wsget(n); if (!p) return 0;
    wsput(p, n); return (u32)p >= modhi;
}
static void unfenc(void)
{
    char b[64]; u32 lo = modlo & ~4095u;
    if (!fen) return;
    memcpy(b, (char *)lo, 64); wsput((u8 *)lo, fen); fen = 0;
    /* if we are in the list of what is free, the list is there */
    if (NW(FREELOWE) > lo) memcpy((char *)lo, b, 64);
}
static int cmscmd(char *s, int kind)
{
    static double al[CMAX + 88];
    char b[CMAX + 88], *t = (char *)al, *p, *q, *ep[6]; int i, n = 0;
    if (!kind && isexec(s)) sprintf(b, "EXEC %s", s); else strcpy(b, s);
    for (p = b; *p; ) {
        while (*p == ' ') p++;
        if (!*p) break;
        q = t + 8 * n++; memset(q, ' ', 8);
        if (*p == '(' || *p == ')') { *q = *p++; continue; }
        for (i = 0; *p && *p != ' ' && *p != '(' && *p != ')'; p++)
            if (i < 8) q[i++] = (char)(kind ? *p : wup(*p));
    }
    memset(t + 8 * n, 0xFF, 8);
    for (p = b; *p == ' '; p++) ;
    ep[0] = p; while (*p && *p != ' ' && *p != '(') p++;
    while (*p == ' ') p++;
    ep[1] = p; ep[2] = b + strlen(b); ep[3] = ep[4] = ep[5] = 0;
    fence(); return wsvc202(t, ep, kind ? 0x01 : 0x0B);
}
/* REXX_PATH, in the group OOREXX of GLOBALV, to B, of N; its length. Before
   anything else: the first time, GLOBALV may stay in storage, and if it did
   where we were, the next WASM would not have so much in one piece */
int wglobv(char *b, int n)
{
    static double al[6]; char *t = (char *)al, *ep[6], l[300]; int k;
    static char c[] = "GLOBALV SELECT OOREXX STACK REXX_PATH";
    memcpy(t, "GLOBALV SELECT  OOREXX  STACK   REXX_PAT", 40);
    memset(t + 40, 0xFF, 8);
    ep[0] = c; ep[1] = c + 8; ep[2] = c + strlen(c); ep[3] = 0;
    ep[4] = ep[5] = 0;
    k = CMSstackQuery();
    if (wsvc202(t, ep, 1) || CMSstackQuery() <= k) return 0;
    k = CMSconsoleRead(l); if (k < 0 || k >= n) return 0;
    memcpy(b, l, (size_t)k); b[k] = 0; return k;
}
static void fromf(char *id)              /* from a file, and erase it */
{
    int n, fd;
    if (wfopen(id, O_RD, &fd)) return;
    n = (int)fils[fd].d->len;            /* it is there twice */
    if (n < 0x10000 || wnewcm() || whas((u32)n + 0x10000u))
        cout = (u8 *)malloc((u32)n + 1);
    if (cout) { wfcopy(fils[fd].d, 0, cout, (u32)n); ncout = (u32)n; }
    wfclos(fd); wfunln(id);
}
/* a later CMS has CMS Pipelines: it catches what a command writes. The
   end of a stage is X'01', which no command has */
static int topipe(char *s, int kind)
{
    char b[CMAX + 80], id[20];
    memcpy(id, "WASMCMS CMSUT2  A1", 19); CMSfileErase(id);
    sprintf(b, "PIPE (STAGESEP 01) %s %s\1> WASMCMS CMSUT2 A1",
        kind ? "COMMAND" : "CMS", s);
    kind = cmscmd(b, 1); fromf(id); return kind;
}
/* what CMS has not written yet on the terminal: now */
static void conwt(void)
{ static double al[2]; memcpy((char *)al, "CONWAIT ", 8);
  memset((char *)al + 8, 0xFF, 8); wsvc202((char *)al, 0, 0); }
/* what a command writes: the console goes to our reader, and from
   there to a file */
static int tofile(char *s, int kind)
{
    char b[RMAX], o[32]; int rc, n = 0;
    static char id[20];
    if (wnewcm()) return topipe(s, kind);
    diag8("QUERY VIRTUAL CONSOLE", b, RMAX - 1, &n); b[n] = 0;
    if (strstr(b, "TERM START")) {
        printf("WSM009E The console is spooled already\n"); return NOTF;
    }
    conwt(); diag8("SPOOL CONSOLE START * NOTERM", b, RMAX, &n);
    rc = cmscmd(s, kind); conwt();
    n = 0; diag8("CLOSE CONSOLE", b, RMAX - 1, &n); b[n] = 0;
    if (!strncmp(b, "CON FILE ", 9)) {
        sprintf(o, "ORDER READER %.4s", b + 9); diag8(o, b, RMAX, &n);
        memcpy(id, "WASMCMS CMSUT2  A1", 19);
        CMSfileErase(id);
        CMScommand("READCARD WASMCMS CMSUT2 A1", CMS_COMMAND);
        diag8("CLOSE CONSOLE PURGE", b, RMAX, &n);
    }
    diag8("SPOOL CONSOLE STOP TERM OFF", b, RMAX, &n);
    if (id[0]) fromf(id);
    id[0] = 0; return rc;
}
static void sput(char *s, int lifo)
{ CMSstackLine(s, lifo ? CMS_STACKLIFO : CMS_STACKFIFO); }
static int scount(void) { return CMSstackQuery(); }
/* from the terminal, if there is none */
static int sget(char *b) { return CMSconsoleRead(b); }
/* only from the terminal. This CMS has the program stack apart, at
   X'D60': the first line, the last, how many. X'54C', X'550' and X'55C'
   are those of the terminal, but the last counts both, and the first can
   be the stack's. The stack goes away while we read */
static int tdirct(char *b)               /* a later CMS: WAITRD, direct */
{
    static double al[2]; char *t = (char *)al; int n;
    memcpy(t, "WAITRD  ", 8); *(char **)(t + 8) = b; t[8] = 1;
    t[12] = 'T'; t[13] = 'D'; *(short *)(t + 14) = 130;
    n = wsvc202(t, 0, 0) ? 0 : *(u16 *)(t + 14); b[n] = 0; return n;
}
static int tget(char *b)
{
    u32 f, l, k; int n, o;
    if (wnewcm()) return tdirct(b);
    f = NW(0xD60); l = NW(0xD64); k = NW(0xD68);
    if (!f || !k) return CMSconsoleRead(b);
    o = skey(0);
    if (NW(0x54C) == f) { NW(0x54C) = 0; NW(0x550) = 0; }
    NW(0xD60) = 0; NW(0xD64) = 0; NW(0xD68) = 0;
    NH(0x55C) = (u16)(NH(0x55C) - k); skey(o);
    n = CMSconsoleRead(b);
    o = skey(0);
    NW(0xD60) = f; NW(0xD64) = l; NW(0xD68) = k;
    NH(0x55C) = (u16)(NH(0x55C) + k); skey(o);
    return n;
}
#else                                    /* for the tests */
int wglobv(char *b, int n)
{
    char *p = getenv("REXX_PATH");
    if (!p || strlen(p) >= (size_t)n) return 0;
    strcpy(b, p); return (int)strlen(p);
}
static int cp(char *s, int fl)
{
    if (strncmp(s, "QUERY ", 6)) return 1;
    if (!strcmp(s, "QUERY USERID") && fl & F_OUT) {
        outto("LINUX AT WASMCMS\n", 17); return 0;
    }
    if (fl & F_OUT) outto("CP ANSWERS\n", 11); else puts("CP ANSWERS");
    return 0;
}
#define NSTK 2000
static char *stk[NSTK]; static int nstk;
static int sget(char *b);
/* a line to the terminal, or to what the caller has of the output */
static char sayb[200000]; static u32 nsay;
static void say(char *s, int out)
{
    u32 n = (u32)strlen(s);
    if (!out) { puts(s); return; }
    if (nsay + n + 1 > sizeof sayb) return;
    memcpy(sayb + nsay, s, n); nsay += n; sayb[nsay++] = '\n';
}
/* what tests/suite/zqcmd.exec does in CMS */
static int zqcmd(char *s, int out)
{
    char l[300]; int i, j, n = nstk;
    if (!strncmp(s, "RC ", 3)) return atoi(s + 3);
    if (!strncmp(s, "SAY ", 4)) { say(s + 4, out); return 0; }
    if (!strncmp(s, "WRITE ", 6)) {      /* name type A, and the line */
        FILE *f; char a[9], b[9], c[3], d[20], *p; int k = 0;
        if (sscanf(s += 6, "%8s %8s %2s %n", a, b, c, &k) < 3 || !k)
            return 24;
        sprintf(d, "%s.%s", a, b);
        for (p = d; *p; p++) if (*p >= 'A' && *p <= 'Z') *p += 32;
        f = fopen(d, "w"); if (!f) return 28;
        fprintf(f, "%s\n", s + k); return fclose(f) ? 28 : 0;
    }
    if (!strcmp(s, "SORT")) for (i = 1; i < n; i++)
        for (j = i; j && strcmp(stk[j - 1], stk[j]) > 0; j--) {
            char *x = stk[j]; stk[j] = stk[j - 1]; stk[j - 1] = x;
        }
    for (i = 0; i < n; i++) {
        sget(l);
        if (strcmp(s, "GREP") || l[strspn(l, " ")]) say(l, out);
    }
    return 0;
}
static int linux1(char *s, int out)
{
    nsay = 0;
    if (!strncmp(s, "ECHO ", 5)) { say(s + 5, out); return 0; }
    if (!strncmp(s, "EXEC ZQCMD ", 11)) return zqcmd(s + 11, out);
    return strncmp(s, "RC ", 3) ? NOTF : atoi(s + 3);
}
static int cmscmd(char *s, int kind) { (void)kind; return linux1(s, 0); }
static int tofile(char *s, int kind)
{
    int rc = linux1(s, 1);
    (void)kind; if (nsay) outto(sayb, nsay);
    return rc;
}
static void sput(char *s, int lifo)
{
    int i = lifo ? 0 : nstk;
    if (nstk == NSTK) return;
    memmove(stk + i + 1, stk + i, (size_t)(nstk - i) * sizeof(char *));
    stk[i] = (char *)malloc(strlen(s) + 1); strcpy(stk[i], s); nstk++;
}
static int scount(void) { return nstk; }
static int sget(char *b)
{
    if (!nstk) return 0;
    strcpy(b, stk[0]); free(stk[0]);
    memmove(stk, stk + 1, (size_t)--nstk * sizeof(char *));
    return (int)strlen(b);
}
#endif
void wcmend(void)                        /* the last thing that is done */
{
#if CMS
    unfenc(); wfmend();
#endif
#if HI
    whend();
#ifdef WFAST
    wjend(); wcend();
#endif
#endif
}
static int tonly;
int wgetc(void)
{
#if CMS
    static char l[300]; static int at, n = -1;
    if (!tonly) return getchar();
    if (n < 0) { n = tget(l); if (n < 0) n = 0; at = 0; }
    if (at < n) return (u8)l[at++];
    n = -1; return '\n';
#else
    return getchar();
#endif
}
static int setto(Thr *t, Fn *f, cell *a)
{ (void)t; (void)f; (void)a; tonly = 1; return R_OK; }
static int isone(char *s, char *w)       /* the first word */
{ int n = (int)strlen(w);
  return !strncmp(s, w, (size_t)n) && (!s[n] || s[n] == ' '); }
/* UTF-8 to a string of the system */
static void tostr(char *d, u8 *s, u32 n)
{
    u32 c, i = 0;
    while (i < n) {
        c = s[i++];
        if ((c == 0xC2 || c == 0xC3) && i < n)
            c = (c & 3) << 6 | (s[i++] & 63);
        *d++ = (char)toloc((int)c);
    }
    *d = 0;
}
/* the same, for the stack, where CMS cuts at 130 and says nothing. 0,
   or S_LONG, or S_CHAR: something that EBCDIC does not have */
#define SMAX 130
#define S_LONG 130
#define S_CHAR 131
static int toline(char *d, u8 *s, u32 n)
{
    u32 c, i = 0, k = 0;
    while (i < n) {
        c = s[i++];
        if (!c) return S_CHAR;
        if (c > 127) {
            if ((c != 0xC2 && c != 0xC3) || i == n ||
                (s[i] & 0xC0) != 0x80) return S_CHAR;
            c = (c & 3) << 6 | (s[i++] & 63);
        }
        if (k == SMAX) return S_LONG;
        d[k++] = (char)toloc((int)c);
    }
    d[k] = 0; return 0;
}
/* address, length, LIFO: 0 or an S_ code */
static int stput(Thr *t, Fn *f, cell *a)
{
    Mem *m = t->fr[t->nf - 1].f->in->mm[0]; u8 b[SMAX * 2 + 1]; int e;
    char l[SMAX + 1];
    (void)f;
    if (!INMEM(m, a[0], a[1])) {
        t->msg = "WASM/CMS: address out of bounds"; return R_TRAP;
    }
    if (a[1] > SMAX * 2) { a[0] = S_LONG; return R_OK; }
    mget(m, a[0], b, a[1]); e = toline(l, b, a[1]);
    if (!e) sput(l, (int)a[2]);
    a[0] = (u32)e; return R_OK;
}
static int stcnt(Thr *t, Fn *f, cell *a)
{ (void)t; (void)f; a[0] = (u32)scount(); return R_OK; }
/* the address of 512 bytes, wait: the length, or -1 */
static int stget(Thr *t, Fn *f, cell *a)
{
    Mem *m = t->fr[t->nf - 1].f->in->mm[0]; char l[300]; u8 b[600];
    int n, i, c; u32 k = 0;
    (void)f;
    if (!INMEM(m, a[0], 512)) {
        t->msg = "WASM/CMS: address out of bounds"; return R_TRAP;
    }
    if (!scount() && !a[1]) { a[0] = (u32)-1; return R_OK; }
    fflush(stdout); n = sget(l);
    for (i = 0; i < n && i < 255; i++) {
        c = toasc((u8)l[i]);
        if (c < 128) b[k++] = (u8)c;
        else { b[k++] = (u8)(0xC0 | c >> 6);
               b[k++] = (u8)(0x80 | (c & 63)); }
    }
    mput(m, a[0], b, k); a[0] = k; return R_OK;
}
/* kind, command, its length, input, its length, flags: the RC */
static int run(Thr *t, Fn *f, cell *a)
{
    Mem *m = t->fr[t->nf - 1].f->in->mm[0]; int k, e, rc;
    char s[CMAX + 1], l[SMAX + 1];
    u8 b[CMAX], z[SMAX * 2 + 1]; u32 i, p, n; int fl = (int)a[5];
    char *q, *c, up[CMAX + 1];
    (void)f;
    if (!INMEM(m, a[1], a[2]) || !INMEM(m, a[3], a[4])) {
        t->msg = "WASM/CMS: address out of bounds"; return R_TRAP;
    }
    if (cout) { free(cout); cout = 0; }
    ncout = 0; k = (int)a[0];
    if (a[2] > CMAX) { a[0] = (u32)NOTF; return R_OK; }
    mget(m, a[1], b, a[2]); tostr(s, b, a[2]);
    for (q = s; *q == ' '; q++) ;
    memcpy(up, s, sizeof up); if (!k)
        for (i = 0; up[i]; i++) up[i] = (char)wup(up[i]);
    c = up + (q - s);                    /* what CP is given */
    if (!*q) { a[0] = 0; return R_OK; }
    if (k == 2 && !isone(q, "COPYFILE") && !isone(q, "DISCARD") &&
        !isone(q, "ERASE") && !isone(q, "RENAME")) {
        a[0] = (u32)-7; return R_OK;
    }
    if (isone(c, "WASM")) {       /* it would fall on us */
        printf("WSM008E WASM cannot run inside WASM\n");
        a[0] = (u32)NOTF; return R_OK;
    }
    e = wfsync();                        /* the command must see them */
    if (e) printf("WSM007E A file could not be written: error %d\n", e);
    if (fl & F_IN) for (p = a[3], i = a[4]; i; ) {
        for (n = 0; n < i; n++) {
            mget(m, p + n, b, 1); if (b[0] == 10) break;
            if (n <= SMAX * 2) z[n] = b[0];
        }
        if (n > SMAX * 2 || toline(l, z, n)) {
            printf("WSM010E A line does not fit in the stack\n");
            a[0] = (u32)NOTF; return R_OK;
        }
        sput(l, 0); p += n; i -= n; if (i) { p++; i--; }
    }
    fflush(stdout);
    if (k < 2 && !strncmp(c, "CP ", 3)) {
        for (c += 3; *c == ' '; c++) ;
        rc = cp(c, fl);
    } else {
        rc = fl & F_OUT ? tofile(q, k) : cmscmd(q, k);
        if (rc == NOTF && !k) {
            if (cout) { free(cout); cout = 0; } ncout = 0;
            rc = cp(c, fl); if (rc == 1) rc = NOTF;
        }
    }
    a[0] = (u32)rc; return R_OK;
}
static int outlen(Thr *t, Fn *f, cell *a)
{ (void)t; (void)f; a[0] = ncout; return R_OK; }
static int outget(Thr *t, Fn *f, cell *a)
{
    Mem *m = t->fr[t->nf - 1].f->in->mm[0];
    (void)f;
    if (!INMEM(m, a[0], ncout)) {
        t->msg = "WASM/CMS: address out of bounds"; return R_TRAP;
    }
    mput(m, a[0], cout, ncout);
    if (cout) free(cout);
    cout = 0; ncout = 0; return R_OK;
}
/* the moment for a snapshot: it is taken in Linux, and the program ends */
static int snap(Thr *t, Fn *f, cell *a)
{
    (void)f; (void)a;
#if !CMS
    if (wsnap(t->fr[t->nf - 1].f->in)) { wexit = 0; return R_EXIT; }
#endif
    (void)t; return R_OK;
}
/* 1 if less than a quarter of the thread's frames or cells is left */
static int stlow(Thr *t, Fn *f, cell *a)
{
    (void)f;
    a[0] = t->nf > t->maxf - (t->maxf >> 2) ||
           t->lim - t->sp < (t->lim - t->stk) >> 2;
    return R_OK;
}
/* a path or a fileid, its length, an address of 20 bytes: the file, as CMS
   has it, Sample DATA A1, and its length; 0 if it is not there */
static int fileid(Thr *t, Fn *f, cell *a)
{
    Mem *m = t->fr[t->nf - 1].f->in->mm[0]; u8 b[256]; char id[20];
    u32 l, mt, n = 0; int i;
    (void)f;
    if (!INMEM(m, a[0], a[1]) || !INMEM(m, a[2], 20)) {
        t->msg = "WASM/CMS: address out of bounds"; return R_TRAP;
    }
    if (a[1] <= sizeof b) {
        mget(m, a[0], b, a[1]);
        if (wpath(b, a[1], id) == P_FILE && !wfstat(id, &l, &mt))
            for (i = 0; i < 18; i++) {
                if (i == 8 || i == 16) b[n++] = 0x20;
                if (id[i] != ' ') b[n++] = (u8)toasc((u8)id[i]);
            }
        mput(m, a[2], b, n);
    }
    a[0] = n; return R_OK;
}
int wcmres(Imp *im, Ext *x)
{
    Host h;
    if (im->kind != K_FUN || !sameas(im->mod.s, im->mod.n, "wasmcms"))
        return 0;
#if CMS
    if (!modlo && NW(0x56C) < (u32)wcmres && (u32)wcmres < NW(0x570)) {
        modlo = NW(0x56C); modhi = NW(0x570);
    }
#endif
    if (sameas(im->nam.s, im->nam.n, "command")) {
        h = run; if (im->ty->np != 6 || im->ty->rc != 1) return 0;
    } else if (sameas(im->nam.s, im->nam.n, "output_length")) {
        h = outlen; if (im->ty->np || im->ty->rc != 1) return 0;
    } else if (sameas(im->nam.s, im->nam.n, "output_copy")) {
        h = outget; if (im->ty->np != 1 || im->ty->rc) return 0;
    } else if (sameas(im->nam.s, im->nam.n, "stack_put")) {
        h = stput; if (im->ty->np != 3 || im->ty->rc != 1) return 0;
    } else if (sameas(im->nam.s, im->nam.n, "stack_count")) {
        h = stcnt; if (im->ty->np || im->ty->rc != 1) return 0;
    } else if (sameas(im->nam.s, im->nam.n, "stack_get")) {
        h = stget; if (im->ty->np != 2 || im->ty->rc != 1) return 0;
    } else if (sameas(im->nam.s, im->nam.n, "stack_low")) {
        h = stlow; if (im->ty->np || im->ty->rc != 1) return 0;
    } else if (sameas(im->nam.s, im->nam.n, "file_id")) {
        h = fileid; if (im->ty->np != 3 || im->ty->rc != 1) return 0;
    } else if (sameas(im->nam.s, im->nam.n, "terminal_only")) {
        h = setto; if (im->ty->np || im->ty->rc) return 0;
    } else if (sameas(im->nam.s, im->nam.n, "snapshot")) {
        h = snap; if (im->ty->np || im->ty->rc) return 0;
    } else return 0;
    memset(x, 0, sizeof *x); x->kind = K_FUN;
    x->f = wfnew(im->ty, h, 0); return 1;
}
