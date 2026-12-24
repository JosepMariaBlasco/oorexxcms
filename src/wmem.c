/* WASM/CMS: linear memory, tables and the threads' storage */
#include <stdlib.h>
#include <string.h>
#include "wasm.h"
#include "wread.h"
#include "wfile.h"
#define CHUNK 0x10000u
u32 wmaxm = BX ? 0x800000u : 0xFFFF0000u;
/* in CMS a big program gets all it will ever have at once: to grow is
   to copy, and the old and the new do not fit together. ALL: that, in a
   later CMS. On VM/370, what is free but LEFT, which is for files, tables
   and code. MEM=n, in MB, is the most; then only LEAST is sure to be left */
#define BIG 8                            /* pages */
#define ALL 0x700000u
#define LEFT 0x180000u
#define LEAST 0xC0000u
static u32 wall = ALL;
u32 wmemk;                               /* MEM=: the most; 0, any */
#if ('A' & 255) == 0xC1
/* how much a program can have, of the MAX pages that it may want */
static u32 most(u32 max)
{
    u32 top = 0xF00000u, c, l;
    if (wmemk && wmemk < 15) top = wmemk << 20;
    if (max < top >> 16) top = max << 16;
    if (wnewcm()) return top < ALL ? top : ALL;
    c = wfree(); l = wmemk ? LEAST : LEFT;
    c = c > l ? (c - l) & ~(CHUNK - 1) : 0;
    return c < top ? c : top;
}
#endif
int wonce;                               /* only the WASM command */
u32 whi;
#if HI
#define HMAX 0x10000000u                 /* the most that we ask for */
#define HSTEP 0x100000u                  /* and what we leave */
static Mem *hm;                          /* the one of the program */
static u32 bb[1026];                     /* below: what is moved */
#define BB ((u8 *)bb)
#define PIECE 4096u
static void hclr(u8 *p, u32 n, int c)
{
    u32 k;
    for (; n; n -= k, p += k) {
        k = n > 0xFFF000u ? 0xFFF000u : n; whmv(p, p, k, (u32)c << 24);
    }
}
/* all that there is over the 16 MB, up to what the program can want: to
   touch it is what costs, so it is cleared as it is needed */
static int hbig(Mem *m)
{
    u32 c = HMAX, w; u8 *p = 0;
    if (m->max < c >> 16) c = m->max << 16;
    if (c < ALL) c = ALL;
    for (w = c; c >= ALL && !(p = whget(c)); c -= HSTEP) ;
    if (!p) return 0;
    if (c < w && c >= ALL + HSTEP) {     /* not the last of it */
        whput(p, c); c -= HSTEP; p = whget(c); if (!p) return 0;
    }
    m->d = p; m->cap = c; m->fix = 1; hm = m; whi = 1; return 1;
}
void whend(void)
{ if (hm) { whput(hm->d, hm->cap); hm->have = 0; hm = 0; } whi = 0; }
#endif
int mneed(Mem *m, u32 end)
{
    u32 k; u8 *p;
    if (end <= m->have) return 1;
#if HI
    if (wonce && !m->d && m->pages >= BIG) hbig(m);
    if (m->cap) {
        if (end > m->cap) return 0;
        k = (end + (end >> 3) + CHUNK - 1) & ~(CHUNK - 1);
        if (k > m->size) k = m->size;
        if (k > m->cap) k = m->cap;
        hclr(m->d + m->have, k - m->have, 0); m->have = k; return 1;
    }
#endif
#if ('A' & 255) == 0xC1
    if (wonce && !m->have && !m->fix && m->pages >= BIG) {
        wall = most(m->max); m->fix = 1; if (end > wall) return 0;
        m->d = (u8 *)malloc(wall); if (!m->d) return 0;
        memset(m->d, 0, wall);
        m->have = m->size < wall ? m->size : wall; return end <= m->have;
    }
#endif
    if (m->fix) return 0;
    if (end > wmaxm) return 0;
    k = m->have + (m->have >> 2);        /* a bit more than asked */
    if (k < end) k = end;
    k = k > 0xFFFF0000u ? 0xFFFF0000u : (k + CHUNK - 1) & ~(CHUNK - 1);
    if (k > m->size) k = m->size;
    if (k > wmaxm) k = wmaxm;
#if HI
    if (whi) {                           /* the tests: any memory */
        p = whget(k); if (!p) return 0;
        if (m->d) { whmv(p, m->d, m->have, m->have); whput(m->d, m->have); }
        hclr(p + m->have, k - m->have, 0);
        m->d = p; m->have = k; return 1;
    }
#endif
    p = m->d ? (u8 *)realloc(m->d, k) : (u8 *)malloc(k);
    if (!p) return 0;
    memset(p + m->have, 0, k - m->have);
    m->d = p; m->have = k; return 1;
}
Mem *mnew(u32 min, u32 max)
{
    Mem *m = (Mem *)wmem(sizeof(Mem));
    m->pages = min; m->max = max; m->size = min << 16;
    return min > 65535u ? 0 : m;
}
u32 mgrow(Mem *m, u32 n)
{
    u32 old = m->pages;
    if (n > 65535u - old || (m->max != NOMAX && n > m->max - old))
        return 0xFFFFFFFFu;
    if (m->fix && old + n > (m->cap ? m->cap : wall) >> 16) return 0xFFFFFFFFu;
    m->pages = old + n; m->size = m->pages << 16;
    if (m->fix && !m->cap) m->have = m->size;    /* never more than that */
    return old;
}
Tab *tnew(u32 min, u32 max, int ty)
{
    Tab *t = (Tab *)wmem(sizeof(Tab));
    if (min > 10000000u) return 0;
    t->n = min; t->max = max; t->ty = (u8)ty;
    t->e = (u32 *)calloc(min ? min : 1, 4);
    return t->e ? t : 0;
}
u32 tgrow(Tab *t, u32 n, u32 v)
{
    u32 old = t->n, *p, i;
    if (n > 10000000u || old + n > 10000000u || old + n > t->max)
        return 0xFFFFFFFFu;
    p = (u32 *)realloc(t->e, (old + n ? old + n : 1) * 4);
    if (!p) return 0xFFFFFFFFu;
    for (i = old; i < old + n; i++) p[i] = v;
    t->e = p; t->n = old + n; return old;
}
#if HI
/* the same three, up there: by pieces, through storage of ours. Whole
   words, so that a byte is where it is in the memory */
static void hget(Mem *m, u32 a, u8 *d, u32 n)
{
    u32 o, k, i;
    for (; n; n -= k, a += k) {
        o = a & 3; k = PIECE - o; if (k > n) k = n;
        i = (o + k + 3) & ~3u; whmv(BB, m->d + a - o, i, i);
        for (i = o; i < o + k; i++) *d++ = BB[i ^ BX];
    }
}
static void hput(Mem *m, u32 a, u8 *s, u32 n)
{
    u32 o, k, i, l;
    for (; n; n -= k, a += k) {
        o = a & 3; k = PIECE - o; if (k > n) k = n;
        l = (o + k + 3) & ~3u;
        if ((o | k) & 3) whmv(BB, m->d + a - o, l, l);
        for (i = o; i < o + k; i++) BB[i ^ BX] = *s++;
        whmv(m->d + a - o, BB, l, l);
    }
}
static void hcopy(Mem *m, u32 d, Mem *q, u32 s, u32 n)
{
    static u8 b[PIECE]; u32 h, k, l; int up = m != q || d <= s || d - s >= n;
    if ((d ^ s) & 3 || n < 12) {         /* not in step */
        for (; n; n -= k) {
            k = n > PIECE ? PIECE : n; l = up ? 0 : n - k;
            hget(q, s + l, b, k); hput(m, d + l, b, k);
            if (up) { d += k; s += k; }
        }
        return;
    }
    h = (4 - (d & 3)) & 3; l = (n - h) & 3; k = n - h - l;
    if (up) {
        hget(q, s, b, h); hput(m, d, b, h);
        for (d += h, s += h; k; k -= h, d += h, s += h) {
            h = k > 0xFFF000u ? 0xFFF000u : k;
            whmv(m->d + d, q->d + s, h, h);
        }
        hget(q, s, b, l); hput(m, d, b, l); return;
    }
    hget(q, s + n - l, b, l); hput(m, d + n - l, b, l);
    while (k) {                          /* from the end */
        l = k > PIECE ? PIECE : k; k -= l;
        whmv(BB, q->d + s + h + k, l, l); whmv(m->d + d + h + k, BB, l, l);
    }
    hget(q, s, b, h); hput(m, d, b, h);
}
static void hfill(Mem *m, u32 a, int c, u32 n)
{
    u8 b[4]; u32 h = (4 - (a & 3)) & 3;
    b[0] = b[1] = b[2] = b[3] = (u8)c;
    if (h > n) h = n;
    hput(m, a, b, h); a += h; n -= h;
    hclr(m->d + a, n & ~3u, c & 255); hput(m, a + (n & ~3u), b, n & 3);
}
#endif
void mput(Mem *m, u32 a, u8 *s, u32 n)
{
    if (!n || !mneed(m, a + n)) return;
#if HI
    if (whi) { hput(m, a, s, n); return; }
#endif
    if (!BX) { memcpy(m->d + a, s, n); return; }
    while (n--) { m->d[a ^ BX] = *s++; a++; }
}
void mget(Mem *m, u32 a, u8 *d, u32 n)
{
    if (!n || !mneed(m, a + n)) return;
#if HI
    if (whi) { hget(m, a, d, n); return; }
#endif
    if (!BX) { memcpy(d, m->d + a, n); return; }
    while (n--) { *d++ = m->d[a ^ BX]; a++; }
}
void mfill(Mem *m, u32 a, int c, u32 n)
{
    u32 k;
    if (!n || !mneed(m, a + n)) return;
#if HI
    if (whi) { hfill(m, a, c, n); return; }
#endif
    if (BX) {
        while (n && (a & 3)) { m->d[a ^ BX] = (u8)c; a++; n--; }
        k = n & ~3u; memset(m->d + a, c, k); a += k; n -= k;
        while (n) { m->d[a ^ BX] = (u8)c; a++; n--; }
    } else memset(m->d + a, c, n);
}
void mcopy(Mem *m, u32 d, Mem *q, u32 s, u32 n)
{
    u8 *D, *S; u32 k;
    if (!n || !mneed(m, d + n) || !mneed(q, s + n)) return;
#if HI
    if (whi) { hcopy(m, d, q, s, n); return; }
#endif
    D = m->d; S = q->d;
    if (!BX) { memmove(D + d, S + s, n); return; }
    if ((d ^ s) & 3) {                   /* not in step: by bytes */
        if (d <= s) for (; n; n--, d++, s++) D[d ^ BX] = S[s ^ BX];
        else while (n) { n--; D[(d + n) ^ BX] = S[(s + n) ^ BX]; }
        return;
    }
    if (d <= s) {
        for (; n && (d & 3); n--, d++, s++) D[d ^ BX] = S[s ^ BX];
        k = n & ~3u; memmove(D + d, S + s, k); d += k; s += k; n -= k;
        for (; n; n--, d++, s++) D[d ^ BX] = S[s ^ BX];
    } else {
        while (n && ((d + n) & 3)) {
            n--; D[(d + n) ^ BX] = S[(s + n) ^ BX];
        }
        k = d & 3 ? 4 - (d & 3) : 0; if (k > n) k = n;
        memmove(D + d + k, S + s + k, n - k); n = k;
        while (n) { n--; D[(d + n) ^ BX] = S[(s + n) ^ BX]; }
    }
}
Thr *wthr(u32 cells, int frames)
{
    Thr *t = (Thr *)wmem(sizeof(Thr));
    t->stk = t->sp = (cell *)wmem(cells * sizeof(cell));
    t->lim = t->stk + cells;
    t->fr = (Frame *)wmem((u32)frames * sizeof(Frame)); t->maxf = frames;
    t->next = wthrs; wthrs = t;
    return t;
}
/* A snapshot (oorexx/snapshot.py): the memory as it was when a program
   had already done what it always does. How many pieces; the address and
   the length of each one, multiples of 4; and the pieces, with the bytes
   of each word in the order of a big-endian machine: a copy, here */
u32 g32le(u8 *p)
{ return p[0] | (u32)p[1] << 8 | (u32)p[2] << 16 | (u32)p[3] << 24; }
u32 g32be(u8 *p)
{ return (u32)p[0] << 24 | (u32)p[1] << 16 | (u32)p[2] << 8 | p[3]; }
int wimage(Mod *m, Mem *q)
{
    u8 *p = m->img, *d; u32 n, i, k, a, l;
    if (m->nimg < 4) return 0;
    n = g32le(p); if (n > (m->nimg - 4) / 8) return 0;
    d = p + 4 + n * 8;
    for (i = 0; i < n; i++) {
        a = g32le(p + 4 + i * 8); l = g32le(p + 8 + i * 8);
        if ((a | l) & 3 || l > m->nimg - (u32)(d - p) ||
            !INMEM(q, a, l) || !mneed(q, a + l)) return 0;
        if (BX && whi) whmv(q->d + a, d, l, l);
        else if (BX) memcpy(q->d + a, d, l);
        else for (k = 0; k < l; k++) q->d[a + (k ^ 3)] = d[k];
        d += l;
    }
    return 1;
}
#if ('A' & 255) != 0xC1
#include <stdio.h>
int wsnap(Inst *in)
{
    FILE *f; char *s = getenv("WASMSNAP"); Mem *q = in->mm[0]; u32 i, v;
    u8 b[4];
    if (!s || !(f = fopen(s, "wb"))) return 0;
    fprintf(f, "%u %u %u", q->pages, q->have, in->m->ngl);
    for (i = 0; i < in->m->ngl; i++) fprintf(f, " %u", in->gl[i]->v[0]);
    putc('\n', f);
    for (i = 0; i < q->have; i += 4) {
        mget(q, i, b, 4); v = (u32)fwrite(b, 1, 4, f);
        if (v != 4) return 0;
    }
    return !fclose(f);
}
#endif
#ifdef WHTEST
#include <sys/mman.h>
/* on Linux: storage which only these can touch */
u8 *whget(u32 n)
{ u8 *p = (u8 *)mmap(0, n, 3, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
  if (p == (u8 *)MAP_FAILED) return 0; memset(p, 0xA7, n); return p; }
void whput(u8 *p, u32 n) { munmap(p, n); }
void whmv(u8 *d, u8 *s, u32 n, u32 l)
{ u32 k = l & 0xFFFFFFu; if (k > n) k = n;
  memmove(d, s, k); memset(d + k, (int)(l >> 24), n - k); }
#endif
