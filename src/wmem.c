/* WASM/CMS: linear memory, tables and the threads' storage */
#include <stdlib.h>
#include <string.h>
#include "wasm.h"
#include "wread.h"
#define CHUNK 0x10000u
u32 wmaxm = BX ? 0x800000u : 0xFFFF0000u;
/* in CMS a big program gets all it will ever have at once: to grow is
   to copy, and the old and the new do not fit together */
#define BIG 8                            /* pages */
#define ALL 0x700000u
int wonce;                               /* only the WASM command */
int mneed(Mem *m, u32 end)
{
    u32 k; u8 *p;
    if (end <= m->have) return 1;
#if ('A' & 255) == 0xC1
    if (wonce && !m->have && m->pages >= BIG && end <= ALL) {
        m->d = (u8 *)malloc(ALL); if (!m->d) return 0;
        memset(m->d, 0, ALL); m->fix = 1;
        m->have = m->size < ALL ? m->size : ALL; return end <= m->have;
    }
#endif
    if (m->fix) return 0;
    if (end > wmaxm) return 0;
    k = m->have + (m->have >> 2);        /* a bit more than asked */
    if (k < end) k = end;
    k = k > 0xFFFF0000u ? 0xFFFF0000u : (k + CHUNK - 1) & ~(CHUNK - 1);
    if (k > m->size) k = m->size;
    if (k > wmaxm) k = wmaxm;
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
    if (m->fix && (old + n) << 16 > ALL) return 0xFFFFFFFFu;
    m->pages = old + n; m->size = m->pages << 16;
    if (m->fix) m->have = m->size;       /* never more than the program's */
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
void mput(Mem *m, u32 a, u8 *s, u32 n)
{
    if (!n || !mneed(m, a + n)) return;
    if (!BX) { memcpy(m->d + a, s, n); return; }
    while (n--) { m->d[a ^ BX] = *s++; a++; }
}
void mget(Mem *m, u32 a, u8 *d, u32 n)
{
    if (!n || !mneed(m, a + n)) return;
    if (!BX) { memcpy(d, m->d + a, n); return; }
    while (n--) { *d++ = m->d[a ^ BX]; a++; }
}
void mfill(Mem *m, u32 a, int c, u32 n)
{
    u32 k;
    if (!n || !mneed(m, a + n)) return;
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
        if (BX) memcpy(q->d + a, d, l);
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
