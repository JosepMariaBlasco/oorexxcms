/* WASM/CMS: WASI preview 1, the console and files */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "wasm.h"
#include "wfile.h"
#define CMS (('A' & 255) == 0xC1)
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

static Fil *fof(u32 fd)                  /* a file or a directory */
{ return fd < NFIL && fils[fd].kind ? &fils[fd] : 0; }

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
    Fil *h = fof(a[0]); int e;
    (void)f;
    if (!h && a[0] != 1 && a[0] != 2) RET(E_BADF)
    if (h && (h->kind != P_FILE || !(h->fl & O_WR))) RET(E_BADF)
    NEED(a[1], a[2] * 8) NEED(a[3], 4)
    for (i = 0; i < a[2]; i++) {
        p = g32(m, a[1] + i * 8); n = g32(m, a[1] + i * 8 + 4);
        NEED(p, n)
        tot += n;
        if (h) { e = wfwrit((int)a[0], m, p, n); if (e) RET(e) continue; }
        while (n) {
            k = n > sizeof b ? sizeof b : n;
            mget(m, p, b, k); conout(b, k); p += k; n -= k;
        }
    }
    p32(m, a[3], tot);
    RET(0)
}
/* a character of the system, in UTF-8: how many bytes */
static u32 utf8(int c, u8 *b)
{
    c = toasc((u8)c); if (c < 128) { b[0] = (u8)c; return 1; }
    b[0] = (u8)(0xC0 | c >> 6); b[1] = (u8)(0x80 | (c & 63)); return 2;
}
static u32 ulen(char *s)                 /* of a string, with its end */
{ u32 n = 1; u8 b[2]; while (*s) n += CMS ? utf8(*s++, b) : (s++, 1);
  return n; }
static u32 uput(Mem *m, u32 p, char *s)  /* the next address */
{
    u8 b[2]; u32 n;
    for (; *s; s++) {
        if (CMS) n = utf8(*s, b); else { b[0] = (u8)*s; n = 1; }
        mput(m, p, b, n); p += n;
    }
    b[0] = 0; mput(m, p, b, 1); return p + 1;
}
static int fdread(Thr *t, Fn *f, cell *a)    /* a line at most */
{
    static int left = -1;                /* half of a character */
    Mem *m = mof(t); u32 i, p, n, tot = 0; int c = 0;
    u8 b[2]; Fil *h = fof(a[0]);
    (void)f;
    if (h && h->kind == P_DIR) RET(E_ISDIR)
    if (h ? !(h->fl & O_RD) : a[0] != 0) RET(E_BADF)
    NEED(a[1], a[2] * 8) NEED(a[3], 4)
    fflush(stdout);
    for (i = 0; i < a[2] && c != '\n' && c != EOF; i++) {
        p = g32(m, a[1] + i * 8); n = g32(m, a[1] + i * 8 + 4);
        NEED(p, n)
        if (h) { tot += wfread((int)a[0], m, p, n); continue; }
        while (n) {
            if (left >= 0) { b[0] = (u8)left; left = -1; }
            else {
                c = wgetc(); if (c == EOF) break;
                if (c == '\n') b[0] = 10;
                else if (!CMS) b[0] = (u8)c;
                else if (utf8(c, b) == 2) left = b[1];
            }
            mput(m, p, b, 1); p++; n--; tot++;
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
    for (i = 0; i < wargc; i++) n += ulen(wargv[i]);
    p32(m, a[0], (u32)wargc); p32(m, a[1], n);
    RET(0)
}
static int argsget(Thr *t, Fn *f, cell *a)
{
    Mem *m = mof(t); u32 p = a[1], v = a[0]; int i; char *s;
    (void)f; NEED(v, (u32)wargc * 4)
    for (i = 0; i < wargc; i++) {
        s = wargv[i]; NEED(p, ulen(s))
        p32(m, v, p); v += 4; p = uput(m, p, s);
    }
    RET(0)
}
/* REXX_PATH: what GLOBALV has, if anything (wglobv) */
static char rexxp[320] = "REXX_PATH=";
static char *env[] = { "PWD=/", "HOME=/", "PATH=/", 0, 0 };
void wenvir(void)
{ if (wglobv(rexxp + 10, 300) > 0) env[3] = rexxp; }
static int envsz(Thr *t, Fn *f, cell *a)
{
    Mem *m = mof(t); u32 n = 0, i;
    (void)f; NEED(a[0], 4) NEED(a[1], 4)
    for (i = 0; env[i]; i++) n += (u32)strlen(env[i]) + 1;
    p32(m, a[0], i); p32(m, a[1], n);
    RET(0)
}
static int envget(Thr *t, Fn *f, cell *a)
{
    Mem *m = mof(t); u32 i, p = a[1]; char *s; u8 b;
    (void)f;
    for (i = 0; env[i]; i++) {
        NEED(a[0] + i * 4, 4) NEED(p, (u32)strlen(env[i]) + 1)
        p32(m, a[0] + i * 4, p);
        for (s = env[i]; *s; s++) { b = (u8)toasc((u8)*s);
                                    mput(m, p++, &b, 1); }
        b = 0; mput(m, p++, &b, 1);
    }
    RET(0)
}
static int pexit(Thr *t, Fn *f, cell *a)
{ (void)t; (void)f; wexit = (int)a[0]; return R_EXIT; }
static int fdstat(Thr *t, Fn *f, cell *a)
{
    Mem *m = mof(t); u8 b[24]; Fil *h = fof(a[0]);
    (void)f;
    if (a[0] > 2 && !h) RET(E_BADF)
    NEED(a[1], 24)
    memset(b, 0, 24); b[0] = 2;          /* a character device */
    b[8] = a[0] ? 0x40 : 0x02;           /* the right to write, or read */
    if (h) {
        b[0] = h->kind == P_DIR ? 3 : 4; b[2] = h->fl & O_APP ? 1 : 0;
        memset(b + 8, 0xFF, 16); b[11] = b[19] = 0x1F;
        memset(b + 12, 0, 4); memset(b + 20, 0, 4);
        if (h->kind == P_FILE && !(h->fl & O_RD)) b[8] &= ~0x02;
        if (h->kind == P_FILE && !(h->fl & O_WR)) b[8] &= ~0x40;
    }
    mput(m, a[1], b, 24);
    RET(0)
}
static int fdsetf(Thr *t, Fn *f, cell *a)
{
    Fil *h = fof(a[0]);
    (void)t; (void)f;
    if (!h) RET(a[0] > 2 ? E_BADF : 0)
    h->fl = (h->fl & ~O_APP) | (a[1] & 1 ? O_APP : 0);
    RET(0)
}
/* i64 in cells: the high half first */
static int fdseek(Thr *t, Fn *f, cell *a)
{
    Mem *m = mof(t); Fil *h = fof(a[0]); W b, x;
    (void)f;
    if (!h) RET(a[0] > 2 ? E_BADF : E_SPIPE)
    if (h->kind == P_DIR) RET(E_BADF)
    NEED(a[4], 8)
    if (a[3] > 2) RET(E_INVAL)
    b = mk64(0, a[3] == 0 ? 0 : a[3] == 1 ? h->pos : h->d->len);
    x = add64(b, mk64(a[1], a[2]));
    if (x.h & 0x80000000u) RET(E_INVAL)
    if (x.h) RET(E_FBIG)
    h->pos = x.l; p32(m, a[4], x.l); p32(m, a[4] + 4, 0);
    RET(0)
}
static int fdclose(Thr *t, Fn *f, cell *a)
{
    (void)t; (void)f;
    if (a[0] < 3 && !fof(a[0])) RET(0)
    if (a[0] == 3 || !fof(a[0])) RET(E_BADF)
    RET((u32)wfclos((int)a[0]))
}
/* what freopen wants: TO is now the file of FROM. 0, 1 and 2 can be files */
static int fdrenum(Thr *t, Fn *f, cell *a)
{
    int e = 0;
    (void)t; (void)f;
    if (a[0] < 4 || a[1] == 3 || !fof(a[0])) RET(E_BADF)
    if (a[1] > 3 && !fof(a[1])) RET(E_BADF)
    if (a[0] == a[1]) RET(0)
    if (fof(a[1])) e = wfclos((int)a[1]);
    fils[a[1]] = fils[a[0]]; memset(&fils[a[0]], 0, sizeof(Fil));
    RET((u32)e)
}
static int prestat(Thr *t, Fn *f, cell *a)
{
    Mem *m = mof(t);
    (void)f;
    if (a[0] != 3) RET(E_BADF)
    NEED(a[1], 8)
    p32(m, a[1], 0); p32(m, a[1] + 4, 1);
    RET(0)
}
static int prename(Thr *t, Fn *f, cell *a)
{
    Mem *m = mof(t); u8 b = 0x2F;
    (void)f;
    if (a[0] != 3) RET(E_BADF)
    if (!a[2]) RET(E_LONG)
    NEED(a[1], 1)
    mput(m, a[1], &b, 1);
    RET(0)
}
/* the path at P, from the directory FD: as wpath. -1000: a trap */
static int path(Thr *t, u32 fd, u32 p, u32 n, char *id)
{
    Mem *m = mof(t); Fil *h = fof(fd); u8 b[256]; int r;
    if (!h) return -E_BADF;
    if (h->kind != P_DIR) return -E_NOTDIR;
    if (!INMEM(m, p, n)) {
        t->msg = "WASI: address out of bounds"; return -1000;
    }
    if (n > sizeof b) return -E_LONG;
    mget(m, p, b, n);
    r = wpath(b, n, id);
    if (r > 0 && id[16] == '*' && h->disk != '*') {
        id[16] = h->disk; id[17] = ' ';
    }
    return r;
}
#define PATH(r, fd, p, n, id) \
    { r = path(t, fd, p, n, id); if (r == -1000) return R_TRAP; }
static u32 inode(char *id)
{
    u32 h = 5381; int i;
    for (i = 0; i < 17; i++) h = h * 33 + (u8)id[i];
    return h ? h : 1;
}
static void pstat(Mem *m, u32 a, int kind, char *id, u32 len, u32 mt)
{
    u8 b[64]; W ns; int i;
    memset(b, 0, 64); mput(m, a, b, 64);
    p32(m, a, 1); p32(m, a + 8, inode(id));
    b[0] = kind == P_DIR ? 3 : kind == P_FILE ? 4 : 2;
    mput(m, a + 16, b, 1);
    p32(m, a + 24, 1); p32(m, a + 32, len);
    ns = m32u(mt, 1000000000u);
    for (i = 40; i < 64; i += 8) {
        p32(m, a + (u32)i, ns.l); p32(m, a + (u32)i + 4, ns.h);
    }
}
static int fdfst(Thr *t, Fn *f, cell *a)
{
    Mem *m = mof(t); Fil *h = fof(a[0]); char id[19];
    (void)f;
    if (a[0] > 2 && !h) RET(E_BADF)
    NEED(a[1], 64)
    memset(id, ' ', 19);
    if (h && h->kind == P_FILE)
        pstat(m, a[1], P_FILE, h->d->id, h->d->len, h->d->mtime);
    else { id[16] = h ? h->disk : (char)a[0];
           pstat(m, a[1], h ? P_DIR : 0, id, 0, 0); }
    RET(0)
}
static int pafst(Thr *t, Fn *f, cell *a) /* fd, flags, path, n, address */
{
    Mem *m = mof(t); char id[19]; int r; u32 len = 0, mt = 0;
    (void)f; NEED(a[4], 64)
    PATH(r, a[0], a[2], a[3], id)
    if (r == -E_INVAL || r == -E_LONG) RET(E_NOENT)
    if (r < 0) RET((u32)-r)
    if (r == P_FILE) {
        int e = wfstat(id, &len, &mt); if (e) RET((u32)e)
    }
    pstat(m, a[4], r, id, len, mt);
    RET(0)
}
/* fd, flags, path, n, oflags, rights (2), more rights (2), fdflags, r */
static int paopen(Thr *t, Fn *f, cell *a)
{
    Mem *m = mof(t); char id[19]; int r, e, fd, fl; u32 of = a[4];
    (void)f; NEED(a[10], 4)
    PATH(r, a[0], a[2], a[3], id)
    if ((r == -E_INVAL || r == -E_LONG) && !(of & O_CRE)) RET(E_NOENT)
    if (r < 0) RET((u32)-r)
    if (r == P_DIR) {
        if (of & (O_CRE | O_TRU) || a[6] & 0x40) RET(E_ISDIR)
        for (fd = 4; fd < NFIL && fils[fd].kind; fd++) ;
        if (fd == NFIL) RET(E_MFILE)
        fils[fd].kind = P_DIR; fils[fd].disk = id[16];
        fils[fd].d = 0; fils[fd].fl = 0;
    } else {
        if (of & 2) {                    /* it had to be a directory */
            u32 x, y; e = wfstat(id, &x, &y);
            RET(e ? (u32)e : E_NOTDIR)
        }
        fl = (int)(of & 13) | (a[9] & 1 ? O_APP : 0) |
             (a[6] & 2 ? O_RD : 0) | (a[6] & 0x40 ? O_WR : 0);
        e = wfopen(id, fl, &fd); if (e) RET((u32)e)
    }
    p32(m, a[10], (u32)fd);
    RET(0)
}
static int paunl(Thr *t, Fn *f, cell *a)
{
    char id[19]; int r;
    (void)f;
    PATH(r, a[0], a[1], a[2], id)
    if (r == -E_INVAL || r == -E_LONG) RET(E_NOENT)
    if (r < 0) RET((u32)-r)
    RET(r == P_DIR ? E_ISDIR : (u32)wfunln(id))
}
static int paren(Thr *t, Fn *f, cell *a) /* fd, old, n, fd, new, n */
{
    char x[19], y[19]; int r;
    (void)f;
    PATH(r, a[0], a[1], a[2], x)
    if (r == -E_INVAL || r == -E_LONG) RET(E_NOENT)
    if (r < 0) RET((u32)-r)
    if (r == P_DIR) RET(E_NOTSUP)
    PATH(r, a[3], a[4], a[5], y)
    if (r < 0) RET((u32)-r)
    if (r == P_DIR) RET(E_ISDIR)
    RET((u32)wfren(x, y))
}
static int palink(Thr *t, Fn *f, cell *a)    /* there are no links */
{
    char id[19]; int r; u32 x, y;
    (void)f;
    PATH(r, a[0], a[1], a[2], id)
    if (r == -E_INVAL || r == -E_LONG) RET(E_NOENT)
    if (r < 0) RET((u32)-r)
    if (r == P_FILE && (r = wfstat(id, &x, &y)) != 0) RET((u32)r)
    RET(E_INVAL)
}
/* fd, buffer, its length, where it goes on (2), how much is used. The
   last one may be cut: the program asks again */
static int readdr(Thr *t, Fn *f, cell *a)
{
    Mem *m = mof(t); Fil *h = fof(a[0]); u32 i, n, k, at = 0; int e, j, c;
    u8 b[42]; char *id;
    (void)f;
    if (!h) RET(E_BADF)
    if (h->kind != P_DIR) RET(E_NOTDIR)
    NEED(a[1], a[2]) NEED(a[5], 4)
    if (!h->ls || (!a[3] && !a[4])) {
        e = wflist((int)a[0]); if (e) RET((u32)e)
    }
    for (i = a[3] ? h->nls : a[4]; i < h->nls && at < a[2]; i++) {
        id = h->ls + i * LSZ; memset(b, 0, 24); n = 24;
        if (id[0] == ' ') { b[n++] = (u8)toasc((u8)id[16]) | 32; }
        else for (j = 0, e = wispth(id); j < 16; j++) {
            if (j == 8) b[n++] = e ? 0x2E : 0x20;    /* hello.rex, or */
            c = toasc((u8)id[j]); if (c == 32) continue;  /* Hello REX */
            b[n++] = (u8)(e && c > 64 && c < 91 ? c + 32 : c);
        }
        k = i + 1;
        b[0] = (u8)k; b[1] = (u8)(k >> 8); b[2] = (u8)(k >> 16);
        b[16] = (u8)(n - 24); b[20] = id[0] == ' ' ? 3 : 4;
        k = inode(id);
        for (j = 8; j < 12; j++, k >>= 8) b[j] = (u8)k;
        if (n > a[2] - at) n = a[2] - at;
        mput(m, a[1] + at, b, n); at += n;
    }
    p32(m, a[5], at);
    RET(0)
}
/* directories are disks: none is made or removed, but why not is said */
static int padir(Thr *t, Fn *f, cell *a, int rm)
{
    char id[19]; int r; u32 x, y;
    (void)f;
    PATH(r, a[0], a[1], a[2], id)
    if (r == -E_INVAL || r == -E_LONG) RET(rm ? E_NOENT : E_NOTSUP)
    if (r < 0) RET((u32)-r)
    if (r == P_FILE && (r = wfstat(id, &x, &y)) != 0)
        RET(r == E_NOENT && !rm ? E_NOTSUP : (u32)r)
    if (rm) RET(r == P_DIR ? E_NOTSUP : E_NOTDIR)
    RET(E_EXIST)
}
static int pamkd(Thr *t, Fn *f, cell *a) { return padir(t, f, a, 0); }
static int parmd(Thr *t, Fn *f, cell *a) { return padir(t, f, a, 1); }
static int notsup(Thr *t, Fn *f, cell *a)
{ (void)t; (void)f; RET(E_NOTSUP) }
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
        if (b[0]) {                      /* a file or the terminal: ready */
            memset(b + 8, 0, 24); b[10] = b[0]; b[16] = 1;
            mget(m, p, b, 8);
            mput(m, a[1], b, 32); p32(m, a[3], 1); RET(0)
        }
        w.l = g32(m, p + 24); w.h = g32(m, p + 28);
        if (g32(m, p + 40) & 1) {        /* an hour, not a time */
            W n = wnow(); w = LTU(n, w) ? sub64(w, n) : mk64(0, 0);
        }
        if (!any || LTU(w, best)) { best = w; any = 1;
            memset(b, 0, 32); mget(m, p, b, 8); }
    }
    if (!any) RET(E_NOSYS)
    mput(m, a[1], b, 32); p32(m, a[3], 1);
    a[0] = 0;
    { static cell none; return wwait(t, 0, 0, best, &none); }
}
static int nosys(Thr *t, Fn *f, cell *a) { (void)t; (void)f; RET(E_NOSYS) }
static struct { char *n; Host h; } tab[] = {
    { "fd_write", fdwrite }, { "fd_read", fdread },
    { "args_sizes_get", argssz }, { "args_get", argsget },
    { "environ_sizes_get", envsz }, { "environ_get", envget },
    { "proc_exit", pexit }, { "fd_fdstat_get", fdstat },
    { "fd_seek", fdseek }, { "fd_close", fdclose },
    { "fd_renumber", fdrenum },
    { "fd_prestat_get", prestat }, { "fd_prestat_dir_name", prename },
    { "fd_fdstat_set_flags", fdsetf }, { "fd_filestat_get", fdfst },
    { "path_filestat_get", pafst }, { "path_open", paopen },
    { "path_unlink_file", paunl }, { "path_rename", paren },
    { "path_readlink", palink }, { "fd_readdir", readdr },
    { "path_create_directory", pamkd }, { "path_symlink", notsup },
    { "path_remove_directory", parmd },
    { "path_filestat_set_times", notsup }, { "clock_time_get", clockt },
    { "random_get", randget }, { "sched_yield", yield },
    { "poll_oneoff", poll }, { 0, nosys } };
static int spawn(Thr *t, Fn *f, cell *a)
{ (void)f; a[0] = (u32)wspawn(t, t->fr[t->nf - 1].f->in, a[0]);
  return R_OK; }
int wasires(Imp *im, Ext *x)
{
    int i;
    fils[3].kind = P_DIR; fils[3].disk = '*';    /* it is always open */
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
    if (wcmres(im, x)) return 1;
    if (im->kind != K_FUN ||
        !sameas(im->mod.s, im->mod.n, "wasi_snapshot_preview1")) return 0;
    for (i = 0; tab[i].n && !sameas(im->nam.s, im->nam.n, tab[i].n); i++) ;
    if (!tab[i].n && im->ty->rc != 1) return 0;
    memset(x, 0, sizeof *x); x->kind = K_FUN;
    x->f = wfnew(im->ty, tab[i].h, 0);
    return 1;
}
