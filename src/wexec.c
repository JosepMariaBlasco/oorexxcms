/* WASM/CMS: the interpreter's loop. A WebAssembly call never uses the
   C stack: all the state of a thread is in its Thr */
#include <string.h>
#include "wasm.h"
#include "wread.h"
#include "wops.h"
#if BX
#define U2(p) (((u32)(p)[0] << 16) | (p)[1])
static u32 sl32(u8 *m, u32 a)
{ return m[a ^ 3] | (u32)m[(a + 1) ^ 3] << 8 | (u32)m[(a + 2) ^ 3] << 16 |
         (u32)m[(a + 3) ^ 3] << 24; }
static void ss32(u8 *m, u32 a, u32 v)
{ m[a ^ 3] = (u8)v; m[(a + 1) ^ 3] = (u8)(v >> 8);
  m[(a + 2) ^ 3] = (u8)(v >> 16); m[(a + 3) ^ 3] = (u8)(v >> 24); }
#define LG32(a) ((a) & 3 ? sl32(mb, a) : *(u32 *)(mb + (a)))
#define LP32(a, v) if ((a) & 3) ss32(mb, a, v); \
    else *(u32 *)(mb + (a)) = (v)
#define LG16(a) ((a) & 1 ? (u32)(mb[(a) ^ 3] | mb[((a) + 1) ^ 3] << 8) \
    : (u32)*(u16 *)(mb + ((a) ^ 2)))
#define LP16(a, v) if ((a) & 1) { mb[(a) ^ 3] = (u8)(v); \
    mb[((a) + 1) ^ 3] = (u8)((v) >> 8); } \
    else *(u16 *)(mb + ((a) ^ 2)) = (u16)(v)
#else
#define U2(p) (((u32)(p)[0] << 16) | (p)[1])
#define LG32(a) (*(u32 *)(mb + (a)))
#define LP32(a, v) *(u32 *)(mb + (a)) = (v)
#define LG16(a) ((u32)*(u16 *)(mb + (a)))
#define LP16(a, v) *(u16 *)(mb + (a)) = (u16)(v)
#endif
#define LG8(a) ((u32)mb[(a) ^ BX])
#define LP8(a, v) mb[(a) ^ BX] = (u8)(v)
#if HI
/* a word up there. In a word of the memory byte A is always the same
   one, 0 the lowest, in both kinds of machine */
#ifdef WFAST
static u32 whl(u8 *p)
{
    register u32 v, k = 0x80000000u;
    __asm__ __volatile__(" BALR 1,0\n LA 1,8(,1)\n OR 1,%2\n DC X'0B01'\n"
        " L %0,0(,%1)\n LA 1,10(,1)\n DC X'0B01'"
        : "=r"(v) : "a"(p), "r"(k) : "1");
    return v;
}
static void whs(u8 *p, u32 v)
{
    register u32 k = 0x80000000u;
    __asm__ __volatile__(" BALR 1,0\n LA 1,8(,1)\n OR 1,%2\n DC X'0B01'\n"
        " ST %0,0(,%1)\n LA 1,10(,1)\n DC X'0B01'"
        : : "r"(v), "a"(p), "r"(k) : "1", "memory");
}
#else
#define whl(p) (*(u32 *)(p))
#define whs(p, v) *(u32 *)(p) = (v)
#endif
static u32 hg(u8 *m, u32 a, int n)       /* N bits */
{
    int s = (int)(a & 3) * 8; u32 v;
    m += a & ~3u; v = whl(m) >> s;
    if (s + n > 32) v |= whl(m + 4) << (32 - s);
    return n < 32 ? v & ((1u << n) - 1) : v;
}
static void hp(u8 *m, u32 a, u32 v, int n)
{
    int s = (int)(a & 3) * 8; u32 k = n < 32 ? (1u << n) - 1 : 0xFFFFFFFFu;
    m += a & ~3u; v &= k;
    if (!s && n == 32) { whs(m, v); return; }
    whs(m, (whl(m) & ~(k << s)) | v << s);
    if (s + n <= 32) return;
    m += 4; s = 32 - s; whs(m, (whl(m) & ~(k >> s)) | v >> s);
}
#define G32(a) (whi ? hg(mb, a, 32) : LG32(a))
#define G16(a) (whi ? hg(mb, a, 16) : LG16(a))
#define G8(a) (whi ? hg(mb, a, 8) : LG8(a))
#define P32(a, v) if (whi) hp(mb, a, v, 32); else LP32(a, v)
#define P16(a, v) if (whi) hp(mb, a, v, 16); else LP16(a, v)
#define P8(a, v) if (whi) hp(mb, a, v, 8); else LP8(a, v)
#else
#define G32 LG32
#define G16 LG16
#define G8 LG8
#define P32 LP32
#define P16 LP16
#define P8 LP8
#endif
#define X8(v) ((u32)(int)((v) ^ 0x80u) - 0x80u)
#define X16(v) ((u32)(int)((v) ^ 0x8000u) - 0x8000u)
#define TRAP(s) { t->msg = s; goto trap; }
/* the address: N bytes at A plus the immediate */
#define EA(p, n) { b = U2(pc); pc += 2; EA1(p, n) }
#define EA1(p, n) { a = (p) + b; \
    if (a < b || ms < n || a > ms - n) { c = n; goto touch; } }
/* the operand K of a frequent instruction, and its address */
#define A(k) ((cell *)((u8 *)fp + pc[k]))
#define V(k) (*A(k))
#define KC(k) ((u32)(int)(short)pc[k])
#define JUMP(k) pc = (u16 *)((u8 *)(pc + (k)) + (int)U2(pc + (k)))
#define N(k) { pc += (k); break; }
#define SGNX(v) ((v) & 0x80000000u ? 0xFFFFFFFFu : 0)
#define GW(x, k) { x.h = sp[k]; x.l = sp[(k) + 1]; }
#define PW(k, x) { sp[k] = x.h; sp[(k) + 1] = x.l; }
#define RMEM { if (in->m->nmm) { mb = in->mm[0]->d; ms = in->mm[0]->have; } \
    else { mb = 0; ms = 0; } }
#define RGLO { gl = t->gl && in == t->root ? t->gl : in->gl; }
#define B32(e) { sp--; sp[-1] = (e); break; }
#define X sp[-1]
#define Y sp[0]
#define SI(x) ((int)(x))
static char TOOB[] = "out of bounds memory access";
static char TTAB[] = "out of bounds table access";
static char TDIV[] = "integer divide by zero";
static char TOVF[] = "integer overflow";
static char TSTK[] = "call stack exhausted";

#ifdef WFAST
#define SAVPC { fr->pc = pc; fr->nr = s.npc == pc ? s.nat : 0; }
#define GETNR if (fr->nr) { s.npc = fr->pc; s.nat = fr->nr; }
#else
#define SAVPC fr->pc = pc;
#define GETNR
#endif
int wrun(Thr *t, int base)
{
    u16 *pc, *ip; cell *sp, *fp; Frame *fr; Fn *f, *fn; Inst *in; u8 *mb;
    u32 ms, a, b, c; int i, op; W x, y, z; Tab *tb, *tc; Mem *m;
    cell *q, *r; Glo **gl; Try *tr; Cat *k; Exn *e;
#ifdef WFAST
    Fst s;
    s.npc = 0;
#endif

frame:
    fr = t->fr + t->nf - 1; f = fr->f; in = f->in; fp = fr->fp;
    pc = fr->pc; GETNR RMEM RGLO
loop:
    for (;;) {
#ifdef WFAST
    if (ms >= 8) {                       /* all it can; then, one here */
        s.pc = pc; s.fp = fp; s.mb = mb; s.ms8 = ms - 8; s.lim = t->lim;
        s.fr = fr; s.frb = t->fr + base; s.frl = t->fr + t->maxf - 1;
        s.in = in; s.fn = in->fn; s.gl = gl; s.ty = in->m->ty;
        if (in->m->ntb) { s.tbe = in->tb[0]->e; s.tbn = in->tb[0]->n; }
        else s.tbn = 0;
        s.fst = fstore - 1; s.quant = t->quant; s.hi = whi << 31;
        s.msn = ms > 4104 ? ms - 4104 : 0;
        s.ret = 0; wfast(&s);
        pc = s.pc; fp = s.fp; fr = s.fr; f = fr->f; t->quant = s.quant;
        t->nf = (int)(fr - t->fr) + 1;
        if (s.ret) goto ret;
        if (!f->heat && pc == f->code && wjit(f)) {
            s.npc = pc; s.nat = f->nat + 4; continue;
        }
    }
#endif
    ip = pc; op = (int)OPOF(*pc);
    if (op > 255) switch (op) {
    case O_MOV: V(1) = V(2); N(3)
    case O_MOV2: q = A(1); r = A(2); q[0] = r[0]; q[1] = r[1]; N(3)
    case O_C16: V(1) = KC(2); N(3)
    case O_C32: V(1) = U2(pc + 2); N(4)
    case O_C64: q = A(1); q[0] = U2(pc + 2); q[1] = U2(pc + 4); N(6)
    case O_BR: JUMP(1); break;
    case O_BRN: if (V(1)) JUMP(2); else pc += 4; break;
    case O_BRZ: if (V(1)) pc += 4; else JUMP(2); break;
    case O_BRU:
        for (a = pc[1], q = A(2), r = A(3); a; a--) *q++ = *r++;
        JUMP(4); break;
    case O_BRTAB:
        a = V(1); b = U2(pc + 2); if (a > b) a = b;
        pc += 4 + a * 5;
        a = pc[0]; r = A(2); q = U2(pc + 3) == BRRET ? fp : A(1);
        for (; a; a--) *q++ = *r++;
        if (U2(pc + 3) == BRRET) goto ret;
        JUMP(3); break;
    case O_RET1: *fp = V(1); goto ret;
    case O_RETN:
        for (a = pc[2], r = A(1), q = fp; a; a--) *q++ = *r++;
    case O_RET0:
    ret:
        t->sp = fp;
        if (--t->nf == base) return R_OK;
        fr--; f = fr->f; fp = fr->fp; pc = fr->pc; GETNR
        if (f->in != in) { in = f->in; RMEM RGLO }
        break;
    case O_CALL:
        fn = in->fn[U2(pc + 1)]; q = A(3); pc += 4;
    call:
        if (fn->host) {
            SAVPC t->sp = q + fn->ty->pc;
            i = fn->host(t, fn, q);
            if (i == R_THROW) goto raise;
            if (i) return i;
            RMEM
            fr = t->fr + t->nf - 1;
            break;
        }
        if (!fn->code && !wcomp(fn->in->m, fn->ix, fn)) TRAP(werr)
        if (t->nf == t->maxf || t->lim - q < fn->nloc + fn->maxst)
            TRAP(TSTK)
        SAVPC if (fn->in != in) fr->nr = 0;
        fr++; t->nf++;
        fr->f = f = fn; fr->fp = fp = q;
        for (q = fp + fn->ty->pc, r = fp + fn->nloc; q < r; ) *q++ = 0;
        pc = f->code;
        if (f->in != in) { in = f->in; RMEM RGLO }
        break;
    case O_CALLI: case O_RCALI:
        a = V(5); tb = in->tb[pc[3]];
        if (a >= tb->n) TRAP("undefined element")
        a = tb->e[a]; if (!a) TRAP("uninitialized element")
        fn = fstore[a - 1];
        if (!tmatch(fn->ty, in->m->ty + U2(pc + 1)))
            TRAP("indirect call type mismatch")
        q = A(4); pc += 6;
        if (op == O_CALLI) goto call;
        goto rcall;
    case O_RCALL:
        fn = in->fn[U2(pc + 1)]; q = A(4); pc += 6;
    rcall:                               /* in place of this frame */
        if (fn->host) {
            SAVPC t->sp = q + fn->ty->pc; i = fn->host(t, fn, q);
            if (i == R_THROW) goto raise;
            if (i == R_BLOCK) TRAP("cannot wait in a tail call")
            if (i) return i;
            for (r = fp, i = fn->ty->rc; i; i--) *r++ = *q++;
            RMEM goto ret;
        }
        if (!fn->code && !wcomp(fn->in->m, fn->ix, fn)) TRAP(werr)
        if (t->lim - fp < fn->nloc + fn->maxst + fn->ty->pc) TRAP(TSTK)
        for (r = fp, i = fn->ty->pc; i; i--) *r++ = *q++;
        while (r < fp + fn->nloc) *r++ = 0;
        fr->f = fn; fr->pc = fn->code; fr->nr = 0; goto frame;
    case O_SEL1: a = V(4) ? V(2) : V(3); V(1) = a; N(5)
    case O_SEL2:
        r = V(4) ? A(2) : A(3); a = r[0]; b = r[1];
        q = A(1); q[0] = a; q[1] = b; N(5)
    case O_GG1: V(1) = gl[pc[2]]->v[0]; N(3)
    case O_GG2: q = A(1); r = gl[pc[2]]->v; q[0] = r[0]; q[1] = r[1]; N(3)
    case O_GS1: gl[pc[2]]->v[0] = V(1); N(3)
    case O_GS2: r = A(1); q = gl[pc[2]]->v; q[0] = r[0]; q[1] = r[1]; N(3)
    case O_LOOP:
        pc++; if (--t->quant > 0) break;
#ifdef WFAST
        if (f->nat || (wheat && (f->heat /= 8) < 2 && wjit(f))) {
            s.npc = pc; s.nat = wjres(f, pc);
            if (!s.nat) s.npc = 0;
        }
#endif
        SAVPC t->sp = fp + f->nloc + f->maxst; return R_YIELD;

    case O_LDA: b = 0; EA1(U2(pc + 2), 4) V(1) = G32(a); N(4)
    case O_STA: b = 0; EA1(U2(pc + 2), 4) b = V(1); P32(a, b); N(4)
    case O_MOVV: a = V(2); b = V(3); q = A(1); q[0] = a; q[1] = b; N(4)
#define LD(n, w) case O_LD + n - 0x28: b = pc[3]; EA1(V(2), w)
    LD(0x28, 4) V(1) = G32(a); N(4)
    LD(0x29, 8) q = A(1); q[0] = G32(a + 4); q[1] = G32(a); N(4)
    LD(0x2C, 1) b = G8(a); V(1) = X8(b); N(4)
    LD(0x2D, 1) V(1) = G8(a); N(4)
    LD(0x2E, 2) b = G16(a); V(1) = X16(b); N(4)
    LD(0x2F, 2) V(1) = G16(a); N(4)
#define ST(n, w) case O_ST + n - 0x36: b = pc[3]; EA1(V(1), w)
    ST(0x36, 4) b = V(2); P32(a, b); N(4)
    ST(0x37, 8) r = A(2); P32(a, r[1]); P32(a + 4, r[0]); N(4)
    ST(0x3A, 1) P8(a, V(2)); N(4)
    ST(0x3B, 2) b = V(2); P16(a, b); N(4)

#define BIN(k, e) case O_BRR + k: a = V(2); b = V(3); V(1) = (e); N(4) \
    case O_BRC + k: a = V(2); b = KC(3); V(1) = (e); N(4)
#define CMP(k, e) BIN(k, e) \
    case O_JRR + k: a = V(1); b = V(2); if (e) JUMP(3); else pc += 5; \
        break; \
    case O_JRC + k: a = V(1); b = KC(2); if (e) JUMP(3); else pc += 5; \
        break;
    CMP(0, a == b)
    CMP(1, a != b)
    CMP(2, SI(a) < SI(b))
    CMP(3, a < b)
    CMP(4, SI(a) > SI(b))
    CMP(5, a > b)
    CMP(6, SI(a) <= SI(b))
    CMP(7, a <= b)
    CMP(8, SI(a) >= SI(b))
    CMP(9, a >= b)
    BIN(10, a + b)
    BIN(11, a - b)
    BIN(12, a * b)
    BIN(13, a & b)
    BIN(14, a | b)
    BIN(15, a ^ b)
    BIN(16, a << (b & 31))
    BIN(17, (u32)(SI(a) >> (b & 31)))
    BIN(18, a >> (b & 31))
    default: TRAP("internal error: unknown code")
    }
    else { sp = A(1); pc += 2; switch (op) {
    case O_TRAP: TRAP("unreachable")
    case O_TGET: tb = in->tb[*pc++]; if (X >= tb->n) TRAP(TTAB)
                 X = tb->e[X]; break;
    case O_TSET: tb = in->tb[*pc++]; sp -= 2; if (Y >= tb->n) TRAP(TTAB)
                 tb->e[Y] = sp[1]; break;
    case O_RNUL: X = !X; break;
    case O_RFUN: *sp++ = in->fn[U2(pc)]->id; pc += 2; break;
    case O_MSIZE: *sp++ = in->mm[0]->pages; break;
    case O_MGROW: X = mgrow(in->mm[0], X); RMEM break;

    case 0x28: EA(X, 4) X = G32(a); break;
    case 0x29: EA(X, 8) X = G32(a + 4); *sp++ = G32(a); break;
    case 0x2C: EA(X, 1) b = G8(a); X = X8(b); break;
    case 0x2D: EA(X, 1) X = G8(a); break;
    case 0x2E: EA(X, 2) b = G16(a); X = X16(b); break;
    case 0x2F: EA(X, 2) X = G16(a); break;
    case 0x30: EA(X, 1) b = G8(a); b = X8(b); X = SGNX(b); *sp++ = b; break;
    case 0x31: EA(X, 1) X = 0; *sp++ = G8(a); break;
    case 0x32: EA(X, 2) b = G16(a); b = X16(b); X = SGNX(b); *sp++ = b;
               break;
    case 0x33: EA(X, 2) X = 0; *sp++ = G16(a); break;
    case 0x34: EA(X, 4) b = G32(a); X = SGNX(b); *sp++ = b; break;
    case 0x35: EA(X, 4) X = 0; *sp++ = G32(a); break;
    case 0x36: sp -= 2; EA(sp[0], 4) P32(a, sp[1]); break;
    case 0x37: sp -= 3; EA(sp[0], 8) P32(a, sp[2]); P32(a + 4, sp[1]);
               break;
    case 0x3A: sp -= 2; EA(sp[0], 1) P8(a, sp[1]); break;
    case 0x3B: sp -= 2; EA(sp[0], 2) P16(a, sp[1]); break;
    case 0x3C: sp -= 3; EA(sp[0], 1) P8(a, sp[2]); break;
    case 0x3D: sp -= 3; EA(sp[0], 2) P16(a, sp[2]); break;
    case 0x3E: sp -= 3; EA(sp[0], 4) P32(a, sp[2]); break;


    case 0x50: sp--; X = !(X | Y); break;
#define C64(e) { sp -= 3; X = (e); break; }
/* now a = sp[-1],sp[0]; b = sp[1],sp[2] */
#define LTL (sp[-1] < sp[1] || (sp[-1] == sp[1] && sp[0] < sp[2]))
#define GTL (sp[-1] > sp[1] || (sp[-1] == sp[1] && sp[0] > sp[2]))
#define LTS (SI(sp[-1]) < SI(sp[1]) || (sp[-1] == sp[1] && sp[0] < sp[2]))
#define GTS (SI(sp[-1]) > SI(sp[1]) || (sp[-1] == sp[1] && sp[0] > sp[2]))
    case 0x51: C64(sp[-1] == sp[1] && sp[0] == sp[2])
    case 0x52: C64(sp[-1] != sp[1] || sp[0] != sp[2])
    case 0x53: C64(LTS)
    case 0x54: C64(LTL)
    case 0x55: C64(GTS)
    case 0x56: C64(GTL)
    case 0x57: C64(!GTS)
    case 0x58: C64(!GTL)
    case 0x59: C64(!LTS)
    case 0x5A: C64(!LTL)
    case 0x5B: case 0x5C: case 0x5D: case 0x5E: case 0x5F: case 0x60:
        sp--; x = fpro(X); y = fpro(Y); i = fcmpd(x, y); op -= 0x5B;
        goto fcmp;
    case 0x61: case 0x62: case 0x63: case 0x64: case 0x65: case 0x66:
        GW(x, -4) GW(y, -2) sp -= 3; i = fcmpd(x, y); op -= 0x61;
    fcmp:
        switch (op) {
        case 0: X = i == 0; break;
        case 1: X = i != 0; break;
        case 2: X = i == -1; break;
        case 3: X = i == 1; break;
        case 4: X = i == -1 || i == 0; break;
        default: X = i == 1 || i == 0;
        }
        break;
    case 0x67: X = (u32)clz32(X); break;
    case 0x68: X = (u32)ctz32(X); break;
    case 0x69: X = (u32)pop32(X); break;
    case 0x6D: sp--; if (!Y) TRAP(TDIV)
               if (Y == 0xFFFFFFFFu) {
                   if (X == 0x80000000u) TRAP(TOVF)
                   X = 0u - X;
               } else X = (u32)(SI(X) / SI(Y));
               break;
    case 0x6E: sp--; if (!Y) TRAP(TDIV) X = X / Y; break;
    case 0x6F: sp--; if (!Y) TRAP(TDIV)
               X = Y == 0xFFFFFFFFu ? 0 : (u32)(SI(X) % SI(Y)); break;
    case 0x70: sp--; if (!Y) TRAP(TDIV) X = X % Y; break;
    case 0x77: sp--; i = Y & 31; if (i) X = X << i | X >> (32 - i); break;
    case 0x78: sp--; i = Y & 31; if (i) X = X >> i | X << (32 - i); break;
    case 0x79: X = sp[-2] ? (u32)clz32(sp[-2]) : 32 + (u32)clz32(X);
               sp[-2] = 0; break;
    case 0x7A: X = X ? (u32)ctz32(X) : 32 + (u32)ctz32(sp[-2]);
               sp[-2] = 0; break;
    case 0x7B: X = (u32)(pop32(X) + pop32(sp[-2])); sp[-2] = 0; break;
    case 0x7C: sp -= 2; a = X + sp[1];
               sp[-2] += sp[0] + (a < sp[1]); X = a; break;
    case 0x7D: sp -= 2; a = X; X = a - sp[1];
               sp[-2] -= sp[0] + (a < sp[1]); break;
    case 0x7E: GW(x, -4) GW(y, -2) sp -= 2; z = mul64(x, y); PW(-2, z)
               break;
    case 0x7F: case 0x80: case 0x81: case 0x82:
        GW(x, -4) GW(y, -2) sp -= 2;
        if (ISZ(y)) TRAP(TDIV)
        a = b = 0;
        if (op == 0x7F || op == 0x81) {
            a = x.h >> 31; b = y.h >> 31;
            if (a) x = neg64(x);
            if (b) y = neg64(y);
            if (op == 0x7F && a && b && x.h == 0x80000000u && !x.l &&
                !y.h && y.l == 1) TRAP(TOVF)
        }
        z = divu64(x, y, &x);
        if (op <= 0x80) { if (a != b) z = neg64(z); PW(-2, z) }
        else { if (a) x = neg64(x); PW(-2, x) }
        break;
    case 0x83: sp -= 2; sp[-2] &= sp[0]; X &= sp[1]; break;
    case 0x84: sp -= 2; sp[-2] |= sp[0]; X |= sp[1]; break;
    case 0x85: sp -= 2; sp[-2] ^= sp[0]; X ^= sp[1]; break;
    case 0x86: case 0x87: case 0x88: case 0x89: case 0x8A:
        i = sp[-1] & 63; sp -= 2; GW(x, -2)
        switch (op) {
        case 0x86: x = shl64(x, i); break;
        case 0x87: x = sar64(x, i); break;
        case 0x88: x = shr64(x, i); break;
        case 0x8A: i = (64 - i) & 63;    /* rotr: rotl of the rest */
        default:
            if (i) { y = shr64(x, 64 - i); x = shl64(x, i);
                     x.h |= y.h; x.l |= y.l; }
        }
        PW(-2, x) break;
    case 0x8B: X &= 0x7FFFFFFFu; break;
    case 0x8C: X ^= 0x80000000u; break;
    case 0x8D: x = fround(fpro(X), 2); X = fdem(x); break;
    case 0x8E: x = fround(fpro(X), 1); X = fdem(x); break;
    case 0x8F: x = fround(fpro(X), 3); X = fdem(x); break;
    case 0x90: x = fround(fpro(X), 0); X = fdem(x); break;
    case 0x91: x = fsqrtd(fpro(X)); X = fdem(x); break;
    case 0x92: case 0x93: case 0x94: case 0x95: case 0x96: case 0x97:
        sp--; x = fpro(X); y = fpro(Y);
        switch (op) {
        case 0x92: x = fadd(x, y); break;
        case 0x93: x = fsub(x, y); break;
        case 0x94: x = fmul(x, y); break;
        case 0x95: x = fdiv(x, y); break;
        case 0x96: x = fminm(x, y, 0); break;
        default: x = fminm(x, y, 1);
        }
        X = fdem(x); break;
    case 0x98: B32((X & 0x7FFFFFFFu) | (Y & 0x80000000u))
    case 0x99: sp[-2] &= 0x7FFFFFFFu; break;
    case 0x9A: sp[-2] ^= 0x80000000u; break;
    case 0x9B: case 0x9C: case 0x9D: case 0x9E: case 0x9F:
        GW(x, -2)
        x = op == 0x9F ? fsqrtd(x) : fround(x, op == 0x9B ? 2 :
            op == 0x9C ? 1 : op == 0x9D ? 3 : 0);
        PW(-2, x) break;
    case 0xA0: case 0xA1: case 0xA2: case 0xA3: case 0xA4: case 0xA5:
        GW(x, -4) GW(y, -2) sp -= 2;
        switch (op) {
        case 0xA0: x = fadd(x, y); break;
        case 0xA1: x = fsub(x, y); break;
        case 0xA2: x = fmul(x, y); break;
        case 0xA3: x = fdiv(x, y); break;
        case 0xA4: x = fminm(x, y, 0); break;
        default: x = fminm(x, y, 1);
        }
        PW(-2, x) break;
    case 0xA6: sp -= 2;
        sp[-2] = (sp[-2] & 0x7FFFFFFFu) | (sp[0] & 0x80000000u); break;
    case 0xA7: sp--; X = Y; break;
    case 0xA8: case 0xA9: case 0xAE: case 0xAF:
        x = fpro(X); i = ftoi(x, op < 0xAC ? 32 : 64, !(op & 1), &z);
        goto conv;
    case 0xAA: case 0xAB: case 0xB0: case 0xB1:
        GW(x, -2) sp--;
        i = ftoi(x, op < 0xAC ? 32 : 64, !(op & 1), &z);
    conv:
        if (i) TRAP(i == 1 ? "invalid conversion to integer" : TOVF)
        if (op < 0xAC) X = z.l; else { X = z.h; *sp++ = z.l; }
        break;
    case 200: case 201: case 204: case 205:
        x = fpro(X); ftoi(x, op < 204 ? 32 : 64, !(op & 1), &z);
        if (op < 204) X = z.l; else { X = z.h; *sp++ = z.l; }
        break;
    case 202: case 203: case 206: case 207:
        GW(x, -2) sp--; ftoi(x, op < 204 ? 32 : 64, !(op & 1), &z);
        if (op < 204) X = z.l; else { X = z.h; *sp++ = z.l; }
        break;
    case 0xAC: a = X; X = SGNX(a); *sp++ = a; break;
    case 0xAD: a = X; X = 0; *sp++ = a; break;
    case 0xB2: x.l = X; x.h = SGNX(x.l); X = fromis(x, 1); break;
    case 0xB3: x.l = X; x.h = 0; X = fromis(x, 0); break;
    case 0xB4: case 0xB5: GW(x, -2) sp--; X = fromis(x, op == 0xB4); break;
    case 0xB6: GW(x, -2) sp--; X = fdem(x); break;
    case 0xB7: x.l = X; x.h = SGNX(x.l); x = fromi(x, 1); sp++; PW(-2, x)
               break;
    case 0xB8: x.l = X; x.h = 0; x = fromi(x, 0); sp++; PW(-2, x) break;
    case 0xB9: case 0xBA: GW(x, -2) x = fromi(x, op == 0xB9); PW(-2, x)
               break;
    case 0xBB: x = fpro(X); sp++; PW(-2, x) break;
    case 0xC0: a = X & 255; X = X8(a); break;
    case 0xC1: a = X & 65535; X = X16(a); break;
    case 0xC2: a = X & 255; X = X8(a); sp[-2] = SGNX(X); break;
    case 0xC3: a = X & 65535; X = X16(a); sp[-2] = SGNX(X); break;
    case 0xC4: sp[-2] = SGNX(X); break;

    case O_MINIT:
        i = *pc++; sp -= 3; m = in->mm[0];
        a = in->dadrop[i] ? 0 : in->m->da[i].n;
        if (sp[1] > a || sp[2] > a - sp[1] || !INMEM(m, sp[0], sp[2]))
            goto oob;
        if (!mneed(m, sp[0] + sp[2])) goto nomem;
        mput(m, sp[0], in->m->da[i].d + sp[1], sp[2]); RMEM break;
    case O_DDROP: in->dadrop[*pc++] = 1; break;
    case O_MCOPY:
        sp -= 3; m = in->mm[0];
        if (!INMEM(m, sp[0], sp[2]) || !INMEM(m, sp[1], sp[2])) goto oob;
        if (!mneed(m, sp[0] + sp[2]) || !mneed(m, sp[1] + sp[2])) goto nomem;
        mcopy(m, sp[0], m, sp[1], sp[2]); RMEM break;
    case O_MFILL:
        sp -= 3; m = in->mm[0];
        if (!INMEM(m, sp[0], sp[2])) goto oob;
        if (!mneed(m, sp[0] + sp[2])) goto nomem;
        mfill(m, sp[0], sp[1] & 255, sp[2]); RMEM break;
    case O_TINIT:
        i = pc[0]; tb = in->tb[pc[1]]; pc += 2; sp -= 3;
        a = in->eldrop[i] ? 0 : in->m->el[i].n;
        if (sp[1] > a || sp[2] > a - sp[1] || sp[0] > tb->n ||
            sp[2] > tb->n - sp[0]) TRAP(TTAB)
        memcpy(tb->e + sp[0], in->elv[i] + sp[1], sp[2] * 4); break;
    case O_EDROP: in->eldrop[*pc++] = 1; break;
    case O_TCOPY:
        tb = in->tb[pc[0]]; tc = in->tb[pc[1]]; pc += 2; sp -= 3;
        if (sp[0] > tb->n || sp[2] > tb->n - sp[0] || sp[1] > tc->n ||
            sp[2] > tc->n - sp[1]) TRAP(TTAB)
        memmove(tb->e + sp[0], tc->e + sp[1], sp[2] * 4); break;
    case O_TGROW: tb = in->tb[*pc++]; sp--; X = tgrow(tb, Y, X); break;
    case O_TSIZE: *sp++ = in->tb[*pc++]->n; break;
    case O_TFILL:
        tb = in->tb[*pc++]; sp -= 3;
        if (sp[0] > tb->n || sp[2] > tb->n - sp[0]) TRAP(TTAB)
        for (a = sp[0], b = sp[2]; b; b--) tb->e[a++] = sp[1];
        break;
    case O_ATOM:
        fr->pc = pc + 3; fr->nr = 0; t->sp = sp;
#ifdef WFAST
        if (s.npc == fr->pc) fr->nr = s.nat;
#endif
        i = watom(t, in->mm[0], *pc, U2(pc + 1), &t->sp);
        if (i) return i;
        pc += 3; RMEM break;
    case O_THROW:
        fn = 0; b = U2(pc); pc += 2; sp -= in->tg[b]->ty->pc;
        t->sp = sp; t->exn = exnew(in->tg[b], sp);
        fr->pc = pc; fr->nr = 0; goto raise;
    case O_THREF:
        if (!*--sp) TRAP("null exception reference")
        t->exn = *sp; fr->pc = pc; fr->nr = 0;
    raise:                               /* t->exn; frames have their pc */
        e = exget(t->exn);
        for (; t->nf > base; t->nf--) {
            fr = t->fr + t->nf - 1; f = fr->f; a = (u32)(fr->pc - f->code);
            for (tr = f->tr, i = f->ntr; i; i--) {
                tr = f->tr + i - 1;      /* the last to open: inside */
                if (a <= tr->from || a > tr->to) continue;
                for (k = tr->c, c = (u32)tr->n; c; c--, k++)
                    if (k->kind > 1 || f->in->tg[k->tag] == e->tag) {
                        sp = fr->fp + f->nloc + tr->hc;
                        if (k->kind < 2)
                            for (b = 0; b < (u32)e->tag->ty->pc; b++)
                                *sp++ = e->v[b];
                        if (k->kind & 1) *sp++ = t->exn;
                        fr->pc = f->code + k->at; fr->nr = 0;
                        t->sp = sp; t->exn = 0;
                        goto frame;
                    }
            }
        }
        t->msg = "uncaught exception"; return R_THROW;
    default: TRAP("internal error: unknown code")
    } }
    }
touch:                                   /* does it exist, but not yet? */
    if (a >= b && INMEM(in->mm[0], a, c)) {
        if (!mneed(in->mm[0], a + c)) goto nomem;
        RMEM pc = ip;                    /* and again */
        goto loop;
    }
oob:
    t->msg = TOOB; goto trap;
nomem:
    t->msg = "out of storage";
trap:
    fr->pc = pc; t->sp = fp + f->nloc + f->maxst;
    return R_TRAP;
}
int wenter(Thr *t, Fn *f, cell *a)
{
    int i; cell *sp = t->sp, *q = sp; Frame *fr;
    if (!f->code && !wcomp(f->in->m, f->ix, f)) {
        t->msg = werr; return R_TRAP;
    }
    if (t->nf == t->maxf || t->lim - sp < f->nloc + f->maxst +
        f->ty->rc + 8) { t->msg = TSTK; return R_TRAP; }
    for (i = 0; i < f->ty->pc; i++) *q++ = a[i];
    fr = t->fr + t->nf++; fr->f = f; fr->fp = sp; fr->pc = f->code;
    fr->nr = 0;
#ifdef WFAST
    if (wheat == 1) wjit(f);
    if (f->nat) fr->nr = f->nat + 4;
#endif
    while (q < sp + f->nloc) *q++ = 0;
    t->sp = q;
    return R_OK;
}
/* to the end, without other threads */
int wcall(Thr *t, Fn *f, cell *a, cell *r)
{
    int i, rc, nf = t->nf; cell *sp = t->sp;
    if (f->host) {
        if (t->lim - sp < f->ty->pc + f->ty->rc + 8) {
            t->msg = TSTK; return R_TRAP;
        }
        for (i = 0; i < f->ty->pc; i++) sp[i] = a[i];
        t->sp = sp + f->ty->pc; rc = f->host(t, f, sp);
    } else {
        rc = wenter(t, f, a);
        while (!rc) {
            t->quant = 1000000; rc = wrun(t, nf);
            if (rc == R_YIELD) { rc = R_OK; continue; }
            if (rc == R_BLOCK) {         /* nobody will wake it */
                t->waits = 0;
                if (t->until.h == 0xFFFFFFFFu) {
                    t->msg = "deadlock"; rc = R_TRAP; break;
                }
                *t->wr = 2; rc = R_OK; continue;
            }
            break;
        }
    }
    if (!rc) for (i = 0; i < f->ty->rc; i++) r[i] = sp[i];
    t->sp = sp; t->nf = nf;
    return rc;
}
