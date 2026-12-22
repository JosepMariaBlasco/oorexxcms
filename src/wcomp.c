/* WASM/CMS: validates a function and translates it to internal code */
#include <stdlib.h>
#include <string.h>
#include "wasm.h"
#include "wread.h"
#include "wops.h"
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
static int ch, chmax;                    /* cells now, and at most */
static int live, gen;
static u16 *cb; static u32 cn, cmaxn;
static u8 *lt; static u32 *lo; static u32 nlt, mlt;   /* locals */
static u8 vtb[] = { T_I32, T_I64, T_F32, T_F64, T_FUN, T_EXT, T_EXN };
static Try *trs; static int ntr, mtr;
#define UNK 0

static void *grow(void *p, u32 n)
{ p = realloc(p, n); if (!p) rbad("out of memory"); return p; }
static void e1(u32 v)
{
    if (!live || !gen) return;
    if (cn == cmaxn) {
        cmaxn = cmaxn ? cmaxn * 2 : 512;
        cb = (u16 *)grow(cb, cmaxn * sizeof(u16));
    }
    cb[cn++] = (u16)v;
}
static void e2(u32 v) { e1(v >> 16); e1(v & 65535); }
static void eop(int op, u32 v)
{ if (v > 65535) rbad("too many"); e1(op); e1(v); }
static void push(u8 t)
{
    if (nvt == mvt) { mvt = mvt ? mvt * 2 : 256; vt = (u8 *)grow(vt, mvt); }
    vt[nvt++] = t; ch += CELLS(t);
    if (ch > chmax) chmax = ch;
}
static u8 popany(void)
{
    Ctl *c = ct + nct - 1; u8 t;
    if (nvt == c->h) {
        if (c->unre) return UNK;
        rbad("type mismatch");
    }
    t = vt[--nvt]; ch -= CELLS(t);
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
    pushn(in, nin);
}
static void dead(void)
{
    Ctl *c = ct + nct - 1;
    nvt = c->h; ch = c->hc; c->unre = 1; live = 0;
}
static void patch(u32 f)                 /* a chain of targets to here */
{
    u32 n;
    while (f) {
        n = ((u32)cb[f - 1] << 16) | cb[f];
        cb[f - 1] = (u16)(cn >> 16); cb[f] = (u16)cn;
        f = n;
    }
}
static void target(Ctl *c)
{
    u32 at = cn + 1;
    if (!live || !gen) return;
    if (c->op == 0x03) e2(c->loop);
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
    int n, k, d; u8 *t = ltyp(c, &n);
    if (!live || !gen) return;
    if (c == ct) { e1(O_RET); return; }
    k = cells(t, n); d = ch - k - c->hc;
    if (!d) e1(O_BR);
    else { eop(O_BRU, k); if (d > 65535) rbad("too many"); e1(d); }
    target(c);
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
static void call(Type *t) { popn(t->p, t->np); pushn(t->r, t->nr); }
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
        pop(op & 2 ? T_F64 : T_F32); push(op & 4 ? T_I64 : T_I32);
        e1(O_SAT + op); return;
    case 8:
        a = ru(); zero(); needm(); needd(a);
        eop(O_MINIT, a); break;
    case 9: a = ru(); needd(a); eop(O_DDROP, a); return;
    case 10: zero(); zero(); needm(); e1(O_MCOPY); break;
    case 11: zero(); needm(); e1(O_MFILL); break;
    case 12:
        a = ru(); b = ru(); t = wttype(cm, b);
        if (needel(a) != t) rbad("type mismatch");
        eop(O_TINIT, a); e1(b); break;
    case 13: a = ru(); needel(a); eop(O_EDROP, a); return;
    case 14:
        a = ru(); b = ru();
        if (wttype(cm, a) != wttype(cm, b)) rbad("type mismatch");
        eop(O_TCOPY, a); e1(b); break;
    case 15:
        a = ru(); t = wttype(cm, a); pop(T_I32); pop(t); push(T_I32);
        eop(O_TGROW, a); return;
    case 16: a = ru(); wttype(cm, a); push(T_I32); eop(O_TSIZE, a); return;
    case 17:
        a = ru(); t = wttype(cm, a); pop(T_I32); pop(t); pop(T_I32);
        eop(O_TFILL, a); return;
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
    needm();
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
    eop(O_ATOM, op); e2(a);
}
static void brtab(void)
{
    u32 n = ru(), i, d; Ctl *c; int ar = -1, k, x, f, at; u8 *t;
    if (n > (u32)(re - rp)) rbad("unexpected end");
    pop(T_I32);
    e1(O_BRTAB); e2(n);
    for (i = 0; i <= n; i++) {
        d = ru(); c = label(d); t = ltyp(c, &k);
        if (ar >= 0 && k != ar) rbad("type mismatch");
        ar = k;
        f = nvt; at = ch; popn(t, k); nvt = f; ch = at;
        if (live && gen) {
            x = cells(t, k); e1(x);
            if (c == ct) { e1(0); e2(BRRET); }
            else { e1(ch - x - c->hc); target(c); }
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
    if (n) { e1(O_BR); over = cn; e2(0); }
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
        branch(l);
        nvt = nv; ch = h0;
        if (c) { c[i].kind = (u8)k; c[i].tag = tag; c[i].at = at; }
    }
    if (!c) return -1;
    if (n) { cb[over] = (u16)(cn >> 16); cb[over + 1] = (u16)cn; }
    if (ntr == mtr) {
        mtr = mtr ? mtr * 2 : 16;
        trs = (Try *)grow(trs, (u32)mtr * sizeof(Try));
    }
    r = ntr++; h = trs + r;
    h->from = cn; h->to = 0; h->hc = hc; h->n = (int)n; h->c = c;
    return r;
}
static void body(void)
{
    u32 op, a; u8 *in, *out, t, x, y, z, mut; int nin, nout, f; Ctl *c;
    W w; Type *ty; u32 skip;
    enter(0x02, 0, 0, cft->r, cft->nr);
    while (nct) {
        op = r8();
        if (op >= 0x45 && op <= 0xC4) {
            sig(op, &x, &y, &z);
            if (y) pop(y);
            pop(x); push(z);
            if (op < 0xBC || op > 0xBF) e1(op);
            continue;
        }
        if (op >= 0x28 && op <= 0x3E) {
            needm(); a = memarg(msz[op - 0x28]); t = mty[op - 0x28];
            if (op < 0x36) { pop(T_I32); push(t); }
            else { pop(t); pop(T_I32); }
            if (op == 0x2A || op == 0x2B || op == 0x38 || op == 0x39)
                op -= 2;                 /* f32 as i32, f64 as i64 */
            e1(op); e2(a);
            continue;
        }
        switch (op) {
        case 0x00: e1(O_TRAP); dead(); break;
        case 0x01: break;
        case 0x02: case 0x03: case 0x04:
            btype(&in, &nin, &out, &nout);
            if (op == 4) pop(T_I32);
            popn(in, nin);
            enter(op, in, nin, out, nout);
            if (op == 3 && cm->shared) e1(O_LOOP);
            if (op == 4) {
                c = ct + nct - 1; e1(O_BRZ);
                if (live && gen) c->elfix = cn + 1;
                e2(0);
            }
            break;
        case 0x1F:
            btype(&in, &nin, &out, &nout);
            popn(in, nin);
            f = trycat(ch);
            enter(op, in, nin, out, nout);
            ct[nct - 1].tr = f; break;
        case 0x08:
            a = ru(); ty = cm->ty + wgtag(cm, a); popn(ty->p, ty->np);
            e1(O_THROW); e2(a); dead(); break;
        case 0x0A: pop(T_EXN); e1(O_THREF); dead(); break;
        case 0x05:
            c = ct + nct - 1;
            if (c->op != 4) rbad("else without if");
            popn(c->out, c->nout);
            if (nvt != c->h) rbad("type mismatch");
            if (live) { e1(O_BR); target(c); }
            live = c->live; patch(c->elfix); c->elfix = 0;
            c->op = 5; c->unre = 0; ch = c->hc;
            pushn(c->in, c->nin);
            break;
        case 0x0B:
            c = ct + nct - 1;
            popn(c->out, c->nout);
            if (nvt != c->h) rbad("type mismatch");
            if (c->op == 4) {
                if (c->nin != c->nout || memcmp(c->in ? c->in : vtb,
                    c->out ? c->out : vtb, c->nin)) rbad("type mismatch");
                patch(c->elfix);
            }
            if (c->tr >= 0) trs[c->tr].to = cn;
            patch(c->fix); live = c->live; ch = c->hc;
            pushn(c->out, c->nout); nct--;
            if (!nct) e1(O_RET);
            break;
        case 0x0C:
            c = label(ru()); in = ltyp(c, &nin);
            f = nvt; a = ch;
            popn(in, nin);
            if (live) { nvt = f; ch = a; branch(c); }
            dead(); break;
        case 0x0D:
            c = label(ru()); pop(T_I32); in = ltyp(c, &nin);
            popn(in, nin); pushn(in, nin);
            if (!live || !gen) break;
            if (c != ct && ch - cells(in, nin) == c->hc) {
                e1(O_BRNZ); target(c); break;
            }
            e1(O_BRZ); skip = cn; e2(0); branch(c);
            cb[skip] = (u16)(cn >> 16); cb[skip + 1] = (u16)cn;
            break;
        case 0x0E: brtab(); break;
        case 0x0F:
            popn(cft->r, cft->nr); e1(O_RET); dead(); break;
        case 0x10:
            a = ru(); if (a >= cm->nfn) rbad("unknown function");
            call(cm->ty + cm->fty[a]); e1(O_CALL); e2(a); break;
        case 0x11:
            a = ru(); if (a >= cm->nty) rbad("unknown type");
            ty = cm->ty + a; f = ru();
            if (wttype(cm, f) != T_FUN) rbad("type mismatch");
            pop(T_I32); call(ty); e1(O_CALLI); e2(a); e1(f); break;
        case 0x12: case 0x13:
            a = ru(); f = 0;
            if (op == 0x12) {
                if (a >= cm->nfn) rbad("unknown function");
                ty = cm->ty + cm->fty[a];
            } else {
                if (a >= cm->nty) rbad("unknown type");
                ty = cm->ty + a; f = ru();
                if (wttype(cm, f) != T_FUN) rbad("type mismatch");
                pop(T_I32);
            }
            if (ty->nr != cft->nr || memcmp(ty->r, cft->r, ty->nr))
                rbad("type mismatch");
            popn(ty->p, ty->np);
            e1(op == 0x12 ? O_RCALL : O_RCALI); e2(a);
            if (op == 0x13) e1(f);
            dead(); break;
        case 0x1A:
            f = ch; popany(); if (live) eop(O_DROP, f - ch); break;
        case 0x1B:
            pop(T_I32); x = popany(); y = popany();
            if (ISREF(x) || ISREF(y)) rbad("type mismatch");
            if (x != y && x && y) rbad("type mismatch");
            if (!x) x = y;
            push(x); e1(CELLS(x) == 2 ? O_SEL2 : O_SEL1); break;
        case 0x1C:
            if (ru() != 1) rbad("invalid result arity");
            x = rvt(); pop(T_I32); pop(x); pop(x); push(x);
            e1(CELLS(x) == 2 ? O_SEL2 : O_SEL1); break;
        case 0x20: case 0x21: case 0x22:
            a = ru(); if (a >= nlt) rbad("unknown local");
            t = lt[a];
            if (op != 0x20) pop(t);
            if (op != 0x21) push(t);
            eop((op == 0x20 ? O_LG1 : op == 0x21 ? O_LS1 : O_LT1) +
                CELLS(t) - 1, lo[a]);
            break;
        case 0x23: case 0x24:
            a = ru(); t = wgtype(cm, a, &mut);
            if (op == 0x24) {
                if (!mut) rbad("global is immutable");
                pop(t);
            } else push(t);
            eop((op == 0x23 ? O_GG1 : O_GS1) + CELLS(t) - 1, a); break;
        case 0x25: case 0x26:
            a = ru(); t = wttype(cm, a);
            if (op == 0x25) { pop(T_I32); push(t); }
            else { pop(t); pop(T_I32); }
            eop(op == 0x25 ? O_TGET : O_TSET, a); break;
        case 0x3F: zero(); needm(); push(T_I32); e1(O_MSIZE); break;
        case 0x40: zero(); needm(); pop(T_I32); push(T_I32); e1(O_MGROW);
                   break;
        case 0x41:
            a = rs(); push(T_I32);
            if (a + 32768u < 65536u) { e1(O_C16); e1(a & 65535); }
            else { e1(O_C32); e2(a); }
            break;
        case 0x42: w = rs64(); push(T_I64); e1(O_C64); e2(w.h); e2(w.l);
                   break;
        case 0x43: a = rf32(); push(T_F32); e1(O_C32); e2(a); break;
        case 0x44: a = rf32(); w.h = rf32(); push(T_F64); e1(O_C64);
                   e2(w.h); e2(a); break;
        case 0xD0: a = r8(); if (!ISREF(a)) rbad("malformed reference type");
                   push((u8)a); e1(O_C16); e1(0); break;
        case 0xD1: t = popany(); if (t && !ISREF(t)) rbad("type mismatch");
                   push(T_I32); e1(O_RNUL); break;
        case 0xD2: a = ru(); if (a >= cm->nfn) rbad("unknown function");
                   if (!cm->decl[a]) rbad("undeclared function reference");
                   push(T_FUN); e1(O_RFUN); e2(a); break;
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
int wcomp(Mod *m, u32 fi, Fn *f)
{
    u32 i, n, k, at = 0, tot; u8 t; jmp_buf old;
    memcpy(&old, &rjb, sizeof old);
    if (setjmp(rjb)) { memcpy(&rjb, &old, sizeof old); return 0; }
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
    body();
    if (f) {
        f->code = (u16 *)wmem(cn * sizeof(u16));
        memcpy(f->code, cb, cn * sizeof(u16));
        f->ntr = ntr; f->tr = (Try *)wmem((u32)ntr * sizeof(Try));
        if (ntr) memcpy(f->tr, trs, (u32)ntr * sizeof(Try));
        f->ncode = cn; f->nloc = (int)at; f->maxst = chmax;
    }
    memcpy(&rjb, &old, sizeof old);
    return 1;
}
