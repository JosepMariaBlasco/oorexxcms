/* WASM/CMS: internal code, in units of 16 bits, for a machine of
   registers: each value has its place in the frame. An instruction
   starts with its number (OPIN, WASM H). Its operands: d s a b, places in the
   frame, in bytes; c, 16 bits with sign; t, two units, how far the
   target is, in bytes, from t itself; o, an offset under 32768.
   Under 256, the instructions which are not frequent: operands and
   results at the top of the stack, as in WebAssembly and with its
   numbers; the first unit is the place of that top. */
#define O_TRAP 0        /* unreachable */
#define O_TGET 25       /* c table */
#define O_TSET 26
#define O_RNUL 27       /* ref.is_null */
#define O_RFUN 28       /* t function */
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
#define O_ATOM 219      /* c operation, t offset */
#define O_THROW 220     /* t tag */
#define O_THREF 221
/* the frequent ones */
#define O_MOV 256       /* d s */
#define O_MOV2 257      /* d s: two cells */
#define O_C16 258       /* d c */
#define O_C32 259       /* d t: the value */
#define O_C64 260       /* d t t */
#define O_BR 261        /* t */
#define O_BRN 262       /* s t: if it is not zero */
#define O_BRZ 263       /* s t */
#define O_BRU 264       /* k d s t: with k cells */
#define O_BRTAB 265     /* s n(2), then n+1 of: k d s t */
#define O_RET0 266
#define O_RET1 267      /* s */
#define O_RETN 268      /* s k */
#define O_CALL 269      /* t function, s arguments */
#define O_CALLI 270     /* t type, c table, s arguments, s which */
#define O_RCALL 271     /* return_call */
#define O_RCALI 272
#define O_SEL1 273      /* d a b s: a if s, or b */
#define O_SEL2 274
#define O_GG1 275       /* d c: global.get */
#define O_GG2 276
#define O_GS1 277       /* s c */
#define O_GS2 278
#define O_LOOP 279      /* a turn may end here */
#define O_LDA 280       /* d t: i32.load of a fixed address */
#define O_STA 281       /* s t */
#define O_MOVV 282      /* d s s: to D, and to the next one */
#define O_LD 288        /* d a o: 28 to 2F */
#define O_ST 296        /* a s o: 36 to 3B */
/* i32, from NB: eq ne lt_s lt_u gt_s gt_u le_s le_u ge_s ge_u, add sub
   mul, and or xor shl shr_s shr_u */
#define NB 19
#define O_BRR 320       /* d a b */
#define O_BRC 352       /* d a c */
#define O_JRR 384       /* a b t: jump if; the first ten */
#define O_JRC 400       /* a c t */
#define BRRET 0xFFFFFFFFu   /* in a br_table: return */
