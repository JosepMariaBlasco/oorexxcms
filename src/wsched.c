/* WASM/CMS: pseudo-threads. Each one runs until its turn ends, it
   waits or it finishes; then, the next */
#include <stdlib.h>
#include <string.h>
#include "wasm.h"
#include "wfile.h"
#if ('A' & 255) == 0xC1
#include <stdio.h>
#include <cmssys.h>
#else
#include <sys/time.h>
#endif
#define TURN 2000                        /* loops */
#define TCELLS 32768u
#define TFRAMES 3000
#define NEVER 0xFFFFFFFFu
Thr *wthrs; static u32 lasttid;
W wnow(void)
{
    u32 s, us;
#if ('A' & 255) == 0xC1
    static u32 off; static int got;      /* bit 51: a microsecond */
    W c, r;
    s = (u32)CMSclock(&c);
    c = divu64(shr64(c, 12), mk64(0, 1000000u), &r); us = r.l;
    /* its seconds do not change when these do: only the hour of the place
       is taken from them, in quarters */
    if (!got) {                          /* from 1900 to 1970, and a day */
        off = (s + 2208988800u + 86400 - c.l + 450) / 900 * 900;
        off -= 2208988800u + 86400; got = 1;
    }
    s = c.l + off;
#else
    struct timeval v;
    gettimeofday(&v, 0); s = (u32)v.tv_sec; us = (u32)v.tv_usec;
#endif
    return add64(m32u(s, 1000000000u), mk64(0, us * 1000));
}
int wwait(Thr *t, Mem *m, u32 a, W ns, cell *r)
{
    if (ns.h & 0x80000000u) t->until = mk64(NEVER, NEVER);
    else { t->until = add64(wnow(), ns);
           if (LTU(t->until, ns)) t->until = mk64(NEVER, NEVER); }
    t->waits = 1; t->wm = m; t->wa = a; t->wr = r;
    return R_BLOCK;
}
u32 wnotify(Mem *m, u32 a, u32 n)
{
    Thr *t; u32 k = 0, best; Thr *b;
    while (k < n) {                      /* the first to come, first */
        b = 0; best = 0;
        for (t = wthrs; t; t = t->next)
            if (t->waits && t->wm == m && t->wa == a &&
                (!b || t->tid < best)) { b = t; best = t->tid; }
        if (!b) break;
        b->waits = 0; *b->wr = 0; k++;
    }
    return k;
}
/* what a thread that ended leaves is for the next one: KEEP of them. And on
   VM/370 a malloc that cannot does not come back: look first */
#define KEEP 2
static Thr *kept[KEEP]; static int nkept;
static Thr *thread(void)
{
    Thr *t; cell *k; Frame *f;
    if (!nkept) {
#if ('A' & 255) == 0xC1
        if (!wnewcm() && !whas(TCELLS * sizeof(cell) +
            TFRAMES * sizeof(Frame) + 0x10000u)) return 0;
#endif
        return wthr(TCELLS, TFRAMES);
    }
    t = kept[--nkept]; k = t->stk; f = t->fr;
    memset(t, 0, sizeof *t); memset(k, 0, TCELLS * sizeof(cell));
    memset(f, 0, TFRAMES * sizeof(Frame));
    t->stk = t->sp = k; t->lim = k + TCELLS; t->fr = f; t->maxf = TFRAMES;
    t->next = wthrs; wthrs = t;
    return t;
}
int wspawn(Thr *o, Inst *in, u32 arg)    /* the thread's number, or -1 */
{
    Thr *t; Ext x; Mod *m = in->m; u32 i; cell a[2];
    (void)o;
    for (i = 0; i < m->nex; i++)
        if (sameas(m->ex[i].nam.s, m->ex[i].nam.n, "wasi_thread_start"))
            break;
    if (i == m->nex) return -1;
    wexport(in, m->ex[i].nam.s, m->ex[i].nam.n, &x);
    if (x.kind != K_FUN || x.f->ty->pc != 2) return -1;
    t = thread(); if (!t) return -1;
    t->tid = ++lasttid; t->root = in;
    t->gl = (Glo **)wmem(m->ngl * sizeof(Glo *));
    for (i = 0; i < m->gim; i++) t->gl[i] = in->gl[i];
    for (; i < m->ngl; i++) {            /* a copy, from the beginning */
        t->gl[i] = (Glo *)wmem(sizeof(Glo)); *t->gl[i] = *in->gl[i];
        cval(in, &m->gl[i - m->gim].x, t->gl[i]->v);
    }
    if (m->start >= 0 && wcall(t, in->fn[m->start], 0, 0)) return -1;
    a[0] = t->tid; a[1] = arg;
    if (wenter(t, x.f, a)) return -1;
    return (int)t->tid;
}
static void finish(Thr *t)
{
    Thr **p; u32 i;
    for (p = &wthrs; *p && *p != t; p = &(*p)->next) ;
    if (*p) *p = t->next;
    if (t->gl) {
        for (i = t->root->m->gim; i < t->root->m->ngl; i++) free(t->gl[i]);
        free(t->gl);
    }
    if (nkept < KEEP) { kept[nkept++] = t; return; }
    free(t->stk); free(t->fr); free(t);
}
/* MAIN has been entered: until it finishes, or something serious */
int wsched(Thr *main)
{
    Thr *t, *nx; int rc, ran, timed; W now;
    for (;;) {
        ran = timed = 0;
        for (t = wthrs; t; t = nx) {
            nx = t->next;
            if (!t->nf) continue;
            if (t->waits) {
                if (t->until.h == NEVER) continue;
                timed = 1; now = wnow();
                if (LTU(now, t->until)) continue;
                t->waits = 0; *t->wr = 2;
            }
            ran = 1; t->quant = TURN;
            rc = wrun(t, 0);
            nx = t->next;                /* others may have been born */
            if (rc == R_YIELD || rc == R_BLOCK) continue;
            if (rc == R_OK && t != main) { finish(t); continue; }
            if (rc && t != main) main->msg = t->msg;
            return rc;
        }
        if (!ran && !timed) { main->msg = "deadlock"; return R_TRAP; }
    }
}
