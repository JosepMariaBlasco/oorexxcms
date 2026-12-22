/* WASM/CMS: internal code, in units of 16 bits. The numeric and memory
   instructions keep their WebAssembly number; these are the others.
   Immediates: a c = one unit, t = two units (a 32-bit value) */
#define O_TRAP 0        /* unreachable */
#define O_BR 1          /* t */
#define O_BRU 2         /* keep drop t */
#define O_BRZ 3         /* t */
#define O_BRNZ 4        /* t */
#define O_BRTAB 5       /* n(2), then n+1 of: keep drop t */
#define O_RET 6
#define O_CALL 7        /* t function */
#define O_CALLI 8       /* t type, c table */
#define O_DROP 9        /* c cells */
#define O_SEL1 10
#define O_SEL2 11
#define O_LG1 12        /* c: local.get */
#define O_LG2 13
#define O_LS1 14
#define O_LS2 15
#define O_LT1 16
#define O_LT2 17
#define O_GG1 18        /* c: global.get */
#define O_GG2 19
#define O_GS1 20
#define O_GS2 21
#define O_C16 22        /* c, sign extended */
#define O_C32 23        /* t */
#define O_C64 24        /* t t */
#define O_TGET 25       /* c table */
#define O_TSET 26
#define O_RNUL 27       /* ref.is_null */
#define O_RFUN 28       /* t */
#define O_MSIZE 63      /* 3F */
#define O_MGROW 64      /* 40 */
#define O_SAT 200       /* 200..207: trunc_sat, FC 0..7 */
#define O_MINIT 208     /* c data */
#define O_DDROP 209
#define O_MCOPY 210
#define O_MFILL 211
#define O_TINIT 212     /* c elem, c table */
#define O_EDROP 213
#define O_TCOPY 214     /* c dst, c src */
#define O_TGROW 215     /* c */
#define O_TSIZE 216
#define O_TFILL 217
#define O_LOOP 218      /* a turn may end here */
#define O_ATOM 219      /* c operation, t offset */
#define O_THROW 220     /* t tag */
#define O_THREF 221
#define O_RCALL 222     /* t: return_call */
#define O_RCALI 223     /* t type, c table */
#define BRRET 0xFFFFFFFFu   /* in a br_table: return */
