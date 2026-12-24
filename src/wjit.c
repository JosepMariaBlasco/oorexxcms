/* WASM/CMS: a function which is called often, from our internal code to
   instructions of the 370. They run with the registers of WFAST: R6 the
   memory, R7 the frame, R8 its length less 8, R10 = 3, R11 and R12 the
   base of WFAST, R13 the Fst; and R9 is their base. R0 and R1 are free;
   the others keep copies of cells of the frame, which is always right in
   storage: so anything unusual goes to WFAST or to WEXEC, as it is.
   A function is made of segments of 4096 bytes at most:
     A(its internal code), H(4), instructions, exits, constants
   Where one can come back, as after a call, there is H(its distance in
   the segment), and R14 points to it. Two passes: the first, to know in
   which segment each thing is */
#include <stdlib.h>
#include <string.h>
#include "wasm.h"
#include "wops.h"
#ifdef WFAST
#include "wfile.h"
#define XGL 40                           /* those of the Fst (WASM H) */
#define XQUANT 60
#define XMSN 72
#define SEG 4096
#define sb ((u8 *)sbd)
#define NR 6
#define MXK 4084                         /* the last cell that is reached */
#define F_CHK 1                          /* it is an address, and valid */
#define F_ALN 2                          /* of a whole word */
static u8 regn[NR] = { 2, 3, 4, 5, 14, 15 };
static int cel[16][3], flg[16], age[16], tick, lok;
static double sbd[SEG / 8 + 200]; static int so;  /* the segment, and where */
static struct { int kind; u32 v; int at; } lit[400]; static int nlit;
static struct { int kind; u32 v; int at; } stu[400]; static int nstu;
typedef struct { int at, i; } Ref;
static Ref lr[1200], sr[900], br[900]; static int nlr, nsr, nbr;
static struct { u32 at, u; } gf[3000]; static int ngf;  /* far targets */
static u32 rel[3000]; static int nrel;   /* words with an address */
static u32 sgp[200]; static int nsg;     /* where each segment is */
static u8 *ob; static u32 no, mo;        /* all of it */
static u16 *of, *sg; static u8 *fl; static u32 mu;     /* of each unit */
#define U_TGT 1
#define U_BRK 2
#define U_DON 4
static struct { u32 u, at; } rs[300]; static int nrs;
static u16 *co; static Fn *jf; static int pass, bad, alive;
static u8 *arena; static u32 aleft, atot;
static u8 *blk[80]; static u32 bsz[80]; static int nblk;
u32 wjn, wjb;                            /* how many, and their bytes */
#define BLK 0x10000u
/* what WFAST gives: distances to its first byte (WFTAB) */
#define W_BAIL 0
#define W_CEX 1
#define W_CALL 2
#define W_CALI 3
#define W_COPY 4
#define W_FILL 5
#define W_CALJ 6
#define W_RET 7
static u32 wat(int k) { return ((u16 *)(void *)wft)[k - 8]; }

#define h2(v) (*(u16 *)(sb + so) = (u16)(v), so += 2)
#define rr(op, a, b) h2((op) << 8 | (a) << 4 | (b))
static void rx(int op, int a, u32 d, int x, int b)
{
    u16 *p = (u16 *)(sb + so);
    p[0] = (u16)(op << 8 | a << 4 | x); p[1] = (u16)((u32)b << 12 | d); so += 4;
}
static void si(int op, int i, u32 d, int b)
{ h2((u32)(op << 8 | i)); h2((u32)b << 12 | d); }
static int lookl(int kind, u32 v)
{
    int i;
    for (i = 0; i < nlit; i++)
        if (lit[i].v == v && lit[i].kind == kind) return i;
    if (nlit == 400) { bad = 1; return 0; }
    lit[i].kind = kind; lit[i].v = v; nlit++; return i;
}
/* an instruction with a constant; K 1, the address of a segment. PL: to
   its second half */
static void rxl(int op, int a, int kind, u32 v, int pl)
{
    int i = lookl(kind, v);
    if (nlr == 1200) { bad = 1; return; }
    rx(op, a, (u32)pl, 0, 9); lr[nlr].at = so - 2; lr[nlr++].i = i;
}
static void rxw(int op, int a, u32 v)    /* one of WFAST */
{ rx(op, a, v & 4095, 0, v > 4095 ? 11 : 12); }
static void bstub(int m, int kind, u32 v)
{
    int i;
    for (i = 0; i < nstu; i++)
        if (stu[i].v == v && stu[i].kind == kind) break;
    if (i == nstu) {
        if (nstu == 400) { bad = 1; return; }
        stu[i].kind = kind; stu[i].v = v; nstu++;
    }
    if (nsr == 900) { bad = 1; return; }
    rx(0x47, m, 0, 0, 9); sr[nsr].at = so - 2; sr[nsr++].i = i;
}
#define BAIL(m) bstub(m, 0, u)           /* to WEXEC, at this one */
static void far1(u32 t)                  /* to another segment */
{
    rxl(0x58, 9, 1, pass ? sg[t] : 0, 0);
    if (ngf == 3000) { bad = 1; return; }
    rx(0x47, 15, 0, 0, 9); gf[ngf].at = no + so - 2; gf[ngf++].u = t;
}
static int near1(u32 t)
{ return (pass || fl[t] & U_DON) && sg[t] == nsg; }
static void go(int m, u32 t)             /* BC M to the unit T */
{
    if (near1(t)) {
        if (nbr == 900) { bad = 1; return; }
        rx(0x47, m, 0, 0, 9); br[nbr].at = so - 2; br[nbr++].i = (int)t;
    } else if (m == 15) far1(t);
    else bstub(m, 1, t);
}
static void p2(int at, u32 v)            /* a distance, there */
{ sb[at] = (u8)(sb[at] | v >> 8); sb[at + 1] = (u8)(sb[at + 1] | (v & 255)); }
static void segend(void)
{
    int i; u32 a;
    for (i = 0; i < nstu; i++) {
        stu[i].at = so;
        if (stu[i].kind) far1(stu[i].v);
        else { rxw(0x45, 1, wat(W_BAIL)); h2(stu[i].v); }
    }
    so = (so + 3) & ~3;
    for (i = 0; i < nlit; i++) {
        lit[i].at = so;
        if (lit[i].kind) {
            if (nrel == 3000) { bad = 1; return; }
            rel[nrel++] = no + so;
        }
        h2(lit[i].v >> 16); h2(lit[i].v & 65535);
    }
    if (so > SEG) { bad = 1; return; }
    for (i = 0; i < nlr; i++) p2(lr[i].at, (u32)lit[lr[i].i].at);
    for (i = 0; i < nsr; i++) p2(sr[i].at, (u32)stu[sr[i].i].at);
    for (i = 0; i < nbr; i++) p2(br[i].at, of[br[i].i]);
    so = (so + 7) & ~7;
    if (no + so > mo) {
        mo = (no + so) * 2; ob = (u8 *)realloc(ob, mo);
        if (!ob) { bad = 1; return; }
    }
    memcpy(ob + no, sb, (size_t)so);
    a = (u32)co; memcpy(ob + no, &a, 4);
    sgp[nsg] = no; no += so;
}
static void segbeg(void)
{
    if (nsg == 199) bad = 1;
    memset(sb, 0, 4); so = 4; h2(4);
    nlit = nstu = nlr = nsr = nbr = 0;
}
/* the copies in the registers */
static void rclr(int r) { cel[r][0] = cel[r][1] = cel[r][2] = -1; flg[r] = 0; }
static void clr(void) { int i; for (i = 0; i < NR; i++) rclr(regn[i]); }
static int find(int k)
{
    int i, r;
    for (i = 0; i < NR; i++) {
        r = regn[i];
        if (cel[r][0] == k || cel[r][1] == k || cel[r][2] == k) {
            age[r] = ++tick; lok |= 1 << r; return r;
        }
    }
    return 0;
}
static int alloc(void)
{
    int i, r, b = 0;
    for (i = 0; i < NR; i++) {
        r = regn[i]; if (lok & 1 << r) continue;
        if (cel[r][0] < 0 && cel[r][1] < 0 && cel[r][2] < 0) { b = r; break; }
        if (!b || age[r] < age[b]) b = r;
    }
    if (!b) { bad = 1; b = 2; }
    rclr(b); age[b] = ++tick; lok |= 1 << b; return b;
}
static int src(int k)
{
    int r = find(k);
    if (!r) { r = alloc(); rx(0x58, r, (u32)k, 0, 7); cel[r][0] = k; }
    return r;
}
static void kill1(int k)
{
    int i, j;
    for (i = 0; i < NR; i++) for (j = 0; j < 3; j++)
        if (cel[regn[i]][j] == k) cel[regn[i]][j] = -1;
}
static void put(int r, int k)            /* R is now the value of K */
{
    int j;
    kill1(k); rx(0x50, r, (u32)k, 0, 7);
    for (j = 0; j < 3; j++) if (cel[r][j] < 0) { cel[r][j] = k; return; }
}
/* a new value for D which begins as that of A: its register */
static int start(int d, int a)
{
    int r = find(a), n;
    if (!r) { n = alloc(); rx(0x58, n, (u32)a, 0, 7); return n; }
    if (d == a && (cel[r][0] < 0) + (cel[r][1] < 0) + (cel[r][2] < 0) == 2) {
        rclr(r); return r;
    }
    n = alloc(); rr(0x18, n, r); return n;
}
static void konst(int r, u32 v)          /* R0 is not for this */
{
    if (!v) rr(0x1F, r, r);
    else if (v < 4096) rx(0x41, r, v, 0, 0);
    else rxl(0x58, r, 0, v, 0);
}
static u32 tgt(u32 p)                    /* the unit where a jump goes */
{ return p + (u32)((int)((u32)co[p] << 16 | co[p + 1]) / 2); }
static u32 u32at(u32 p) { return (u32)co[p] << 16 | co[p + 1]; }
static int len(u32 u, int op)            /* in units */
{
    if (op < 256) {
        if (op >= 0x28 && op <= 0x3E) return 4;
        switch (op) {
        case O_TGET: case O_TSET: case O_MINIT: case O_DDROP: case O_EDROP:
        case O_TGROW: case O_TSIZE: case O_TFILL: return 3;
        case O_RFUN: case O_TINIT: case O_TCOPY: case O_THROW: return 4;
        case O_ATOM: return 5;
        }
        return 2;
    }
    if (op >= O_JRR) return 5;
    if (op >= O_LD) return 4;
    switch (op) {
    case O_RET0: case O_LOOP: return 1;
    case O_RET1: return 2;
    case O_C32: case O_BRN: case O_BRZ: case O_CALL: case O_LDA: case O_STA:
    case O_MOVV: return 4;
    case O_SEL1: case O_SEL2: return 5;
    case O_C64: case O_BRU: case O_CALLI: case O_RCALL: case O_RCALI:
        return 6;
    case O_BRTAB: return 4 + ((int)u32at(u + 2) + 1) * 5;
    }
    return 3;
}
static void mark(u32 n)                  /* where jumps arrive */
{
    u32 u, i, k; int op;
#define T(p) { k = tgt(p); if (k >= n) { bad = 1; return; } fl[k] |= U_TGT; }
    for (u = 0; u < n; u += (u32)len(u, op)) {
        op = (int)OPOF(co[u]);
        if (op >= O_JRR) T(u + 3)
        else if (op == O_BR) T(u + 1)
        else if (op == O_BRN || op == O_BRZ) T(u + 2)
        else if (op == O_BRU) T(u + 4)
        else if (op == O_BRTAB)
            for (i = 0; i <= u32at(u + 2); i++)
                if (u32at(u + 7 + i * 5) != BRRET) T(u + 7 + i * 5)
    }
    if (u != n) bad = 1;
}
static void back(void) { h2((u32)so); clr(); }         /* it returns here */
static void cexit(u32 u, int n, int how)               /* WEXEC does it */
{
    rxl(0x58, 9, 0, (u32)(co + u), 0); rxw(0x45, 14, wat(how));
    h2((u32)n * 2); back();
}
/* the address of N bytes at the cell A, and O: its base register, and in
   *D the distance. With W, 3 or 1, those bits of it have to be 0 */
static int addr(u32 u, int a, u32 o, int w, u32 *d)
{
    int r = src(a);
    if (o < MXK && !(o & (u32)w)) {
        if (!(flg[r] & F_CHK)) {
            rx(0x55, r, XMSN, 0, 13); BAIL(2); flg[r] |= F_CHK;
        }
        if (w && !(flg[r] & F_ALN)) {
            si(0x91, w, (u32)a + 3, 7); BAIL(7);
            if (w == 3) flg[r] |= F_ALN;
        }
        *d = o; return r;
    }
    rr(0x18, 1, r); if (o) rxl(0x5E, 1, 0, o, 0);
    if (o && !(flg[r] & F_CHK)) BAIL(3);
    rr(0x15, 1, 8); BAIL(2);
    if (w) {
        if (w == 3) { rr(0x18, 0, 1); rr(0x14, 0, 10); }
        else { rx(0x41, 0, 1, 0, 0); rr(0x14, 0, 1); }
        BAIL(7);
    }
    *d = 0; return 1;
}
/* bytes and halves are at the address xor 3 or 2 */
static int xaddr(int r, u32 *d, int x)
{
    if (r != 1 && flg[r] & F_ALN) { *d ^= (u32)x; return r; }
    if (r != 1 || *d) rx(0x41, 1, *d, 0, r);
    if (x == 3) rr(0x17, 1, 10); else rxl(0x57, 1, 0, (u32)x, 0);
    *d = 0; return 1;
}
static void load(u32 u, int k, int t, int a, u32 o)
{
    u32 d; int b, r;
    switch (k) {
    case 0x28:
        b = addr(u, a, o, 3, &d); r = alloc();
        rx(0x58, r, d, b, 6); put(r, t); break;
    case 0x29:
        b = addr(u, a, o, 3, &d);
        rx(0x58, 0, d, b, 6); rx(0x58, 1, d + 4, b, 6);
        kill1(t); kill1(t + 4);
        rx(0x50, 0, (u32)t + 4, 0, 7); rx(0x50, 1, (u32)t, 0, 7); break;
    case 0x2C: case 0x2D:
        b = xaddr(addr(u, a, o, 0, &d), &d, 3); r = alloc();
        rr(0x1F, r, r); rx(0x43, r, d, b, 6);
        if (k == 0x2C) { rx(0x89, r, 24, 0, 0); rx(0x8A, r, 24, 0, 0); }
        put(r, t); break;
    default:
        b = xaddr(addr(u, a, o, 1, &d), &d, 2); r = alloc();
        rx(0x48, r, d, b, 6);
        if (k == 0x2F) rxl(0x54, r, 0, 65535, 0);
        put(r, t);
    }
}
static void store(u32 u, int k, int a, int s, u32 o)
{
    u32 d; int b, r;
    if (k == 0x37) {
        b = addr(u, a, o, 3, &d); r = alloc();
        rx(0x58, r, (u32)s + 4, 0, 7); rx(0x58, 0, (u32)s, 0, 7);
        rx(0x50, r, d, b, 6); rx(0x50, 0, d + 4, b, 6); return;
    }
    r = src(s);
    if (k == 0x36) {
        b = addr(u, a, o, 3, &d); rx(0x50, r, d, b, 6);
    } else if (k == 0x3A) {
        b = xaddr(addr(u, a, o, 0, &d), &d, 3); rx(0x42, r, d, b, 6);
    } else { b = xaddr(addr(u, a, o, 1, &d), &d, 2); rx(0x40, r, d, b, 6); }
}
static u8 mas[] = { 8, 7, 4, 4, 2, 2, 13, 13, 11, 11 };
/* A against B, a place or (K) a constant: the mask of BC, for I */
static int comp(int i, int a, int b, int k)
{
    int r, q, sgn = !(i & 1) && i > 1;
    if (k) {
        b = (int)(short)b;
        if (!b && (i < 2 || sgn)) {
            r = find(a);
            if (r) rr(0x12, r, r);
            else { r = alloc(); si(0xBF, r << 4 | 15, (u32)a, 7);
                   cel[r][0] = a; }
            return mas[i];
        }
        r = src(a); rxl(sgn ? 0x59 : 0x55, r, 0, (u32)b, 0);
        return mas[i];
    }
    r = src(a); q = find(b);
    if (q) rr(sgn ? 0x19 : 0x15, r, q);
    else rx(sgn ? 0x59 : 0x55, r, (u32)b, 0, 7);
    return mas[i];
}
/*                      add   sub   mul   and   or    xor (R; X: + 40) */
static u8 aop[] = { 0x1E, 0x1F, 0x1C, 0x14, 0x16, 0x17 };
static u8 sop[] = { 0x89, 0x8A, 0x88 };
static void arith(int i, int d, int a, int b, int k)
{
    int r, q, m;
    if (i < 10) {
        m = comp(i, a, b, k); r = alloc();
        rx(0x41, r, 1, 0, 0); rx(0x47, m, (u32)so + 6, 0, 9);
        rr(0x1B, r, r); put(r, d); return;
    }
    if (i == 12) {
        if (k) { r = start(d, a); rxl(0x4C, r, 0, (u32)(int)(short)b, 2); }
        else {
            q = find(a); if (q) rr(0x18, 1, q); else rx(0x58, 1, (u32)a, 0, 7);
            rx(0x5C, 0, (u32)b, 0, 7); r = alloc(); rr(0x18, r, 1);
        }
        put(r, d); return;
    }
    if (i > 15) {
        if (k) {
            r = start(d, a); rx(sop[i - 16], r, (u32)b & 31, 0, 0);
        } else {
            q = find(b); if (q) rr(0x18, 1, q); else rx(0x58, 1, (u32)b, 0, 7);
            rxl(0x54, 1, 0, 31, 0);
            r = start(d, a); rx(sop[i - 16], r, 0, 0, 1);
        }
        put(r, d); return;
    }
    if (k) {
        r = start(d, a);
        rxl(aop[i - 10] + 0x40, r, 0, (u32)(int)(short)b, 0);
        put(r, d); return;
    }
    q = find(b);
    if (i != 11 && (d == b || (!q && find(a) && d != a))) {
        q = a; a = b; b = q; q = find(b);
    }
    r = start(d, a);                     /* if A is B, it may be the same */
    if (a == b && r == q) rr(aop[i - 10], r, r);
    else if (q && q != r) rr(aop[i - 10], r, q);
    else rx(aop[i - 10] + 0x40, r, (u32)b, 0, 7);
    put(r, d);
}
static void brtab(u32 u)
{
    u32 n = u32at(u + 2), i, e, t;
    if (n > 200) { cexit(u, 4, W_CEX); alive = 0; return; }
    rx(0x58, 1, co[u + 1], 0, 7); rxl(0x55, 1, 0, n, 0);
    rx(0x47, 13, (u32)so + 8, 0, 9); rxl(0x58, 1, 0, n, 0);
    rx(0x89, 1, 2, 0, 0); rx(0x47, 15, (u32)so + 4, 1, 9);
    for (i = 0; i <= n; i++) {
        e = u + 4 + i * 5; t = tgt(e + 3);
        if (co[e] || u32at(e + 3) == BRRET) bstub(15, 0, u);
        else if (near1(t)) go(15, t);
        else bstub(15, 1, t);
    }
    alive = 0;
}
/* the places that it uses: all under MXK? */
static int fits(u32 u, int op)
{
    int i, n = op >= O_JRR ? 2 : op >= O_BRC ? 2 : op >= O_BRR ? 3 : 2;
    if (op < 256) n = 1;
    else switch (op) {
    case O_BR: case O_RET0: case O_LOOP: n = 0; break;
    case O_C16: case O_C32: case O_C64: case O_BRN: case O_BRZ: case O_BRTAB:
    case O_RET1: case O_GG1: case O_GS1: case O_LDA: case O_STA: case O_JRC:
        n = 1; break;
    case O_CALL: return co[u + 3] < 4096;
    case O_CALLI: return 1;
    case O_SEL1: n = 4; break;
    case O_MOVV: n = 3; break;
    }
    if (op >= O_JRC) n = 1;
    for (i = 1; i <= n; i++) if (co[u + i] > MXK) return 0;
    return 1;
}
static void one(u32 u, int op, int n)
{
    int a = co[u + 1], b = co[u + 2], c = co[u + 3], r, q; u32 o, d;
    lok = 0;
    if (!fits(u, op)) { cexit(u, n, W_CEX); return; }
    if (op >= O_JRR) {
        o = tgt(u + 3); r = op >= O_JRC;
        go(comp(op - (r ? O_JRC : O_JRR), a, b, r), o); return;
    }
    if (op >= O_BRR) {
        r = op >= O_BRC;
        arith(op - (r ? O_BRC : O_BRR), a, b, c, r); return;
    }
    if (op >= O_ST && op <= O_ST + 5) {
        store(u, op - O_ST + 0x36, a, b, (u32)c); return;
    }
    if (op >= O_LD && op <= O_LD + 7) {
        r = op - O_LD + 0x28;
        if (r != 0x2A && r != 0x2B) { load(u, r, a, b, (u32)c); return; }
    }
    switch (op) {
    case O_MOV:
        r = src(b); if (find(a) != r) put(r, a); return;
    case O_MOVV:
        r = src(b); q = src(c); put(r, a); put(q, a + 4); return;
    case O_MOV2:
        rx(0x58, 0, (u32)b, 0, 7); rx(0x58, 1, (u32)b + 4, 0, 7);
        kill1(a); kill1(a + 4);
        rx(0x50, 0, (u32)a, 0, 7); rx(0x50, 1, (u32)a + 4, 0, 7); return;
    case O_C16:
        r = alloc(); konst(r, (u32)(int)(short)b); put(r, a); return;
    case O_C32: r = alloc(); konst(r, u32at(u + 2)); put(r, a); return;
    case O_C64:
        r = alloc(); konst(r, u32at(u + 2)); put(r, a);
        r = alloc(); konst(r, u32at(u + 4)); put(r, a + 4); return;
    case O_BR:
        o = tgt(u + 1); if (o != u + 3) go(15, o);
        else if (!near1(o)) go(15, o);
        alive = o == u + 3 && near1(o); return;
    case O_BRN: case O_BRZ:
        r = comp(op == O_BRN, a, 0, 1); go(r, tgt(u + 2)); return;
    case O_BRTAB: brtab(u); return;
    case O_SEL1:                         /* loads do not touch the code */
        q = find(co[u + 4]);
        if (q) rr(0x12, q, q);
        else { q = alloc(); si(0xBF, q << 4 | 15, co[u + 4], 7);
               cel[q][0] = co[u + 4]; }
        q = find(b); c = find(co[u + 3]); r = alloc();
        if (q) rr(0x18, r, q); else rx(0x58, r, (u32)b, 0, 7);
        rx(0x47, 7, (u32)so + (c ? 6 : 8), 0, 9);
        if (c) rr(0x18, r, c); else rx(0x58, r, co[u + 3], 0, 7);
        put(r, a); return;
    case O_GG1:
        if (b > 1000) break;
        rx(0x58, 1, XGL, 0, 13); rx(0x58, 1, (u32)b * 4, 0, 1);
        r = alloc(); rx(0x58, r, 4, 0, 1); put(r, a); return;
    case O_GS1:
        if (b > 1000) break;
        r = src(a); rx(0x58, 1, XGL, 0, 13); rx(0x58, 1, (u32)b * 4, 0, 1);
        rx(0x50, r, 4, 0, 1); return;
    case O_LOOP:
        rx(0x58, 1, XQUANT, 0, 13); clr();
        rx(0x46, 1, (u32)so + 20, 0, 9);
        rxl(0x58, 9, 0, (u32)(co + u), 0); rxw(0x45, 14, wat(W_CEX)); h2(2);
        if (nrs < 300) { rs[nrs].u = u + 1; rs[nrs++].at = no + so; }
        back(); rx(0x47, 15, (u32)so + 8, 0, 9);
        rx(0x50, 1, XQUANT, 0, 13); return;
    case O_LDA:
    case O_STA:
        o = u32at(u + 2); d = jf->in->mm[0]->have;
        if (o & 3) break;
        if (op == O_STA) r = src(a);
        else r = 0;
        konst(1, o);
        if (d < 8 || o > d - 8) { rr(0x15, 1, 8); BAIL(2); }
        if (r) rx(0x50, r, 0, 1, 6);
        else { r = alloc(); rx(0x58, r, 0, 1, 6); put(r, a); }
        return;
    case O_CALL:
        rxl(0x58, 3, 0, (u32)jf->in->fn[u32at(u + 1)], 0);
        rx(0x41, 4, (u32)c, 0, 0); rxl(0x58, 5, 0, (u32)(co + u + 4), 0);
        rxw(0x45, 14, wat(jf->in->fn[u32at(u + 1)]->in == jf->in ? W_CALL :
            W_CALJ)); back(); return;
    case O_CALLI:
        rxl(0x58, 9, 0, (u32)(co + u), 0); rxw(0x45, 14, wat(W_CALI));
        back(); return;
    case O_RET1: r = src(a); if (a) rx(0x50, r, 0, 0, 7);
    case O_RET0:
        rxw(0x45, 1, wat(W_RET)); h2(u); alive = 0; return;
    case 0x28: case 0x2C: case 0x2D:     /* a distance over 32767 */
        if (a < 4) break;
        load(u, op, a - 4, a - 4, u32at(u + 2)); return;
    case 0xC0: case 0xC1:                /* extend8_s, extend16_s */
        if (a < 4) break;
        r = start(a - 4, a - 4); q = op == 0xC0 ? 24 : 16;
        rx(0x89, r, (u32)q, 0, 0); rx(0x8A, r, (u32)q, 0, 0);
        put(r, a - 4); return;
    case 0x6D:                           /* by more than 0 */
        if (a < 8) break;
        r = src(a - 4); rr(0x12, r, r); BAIL(12);
        rx(0x58, 0, (u32)a - 8, 0, 7); rx(0x8E, 0, 32, 0, 0);
        rr(0x1D, 0, r); r = alloc(); rr(0x18, r, 1); put(r, a - 8); return;
    case O_ATOM:                         /* two loads */
        if ((b != 0x10 && b != 0x12) || a < 4) break;
        load(u, b == 0x10 ? 0x28 : 0x2D, a - 4, a - 4, u32at(u + 3));
        return;
    case O_MCOPY: cexit(u, 2, W_COPY); return;
    case O_MFILL: cexit(u, 2, W_FILL); return;
    }
    cexit(u, n, W_CEX);
    if (op == O_TRAP || op == O_RETN || op == O_BRU || op == O_THROW ||
        op == O_THREF || op == O_RCALL || op == O_RCALI) alive = 0;
}
static void gen(u32 n)
{
    u32 u; int op, k, w;
    no = 0; nsg = 0; ngf = nrel = nrs = 0; alive = 1; clr(); segbeg();
    for (k = jf->zb + 1, w = jf->zo; k > 0; k -= 256, w += 256) {
        if (k > 1024 || w > 4000) { bad = 1; return; }
        h2(0xD700 | ((k > 256 ? 256 : k) - 1));     /* the locals: XC */
        h2(0x7000 | w); h2(0x7000 | w);
    }
    for (u = 0; u < n && !bad; u += (u32)k) {
        op = (int)OPOF(co[u]); k = len(u, op);
        if (fl[u] & U_TGT) alive = 1;
        if (!alive) continue;
        w = 200 + (op == O_BRTAB ? (int)u32at(u + 2) * 12 : 0);
        if (pass ? fl[u] & U_BRK :
            so + w + (nlit + nstu * 3) * 4 > SEG) {
            if (so < 40 && nsg) { bad = 1; break; }
            fl[u] |= U_BRK; rxl(0x58, 9, 1, (u32)nsg + 1, 0);
            rx(0x47, 15, 6, 0, 9); segend(); nsg++; segbeg();
        }
        if (fl[u] & U_TGT) clr();
        of[u] = (u16)so; sg[u] = (u16)nsg; fl[u] |= U_DON;
        one(u, op, k);
    }
    if (!bad) segend();
}
static u8 *room(u32 n)
{
    u8 *p; u32 k = n > BLK ? (n + 4095) & ~4095u : BLK;
    if (n > aleft) {
        if (nblk == 80 || atot + k > (wnewcm() ? 0x400000u : 0x80000u))
            return 0;
        p = wsget(k); if (!p) return 0;
        blk[nblk++] = p; arena = p; aleft = k; atot += k;
        bsz[nblk - 1] = k;
    }
    p = arena; arena += n; aleft -= n; return p;
}
/* 1: F->NAT is there */
int wjit(Fn *f)
{
    u32 n = f->ncode, i, v, a; u8 *p;
    f->heat = 0x7FFFFFFF;
    if (f->nat) return 1;
    if (f->host || !f->code || n > 30000u) return 0;
    if (n > mu) {
        free(of); free(sg); free(fl); mu = n + n / 2;
        of = (u16 *)malloc(mu * 2); sg = (u16 *)malloc(mu * 2);
        fl = (u8 *)malloc(mu);
        if (!of || !sg || !fl) { mu = 0; return 0; }
    }
    memset(fl, 0, n); jf = f; co = f->code; bad = 0; tick = 0;
    mark(n); pass = 0; if (!bad) gen(n);
    pass = 1; if (!bad) gen(n);
    if (bad) return 0;
    p = room(no + (u32)nrs * 8 + 8); if (!p) return 0;
    memcpy(p, ob, no);
    for (i = 0; i < (u32)nrel; i++) {
        v = *(u32 *)(p + rel[i]); a = (u32)p + sgp[v];
        *(u32 *)(p + rel[i]) = a;
    }
    for (i = 0; i < (u32)ngf; i++)
        *(u16 *)(p + gf[i].at) = (u16)(*(u16 *)(p + gf[i].at) | of[gf[i].u]);
    f->res = (u32 *)(p + no); f->res[0] = (u32)nrs;
    for (i = 0; i < (u32)nrs; i++) {
        f->res[1 + i * 2] = rs[i].u; f->res[2 + i * 2] = (u32)p + rs[i].at;
    }
    f->nat = p; wjn++; wjb += no;
    return 1;
}
u8 *wjres(Fn *f, u16 *pc)                /* to go on after a LOOP */
{
    u32 i, u = (u32)(pc - f->code);
    if (!f->nat) return 0;
    for (i = 0; i < f->res[0]; i++)
        if (f->res[1 + i * 2] == u) return (u8 *)f->res[2 + i * 2];
    return 0;
}
void wjend(void)
{ while (nblk) { nblk--; wsput(blk[nblk], bsz[nblk]); } aleft = atot = 0; }
#endif
