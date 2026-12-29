/* WASM/CMS: validates a function and translates it to internal code */
#include <stdlib.h>
#include <string.h>
#include "wasm.h"
#include "wread.h"
#include "wops.h"
#include "wfile.h"
typedef struct {
    u8 op, unre, live; int nin, nout; u8 *in, *out;
    int h, hc;                           /* values and cells below */
    u32 loop, fix, elfix;                /* chains, position + 1 */
    int tr;                              /* its handler, or -1 */
} Ctl;
static Mod *cm;
static Type *cft;
static Ctl *ct; static int nct, mct;
static u8 *vt; static int nvt, mvt;
static int *vd, *vh;                     /* where it is; its own place */
static int nfl;                          /* under this, all in place */
static int nlc;                          /* cells of the locals */
static int pd, ph;                       /* those of the last popped */
static u32 li, ld;                       /* last instruction, and its D: +1 */
static int ch, chmax;                    /* cells now, and at most */
static int live, gen;
static u16 *cb; static u32 cn, cmaxn;
/* a place is its distance in the frame, in bytes; a constant, under 0 */
#define PLACE(c) ((nlc + (c)) * 4)
#define KON(c) ((c) - 100000)
#define KVAL(d) ((d) + 100000)
#define ON (live && gen)
static u8 *lt; static u32 *lo; static u32 nlt, mlt;   /* locals */
static u8 vtb[] = { T_I32, T_I64, T_F32, T_F64, T_FUN, T_EXT, T_EXN };
static Try *trs; static int ntr, mtr;
#define UNK 0
#ifdef WFAST
Ftab *wft;
#endif

#if ('A' & 255) != 0xC1                  /* where instructions begin */
#include <stdio.h>
#define MARKS
static u8 *isop;
#endif
/* the code of a function, or the buffer where it is made, can be of 1 MB.
   On VM/370 a malloc that cannot does not come back, and what is freed the
   C library keeps: there they are asked of CMS, which has to have them
   back at the end */
#if ('A' & 255) == 0xC1
#define BIGC 0x10000u
typedef struct Blk { struct Blk *next; u32 n; } Blk;
static Blk *blks;
static void *cget(u32 n)
{
    Blk *b;
    if (n < BIGC || wnewcm()) return wmem(n);
    n = (n + sizeof(Blk) + 4095) & ~4095u; b = (Blk *)wsget(n);
    if (!b) rbad("out of memory (MEM=6 leaves more for the code)");
    b->next = blks; b->n = n; blks = b; return b + 1;
}
static void cput(void *p, u32 n)
{
    Blk *b = (Blk *)p - 1, **q;
    if (n < BIGC || wnewcm()) { free(p); return; }
    for (q = &blks; *q != b; q = &(*q)->next) ;
    *q = b->next; wsput((u8 *)b, b->n);
}
void wcend(void)
{ Blk *b; while ((b = blks) != 0) { blks = b->next; wsput((u8 *)b, b->n); } }
#else
#define BIGC 0x20000u
#define cget wmem
#define cput(p, n) free(p)
void wcend(void) { }
#endif
static void *grow(void *p, u32 n)        /* to N, which is the double */
{
    void *q;
    if (n < BIGC) {
        p = realloc(p, n); if (!p) rbad("out of memory"); return p;
    }
    q = cget(n); if (p) { memcpy(q, p, n / 2); cput(p, n / 2); }
    return q;
}
static void e1(u32 v)
{
    if (!live || !gen) return;
    if (cn == cmaxn) {
        cmaxn = cmaxn ? cmaxn * 2 : 512;
        cb = (u16 *)grow(cb, cmaxn * sizeof(u16));
#ifdef MARKS
        isop = (u8 *)grow(isop, cmaxn);
#endif
    }
#ifdef MARKS
    isop[cn] = 0;
#endif
    cb[cn++] = (u16)v;
}
static void e2(u32 v) { e1(v >> 16); e1(v & 65535); }
static void e1x(u32 v)
{ if (v > 65535) rbad("too many"); e1(v); }
static void inst(int op)
{
    if (!ON) return;
    li = cn + 1; ld = 0; e1((u32)OPIN(op));
#ifdef MARKS
    isop[cn - 1] = 1;
#endif
}
static void dst(int d) { if (ON) { ld = cn + 1; e1((u32)d); } }
#define NOLAST li = ld = 0               /* somebody may arrive here */
static void push(u8 t)
{
    if (nvt == mvt) {
        mvt = mvt ? mvt * 2 : 256; vt = (u8 *)grow(vt, mvt);
        vd = (int *)grow(vd, mvt * sizeof(int));
        vh = (int *)grow(vh, mvt * sizeof(int));
    }
    if (nfl >= nvt) nfl = nvt + 1;
    vd[nvt] = vh[nvt] = PLACE(ch);
    vt[nvt++] = t; ch += CELLS(t);
    if (ch > chmax) chmax = ch;
}
static void pushd(u8 t, int d)           /* it is somewhere else */
{ push(t); vd[nvt - 1] = d; if (nfl >= nvt) nfl = nvt - 1; }
static void mov(int d, int s, int two)
{
    if (d == s) return;
    if (ON && !two && s >= 0 && li && ld && cb[li - 1] == OPIN(O_MOV) &&
        d == cb[li] + 4 && s != cb[li]) {
        cb[li - 1] = (u16)OPIN(O_MOVV); e1((u32)s); ld = 0; return;
    }
    inst(s < 0 ? O_C16 : two ? O_MOV2 : O_MOV); dst(d);
    e1((u32)(s < 0 ? KVAL(s) : s) & 65535);
}
static int inreg(int s, int h)           /* a constant, to its place */
{ if (s >= 0) return s; mov(h, s, 0); return h; }
static void fl1(int i)
{
    if (vd[i] != vh[i]) mov(vh[i], vd[i], CELLS(vt[i]) == 2);
    vd[i] = vh[i];
}
static void flush(int n)                 /* the last N, to their places */
{
    int i = nvt - n, k = ct[nct - 1].h;
    if (!ON) return;
    if (i < k) i = k;
    for (; i < nvt; i++) fl1(i);
}
static void flall(void)
{
    int i;
    if (ON) for (i = nfl; i < nvt; i++) fl1(i);
    nfl = nvt;
}
/* one of those under 256, with K operands: before they are popped */
static void sop(int op, int k)
{ flush(k); inst(op); e1((u32)PLACE(ch)); }
static u8 popany(void)
{
    Ctl *c = ct + nct - 1; u8 t;
    if (nvt == c->h) {
        pd = ph = PLACE(ch);
        if (c->unre) return UNK;
        rbad("type mismatch");
    }
    t = vt[--nvt]; ch -= CELLS(t); pd = vd[nvt]; ph = vh[nvt];
    return t;
}
static u8 pop(u8 want)
{
    u8 t = popany();
    if (t != want && t != UNK && want != UNK) rbad("type mismatch");
    return t == UNK ? want : t;
}
static void popn(u8 *t, int n) { while (n) pop(t[--n]); }
static void pushn(u8 *t, int n) { int i; for (i = 0; i < n; i++) push(t[i]); }
static int cells(u8 *t, int n)
{ int c = 0; while (n) { n--; c += CELLS(t[n]); } return c; }
static void enter(int op, u8 *in, int nin, u8 *out, int nout)
{
    Ctl *c;
    if (nct == mct) {
        mct = mct ? mct * 2 : 64; ct = (Ctl *)grow(ct, mct * sizeof(Ctl));
    }
    c = ct + nct++;
    c->op = (u8)op; c->unre = 0; c->live = (u8)live;
    c->in = in; c->nin = nin; c->out = out; c->nout = nout;
    c->h = nvt; c->hc = ch; c->loop = cn; c->fix = c->elfix = 0; c->tr = -1;
    pushn(in, nin); nfl = nvt; NOLAST;
}
static void dead(void)
{
    Ctl *c = ct + nct - 1;
    nvt = c->h; ch = c->hc; c->unre = 1; live = 0;
}
static void here(u32 f)                  /* the target at F is here */
{
    u32 v = (cn - f) * 2;
    cb[f] = (u16)(v >> 16); cb[f + 1] = (u16)v; NOLAST;
}
static void patch(u32 f)                 /* a chain of them */
{
    u32 n;
    NOLAST;
    while (f) { n = ((u32)cb[f - 1] << 16) | cb[f]; here(f - 1); f = n; }
}
static void target(Ctl *c)
{
    u32 at = cn + 1;
    if (!ON) return;
    if (c->op == 0x03) e2((c->loop - cn) * 2);
    else { e2(c->fix); c->fix = at; }
}
static Ctl *label(u32 d)
{ if (d >= (u32)nct) rbad("unknown label"); return ct + nct - 1 - d; }
static u8 *ltyp(Ctl *c, int *n)
{
    if (c->op == 0x03) { *n = c->nin; return c->in; }
    *n = c->nout; return c->out;
}
static void branch(Ctl *c)               /* stack as before popping */
{
    int n, k, d, a; u8 *t = ltyp(c, &n);
    if (!ON) return;
    k = cells(t, n); a = PLACE(ch - k); d = PLACE(c->hc);
    if (n > 1) flush(n);
    if (c == ct) {
        if (!k) inst(O_RET0);
        else if (k == 1) {
            a = inreg(vd[nvt - 1], a); inst(O_RET1); e1((u32)a);
        } else {
            if (n == 1) a = vd[nvt - 1];
            inst(O_RETN); e1((u32)a); e1x((u32)k);
        }
        return;
    }
    if (n == 1) mov(d, vd[nvt - 1], k == 2);
    if (n < 2 || a == d) inst(O_BR);
    else { inst(O_BRU); e1x((u32)k); e1((u32)d); e1((u32)a); }
    target(c);
}
/* the comparison which left its result in H, if it was the last thing:
   its number, or 0 */
static int lastc(int s, int h)
{
    int o;
    if (!ON || s != h || !li || !ld || cb[ld - 1] != h) return 0;
    o = (int)OPOF(cb[li - 1]);
    return (o >= O_BRR && o < O_BRR + 10) || (o >= O_BRC && o < O_BRC + 10)
           ? o : 0;
}
static u8 inv[] = { 1, 0, 8, 9, 6, 7, 4, 5, 2, 3 };
static u8 swa[] = { 1, 2, 5, 6, 3, 4, 9, 10, 7, 8,    /* 1 more; 0: no */
    11, 0, 13, 14, 15, 16, 0, 0, 0 };
/* jump if S is (WANT) or is not zero; the target comes after */
static void jcc(int s, int h, int want)
{
    int o, c, k; u32 a, b;
    if (!ON) return;
    o = lastc(s, h);
    if (!o) {
        s = inreg(s, h); inst(want ? O_BRN : O_BRZ); e1((u32)s); return;
    }
    k = o >= O_BRC; c = o - (k ? O_BRC : O_BRR); if (!want) c = inv[c];
    a = cb[li + 1]; b = cb[li + 2]; cn = li - 1;
    if (k && !b && c < 2) { inst(c ? O_BRN : O_BRZ); e1(a); }
    else { inst((k ? O_JRC : O_JRR) + c); e1(a); e1(b); }
}
static void binop(int op)                /* i32 */
{
    int a, b, ha, hb, k = op < 0x50 ? op - 0x46 : op < 0x6D ?
        op - 0x6A + 10 : op - 0x71 + 13;
    pop(T_I32); b = pd; hb = ph; pop(T_I32); a = pd; ha = ph; push(T_I32);
    if (!ON) return;
    if (a < 0 && b >= 0 && swa[k]) {
        op = a; a = b; b = op; k = swa[k] - 1;
    }
    if (k > 15 && b < 0) b = KON(KVAL(b) & 31);
    if (k == 11 && b < 0 && KVAL(b) != -32768) {
        k = 10; b = KON(-KVAL(b));
    }
    a = inreg(a, ha);
    if (k == 11) b = inreg(b, hb);
    inst((b < 0 ? O_BRC : O_BRR) + k); dst(ha); e1((u32)a);
    e1((u32)(b < 0 ? KVAL(b) : b) & 65535);
}
/* is the address, the last but N - 1, a constant? *A, with it */
static int fixed(int n, u32 *a)
{
    int i = nvt - n; u32 v;
    if (!ON || i < ct[nct - 1].h || vd[i] >= 0) return 0;
    v = (u32)KVAL(vd[i]) + *a;
    if (v < *a) return 0;
    *a = v; return 1;
}
static void eqz(void)
{
    int o, k;
    pop(T_I32); o = lastc(pd, ph);
    if (o) {
        push(T_I32); k = o >= O_BRC ? O_BRC : O_BRR;
        cb[li - 1] = (u16)OPIN(k + inv[o - k]); return;
    }
    pushd(T_I32, pd); pushd(T_I32, KON(0)); binop(0x46);
}
/* the local at L takes what was popped */
static void setl(int l, u8 t)
{
    int i, s = pd, h = ph, n = CELLS(t);
    if (!ON) return;
    for (i = nfl; i < nvt; i++)          /* who wanted the old value? */
        if (vd[i] >= l && vd[i] < l + 4 * n) fl1(i);
    if (s == h && ld && cb[ld - 1] == h) cb[ld - 1] = (u16)l;
    else mov(l, s, n == 2);
    NOLAST;
}
static void btype(u8 **in, int *nin, u8 **out, int *nout)
{
    u32 b; Type *t; int i;
    *nin = *nout = 0; *in = *out = 0;
    if (rp >= re) rbad("unexpected end");
    b = *rp;
    if (b == 0x40) { rp++; return; }
    if ((b & 0xC0) == 0x40) {
        b = rvt(); for (i = 0; vtb[i] != b; i++) ;
        *out = vtb + i; *nout = 1; return;
    }
    b = rs();
    if (b >= cm->nty) rbad("unknown type");
    t = cm->ty + b;
    *in = t->p; *nin = t->np; *out = t->r; *nout = t->nr;
}
static void sig(int op, u8 *a, u8 *b, u8 *r)
{
    u8 I = T_I32, L = T_I64, F = T_F32, D = T_F64;
#define S(x, y, z) { *a = x; *b = y; *r = z; return; }
    if (op == 0x45) S(I, 0, I)
    if (op <= 0x4F) S(I, I, I)
    if (op == 0x50) S(L, 0, I)
    if (op <= 0x5A) S(L, L, I)
    if (op <= 0x60) S(F, F, I)
    if (op <= 0x66) S(D, D, I)
    if (op <= 0x69) S(I, 0, I)
    if (op <= 0x78) S(I, I, I)
    if (op <= 0x7B) S(L, 0, L)
    if (op <= 0x8A) S(L, L, L)
    if (op <= 0x91) S(F, 0, F)
    if (op <= 0x98) S(F, F, F)
    if (op <= 0x9F) S(D, 0, D)
    if (op <= 0xA6) S(D, D, D)
    if (op == 0xA7) S(L, 0, I)
    if (op <= 0xA9) S(F, 0, I)
    if (op <= 0xAB) S(D, 0, I)
    if (op <= 0xAD) S(I, 0, L)
    if (op <= 0xAF) S(F, 0, L)
    if (op <= 0xB1) S(D, 0, L)
    if (op <= 0xB3) S(I, 0, F)
    if (op <= 0xB5) S(L, 0, F)
    if (op == 0xB6) S(D, 0, F)
    if (op <= 0xB8) S(I, 0, D)
    if (op <= 0xBA) S(L, 0, D)
    if (op == 0xBB) S(F, 0, D)
    if (op == 0xBC) S(F, 0, I)
    if (op == 0xBD) S(D, 0, L)
    if (op == 0xBE) S(I, 0, F)
    if (op == 0xBF) S(L, 0, D)
    if (op <= 0xC1) S(I, 0, I)
    S(L, 0, L)
#undef S
}
/* loads and stores from 28: value type and log2 of the size */
static u8 mty[] = { T_I32, T_I64, T_F32, T_F64, T_I32, T_I32, T_I32, T_I32,
    T_I64, T_I64, T_I64, T_I64, T_I64, T_I64,
    T_I32, T_I64, T_F32, T_F64, T_I32, T_I32, T_I64, T_I64, T_I64 };
static u8 msz[] = { 2, 3, 2, 3, 0, 0, 1, 1, 0, 0, 1, 1, 2, 2,
    2, 3, 2, 3, 0, 1, 0, 1, 2 };
static void needm(void)
{ if (!cm->nmm) rbad("unknown memory"); }
static u32 memarg(int max)
{
    u32 a = ru();
    if (a >= 32) rbad("malformed memop flags");
    if (a > (u32)max) rbad("alignment must not be larger than natural");
    return ru();
}
static void zero(void)
{ if (r8()) rbad("zero byte expected"); }
static int args(Type *t)                 /* in their places: where */
{ flush(t->np); popn(t->p, t->np); return PLACE(ch); }
static void needd(u32 i)
{
    if (!cm->hasdc) rbad("data count section required");
    if (i >= cm->ndc) rbad("unknown data segment");
}
static u8 needel(u32 i)
{ if (i >= cm->nel) rbad("unknown elem segment"); return cm->el[i].ty; }
static void prefix(void)
{
    u32 op = ru(), a, b; u8 t;
    switch (op) {
    case 0: case 1: case 2: case 3: case 4: case 5: case 6: case 7:
        sop(O_SAT + (int)op, 1);
        pop(op & 2 ? T_F64 : T_F32); push(op & 4 ? T_I64 : T_I32);
        return;
    case 8:
        a = ru(); zero(); needm(); needd(a);
        sop(O_MINIT, 3); e1x(a); break;
    case 9: a = ru(); needd(a); sop(O_DDROP, 0); e1x(a); return;
    case 10: zero(); zero(); needm(); sop(O_MCOPY, 3); break;
    case 11: zero(); needm(); sop(O_MFILL, 3); break;
    case 12:
        a = ru(); b = ru(); t = wttype(cm, b);
        if (needel(a) != t) rbad("type mismatch");
        sop(O_TINIT, 3); e1x(a); e1(b); break;
    case 13: a = ru(); needel(a); sop(O_EDROP, 0); e1x(a); return;
    case 14:
        a = ru(); b = ru();
        if (wttype(cm, a) != wttype(cm, b)) rbad("type mismatch");
        sop(O_TCOPY, 3); e1x(a); e1(b); break;
    case 15:
        a = ru(); t = wttype(cm, a); sop(O_TGROW, 2); e1x(a);
        pop(T_I32); pop(t); push(T_I32); return;
    case 16: a = ru(); wttype(cm, a); sop(O_TSIZE, 0); e1x(a);
             push(T_I32); return;
    case 17:
        a = ru(); t = wttype(cm, a); sop(O_TFILL, 3); e1x(a);
        pop(T_I32); pop(t); pop(T_I32); return;
    default: rbad("illegal opcode");
    }
    pop(T_I32); pop(T_I32); pop(T_I32);
}
/* from 1E, by the last three bits of the distance to 1E mod 7 */
static u8 aty[] = { T_I32, T_I64, T_I32, T_I32, T_I64, T_I64, T_I64 };
static u8 asz[] = { 2, 3, 0, 1, 0, 1, 2 };
static u32 amarg(int sz)
{
    u32 a = ru();
    if (a >= 32) rbad("malformed memop flags");
    if (a != (u32)sz) rbad("atomic alignment must be natural");
    return ru();
}
static void atom(void)
{
    u32 op = ru(), a; int k; u8 t;
    if (op == 3) { zero(); return; }
    if (op > 0x4E || (op > 3 && op < 0x10)) rbad("illegal opcode");
    needm(); sop(O_ATOM, 3); e1(op);
    if (op < 3) {
        a = amarg(op == 2 ? 3 : 2);
        if (op) { pop(T_I64); pop(op == 2 ? T_I64 : T_I32); }
        else pop(T_I32);
        pop(T_I32); push(T_I32);
    } else {
        k = (int)(op - 0x10) % 7; t = aty[k]; a = amarg(asz[k]);
        if (op < 0x17) { pop(T_I32); push(t); }
        else if (op < 0x1E) { pop(t); pop(T_I32); }
        else {
            pop(t); if (op >= 0x48) pop(t);
            pop(T_I32); push(t);
        }
    }
    e2(a);
}
static void brtab(void)
{
    u32 n = ru(), i, d; Ctl *c; int ar = -1, k, x, f, at; u8 *t;
    if (n > (u32)(re - rp)) rbad("unexpected end");
    pop(T_I32); x = pd; at = ph; flall();
    x = ON ? inreg(x, at) : 0; inst(O_BRTAB); e1((u32)x); e2(n);
    for (i = 0; i <= n; i++) {
        d = ru(); c = label(d); t = ltyp(c, &k);
        if (ar >= 0 && k != ar) rbad("type mismatch");
        ar = k;
        f = nvt; at = ch; popn(t, k); nvt = f; ch = at;
        if (live && gen) {
            x = cells(t, k);
            if (c != ct && ch - x == c->hc) x = 0;
            e1x((u32)x); e1((u32)PLACE(c->hc)); e1((u32)PLACE(ch - x));
            if (c == ct) e2(BRRET); else target(c);
        }
    }
    dead();
}
static int trycat(int hc)                /* the clauses of a try_table */
{
    u32 n = ru(), i, tag, at; Try *h; Cat *c = 0; Ctl *l; Type *t; int k, j;
    int nv = nvt, h0 = ch, r; u32 over = 0; u8 *w; int nw;
    if (n > (u32)(re - rp)) rbad("unexpected end");
    if (live && gen) c = (Cat *)wmem(n * sizeof(Cat));
    if (n) { inst(O_BR); over = cn; e2(0); }
    NOLAST;
    for (i = 0; i < n; i++) {
        k = (int)r8(); if (k > 3) rbad("malformed catch clause");
        tag = 0; t = 0;
        if (k < 2) { tag = ru(); t = cm->ty + wgtag(cm, tag); }
        l = label(ru());
        at = cn;
        if (t) pushn(t->p, t->np);
        if (k & 1) push(T_EXN);
        w = ltyp(l, &nw);
        if (nw != (t ? t->np : 0) + (k & 1)) rbad("type mismatch");
        for (j = 0; j < nw; j++)
            if (vt[nv + j] != w[j]) rbad("type mismatch");
        branch(l); NOLAST;
        nvt = nv; ch = h0;
        if (c) { c[i].kind = (u8)k; c[i].tag = tag; c[i].at = at; }
    }
    if (!c) return -1;
    if (n) here(over);
    if (ntr == mtr) {
        mtr = mtr ? mtr * 2 : 16;
        trs = (Try *)grow(trs, (u32)mtr * sizeof(Try));
    }
    r = ntr++; h = trs + r;
    h->from = cn; h->to = 0; h->hc = hc; h->n = (int)n; h->c = c;
    return r;
}
static void k32(u8 t, u32 v)
{ push(t); inst(O_C32); dst(vh[nvt - 1]); e2(v); }
static void k64(u8 t, W v)
{ push(t); inst(O_C64); dst(vh[nvt - 1]); e2(v.h); e2(v.l); }
static void body(void)
{
    u32 op, a; u8 *in, *out, t, x, y, z, mut; int nin, nout, f; Ctl *c;
    W w; Type *ty; u32 skip; int s, l;
    enter(0x02, 0, 0, cft->r, cft->nr);
    while (nct) {
        op = r8();
        if (op == 0x45) { eqz(); continue; }
        if ((op > 0x45 && op < 0x50) || (op > 0x69 && op < 0x6D) ||
            (op > 0x70 && op < 0x77)) { binop((int)op); continue; }
        if (op >= 0x45 && op <= 0xC4) {
            sig(op, &x, &y, &z);
            if (op >= 0xBC && op <= 0xBF) { pop(x); pushd(z, pd); continue; }
            if (op == 0xA7) {            /* the low half */
                pop(x); s = pd; l = ph; push(z);
                if (s != l) { nvt--; ch--; pushd(z, s + 4); }
                else mov(l, s + 4, 0);
                continue;
            }
            sop((int)op, y ? 2 : 1);
            if (y) pop(y);
            pop(x); push(z);
            continue;
        }
        if (op >= 0x28 && op <= 0x3E) {
            needm(); a = memarg(msz[op - 0x28]); t = mty[op - 0x28];
            if (op == 0x2A || op == 0x2B || op == 0x38 || op == 0x39)
                op -= 2;                 /* f32 as i32, f64 as i64 */
            if (op == 0x28 && fixed(1, &a)) {
                pop(T_I32); push(t); inst(O_LDA); dst(ph); e2(a); continue;
            }
            if (op == 0x36 && fixed(2, &a)) {
                pop(t); s = inreg(pd, ph); pop(T_I32);
                inst(O_STA); e1((u32)s); e2(a); continue;
            }
            if (op < 0x36) {
                if (a > 32767 || op > 0x2F) {
                    sop((int)op, 1); e2(a); pop(T_I32); push(t); continue;
                }
                pop(T_I32); s = inreg(pd, ph); push(t);
                inst(O_LD + (int)op - 0x28); dst(ph); e1((u32)s); e1(a);
                continue;
            }
            if (a > 32767) {
                sop((int)op, 2); e2(a); pop(t); pop(T_I32); continue;
            }
            pop(t); s = inreg(pd, ph); pop(T_I32); l = inreg(pd, ph);
            if (op > 0x3B) {             /* the low half of an i64 */
                s += 4; op = op == 0x3E ? 0x36 : op - 2;
            }
            inst(O_ST + (int)op - 0x36); e1((u32)l); e1((u32)s); e1(a);
            continue;
        }
        switch (op) {
        case 0x00: sop(O_TRAP, 0); dead(); break;
        case 0x01: break;
        case 0x02: case 0x03: case 0x04:
            btype(&in, &nin, &out, &nout);
            if (op == 4) { pop(T_I32); s = pd; l = ph; }
            flall();
            popn(in, nin); skip = 0;
            if (op == 4 && ON) { jcc(s, l, 0); skip = cn + 1; e2(0); }
            enter(op, in, nin, out, nout); ct[nct - 1].elfix = skip;
            if (op == 3 && cm->shared) { inst(O_LOOP); NOLAST; }
            break;
        case 0x1F:
            btype(&in, &nin, &out, &nout);
            flall(); popn(in, nin);
            f = trycat(ch);
            enter(op, in, nin, out, nout);
            ct[nct - 1].tr = f; break;
        case 0x08:
            a = ru(); ty = cm->ty + wgtag(cm, a);
            sop(O_THROW, ty->np); e2(a); popn(ty->p, ty->np); dead(); break;
        case 0x0A: sop(O_THREF, 1); pop(T_EXN); dead(); break;
        case 0x05:
            c = ct + nct - 1;
            if (c->op != 4) rbad("else without if");
            flall(); popn(c->out, c->nout);
            if (nvt != c->h) rbad("type mismatch");
            if (live) { inst(O_BR); target(c); }
            live = c->live; patch(c->elfix); c->elfix = 0;
            c->op = 5; c->unre = 0; ch = c->hc;
            pushn(c->in, c->nin); nfl = nvt;
            break;
        case 0x0B:
            c = ct + nct - 1;
            if (nct > 1) flall();
            f = nvt; a = ch; popn(c->out, c->nout);
            if (nvt != c->h) rbad("type mismatch");
            if (nct == 1 && live) { nvt = f; ch = a; branch(c); nvt = c->h; }
            if (c->op == 4) {
                if (c->nin != c->nout || memcmp(c->in ? c->in : vtb,
                    c->out ? c->out : vtb, c->nin)) rbad("type mismatch");
                patch(c->elfix);
            }
            if (c->tr >= 0) trs[c->tr].to = cn;
            patch(c->fix); live = c->live; ch = c->hc;
            pushn(c->out, c->nout); nfl = nvt; nct--;
            break;
        case 0x0C:
            c = label(ru()); in = ltyp(c, &nin);
            f = nvt; a = ch;
            popn(in, nin);
            if (live) { nvt = f; ch = a; branch(c); }
            dead(); break;
        case 0x0D:
            c = label(ru()); pop(T_I32); s = pd; l = ph; in = ltyp(c, &nin);
            f = nvt; a = ch; popn(in, nin);
            if (!ON) { pushn(in, nin); break; }
            nvt = f; ch = a; flush(nin);
            if (c != ct && (!nin || ch - cells(in, nin) == c->hc)) {
                jcc(s, l, 1); target(c); break;
            }
            jcc(s, l, 0); skip = cn; e2(0); branch(c); here(skip);
            break;
        case 0x0E: brtab(); break;
        case 0x0F:
            f = nvt; a = ch; popn(cft->r, cft->nr);
            if (live) { nvt = f; ch = a; branch(ct); }
            dead(); break;
        case 0x10:
            a = ru(); if (a >= cm->nfn) rbad("unknown function");
            ty = cm->ty + cm->fty[a]; s = args(ty); pushn(ty->r, ty->nr);
            inst(O_CALL); e2(a); e1((u32)s); break;
        case 0x11:
            a = ru(); if (a >= cm->nty) rbad("unknown type");
            ty = cm->ty + a; f = ru();
            if (wttype(cm, f) != T_FUN) rbad("type mismatch");
            pop(T_I32); l = inreg(pd, ph); s = args(ty);
            pushn(ty->r, ty->nr); inst(O_CALLI); e2(a); e1((u32)f);
            e1((u32)s); e1((u32)l); break;
        case 0x12: case 0x13:
            a = ru(); f = l = 0;
            if (op == 0x12) {
                if (a >= cm->nfn) rbad("unknown function");
                ty = cm->ty + cm->fty[a];
            } else {
                if (a >= cm->nty) rbad("unknown type");
                ty = cm->ty + a; f = ru();
                if (wttype(cm, f) != T_FUN) rbad("type mismatch");
                pop(T_I32); l = inreg(pd, ph);
            }
            if (ty->nr != cft->nr || memcmp(ty->r, cft->r, ty->nr))
                rbad("type mismatch");
            s = args(ty); inst(op == 0x12 ? O_RCALL : O_RCALI); e2(a);
            e1((u32)f); e1((u32)s); e1((u32)l);
            dead(); break;
        case 0x1A:
            popany(); break;
        case 0x1B:
            pop(T_I32); s = inreg(pd, ph); x = popany();
            l = inreg(pd, ph); y = popany(); f = inreg(pd, ph);
            if (ISREF(x) || ISREF(y)) rbad("type mismatch");
            if (x != y && x && y) rbad("type mismatch");
            if (!x) x = y;
        sel:
            push(x); inst(CELLS(x) == 2 ? O_SEL2 : O_SEL1); dst(ph);
            e1((u32)f); e1((u32)l); e1((u32)s); break;
        case 0x1C:
            if (ru() != 1) rbad("invalid result arity");
            x = rvt(); pop(T_I32); s = inreg(pd, ph); pop(x);
            l = inreg(pd, ph); pop(x); f = inreg(pd, ph); goto sel;
        case 0x20: case 0x21: case 0x22:
            a = ru(); if (a >= nlt) rbad("unknown local");
            t = lt[a]; l = (int)lo[a] * 4;
            if (op == 0x20) { pushd(t, l); break; }
            pop(t); s = pd; setl(l, t);
            if (op == 0x22) pushd(t, s < 0 ? s : l);
            break;
        case 0x23: case 0x24:
            a = ru(); t = wgtype(cm, a, &mut);
            if (op == 0x24) {
                if (!mut) rbad("global is immutable");
                pop(t); s = inreg(pd, ph); inst(O_GS1 + CELLS(t) - 1);
                e1((u32)s);
            } else {
                push(t); inst(O_GG1 + CELLS(t) - 1); dst(vh[nvt - 1]);
            }
            e1x(a); break;
        case 0x25: case 0x26:
            a = ru(); t = wttype(cm, a);
            sop(op == 0x25 ? O_TGET : O_TSET, op == 0x25 ? 1 : 2); e1x(a);
            if (op == 0x25) { pop(T_I32); push(t); }
            else { pop(t); pop(T_I32); }
            break;
        case 0x3F: zero(); needm(); sop(O_MSIZE, 0); push(T_I32); break;
        case 0x40: zero(); needm(); sop(O_MGROW, 1); pop(T_I32);
                   push(T_I32); break;
        case 0x41:
            a = rs();
            if (a + 32768u < 65536u) pushd(T_I32, KON((int)a));
            else k32(T_I32, a);
            break;
        case 0x42: w = rs64(); k64(T_I64, w); break;
        case 0x43: a = rf32(); k32(T_F32, a); break;
        case 0x44: w.l = rf32(); w.h = rf32(); k64(T_F64, w); break;
        case 0xD0: a = r8(); if (!ISREF(a)) rbad("malformed reference type");
                   pushd((u8)a, KON(0)); break;
        case 0xD1: sop(O_RNUL, 1); t = popany();
                   if (t && !ISREF(t)) rbad("type mismatch");
                   push(T_I32); break;
        case 0xD2: a = ru(); if (a >= cm->nfn) rbad("unknown function");
                   if (!cm->decl[a]) rbad("undeclared function reference");
                   sop(O_RFUN, 0); e2(a); push(T_FUN); break;
        case 0xFC: prefix(); break;
        case 0xFE: atom(); break;
        default: rbad("illegal opcode");
        }
    }
    if (rp != re) rbad("END opcode expected");
}
static void addl(u8 t, u32 *at)
{
    if (nlt == mlt) {
        mlt = mlt ? mlt * 2 : 128; lt = (u8 *)grow(lt, mlt);
        lo = (u32 *)grow(lo, mlt * 4);
    }
    lt[nlt] = t; lo[nlt++] = *at; *at += CELLS(t);
}
/* functions that a snapshot has already translated (oorexx/snapshot.py),
   words with the highest byte first: how many; for each, its number, in
   order, and where; there: code, locals, stack, tries, bytes of marks; the
   tries; the marks, from an instruction to the next one (0: 255 and no
   instruction yet); and the code, with their numbers and not OPIN */
static void *pmem(u32 n) { return n ? wmem(n) : 0; }
static int before(Mod *m, u32 fi, Fn *f)
{
    u32 lo = 0, hi = m->npre, k, v, n, i, j, x[5]; u8 *p, *b; u16 *c;
    Try *t; Cat *q;
    while (lo < hi) {
        k = (lo + hi) / 2; p = m->pre + 4 + k * 8; v = g32be(p);
        if (v == fi) break;
        if (v < fi) lo = k + 1; else hi = k;
    }
    if (lo >= hi) return 0;
    p = m->pre + g32be(p + 4);
    for (i = 0; i < 5; i++, p += 4) x[i] = g32be(p);
    f->ncode = x[0]; f->nloc = (int)x[1]; f->maxst = (int)x[2];
    f->ntr = (int)x[3]; n = x[4];
    f->tr = t = (Try *)pmem(x[3] * sizeof(Try));
    for (i = 0; i < x[3]; i++, t++) {
        t->from = g32be(p); t->to = g32be(p + 4); t->hc = (int)g32be(p + 8);
        t->n = (int)g32be(p + 12); p += 16;
        t->c = q = (Cat *)pmem((u32)t->n * sizeof(Cat));
        for (j = 0; j < (u32)t->n; j++, q++, p += 12) {
            q->kind = (u8)g32be(p); q->tag = g32be(p + 4);
            q->at = g32be(p + 8);
        }
    }
    b = p; p += (n + 3) & ~3u; f->code = c = (u16 *)p;
#ifdef MARKS
    f->code = c = (u16 *)cget(x[0] * sizeof(u16));
    for (i = 0; i < x[0]; i++) c[i] = (u16)(p[i * 2] << 8 | p[i * 2 + 1]);
#endif
    for (c--; n; n--) {
        i = *b++; if (!i) { c += 255; continue; }
        c += i; *c = (u16)OPIN(*c);
    }
    return 1;
}
#ifdef MARKS
static void w32(FILE *o, u32 v)
{ putc((int)(v >> 24), o); putc((int)(v >> 16 & 255), o);
  putc((int)(v >> 8 & 255), o); putc((int)(v & 255), o); }
/* WASMCODE: a file where each one that is translated is added */
static void after(u32 fi, Fn *f)
{
    char *s = getenv("WASMCODE"); FILE *o; u32 i, n, last; int k, j;
    if (!s || !(o = fopen(s, "ab"))) return;
    for (n = 0, last = 0, i = 1; i <= f->ncode; i++)
        if (isop[i - 1]) { n += (i - last - 1) / 255 + 1; last = i; }
    w32(o, fi); w32(o, f->ncode); w32(o, (u32)f->nloc);
    w32(o, (u32)f->maxst); w32(o, (u32)f->ntr); w32(o, n);
    for (k = 0; k < f->ntr; k++) {
        w32(o, f->tr[k].from); w32(o, f->tr[k].to); w32(o, (u32)f->tr[k].hc);
        w32(o, (u32)f->tr[k].n);
        for (j = 0; j < f->tr[k].n; j++) {
            w32(o, f->tr[k].c[j].kind); w32(o, f->tr[k].c[j].tag);
            w32(o, f->tr[k].c[j].at);
        }
    }
    for (last = 0, i = 1; i <= f->ncode; i++) if (isop[i - 1]) {
        for (; i - last > 255; last += 255) putc(0, o);
        putc((int)(i - last), o); last = i;
    }
    for (; n & 3; n++) putc(0, o);
    for (i = 0; i < f->ncode; i++) {
        n = isop[i] ? OPOF(f->code[i]) : f->code[i];
        putc((int)(n >> 8 & 255), o); putc((int)(n & 255), o);
    }
    if (f->ncode & 1) { putc(0, o); putc(0, o); }
    fclose(o);
}
#endif
int wheat = 1000;                        /* 0: never; 1: always */
static void sizes(Fn *f)
{
    f->fsb = (f->nloc + f->maxst) * 4; f->zo = f->ty->pc * 4;
    f->zb = (f->nloc - f->ty->pc) * 4 - 1; 
    f->heat = wheat ? wheat : 0x7FFFFFFF;
}
int wcomp(Mod *m, u32 fi, Fn *f)
{
    u32 i, n, k, at = 0, tot; u8 t; jmp_buf old;
#ifdef WFAST
    wft = wftab();
#endif
    memcpy(&old, &rjb, sizeof old);
    if (setjmp(rjb)) { memcpy(&rjb, &old, sizeof old); return 0; }
    if (f && m->npre && before(m, fi, f)) {
        sizes(f); memcpy(&rjb, &old, sizeof old); return 1;
    }
    cm = m; cft = m->ty + m->fty[fi + m->fim];
    rp = m->bod[fi]; re = m->ben[fi];
    nct = nvt = ch = chmax = ntr = 0; cn = 0; nlt = 0; live = 1; gen = f != 0;
    for (i = 0; i < (u32)cft->np; i++) addl(cft->p[i], &at);
    n = ru(); tot = 0;
    for (i = 0; i < n; i++) {
        k = ru(); t = rvt();
        if (k > 50000u || tot + k > 50000u) rbad("too many locals");
        tot += k;
        while (k--) addl(t, &at);
    }
    nlc = (int)at; nfl = 0; NOLAST;
    body();
    if (f) {
        if (at + (u32)chmax > 8190u) rbad("function too big");
        f->code = (u16 *)cget(cn * sizeof(u16));
        memcpy(f->code, cb, cn * sizeof(u16));
        if (cmaxn * sizeof(u16) >= BIGC) {
            cput(cb, cmaxn * sizeof(u16)); cb = 0; cmaxn = 0;
        }
        f->ntr = ntr; f->tr = (Try *)wmem((u32)ntr * sizeof(Try));
        if (ntr) memcpy(f->tr, trs, (u32)ntr * sizeof(Try));
        f->ncode = cn; f->nloc = (int)at; f->maxst = chmax;
        sizes(f);
#ifdef MARKS
        after(fi, f);
#endif
    }
    memcpy(&rjb, &old, sizeof old);
    return 1;
}
