/* WASM/CMS: atomic operations. Threads change only at a loop, so any
   operation is atomic */
#include "wasm.h"
static W get(Mem *m, u32 a, int n)
{
    u8 b[8]; W r; int i;
    r.h = r.l = 0; mget(m, a, b, (u32)n);
    for (i = 0; i < n && i < 4; i++) r.l |= (u32)b[i] << (8 * i);
    for (; i < n; i++) r.h |= (u32)b[i] << (8 * (i - 4));
    return r;
}
static void put(Mem *m, u32 a, int n, W v)
{
    u8 b[8]; int i;
    for (i = 0; i < 4; i++) { b[i] = (u8)(v.l >> (8 * i));
                              b[i + 4] = (u8)(v.h >> (8 * i)); }
    mput(m, a, b, (u32)n);
}
static int asz[] = { 4, 8, 1, 2, 1, 2, 4 };
int watom(Thr *t, Mem *m, int op, u32 off, cell **spp)
{
    cell *sp = *spp; int k, n, big, args; u32 a; W v, x, y;
    if (op < 3) { n = op == 2 ? 8 : 4; big = op == 2; k = 0; }
    else { k = (op - 0x10) % 7; n = asz[k]; big = k == 1 || k > 3; }
    /* cells above the address */
    args = op == 0 ? 1 : op < 3 ? 3 + big : op < 0x17 ? 0 :
           op < 0x48 ? 1 + big : 2 + 2 * big;
    sp -= args + 1; a = sp[0] + off;
    if (a < off || !INMEM(m, a, (u32)n)) {
        t->msg = "out of bounds memory access"; return R_TRAP; }
    if (a & (u32)(n - 1)) { t->msg = "unaligned atomic"; return R_TRAP; }
    if (!mneed(m, a + (u32)n)) { t->msg = "out of storage"; return R_TRAP; }
    if (op == 0) { sp[0] = wnotify(m, a, sp[1]); *spp = sp + 1; return 0; }
    v = get(m, a, n);
    if (op < 3) {
        if (!m->shared) { t->msg = "expected shared memory"; return R_TRAP; }
        x.h = big ? sp[1] : 0; x.l = sp[1 + big];
        y.h = sp[2 + big]; y.l = sp[3 + big];
        *spp = sp + 1;
        if (x.h != v.h || x.l != v.l) { sp[0] = 1; return 0; }
        return wwait(t, m, a, y, sp);
    }
    if (op < 0x17) {
        if (big) { sp[0] = v.h; sp[1] = v.l; } else sp[0] = v.l;
        *spp = sp + 1 + big; return 0;
    }
    x.h = big ? sp[1] : 0; x.l = sp[1 + big];
    if (op < 0x1E) { put(m, a, n, x); *spp = sp; return 0; }
    switch ((op - 0x1E) / 7) {
    case 0: y = add64(v, x); break;
    case 1: y = sub64(v, x); break;
    case 2: y.h = v.h & x.h; y.l = v.l & x.l; break;
    case 3: y.h = v.h | x.h; y.l = v.l | x.l; break;
    case 4: y.h = v.h ^ x.h; y.l = v.l ^ x.l; break;
    case 5: y = x; break;
    default:
        y.h = big ? sp[3] : 0; y.l = sp[2 + 2 * big];
        if (x.h != v.h || x.l != v.l) y = v;
    }
    put(m, a, n, y);
    if (big) { sp[0] = v.h; sp[1] = v.l; } else sp[0] = v.l;
    *spp = sp + 1 + big; return 0;
}
