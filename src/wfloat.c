/* WASM/CMS: IEEE 754 arithmetic with integers. f32 operations are done
   in f64 and rounded, which gives the same result (53 >= 2 * 24 + 2) */
#include "wasm.h"
#define SGN(a) ((a).h >> 31)
#define EXPO(a) ((int)(((a).h >> 20) & 2047))
#define ISNAN(a) (((a).h & 0x7FFFFFFFu) > 0x7FF00000u || \
    (((a).h & 0x7FFFFFFFu) == 0x7FF00000u && (a).l))
#define ISINF(a) (((a).h & 0x7FFFFFFFu) == 0x7FF00000u && !(a).l)
#define ZERO(a) ((((a).h << 1) | (a).l) == 0)
static W qnan(void) { return mk64(0x7FF80000u, 0); }
static W quiet(W a) { a.h |= 0x80000u; return a; }
static W nan2(W a, W b)
{ return ISNAN(a) ? quiet(a) : ISNAN(b) ? quiet(b) : qnan(); }
static W sticky(W a, int s)              /* shift right, keep a trace */
{
    W r;
    if (s <= 0) return a;
    if (s > 63) return mk64(0, !ISZ(a));
    r = shl64(a, 64 - s); a = shr64(a, s);
    if (!ISZ(r)) a.l |= 1;
    return a;
}
static W norm(W m, int *e)               /* leading one to bit 62 */
{
    int n;
    n = m.h ? clz32(m.h) : 32 + clz32(m.l);
    n--;
    if (n < 0) { *e += 1; return sticky(m, 1); }
    *e -= n; return shl64(m, n);
}
static W unpack(W a, int *e)             /* finite, not zero */
{
    W m; *e = EXPO(a);
    m.h = a.h & 0xFFFFFu; m.l = a.l;
    if (*e) m.h |= 0x100000u; else *e = 1;
    m = shl64(m, 10);
    return norm(m, e);
}
static W pack(u32 s, int e, W m)         /* leading one at bit 62 */
{
    u32 r;
    if (e >= 2047) return mk64((s << 31) | 0x7FF00000u, 0);
    if (e <= 0) { m = sticky(m, 1 - e); e = 1; }
    r = m.l & 0x3FF; m = shr64(m, 10);
    if (r > 0x200 || (r == 0x200 && (m.l & 1))) {
        m.l++; if (!m.l) m.h++;
    }
    m.h += (u32)(e - 1) << 20;
    m.h |= s << 31;
    return m;
}
static u32 pack32(u32 s, int e, W m)     /* e with the bias of f64 */
{
    u32 v;
    e -= 1023 - 127;
    if (e >= 255) return (s << 31) | 0x7F800000u;
    if (e <= 0) { m = sticky(m, 1 - e); e = 1; }
    m = sticky(m, 32); v = m.l;          /* leading one at bit 30 */
    e--;
    {
        u32 r = v & 127; v >>= 7;
        if (r > 64 || (r == 64 && (v & 1))) v++;
    }
    return (s << 31) | (((u32)e << 23) + v);
}
W fadd(W a, W b)
{
    W x, y, t; int ea, eb; u32 sa, sb;
    if (ISNAN(a) || ISNAN(b)) return nan2(a, b);
    sa = SGN(a); sb = SGN(b);
    if (ISINF(a)) return ISINF(b) && sa != sb ? qnan() : a;
    if (ISINF(b)) return b;
    if (ZERO(a)) {
        if (ZERO(b)) return mk64((sa & sb) << 31, 0);
        return b;
    }
    if (ZERO(b)) return a;
    x = a; x.h &= 0x7FFFFFFFu; y = b; y.h &= 0x7FFFFFFFu;
    if (LTU(x, y)) { t = a; a = b; b = t; sa ^= sb; sb ^= sa; sa ^= sb; }
    x = unpack(a, &ea); y = unpack(b, &eb);
    y = sticky(y, ea - eb);
    if (sa == sb) x = add64(x, y);
    else { x = sub64(x, y); if (ISZ(x)) return x; }
    x = norm(x, &ea);
    return pack(sa, ea, x);
}
W fsub(W a, W b)
{ if (!ISNAN(b)) b.h ^= 0x80000000u; return fadd(a, b); }
W fmul(W a, W b)
{
    W x, y, ll, lh, hl, hh, t; int ea, eb; u32 s;
    if (ISNAN(a) || ISNAN(b)) return nan2(a, b);
    s = SGN(a) ^ SGN(b);
    if (ISINF(a) || ISINF(b)) {
        if (ZERO(a) || ZERO(b)) return qnan();
        return mk64((s << 31) | 0x7FF00000u, 0);
    }
    if (ZERO(a) || ZERO(b)) return mk64(s << 31, 0);
    x = unpack(a, &ea); y = unpack(b, &eb);
    x = shl64(x, 1);
    ll = m32u(x.l, y.l); lh = m32u(x.l, y.h);
    hl = m32u(x.h, y.l); hh = m32u(x.h, y.h);
    t = add64(mk64(0, ll.h), mk64(0, lh.l)); t = add64(t, mk64(0, hl.l));
    hh = add64(hh, mk64(0, lh.h)); hh = add64(hh, mk64(0, hl.h));
    hh = add64(hh, mk64(0, t.h));
    if (t.l | ll.l) hh.l |= 1;
    ea += eb - 1023;                     /* one in 62 or in 61 */
    if (hh.h >> 30) ea++;
    else {
        hh = shl64(hh, 1);               /* the trace stays below */
        if (t.l >> 31) hh.l |= 1;
    }
    return pack(s, ea, hh);
}
W fdiv(W a, W b)
{
    W x, y, q; int ea, eb, i; u32 s;
    if (ISNAN(a) || ISNAN(b)) return nan2(a, b);
    s = SGN(a) ^ SGN(b);
    if (ISINF(a)) return ISINF(b) ? qnan() : mk64((s << 31) |
                                                  0x7FF00000u, 0);
    if (ISINF(b)) return mk64(s << 31, 0);
    if (ZERO(b)) return ZERO(a) ? qnan() : mk64((s << 31) |
                                                0x7FF00000u, 0);
    if (ZERO(a)) return mk64(s << 31, 0);
    x = unpack(a, &ea); y = unpack(b, &eb);
    ea = ea - eb + 1023;
    if (LTU(x, y)) { x = shl64(x, 1); ea--; }
    q.h = q.l = 0;
    for (i = 0; i < 57; i++) {           /* 57 bits and a trace */
        q.h = (q.h << 1) | (q.l >> 31); q.l <<= 1;
        if (!LTU(x, y)) { x = sub64(x, y); q.l |= 1; }
        x.h = (x.h << 1) | (x.l >> 31); x.l <<= 1;
    }
    q = shl64(q, 6);
    if (!ISZ(x)) q.l |= 1;
    return pack(s, ea, q);
}
W fsqrtd(W a)
{
    W x, q, r, t; int e, i, b;
    if (ISNAN(a)) return quiet(a);
    if (ZERO(a)) return a;
    if (SGN(a)) return qnan();
    if (ISINF(a)) return a;
    x = unpack(a, &e);                   /* 1.f * 2^(e-1023), bit 62 */
    e -= 1023;
    if (e & 1) { x = shl64(x, 1); e--; }
    e = e / 2 + 1023;
    /* x in [1,4) with 62 fraction bits: root bit by bit */
    q.h = q.l = r.h = r.l = 0;
    for (i = 0; i < 57; i++) {
        for (b = 0; b < 2; b++) {
            r.h = (r.h << 1) | (r.l >> 31);
            r.l = (r.l << 1) | (x.h >> 31);
            x.h = (x.h << 1) | (x.l >> 31); x.l <<= 1;
        }
        t = shl64(q, 2); t.l |= 1;
        q = shl64(q, 1);
        if (!LTU(r, t)) { r = sub64(r, t); q.l |= 1; }
    }
    q = shl64(q, 6);
    if (!ISZ(r)) q.l |= 1;
    return pack(0, e, q);
}
int fcmpd(W a, W b)
{
    int c;
    if (ISNAN(a) || ISNAN(b)) return 2;
    if (ZERO(a) && ZERO(b)) return 0;
    if (SGN(a) != SGN(b)) return SGN(a) ? -1 : 1;
    c = LTU(a, b) ? -1 : LTU(b, a) ? 1 : 0;
    return SGN(a) ? -c : c;
}
W fminm(W a, W b, int max)
{
    if (ISNAN(a) || ISNAN(b)) return nan2(a, b);
    if (ZERO(a) && ZERO(b)) {
        a.h = max ? a.h & b.h : a.h | b.h; return a;
    }
    if (max) return fcmpd(a, b) >= 0 ? a : b;
    return fcmpd(a, b) <= 0 ? a : b;
}
W fround(W a, int mode)
{
    int e, n, up; W m, f, half;
    if (ISNAN(a)) return quiet(a);
    e = EXPO(a) - 1023;
    if (e >= 52 || ZERO(a)) return a;
    if (e < 0) {
        up = 0;
        if (mode == 1) up = SGN(a);
        else if (mode == 2) up = !SGN(a);
        else if (mode == 0)
            up = e == -1 && ((a.h & 0xFFFFFu) | a.l);
        return mk64((a.h & 0x80000000u) | (up ? 0x3FF00000u : 0), 0);
    }
    n = 52 - e;                          /* fraction bits, 1 to 52 */
    m = shl64(shr64(a, n), n); f = sub64(a, m);
    if (ISZ(f)) return a;
    up = 0;
    if (mode == 1) up = SGN(a);
    else if (mode == 2) up = !SGN(a);
    else if (mode == 0) {
        half = shl64(mk64(0, 1), n - 1);
        if (LTU(half, f)) up = 1;
        else if (!LTU(f, half)) {        /* a tie: to even */
            f = shr64(a, n); up = n == 52 ? 1 : f.l & 1;
        }
    }
    if (up) m = add64(m, shl64(mk64(0, 1), n));
    return m;
}
u32 fdem(W a)
{
    int e; W m;
    if (ISNAN(a)) return (SGN(a) << 31) | 0x7FC00000u |
                  ((a.h & 0x7FFFFu) << 3) | (a.l >> 29);
    if (ISINF(a)) return (SGN(a) << 31) | 0x7F800000u;
    if (ZERO(a)) return a.h;
    m = unpack(a, &e);
    return pack32(SGN(a), e, m);
}
W fpro(u32 a)
{
    u32 s = a & 0x80000000u, m = a & 0x7FFFFFu; int e = (a >> 23) & 255, n;
    if (e == 255) return mk64(s | 0x7FF00000u | (m >> 3) |
                              (m ? 0x80000u : 0), m << 29);
    if (!e) {
        if (!m) return mk64(s, 0);
        n = clz32(m) - 8; m = (m << n) & 0x7FFFFFu; e = 1 - n;
    }
    return mk64(s | ((u32)(e + 1023 - 127) << 20) | (m >> 3), m << 29);
}
static int inorm(W *a, int sgn, u32 *s)
{
    int e = 1023 + 62;
    *s = 0;
    if (sgn && (a->h >> 31)) { *s = 1; *a = neg64(*a); }
    *a = norm(*a, &e);
    return e;
}
W fromi(W a, int sgn)
{ u32 s; int e; if (ISZ(a)) return a; e = inorm(&a, sgn, &s);
  return pack(s, e, a); }
u32 fromis(W a, int sgn)
{ u32 s; int e; if (ISZ(a)) return 0; e = inorm(&a, sgn, &s);
  return pack32(s, e, a); }
int ftoi(W a, int bits, int sgn, W *r)   /* saturated value in r */
{
    int e, s = SGN(a), big; W m, lim;
    r->h = r->l = 0;
    if (ISNAN(a)) return 1;
    e = EXPO(a) - 1023;
    if (e < 0) return 0;
    /* the limit of the magnitude: 2^(bits-1), or 2^bits */
    if (e >= 64) big = 1;
    else {
        m.h = (a.h & 0xFFFFFu) | 0x100000u; m.l = a.l;
        m = e >= 52 ? shl64(m, e - 52) : shr64(m, 52 - e);
        big = e >= 65;
        if (!sgn) { if (s) big = 1; else if (bits == 32) big = m.h != 0; }
        else {
            lim = bits == 32 ? mk64(0, 0x80000000u) : mk64(0x80000000u, 0);
            if (s) big = LTU(lim, m); else big = !LTU(m, lim);
        }
        if (!big) { *r = s ? neg64(m) : m; return 0; }
    }
    if (!sgn) { if (!s) r->h = r->l = 0xFFFFFFFFu; }
    else if (bits == 32) r->h = 0, r->l = s ? 0x80000000u : 0x7FFFFFFFu;
    else { r->h = s ? 0x80000000u : 0x7FFFFFFFu; r->l = s ? 0 : 0xFFFFFFFFu; }
    return s ? 2 : 3;
}
