/* WASM/CMS: a WebAssembly interpreter for CMS on a System/370.
   Plain C89. No 64-bit integers and no floating point (GCC 3.2.3 for
   the 370 breaks with the first, and the machine has no IEEE for the
   second). Global and static names have at most 8 characters and do
   not differ only in case: the assembler requires it. */
#ifndef WASM_H
#define WASM_H
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef struct { u32 h, l; } W;          /* 64 bits */
typedef u32 cell;                        /* stack cell; i64, f64: two */

/* Byte order. In a big-endian machine the linear memory keeps each
   aligned word in the machine's order, so that byte A is at A^3 and an
   aligned i32.load is one load instruction. */
#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
#define BX 0
#else
#define BX 3
#endif

#define T_I32 0x7F
#define T_I64 0x7E
#define T_F32 0x7D
#define T_F64 0x7C
#define T_FUN 0x70
#define T_EXT 0x6F
#define T_EXN 0x69
#define CELLS(t) ((t) == T_I64 || (t) == T_F64 ? 2 : 1)
#define ISREF(t) ((t) == T_FUN || (t) == T_EXT || (t) == T_EXN)

typedef struct { int np, nr, pc, rc; u8 *p, *r; } Type;
typedef struct Inst Inst;
typedef struct Thr Thr;
typedef struct Fn Fn;
/* a host function: arguments at A, results at A. Returns an R_ code */
typedef int (*Host)(Thr *t, Fn *f, cell *a);
/* a catch: KIND 0 catch, 1 catch_ref, 2 catch_all, 3 catch_all_ref */
typedef struct { u8 kind; u32 tag, at; } Cat;
typedef struct { u32 from, to; int hc, n; Cat *c; } Try;
struct Fn {
    Type *ty; Inst *in; u32 ix; u16 *code; u32 ncode;
    int nloc, maxst, ntr; Try *tr; Host host; void *ud; u32 id;
    int fsb, zo, zb;                     /* bytes: the frame; locals to */
                                         /* clear, from, and how many - 1 */
    u8 *nat; int heat; u32 *res;         /* WJIT: its code; calls left */
};
/* SIZE is what the program sees; HAVE, what really exists: storage is
   asked for when it is touched, because in CMS there is no paging of
   what was never used that saves us from the 16 MB */
typedef struct { u8 *d; u32 size, pages, max, have; int shared, fix;
                 u32 cap; } Mem;         /* CAP: over the 16 MB, how much */
typedef struct { u32 *e; u32 n, max; u8 ty; } Tab;
typedef struct { u8 ty, mut; cell v[2]; } Glo;
typedef struct { Type *ty; } Tag;
typedef struct { Tag *tag; cell *v; u8 used; } Exn;  /* exnref n: n-1 */
#define NOMAX 0xFFFFFFFFu

typedef struct { u8 *s; u32 n; } Str;    /* bytes, UTF-8 */
#define K_FUN 0
#define K_TAB 1
#define K_MEM 2
#define K_GLO 3
#define K_TAG 4
typedef struct { Str mod, nam; int kind; Type *ty; u8 vt, mut;
                 u32 min, max; int shared; } Imp;
typedef struct { Str nam; int kind; u32 ix; } Exp;
typedef struct { u8 op; u32 ix; cell v[2]; } Cex;    /* constant expr */
typedef struct { u8 mode, ty; u32 tab, n; Cex off, *e; } Elem;
typedef struct { u8 mode; u32 mem, n; Cex off; u8 *d; } Data;
typedef struct { u8 ty, mut; Cex x; } Gdef;
typedef struct { u32 min, max; u8 ty, shared; } Lim;

typedef struct {                         /* a module, decoded */
    u8 *buf; u32 len;
    u32 nty, nim, nfn, ntb, nmm, ngl, nex, nel, nda;
    u32 ntg, xim, *tgt;                  /* tags; their types */
    u32 fim, tim, mim, gim;              /* how many are imported */
    Type *ty; Imp *im; u32 *fty; Lim *tb, *mm; Gdef *gl; Exp *ex;
    Elem *el; Data *da; u8 **bod, **ben; u8 *decl;
    int start, hasdc, shared; u32 ndc;
    u8 *img; u32 nimg;                   /* the memory of a snapshot */
    u8 *pre; u32 npre;                   /* functions already translated */
} Mod;
struct Inst {
    Mod *m; Fn **fn; Tab **tb; Mem **mm; Glo **gl; Tag **tg;
    u8 *eldrop, *dadrop; u32 **elv;
};

typedef struct { Fn *f; u16 *pc; cell *fp;
                 u8 *nr; } Frame;        /* NR: PC, in its code, or 0 */
#define R_OK 0
#define R_TRAP 1
#define R_YIELD 2
#define R_BLOCK 3
#define R_EXIT 4
#define R_THROW 5                        /* nobody caught T->exn */
struct Thr {
    cell *stk, *lim, *sp; Frame *fr; int nf, maxf; char *msg;
    int quant;                           /* loops left in this turn */
    u32 exn;
    /* threads: its own globals, and what it waits for (wsched.c) */
    Inst *root; Glo **gl; Thr *next; u32 tid;
    int waits; Mem *wm; u32 wa; W until; cell *wr;
};

/* CMS: the state for WFAST ASSEMBLE, which knows the distances of this,
   Fn, Frame, Type and Glo */
#if ('A' & 255) == 0xC1
#define WFAST
typedef struct {
    u16 *pc; cell *fp; u8 *mb; u32 ms8; Frame *fr, *frb, *frl; cell *lim;
    Inst *in; Fn **fn; Glo **gl; Type *ty; u32 *tbe, tbn; Fn **fst;
    int quant; void *save; u32 hi;
    u32 msn; u16 *npc; u8 *nat;          /* at NPC, one can go to NAT */
    u32 ret;                             /* it is a return, value and all */
} Fst;
int wfast(Fst *x);
/* in the code, an instruction is where WFAST has it: at V, with its
   number times 4 just before, or, those it has not, in a row at OUT */
typedef struct { u8 *at; u32 out; u16 op[1]; } Ftab;
Ftab *wftab(void);
extern Ftab *wft;
#define OPIN(n) wft->op[n]
#define OPOF(v) ((u32)(v) - wft->out < 1640u ? \
    ((u32)(v) - wft->out) >> 2 : (u32)*(u16 *)(wft->at + (v) - 2) >> 2)
#else
#define OPIN(n) ((n) * 4)
#define OPOF(v) ((v) >> 2)
#endif

/* what an import resolves to */
typedef struct { int kind; Fn *f; Tab *t; Mem *m; Glo *g; Tag *e; } Ext;
typedef int (*Resolve)(Imp *im, Ext *x);

extern char *werr;                       /* last error */
extern Fn **fstore; extern u32 nfst;     /* funcref n is fstore[n-1] */

Mod *wload(u8 *p, u32 n, int check);
int wcomp(Mod *m, u32 fi, Fn *f);        /* validate (f=0) / compile */
Inst *winst(Mod *m, Resolve r, Thr *t, int *rc);
int wexport(Inst *in, u8 *s, u32 n, Ext *x);
Fn *wfnew(Type *ty, Host h, void *ud);
Thr *wthr(u32 cells, int frames);
int wcall(Thr *t, Fn *f, cell *a, cell *r);
int wenter(Thr *t, Fn *f, cell *a);      /* the frame, without running */
void cval(Inst *in, Cex *x, cell *v);
u32 exnew(Tag *tag, cell *v);
Exn *exget(u32 n);
int wrun(Thr *t, int base);
int tmatch(Type *a, Type *b);
void *wmem(u32 n);
Mem *mnew(u32 min, u32 max);
Tab *tnew(u32 min, u32 max, int ty);
u32 mgrow(Mem *m, u32 n);
u32 tgrow(Tab *t, u32 n, u32 v);
extern int wonce;
extern u32 wmaxm;                        /* most bytes of a memory */
int mneed(Mem *m, u32 end);              /* make it exist up to END */
void mput(Mem *m, u32 a, u8 *s, u32 n);  /* host to memory */
void mget(Mem *m, u32 a, u8 *d, u32 n);  /* memory to host */
void mfill(Mem *m, u32 a, int c, u32 n);
void mcopy(Mem *m, u32 d, Mem *q, u32 s, u32 n);
/* the linear memory can be over the 16 MB of 24 bits, in a later CMS. Then
   WHI is not 0, and only these see it, and WFAST: all the rest runs, and
   calls CMS, in 24 bits. WHTEST: the same on Linux, to test it */
extern u32 whi;
extern u32 wmemk;                        /* wmem: MEM= */
#ifdef WFAST
#define HI 1
void whmv(u8 *d, u8 *s, u32 n, u32 l);   /* MVCL; L: of S, and filling */
#endif
#ifdef WHTEST
#define HI 1
void whmv(u8 *d, u8 *s, u32 n, u32 l);
#endif
#ifndef HI
#define HI 0
#define whmv(d, s, n, l)
#endif
int wjit(Fn *f);                         /* to instructions of the 370 */
u8 *wjres(Fn *f, u16 *pc);
void wjend(void);
void wcend(void);                        /* wcomp: its big pieces */
extern u32 wjn, wjb;
extern int wheat;                        /* WJIT: after how many calls */
u8 *whget(u32 n);                        /* wfile: storage up there */
void whput(u8 *p, u32 n);
void whend(void);
#define INMEM(m, a, n) ((n) <= (m)->size && (a) <= (m)->size - (n))

/* wcode: code pages */
int toloc(int c);
int toasc(int c);
int sameas(u8 *s, u32 n, char *lit);
/* wsched, watom: threads and atomic operations */
int watom(Thr *t, Mem *m, int op, u32 off, cell **sp);
int wwait(Thr *t, Mem *m, u32 a, W ns, cell *r);
u32 wnotify(Mem *m, u32 a, u32 n);
int wspawn(Thr *t, Inst *in, u32 arg);
int wsched(Thr *main);
W wnow(void);                            /* nanoseconds */
extern Thr *wthrs;                       /* all of them */
/* wasi */
int wasires(Imp *im, Ext *x);
extern int wargc, wexit;
extern char **wargv;
void wbinty(char *s);                    /* wfile */
int wfend(void);
int wcmres(Imp *im, Ext *x);             /* wcmd */
int wgetc(void);                         /* the standard input */

/* w64 */
W mk64(u32 h, u32 l);
W add64(W a, W b);
W sub64(W a, W b);
W neg64(W a);
W m32u(u32 a, u32 b);
W mul64(W a, W b);
W divu64(W a, W b, W *rem);
W shl64(W a, int s);
W shr64(W a, int s);
W sar64(W a, int s);
int clz32(u32 x);
int ctz32(u32 x);
int pop32(u32 x);
#define LTU(a, b) ((a).h < (b).h || ((a).h == (b).h && (a).l < (b).l))
#define ISZ(a) (((a).h | (a).l) == 0)

/* IEEE 754 in integers */
W fadd(W a, W b);
W fsub(W a, W b);
W fmul(W a, W b);
W fdiv(W a, W b);
W fsqrtd(W a);
W fminm(W a, W b, int max);
W fround(W a, int mode);                 /* 0 near 1 floor 2 ceil 3 trunc */
int fcmpd(W a, W b);                     /* -1 0 1; 2 unordered */
u32 fdem(W a);
W fpro(u32 a);
W fromi(W a, int sgn);                   /* integer to f64 */
u32 fromis(W a, int sgn);                /* integer to f32 */
int ftoi(W a, int bits, int sgn, W *r);  /* 0 ok 1 NaN 2 low 3 high */
u32 g32le(u8 *p);
u32 g32be(u8 *p);
int wimage(Mod *m, Mem *q);              /* 0 if it is not right */
int wsnap(Inst *in);                     /* Linux: writes a snapshot */
#endif
