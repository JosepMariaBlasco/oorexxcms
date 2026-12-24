/* WASM/CMS: instances */
#include <stdlib.h>
#include <string.h>
#include "wasm.h"
#include "wfile.h"
#include "wread.h"
Fn **fstore; u32 nfst; static u32 mfst;
static void regfn(Fn *f)
{
    if (nfst == mfst) {
        mfst = mfst ? mfst * 2 : 256;
        fstore = (Fn **)realloc(fstore, mfst * sizeof(Fn *));
        if (!fstore) rbad("out of memory");
    }
    fstore[nfst++] = f; f->id = nfst;
}
Fn *wfnew(Type *ty, Host h, void *ud)
{
    Fn *f = (Fn *)wmem(sizeof(Fn));
    f->ty = ty; f->host = h; f->ud = ud; regfn(f); return f;
}
int tmatch(Type *a, Type *b)
{
    return a == b || (a->np == b->np && a->nr == b->nr &&
        !memcmp(a->p, b->p, a->np) && !memcmp(a->r, b->r, a->nr));
}
void cval(Inst *in, Cex *x, cell *v)
{
    if (x->op == 0x23) { v[0] = in->gl[x->ix]->v[0];
                         v[1] = in->gl[x->ix]->v[1]; }
    else if (x->op == 0xD2) v[0] = in->fn[x->ix]->id;
    else { v[0] = x->v[0]; v[1] = x->v[1]; }
}
static Exn *exs; static u32 mexs, nexs;
/* the exceptions that nobody can name any more are free again. An
   exnref is not told from a number: a false one only keeps some */
static u8 *mark; static int nogc;    /* in globals or tables: keep */
static void see(cell c)
{
    if ((c >> 24) != 0xE7) return;
    c = (c & 0xFFFFFFu) - 1; if (c < nexs) mark[c] = 1;
}
static void exgc(void)
{
    Thr *t; cell *p; u32 i;
    mark = (u8 *)wmem(nexs);
    for (t = wthrs; t; t = t->next) {
        for (p = t->stk; p < t->sp; p++) see(*p);
        see(t->exn);
    }
    for (i = 0; i < nexs; i++)
        if (!mark[i] && exs[i].used) { free(exs[i].v); exs[i].used = 0; }
    free(mark);
}
u32 exnew(Tag *tag, cell *v)
{
    u32 i, k; int n = tag->ty->pc;
    static u32 last;
    for (k = 0; k < 2; k++) {
        for (i = 0; i < nexs; i++) {
            if (++last >= nexs) last = 0;
            if (!exs[last].used) goto got;
        }
        if (!k && nexs && !nogc) exgc();
    }
    i = nexs; mexs = nexs ? nexs * 2 : 64;
    exs = (Exn *)realloc(exs, mexs * sizeof(Exn));
    if (!exs) rbad("out of memory");
    memset(exs + i, 0, (mexs - i) * sizeof(Exn)); nexs = mexs; last = i;
got:
    exs[last].tag = tag; exs[last].used = 1;
    exs[last].v = (cell *)wmem((u32)n * sizeof(cell));
    memcpy(exs[last].v, v, (u32)n * sizeof(cell));
    return 0xE7000000u | (last + 1);
}
Exn *exget(u32 n) { return exs + (n & 0xFFFFFFu) - 1; }
static int limok(Imp *p, u32 n, u32 max)
{
    return n >= p->min && (p->max == NOMAX ||
                           (max != NOMAX && max <= p->max));
}
int wexport(Inst *in, u8 *s, u32 n, Ext *x)
{
    u32 i; Exp *e;
    for (i = 0; i < in->m->nex; i++) {
        e = in->m->ex + i;
        if (e->nam.n != n || memcmp(e->nam.s, s, n)) continue;
        memset(x, 0, sizeof *x); x->kind = e->kind;
        switch (e->kind) {
        case K_FUN: x->f = in->fn[e->ix]; break;
        case K_TAB: x->t = in->tb[e->ix]; break;
        case K_MEM: x->m = in->mm[e->ix]; break;
        case K_TAG: x->e = in->tg[e->ix]; break;
        default: x->g = in->gl[e->ix];
        }
        return 1;
    }
    return 0;
}
/* rc: 0 all right, 1 does not link, 2 traps while starting */
Inst *winst(Mod *m, Resolve res, Thr *th, int *rc)
{
    Inst *in; Ext x; Imp *p; u32 i, j, f = 0, t = 0, mm = 0, g = 0, k = 0;
    Elem *e; Data *d; cell v[2]; Fn *fn; jmp_buf old;
    *rc = 1;
    memcpy(&old, &rjb, sizeof old);
    if (setjmp(rjb)) { memcpy(&rjb, &old, sizeof old); return 0; }
    in = (Inst *)wmem(sizeof(Inst)); in->m = m;
    in->fn = (Fn **)wmem(m->nfn * sizeof(Fn *));
    in->tb = (Tab **)wmem(m->ntb * sizeof(Tab *));
    in->mm = (Mem **)wmem(m->nmm * sizeof(Mem *));
    in->gl = (Glo **)wmem(m->ngl * sizeof(Glo *));
    in->tg = (Tag **)wmem(m->ntg * sizeof(Tag *));
    for (i = 0; i < m->nim; i++) {
        p = m->im + i;
        if (!res || !res(p, &x)) rbad("unknown import");
        if (x.kind != p->kind) rbad("incompatible import type");
        switch (p->kind) {
        case K_FUN: if (!tmatch(x.f->ty, p->ty))
                        rbad("incompatible import type");
                    in->fn[f++] = x.f; break;
        case K_TAB: if (x.t->ty != p->vt || !limok(p, x.t->n, x.t->max))
                        rbad("incompatible import type");
                    in->tb[t++] = x.t; break;
        case K_TAG: if (!tmatch(x.e->ty, p->ty))
                        rbad("incompatible import type");
                    in->tg[k++] = x.e; break;
        case K_MEM: if (x.m->shared != p->shared ||
                        !limok(p, x.m->pages, x.m->max))
                        rbad("incompatible import type");
                    in->mm[mm++] = x.m; break;
        default: if (x.g->ty != p->vt || x.g->mut != p->mut)
                     rbad("incompatible import type");
                 in->gl[g++] = x.g;
        }
    }
    for (i = 0; k < m->ntg; k++, i++) {
        in->tg[k] = (Tag *)wmem(sizeof(Tag));
        in->tg[k]->ty = m->ty + m->tgt[i];
    }
    for (; f < m->nfn; f++) {
        fn = (Fn *)wmem(sizeof(Fn)); fn->ty = m->ty + m->fty[f];
        fn->in = in; fn->ix = f - m->fim; regfn(fn); in->fn[f] = fn;
    }
    for (i = 0; t < m->ntb; t++, i++)
        if (!(in->tb[t] = tnew(m->tb[i].min, m->tb[i].max, m->tb[i].ty)))
            rbad("out of memory");
    for (i = 0; mm < m->nmm; mm++, i++) {
        if (!(in->mm[mm] = mnew(m->mm[i].min, m->mm[i].max)))
            rbad("out of memory");
        in->mm[mm]->shared = m->mm[i].shared;
    }
    for (i = 0; g < m->ngl; g++, i++) {
        in->gl[g] = (Glo *)wmem(sizeof(Glo));
        in->gl[g]->ty = m->gl[i].ty; in->gl[g]->mut = m->gl[i].mut;
        cval(in, &m->gl[i].x, in->gl[g]->v);
    }
    in->eldrop = (u8 *)wmem(m->nel); in->dadrop = (u8 *)wmem(m->nda);
    in->elv = (u32 **)wmem(m->nel * sizeof(u32 *));
    for (i = 0; i < m->nel; i++) {
        e = m->el + i; in->elv[i] = (u32 *)wmem(e->n * 4);
        for (j = 0; j < e->n; j++) {
            cval(in, e->e + j, v); in->elv[i][j] = v[0];
        }
    }
    for (i = 0; i < m->ngl; i++) if (in->gl[i]->ty == T_EXN) nogc = 1;
    for (i = 0; i < m->ntb; i++) if (in->tb[i]->ty == T_EXN) nogc = 1;
    *rc = 2;
    for (i = 0; i < m->nel; i++) {
        e = m->el + i;
        if (e->mode == 1) continue;
        in->eldrop[i] = 1;
        if (e->mode == 2) continue;
        cval(in, &e->off, v);
        if (v[0] > in->tb[e->tab]->n || e->n > in->tb[e->tab]->n - v[0])
            rbad("out of bounds table access");
        memcpy(in->tb[e->tab]->e + v[0], in->elv[i], e->n * 4);
    }
    for (i = 0; i < m->nda; i++) {
        d = m->da + i;
        if (d->mode) continue;
        in->dadrop[i] = 1; cval(in, &d->off, v);
        if (!INMEM(in->mm[d->mem], v[0], d->n))
            rbad("out of bounds memory access");
        mput(in->mm[d->mem], v[0], d->d, d->n);
    }
    if (m->img && (!m->nmm || !wimage(m, in->mm[0])))
        rbad("the image of the memory is not right");
#if ('A' & 255) == 0xC1
    if (m->nmm && !wfimg(in->mm[0]))
        rbad("the image of the memory is not right");
#endif
    memcpy(&rjb, &old, sizeof old);
    if (m->start >= 0) {
        if (wcall(th, in->fn[m->start], 0, 0)) { werr = th->msg; return 0; }
    }
    *rc = 0;
    return in;
}
