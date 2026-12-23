/* WASM/CMS: decoding a module */
#include <stdlib.h>
#include <string.h>
#include <setjmp.h>
#include "wasm.h"
#include "wread.h"
char *werr;
jmp_buf rjb;
u8 *rp, *re;
void rbad(char *s) { werr = s; longjmp(rjb, 1); }
void *wmem(u32 n)
{ void *p = calloc(n ? n : 1, 1); if (!p) rbad("out of memory"); return p; }
u32 r8(void)
{ if (rp >= re) rbad("unexpected end"); return *rp++; }
u32 ru(void)
{
    u32 v = 0, b; int s = 0;
    for (;;) {
        b = r8();
        if (s == 28 && (b & 0xF0))
            rbad(b & 0x80 ? "integer representation too long"
                          : "integer too large");
        v |= (b & 127) << s; s += 7;
        if (!(b & 128)) return v;
    }
}
u32 rs(void)
{
    u32 v = 0, b; int s = 0;
    for (;;) {
        b = r8();
        if (s == 28) {
            if (b & 0x80) rbad("integer representation too long");
            if ((b & 0x78) != 0 && (b & 0x78) != 0x78)
                rbad("integer too large");
        }
        v |= (b & 127) << s; s += 7;
        if (!(b & 128)) break;
    }
    if (s < 32 && (b & 64)) v |= 0xFFFFFFFFu << s;
    return v;
}
W rs64(void)
{
    W v; u32 b; int s = 0;
    v.h = v.l = 0;
    for (;;) {
        b = r8();
        if (s == 63) {
            if (b & 0x80) rbad("integer representation too long");
            if (b != 0 && b != 0x7F) rbad("integer too large");
        }
        if (s < 32) v.l |= (b & 127) << s;
        if (s > 25) v.h |= s < 32 ? (b & 127) >> (32 - s)
                                  : (b & 127) << (s - 32);
        s += 7;
        if (!(b & 128)) break;
    }
    if (s < 64 && (b & 64)) {
        if (s < 32) { v.h = 0xFFFFFFFFu; v.l |= 0xFFFFFFFFu << s; }
        else v.h |= 0xFFFFFFFFu << (s - 32);
    }
    return v;
}
u32 rf32(void)
{ u32 v = r8(); v |= r8() << 8; v |= r8() << 16; return v | r8() << 24; }
u8 rvt(void)
{
    u32 t = r8();
    if ((t >= T_F64 && t <= T_I32) || ISREF(t)) return (u8)t;
    rbad(t == 0x7B ? "v128 is not supported" : "malformed value type");
    return 0;
}
static u8 rrt(void)
{
    u32 t = r8();
    if (!ISREF(t)) rbad("malformed reference type");
    return (u8)t;
}
static int utf8(u8 *p, u32 n)
{
    u8 *e = p + n; u32 c, k, lo;
    while (p < e) {
        c = *p++;
        if (c < 0x80) continue;
        if (c < 0xC2 || c > 0xF4) return 0;
        k = c < 0xE0 ? 1 : c < 0xF0 ? 2 : 3;
        if ((u32)(e - p) < k) return 0;
        lo = p[0];
        if (c == 0xE0 && lo < 0xA0) return 0;
        if (c == 0xED && lo > 0x9F) return 0;
        if (c == 0xF0 && lo < 0x90) return 0;
        if (c == 0xF4 && lo > 0x8F) return 0;
        while (k--) if ((*p++ & 0xC0) != 0x80) return 0;
    }
    return 1;
}
static Str rstr(void)
{
    Str s; s.n = ru();
    if (s.n > (u32)(re - rp)) rbad("unexpected end");
    s.s = rp; rp += s.n;
    if (!utf8(s.s, s.n)) rbad("malformed UTF-8 encoding");
    return s;
}
static u32 rcnt(void)                    /* a count: one byte each */
{
    u32 n = ru();
    if (n > (u32)(re - rp)) rbad("unexpected end");
    return n;
}
static int rlim(u32 *lo, u32 *hi, u32 cap, char *msg, int shok)
{
    u32 f = r8();
    if (f > 1 && (!shok || f > 3)) rbad("malformed limits flags");
    if (f == 2) rbad("shared memory must have maximum");
    *lo = ru(); *hi = f & 1 ? ru() : NOMAX;
    if (*lo > cap || ((f & 1) && *hi > cap)) rbad(msg);
    if (*hi < *lo) rbad("size minimum must not be greater than maximum");
    return f == 3;
}
#define LTAB(a, b) rlim(a, b, 0xFFFFFFFFu, "table size", 0)
#define LMEM(a, b) rlim(a, b, 65536u, \
    "memory size must be at most 65536 pages (4GiB)", 1)
static u8 gtype(Mod *m, u32 i, u8 *mut)
{
    u32 k;
    if (i >= m->ngl) rbad("unknown global");
    if (i >= m->gim) { *mut = m->gl[i - m->gim].mut;
                       return m->gl[i - m->gim].ty; }
    for (k = 0; k < m->nim; k++)
        if (m->im[k].kind == K_GLO && !i--) break;
    *mut = m->im[k].mut; return m->im[k].vt;
}
u8 wgtype(Mod *m, u32 i, u8 *mut) { return gtype(m, i, mut); }
static void rcex(Mod *m, Cex *x, u8 want)
{
    u8 t = 0, mut; W w; u32 op, n = 0;
    for (;;) {
        op = r8();
        if (op == 0x0B) break;
        if (n++) t = 1;
        switch (op) {
        case 0x41: x->v[0] = rs(); if (!t) t = T_I32; break;
        case 0x42: w = rs64(); x->v[0] = w.h; x->v[1] = w.l;
                   if (!t) t = T_I64; break;
        case 0x43: x->v[0] = rf32(); if (!t) t = T_F32; break;
        case 0x44: x->v[1] = rf32(); x->v[0] = rf32();
                   if (!t) t = T_F64; break;
        case 0x23: x->ix = ru();
                   if (x->ix >= m->gim) rbad("unknown global");
                   op = 0x23;
                   { u8 g = gtype(m, x->ix, &mut); if (!t) t = g; }
                   if (mut) rbad("constant expression required");
                   break;
        case 0xD0: { u8 g = rrt(); if (!t) t = g; } x->v[0] = 0; break;
        case 0xD2: x->ix = ru();
                   if (x->ix >= m->nfn) rbad("unknown function");
                   m->decl[x->ix] = 1;
                   if (!t) t = T_FUN; break;
        default: if (op > 0xC4 && op < 0xD0)
                     rbad("illegal opcode");
                 rbad("constant expression required");
        }
        x->op = (u8)op;
    }
    if (n != 1 || t != want) rbad("type mismatch");
}
static u32 rtag(Mod *m)
{
    u32 t;
    if (r8()) rbad("malformed tag attribute");
    t = ru(); if (t >= m->nty) rbad("unknown type");
    if (m->ty[t].nr) rbad("non-empty tag result type");
    return t;
}
u32 wgtag(Mod *m, u32 i)                 /* the type of a tag */
{
    u32 k;
    if (i >= m->ntg) rbad("unknown tag");
    if (i >= m->xim) return m->tgt[i - m->xim];
    for (k = 0; k < m->nim; k++)
        if (m->im[k].kind == K_TAG && !i--) break;
    return m->im[k].min;
}
static void rimps(Mod *m)
{
    u32 i, n = rcnt(), t; Imp *p;
    m->im = (Imp *)wmem(n * sizeof(Imp)); m->nim = n;
    for (i = 0; i < n; i++) {
        p = m->im + i; p->mod = rstr(); p->nam = rstr();
        p->kind = r8();
        switch (p->kind) {
        case K_FUN: t = ru(); if (t >= m->nty) rbad("unknown type");
                    p->ty = m->ty + t; p->min = t; m->fim++; break;
        case K_TAB: p->vt = rrt(); LTAB(&p->min, &p->max); m->tim++; break;
        case K_MEM: p->shared = LMEM(&p->min, &p->max); m->mim++; break;
        case K_GLO: p->vt = rvt(); p->mut = (u8)r8();
                    if (p->mut > 1) rbad("malformed mutability");
                    m->gim++; break;
        case K_TAG: p->min = rtag(m); p->ty = m->ty + p->min;
                    m->xim++; break;
        default: rbad("malformed import kind");
        }
    }
    m->nfn = m->fim; m->ntb = m->tim; m->nmm = m->mim; m->ngl = m->gim;
    m->ntg = m->xim;
}
u8 wttype(Mod *m, u32 i)
{
    u32 k;
    if (i >= m->ntb) rbad("unknown table");
    if (i >= m->tim) return m->tb[i - m->tim].ty;
    for (k = 0; k < m->nim; k++)
        if (m->im[k].kind == K_TAB && !i--) break;
    return m->im[k].vt;
}
static void relems(Mod *m)
{
    u32 i, j, n = rcnt(), f; Elem *e; Cex x;
    m->el = (Elem *)wmem(n * sizeof(Elem)); m->nel = n;
    for (i = 0; i < n; i++) {
        e = m->el + i; f = ru();
        if (f > 7) rbad("malformed elements segment kind");
        e->mode = (u8)(f & 1 ? (f & 2 ? 2 : 1) : 0);  /* act pas decl */
        e->ty = T_FUN;
        if (!e->mode) {
            e->tab = f & 2 ? ru() : 0;
            wttype(m, e->tab);
            rcex(m, &e->off, T_I32);
        }
        if (f & 3) {
            if (f & 4) e->ty = rrt();
            else if (r8()) rbad("malformed element kind");
        }
        if (!e->mode && wttype(m, e->tab) != e->ty) rbad("type mismatch");
        e->n = rcnt(); e->e = (Cex *)wmem(e->n * sizeof(Cex));
        for (j = 0; j < e->n; j++) {
            if (f & 4) rcex(m, e->e + j, e->ty);
            else {
                memset(&x, 0, sizeof x); x.op = 0xD2; x.ix = ru();
                if (x.ix >= m->nfn) rbad("unknown function");
                m->decl[x.ix] = 1; e->e[j] = x;
            }
        }
    }
}
static void rdatas(Mod *m)
{
    u32 i, n = rcnt(), f; Data *d;
    if (m->hasdc && n != m->ndc)
        rbad("data count and data section have inconsistent lengths");
    m->da = (Data *)wmem(n * sizeof(Data)); m->nda = n;
    for (i = 0; i < n; i++) {
        d = m->da + i; f = ru();
        if (f > 2) rbad("malformed data segment kind");
        d->mode = (u8)(f & 1);
        if (!d->mode) {
            d->mem = f == 2 ? ru() : 0;
            if (d->mem >= m->nmm) rbad("unknown memory");
            rcex(m, &d->off, T_I32);
        }
        d->n = ru();
        if (d->n > (u32)(re - rp)) rbad("unexpected end");
        d->d = rp; rp += d->n;
    }
}
static u32 fsig(Mod *m, u32 i)
{ return m->fty[i]; }
static void rsec(Mod *m, u32 id)
{
    u32 i, j, n, k; Type *t; Exp *x; u8 *e, v;
    switch (id) {
    case 1:
        n = rcnt(); m->ty = (Type *)wmem(n * sizeof(Type)); m->nty = n;
        for (i = 0; i < n; i++) {
            t = m->ty + i;
            if (r8() != 0x60) rbad("malformed functype");
            t->np = (int)rcnt(); t->p = rp;
            for (j = 0; j < (u32)t->np; j++) { v = rvt(); t->pc += CELLS(v); }
            t->nr = (int)rcnt(); t->r = rp;
            for (j = 0; j < (u32)t->nr; j++) { v = rvt(); t->rc += CELLS(v); }
        }
        break;
    case 2: rimps(m); break;
    case 3:
        n = rcnt(); m->nfn = m->fim + n;
        m->fty = (u32 *)wmem(m->nfn * 4);
        for (i = m->fim; i < m->nfn; i++) {
            m->fty[i] = ru();
            if (m->fty[i] >= m->nty) rbad("unknown type");
        }
        break;
    case 4:
        n = rcnt(); m->tb = (Lim *)wmem(n * sizeof(Lim)); m->ntb += n;
        for (i = 0; i < n; i++) {
            m->tb[i].ty = rrt(); LTAB(&m->tb[i].min, &m->tb[i].max);
        }
        break;
    case 5:
        n = rcnt(); m->mm = (Lim *)wmem(n * sizeof(Lim)); m->nmm += n;
        for (i = 0; i < n; i++)
            m->mm[i].shared = (u8)LMEM(&m->mm[i].min, &m->mm[i].max);
        break;
    case 6:
        n = rcnt(); m->gl = (Gdef *)wmem(n * sizeof(Gdef));
        for (i = 0; i < n; i++) {
            m->gl[i].ty = rvt(); m->gl[i].mut = (u8)r8();
            if (m->gl[i].mut > 1) rbad("malformed mutability");
            rcex(m, &m->gl[i].x, m->gl[i].ty);
            m->ngl++;
        }
        break;
    case 13:
        n = rcnt(); m->tgt = (u32 *)wmem(n * 4); m->ntg += n;
        for (i = 0; i < n; i++) m->tgt[i] = rtag(m);
        break;
    case 7:
        n = rcnt(); m->ex = (Exp *)wmem(n * sizeof(Exp)); m->nex = n;
        for (i = 0; i < n; i++) {
            x = m->ex + i; x->nam = rstr(); x->kind = r8(); x->ix = ru();
            switch (x->kind) {
            case K_FUN: if (x->ix >= m->nfn) rbad("unknown function");
                        m->decl[x->ix] = 1; break;
            case K_TAB: if (x->ix >= m->ntb) rbad("unknown table"); break;
            case K_MEM: if (x->ix >= m->nmm) rbad("unknown memory"); break;
            case K_GLO: if (x->ix >= m->ngl) rbad("unknown global"); break;
            case K_TAG: if (x->ix >= m->ntg) rbad("unknown tag"); break;
            default: rbad("malformed export kind");
            }
            for (j = 0; j < i; j++)
                if (m->ex[j].nam.n == x->nam.n &&
                    !memcmp(m->ex[j].nam.s, x->nam.s, x->nam.n))
                    rbad("duplicate export name");
        }
        break;
    case 8:
        n = ru(); if (n >= m->nfn) rbad("unknown function");
        t = m->ty + fsig(m, n);
        if (t->np || t->nr) rbad("start function");
        m->start = (int)n; break;
    case 9: relems(m); break;
    case 12: m->hasdc = 1; m->ndc = ru(); break;
    case 10:
        n = rcnt();
        if (n != m->nfn - m->fim)
            rbad("function and code section have inconsistent lengths");
        m->bod = (u8 **)wmem(n * sizeof(u8 *));
        m->ben = (u8 **)wmem(n * sizeof(u8 *));
        for (i = 0; i < n; i++) {
            k = ru(); if (k > (u32)(re - rp)) rbad("unexpected end");
            e = rp + k; m->bod[i] = rp; m->ben[i] = e; rp = e;
        }
        break;
    case 11: rdatas(m); break;
    default: rbad("malformed section id");
    }
}
Mod *wload(u8 *p, u32 n, int check)
{
    Mod *m; u8 *end; volatile int last = 0; int ord; u32 id, k;
    volatile int code = 0, decl = 0; volatile u32 i;
    static char order[] = { 0, 1, 2, 3, 4, 5, 7, 8, 9, 10, 12, 13, 11, 6 };
    if (setjmp(rjb)) return 0;
    m = (Mod *)wmem(sizeof(Mod)); m->buf = p; m->len = n; m->start = -1;
    rp = p; re = end = p + n;
    if (n < 4 || p[0] || p[1] != 0x61 || p[2] != 0x73 || p[3] != 0x6D)
        rbad("magic header not detected");
    if (n < 8 || p[4] != 1 || p[5] || p[6] || p[7])
        rbad("unknown binary version");
    rp += 8;
    m->fty = (u32 *)wmem(4); m->decl = (u8 *)wmem(1);
    while (rp < end) {
        id = r8(); k = ru();
        if (k > (u32)(end - rp)) rbad("unexpected end");
        re = rp + k;
        if (!id) {
            Str x; x = rstr();
            if (sameas(x.s, x.n, "wasmcms.image")) {
                m->img = rp; m->nimg = (u32)(re - rp);
            }
            if (sameas(x.s, x.n, "wasmcms.code") && re - rp > 8) {
                m->pre = rp + 1 + *rp;   /* to be aligned */
                m->npre = g32be(m->pre);
            }
            rp = re; re = end; continue;
        }
        if (id > 13) rbad("malformed section id");
        ord = order[id];
        if (ord <= last) rbad("unexpected content after last section");
        last = ord;
        if (last >= 4 && !decl) {            /* functions are known now */
            m->decl = (u8 *)wmem(m->nfn + 1); decl = 1;
        }
        rsec(m, id);
        if (id == 2) {
            u32 a, b = 0;
            m->fty = (u32 *)wmem(m->fim * 4 + 4);
            for (a = 0; a < m->nim; a++)
                if (m->im[a].kind == K_FUN) m->fty[b++] = m->im[a].min;
        }
        if (id == 3) {
            u32 a, b = 0;
            for (a = 0; a < m->nim; a++)
                if (m->im[a].kind == K_FUN) m->fty[b++] = m->im[a].min;
        }
        if (id == 10) code = 1;
        if (rp != re) rbad("section size mismatch");
        re = end;
    }
    if (!code && m->nfn > m->fim)
        rbad("function and code section have inconsistent lengths");
    if (m->hasdc && m->ndc != m->nda)
        rbad("data count and data section have inconsistent lengths");
    if (m->nmm > 1) rbad("multiple memories");
    for (i = 0; i < m->nim; i++) if (m->im[i].shared) m->shared = 1;
    for (i = 0; i < m->nmm - m->mim; i++)
        if (m->mm[i].shared) m->shared = 1;
    if (!decl) m->decl = (u8 *)wmem(m->nfn + 1);
    if (check)
        for (i = 0; i < m->nfn - m->fim; i++)
            if (!wcomp(m, i, 0)) return 0;
    return m;
}
