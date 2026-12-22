/* WASM/CMS: linear memory, tables and the threads' storage */
#include <stdlib.h>
#include <string.h>
#include "wasm.h"
#include "wread.h"
Mem *mnew(u32 min, u32 max)
{
    Mem *m = (Mem *)wmem(sizeof(Mem));
    m->pages = min; m->max = max; m->size = min << 16;
    if (min > 65535u) return 0;
    m->d = (u8 *)calloc(m->size ? m->size : 4, 1);
    return m->d ? m : 0;
}
u32 mgrow(Mem *m, u32 n)
{
    u32 old = m->pages; u8 *p;
    if (!n) return old;
    if (n > 65535u - old || (m->max != NOMAX && n > m->max - old))
        return 0xFFFFFFFFu;
    p = (u8 *)realloc(m->d, (old + n) << 16);
    if (!p) return 0xFFFFFFFFu;
    memset(p + (old << 16), 0, n << 16);
    m->d = p; m->pages = old + n; m->size = m->pages << 16;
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
    if (!BX) { memcpy(m->d + a, s, n); return; }
    while (n--) { m->d[a ^ BX] = *s++; a++; }
}
void mget(Mem *m, u32 a, u8 *d, u32 n)
{
    if (!BX) { memcpy(d, m->d + a, n); return; }
    while (n--) { *d++ = m->d[a ^ BX]; a++; }
}
void mfill(Mem *m, u32 a, int c, u32 n)
{
    u32 k;
    if (BX) {
        while (n && (a & 3)) { m->d[a ^ BX] = (u8)c; a++; n--; }
        k = n & ~3u; memset(m->d + a, c, k); a += k; n -= k;
        while (n) { m->d[a ^ BX] = (u8)c; a++; n--; }
    } else memset(m->d + a, c, n);
}
void mcopy(Mem *m, u32 d, Mem *q, u32 s, u32 n)
{
    u8 *D = m->d, *S = q->d; u32 k;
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
    return t;
}
