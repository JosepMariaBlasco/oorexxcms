/* WASM/CMS: WASI preview 1, what a program of the console needs */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "wasm.h"
#define EBADF 8
#define EINVAL 28
#define ENOSYS 52
#define ESPIPE 70
int wargc, wexit; char **wargv;
static u32 seed;
static Mem *mof(Thr *t) { return t->fr[t->nf - 1].f->in->mm[0]; }
static u32 g32(Mem *m, u32 a)
{ u8 b[4]; mget(m, a, b, 4);
  return b[0] | (u32)b[1] << 8 | (u32)b[2] << 16 | (u32)b[3] << 24; }
static void p32(Mem *m, u32 a, u32 v)
{ u8 b[4]; b[0] = (u8)v; b[1] = (u8)(v >> 8); b[2] = (u8)(v >> 16);
  b[3] = (u8)(v >> 24); mput(m, a, b, 4); }
#define NEED(a, n) if (!INMEM(m, a, n)) { \
    t->msg = "WASI: address out of bounds"; return R_TRAP; }
#define RET(e) { a[0] = (e); return R_OK; }

/* UTF-8 to the console: what is in Latin-1, as it is; the rest, a dot */
static int umore; static u32 uval;
static void conout(u8 *s, u32 n)
{
    u32 c;
    while (n--) {
        c = *s++;
        if (c >= 0xC0) { umore = c < 0xE0 ? 1 : c < 0xF0 ? 2 : 3;
                         uval = c & (0x3F >> umore); continue; }
        if (c >= 0x80 && umore) {
            uval = (uval << 6) | (c & 63);
            if (--umore) continue;
            if (uval > 255) { putchar('.'); continue; }
            if (toloc(0x41) == 0x41) {   /* an ASCII host: UTF-8 again */
                putchar(0xC0 | (int)(uval >> 6));
                putchar(0x80 | (int)(uval & 63)); continue;
            }
            c = uval;
        }
        if (c == 10) putchar('\n');
        else if (c != 13) putchar(toloc((int)c));
    }
}
static int fdwrite(Thr *t, Fn *f, cell *a)
{
    Mem *m = mof(t); u32 i, p, n, k, tot = 0; u8 b[256];
    (void)f;
    if (a[0] != 1 && a[0] != 2) RET(EBADF)
    NEED(a[1], a[2] * 8) NEED(a[3], 4)
    for (i = 0; i < a[2]; i++) {
        p = g32(m, a[1] + i * 8); n = g32(m, a[1] + i * 8 + 4);
        NEED(p, n)
        tot += n;
        while (n) {
            k = n > sizeof b ? sizeof b : n;
            mget(m, p, b, k); conout(b, k); p += k; n -= k;
        }
    }
    p32(m, a[3], tot);
    RET(0)
}
static int fdread(Thr *t, Fn *f, cell *a)    /* a line at most */
{
    Mem *m = mof(t); u32 i, p, n, tot = 0; int c = 0; u8 b;
    (void)f;
    if (a[0]) RET(EBADF)
    NEED(a[1], a[2] * 8) NEED(a[3], 4)
    fflush(stdout);
    for (i = 0; i < a[2] && c != '\n' && c != EOF; i++) {
        p = g32(m, a[1] + i * 8); n = g32(m, a[1] + i * 8 + 4);
        NEED(p, n)
        while (n) {
            c = getchar(); if (c == EOF) break;
            b = (u8)(c == '\n' ? 10 : toasc(c));
            mput(m, p, &b, 1); p++; n--; tot++;
            if (c == '\n') break;
        }
    }
    p32(m, a[3], tot);
    RET(0)
}
static int argssz(Thr *t, Fn *f, cell *a)
{
    Mem *m = mof(t); u32 n = 0; int i;
    (void)f; NEED(a[0], 4) NEED(a[1], 4)
    for (i = 0; i < wargc; i++) n += (u32)strlen(wargv[i]) + 1;
    p32(m, a[0], (u32)wargc); p32(m, a[1], n);
    RET(0)
}
static int argsget(Thr *t, Fn *f, cell *a)
{
    Mem *m = mof(t); u32 p = a[1], v = a[0]; int i; char *s; u8 b;
    (void)f; NEED(v, (u32)wargc * 4)
    for (i = 0; i < wargc; i++) {
        s = wargv[i]; NEED(p, (u32)strlen(s) + 1)
        p32(m, v, p); v += 4;
        for (; *s; s++) { b = (u8)toasc((u8)*s); mput(m, p++, &b, 1); }
        b = 0; mput(m, p++, &b, 1);
    }
    RET(0)
}
static int envsz(Thr *t, Fn *f, cell *a)
{
    Mem *m = mof(t);
    (void)f; NEED(a[0], 4) NEED(a[1], 4)
    p32(m, a[0], 0); p32(m, a[1], 0);
    RET(0)
}
static int envget(Thr *t, Fn *f, cell *a) { (void)t; (void)f; RET(0) }
static int pexit(Thr *t, Fn *f, cell *a)
{ (void)t; (void)f; wexit = (int)a[0]; return R_EXIT; }
static int fdstat(Thr *t, Fn *f, cell *a)
{
    Mem *m = mof(t); u8 b[24];
    (void)f;
    if (a[0] > 2) RET(EBADF)
    NEED(a[1], 24)
    memset(b, 0, 24); b[0] = 2;          /* a character device */
    b[8] = a[0] ? 0x40 : 0x02;           /* the right to write, or read */
    mput(m, a[1], b, 24);
    RET(0)
}
static int fdseek(Thr *t, Fn *f, cell *a)
{ (void)t; (void)f; RET(a[0] > 2 ? EBADF : ESPIPE) }
static int fdclose(Thr *t, Fn *f, cell *a)
{ (void)t; (void)f; RET(a[0] > 2 ? EBADF : 0) }
static int prestat(Thr *t, Fn *f, cell *a) { (void)t; (void)f; RET(EBADF) }
static int clockt(Thr *t, Fn *f, cell *a)
{
    Mem *m = mof(t); W x;                /* id, precision (2), address */
    (void)f; NEED(a[3], 8)
    x = wnow();
    p32(m, a[3], x.l); p32(m, a[3] + 4, x.h);
    RET(0)
}
static int randget(Thr *t, Fn *f, cell *a)   /* not for secrets */
{
    Mem *m = mof(t); u32 i; u8 b;
    (void)f; NEED(a[0], a[1])
    if (!seed) seed = (u32)time(0) | 1;
    for (i = 0; i < a[1]; i++) {
        seed ^= seed << 13; seed ^= seed >> 17; seed ^= seed << 5;
        b = (u8)(seed >> 24); mput(m, a[0] + i, &b, 1);
    }
    RET(0)
}
static int yield(Thr *t, Fn *f, cell *a)
{ (void)f; t->quant = 0; RET(0) }
static int poll(Thr *t, Fn *f, cell *a)  /* clocks: the first to come */
{
    Mem *m = mof(t); u32 i, p; W w, best; u8 b[32]; int any = 0;
    (void)f; NEED(a[0], a[2] * 48) NEED(a[1], a[2] * 32) NEED(a[3], 4)
    best = mk64(0, 0);
    for (i = 0; i < a[2]; i++) {
        p = a[0] + i * 48; mget(m, p + 8, b, 1);
        if (b[0]) continue;
        w.l = g32(m, p + 24); w.h = g32(m, p + 28);
        if (g32(m, p + 40) & 1) {        /* an hour, not a time */
            W n = wnow(); w = LTU(n, w) ? sub64(w, n) : mk64(0, 0);
        }
        if (!any || LTU(w, best)) { best = w; any = 1;
            memset(b, 0, 32); mget(m, p, b, 8); }
    }
    if (!any) RET(ENOSYS)
    mput(m, a[1], b, 32); p32(m, a[3], 1);
    a[0] = 0;
    { static cell none; return wwait(t, 0, 0, best, &none); }
}
static int nosys(Thr *t, Fn *f, cell *a) { (void)t; (void)f; RET(ENOSYS) }
static struct { char *n; Host h; } tab[] = {
    { "fd_write", fdwrite }, { "fd_read", fdread },
    { "args_sizes_get", argssz }, { "args_get", argsget },
    { "environ_sizes_get", envsz }, { "environ_get", envget },
    { "proc_exit", pexit }, { "fd_fdstat_get", fdstat },
    { "fd_seek", fdseek }, { "fd_close", fdclose },
    { "fd_prestat_get", prestat }, { "clock_time_get", clockt },
    { "random_get", randget }, { "sched_yield", yield },
    { "poll_oneoff", poll }, { 0, nosys } };
static int spawn(Thr *t, Fn *f, cell *a)
{ (void)f; a[0] = (u32)wspawn(t, t->fr[t->nf - 1].f->in, a[0]);
  return R_OK; }
int wasires(Imp *im, Ext *x)
{
    int i;
    if (im->kind == K_MEM) {             /* env.memory, of the threads */
        memset(x, 0, sizeof *x); x->kind = K_MEM;
        x->m = mnew(im->min, im->max);
        if (x->m) x->m->shared = im->shared;
        return x->m != 0;
    }
    if (im->kind == K_FUN && sameas(im->mod.s, im->mod.n, "wasi") &&
        sameas(im->nam.s, im->nam.n, "thread-spawn")) {
        memset(x, 0, sizeof *x); x->kind = K_FUN;
        x->f = wfnew(im->ty, spawn, 0); return 1;
    }
    if (im->kind != K_FUN ||
        !sameas(im->mod.s, im->mod.n, "wasi_snapshot_preview1")) return 0;
    for (i = 0; tab[i].n && !sameas(im->nam.s, im->nam.n, tab[i].n); i++) ;
    if (!tab[i].n && im->ty->rc != 1) return 0;
    memset(x, 0, sizeof *x); x->kind = K_FUN;
    x->f = wfnew(im->ty, tab[i].h, 0);
    return 1;
}
