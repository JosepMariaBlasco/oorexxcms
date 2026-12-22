/* WASM/CMS: 64-bit integers with pairs of 32 */
#include "wasm.h"
W mk64(u32 h, u32 l) { W r; r.h = h; r.l = l; return r; }
W add64(W a, W b)
{ W r; r.l = a.l + b.l; r.h = a.h + b.h + (r.l < a.l); return r; }
W sub64(W a, W b)
{ W r; r.l = a.l - b.l; r.h = a.h - b.h - (a.l < b.l); return r; }
W neg64(W a) { return mk64(~a.h + (a.l == 0), 0u - a.l); }
W m32u(u32 a, u32 b)
{
    u32 al = a & 65535, ah = a >> 16, bl = b & 65535, bh = b >> 16;
    u32 p0 = al * bl, p1 = ah * bl, p2 = al * bh, p3 = ah * bh;
    p1 += p0 >> 16; p2 += p1 & 65535;
    return mk64(p3 + (p1 >> 16) + (p2 >> 16), (p2 << 16) | (p0 & 65535));
}
W mul64(W a, W b)
{ W r; r = m32u(a.l, b.l); r.h += a.l * b.h + a.h * b.l; return r; }
W shl64(W a, int s)
{
    if (s >= 32) return mk64(a.l << (s - 32), 0);
    if (!s) return a;
    return mk64((a.h << s) | (a.l >> (32 - s)), a.l << s);
}
W shr64(W a, int s)
{
    if (s >= 32) return mk64(0, a.h >> (s - 32));
    if (!s) return a;
    return mk64(a.h >> s, (a.l >> s) | (a.h << (32 - s)));
}
W sar64(W a, int s)
{
    if (s >= 32) return mk64((u32)((int)a.h >> 31),
                             (u32)((int)a.h >> (s - 32)));
    if (!s) return a;
    return mk64((u32)((int)a.h >> s), (a.l >> s) | (a.h << (32 - s)));
}
W divu64(W a, W b, W *rem)               /* b is not zero */
{
    W q, r; int i, c;
    q.h = q.l = r.h = r.l = 0;
    if (!(a.h | b.h)) {
        q.l = a.l / b.l; r.l = a.l - q.l * b.l; *rem = r; return q;
    }
    i = 64;
    if (!a.h) { a.h = a.l; a.l = 0; i = 32; }
    for (; i; i--) {
        c = r.h >> 31;
        r.h = (r.h << 1) | (r.l >> 31); r.l = (r.l << 1) | (a.h >> 31);
        a.h = (a.h << 1) | (a.l >> 31); a.l <<= 1;
        q.h = (q.h << 1) | (q.l >> 31); q.l <<= 1;
        if (c || !LTU(r, b)) {
            r.h = r.h - b.h - (r.l < b.l); r.l -= b.l; q.l |= 1;
        }
    }
    *rem = r; return q;
}
int clz32(u32 x)
{
    int n = 0;
    if (!x) return 32;
    if (!(x >> 16)) { n += 16; x <<= 16; }
    if (!(x >> 24)) { n += 8; x <<= 8; }
    if (!(x >> 28)) { n += 4; x <<= 4; }
    if (!(x >> 30)) { n += 2; x <<= 2; }
    return n + !(x >> 31);
}
int ctz32(u32 x) { return x ? 31 - clz32(x & (0u - x)) : 32; }
int pop32(u32 x)
{
    x = x - ((x >> 1) & 0x55555555u);
    x = (x & 0x33333333u) + ((x >> 2) & 0x33333333u);
    x = (x + (x >> 4)) & 0x0F0F0F0Fu;
    return (int)((x * 0x01010101u) >> 24);
}
