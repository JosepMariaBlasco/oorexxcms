* WASM/CMS: the frequent instructions, in assembler. What each one
* does is in WEXEC C, which does the others too: anything not usual
* (an error, an address which is not aligned, storage not asked for
* yet, a function of the host) comes back to it with the PC at the
* instruction and nothing done. Called as WFAST(&X), an Fst (WASM H).
*
* R6 linear memory   R7 frame (FP)   R8 its length less 8   R9 PC
* R10 = 3   R11, R12 base   R13 the Fst   the others, free
         MACRO
&L       NEXT  &N                  to the one which is &N bytes ahead
&L       LH    1,&N.(,9)
         LA    9,&N.(,9)
         B     0(1,12)
         MEND
         MACRO
&L       GET   &R,&K               the operand at &K
&L       LH    2,&K.(,9)
         L     &R,0(2,7)
         MEND
         MACRO
&L       PUT   &R,&K
&L       LH    2,&K.(,9)
         ST    &R,0(2,7)
         MEND
         MACRO
&L       ADDR  &K,&M               R3: the address; &M 3: a word
&L       LH    2,&K.(,9)
         LH    3,6(,9)
         AL    3,0(2,7)
         BC    3,SLOW              it went round
         CLR   3,8
         BH    SLOW
         AIF   ('&M' EQ '0').E
         LA    4,&M
         NR    4,3
         BNZ   SLOW
.E       MEND
         MACRO
&L       BIG   &M,&T               R5: the last cell; R3: the address
&L       LH    5,2(,9)
         AR    5,7
         S     5,F4
         AIF   ('&T' NE '').T
         L     3,4(,9)
         AGO   .S
.T       L     3,&T.(,9)
.S       AL    3,0(,5)
         BC    3,SLOW
         CLR   3,8
         BH    SLOW
         AIF   ('&M' EQ '0').E
         LA    4,&M
         NR    4,3
         BNZ   SLOW
.E       MEND
         MACRO
&L       OP    &N                  before each one, its number times 4
         DC    Y(4*&N)
&L       DS    0H
         MEND
         MACRO
         JT    &X                  where each one is
         LCLA  &I
&I       SETA  1
.L       AIF   (&I GT N'&SYSLIST).E
         DC    Y(&SYSLIST(&I)-WFAST)
&I       SETA  &I+1
         AGO   .L
.E       MEND
         MACRO
         OUTS  &N
         LCLA  &I
&I       SETA  0
.L       AIF   (&I GE &N).E
         B     SLOW
&I       SETA  &I+1
         AGO   .L
.E       MEND
         MACRO
         JS    &N                  &N which are not here
         LCLA  &I
&I       SETA  0
.L       AIF   (&I GE &N).E
         DC    Y(*-TAB+*-TAB+OUT-WFAST)
&I       SETA  &I+1
         AGO   .L
.E       MEND
         MACRO
&L       ARR   &OP                 d a b
&L       GET   0,4
         LH    2,6(,9)
         &OP   0,0(2,7)
         PUT   0,2
         NEXT  8
         MEND
         MACRO
&L       ARC   &OP                 d a c
&L       GET   0,4
         LH    3,6(,9)
         &OP   0,3
         PUT   0,2
         NEXT  8
         MEND
         MACRO
&L       SHR   &OP
&L       GET   3,6
         N     3,F31
         GET   0,4
         &OP   0,0(3)
         PUT   0,2
         NEXT  8
         MEND
         MACRO
&L       SHC   &OP                 the constant is already under 32
&L       GET   0,4
         LH    3,6(,9)
         &OP   0,0(3)
         PUT   0,2
         NEXT  8
         MEND
         MACRO
&L       VRR   &OP,&M              d a b: 1 or 0
&L       GET   0,4
         LH    2,6(,9)
         &OP   0,0(2,7)
         B&M   ONE
         B     ZERO
         MEND
         MACRO
&L       VRC   &OP,&M
&L       GET   0,4
         LH    3,6(,9)
         &OP   0,3
         B&M   ONE
         B     ZERO
         MEND
         MACRO
&L       JRR   &OP,&M              a b t; &M: the contrary
&L       GET   0,2
         LH    2,4(,9)
         &OP   0,0(2,7)
         B&M   *+20
         A     9,6(,9)
         NEXT  6
         NEXT  10
         MEND
         MACRO
&L       JRC   &OP,&M
&L       GET   0,2
         LH    3,4(,9)
         &OP   0,3
         B&M   *+20
         A     9,6(,9)
         NEXT  6
         NEXT  10
         MEND
         MACRO
&L       LIM   &R                  all of it is there?
&L       CLR   &R,8
         BH    SLOW
         LR    0,&R
         ALR   0,5
         CLR   0,8
         BH    SLOW
         MEND
         MACRO
&L       PREP
&L       LR    1,9
         AH    1,0(,14)
         ST    1,XNPC
         LA    14,2(,14)
         ST    14,XNAT
         MEND
         MACRO
&L       PUSHF &N,&M               between two of WJIT: R3 the Fn
&L       L     15,60(,3)           R4 its frame, R5 and R14: back
         LTR   15,15
         BZ    &M
         L     2,XFR
         C     2,XFRL
         BE    &M
         AR    4,7
         L     0,XLIM
         SR    0,4
         C     0,48(,3)
         BL    &M.2
         ST    5,4(,2)
         ST    14,12(,2)
         LA    2,16(,2)
         ST    2,XFR
         ST    3,0(,2)
         ST    4,8(,2)
         LR    7,4
         LR    9,15
         B     6(,9)
         MEND
WFAST    CSECT
         ENTRY WFTAB,WHMV
         USING WFAST,15
         STM   14,12,12(13)
         LA    12,0(,15)
         DROP  15
         LA    11,4095(,12)
         LA    11,1(,11)
         USING WFAST,12,11
         L     1,0(,1)
         ST    13,XSAVE-X(,1)
         LR    13,1
         USING X,13
         L     9,XPC
         L     7,XFP
         L     6,XMB
         L     8,XMS8
         LA    10,3
         L     2,XHI               is the memory over the 16 MB?
         LTR   2,2
         BZ    LOW
         LA    1,LOW               then, all this in 31 bits:
         OR    1,2
         DC    X'0B01'             BSM 0,1, which a 370 has not
LOW      DS    0H
CNEXT    C     9,XNPC              does its code of the 370 go on here?
         BE    RESNPC
         NEXT  0
RESNPC   L     14,XNAT
RESUME   LR    9,14                R14: at H(the distance to its base)
         SH    9,0(,14)
         B     2(,14)
         DROP  13
         USING WFTAB,15
WFTAB    L     15,=A(TAB-8)        what WCOMP and WEXEC need
         BR    14
         DROP  15
* WHMV(D,S,N,L): MVCL in 31 bits. L: the length of S, and the filling
         USING WHMV,15
WHMV     STM   14,12,12(13)
         LA    15,0(,15)
         L     2,0(,1)
         L     3,8(,1)
         L     4,4(,1)
         L     5,12(,1)
         LA    1,WHM31
         O     1,WHMB
         DC    X'0B01'
WHM31    MVCL  2,4
         LA    1,WHM24             in 31 bits: bit 0 is 0
         DC    X'0B01'
WHM24    LM    14,12,12(13)
         BR    14
WHMB     DC    0F'0',X'80000000'
         DROP  15
         USING X,13
         LTORG
SLOW     ST    9,XPC
         ST    7,XFP
         L     2,XHI
         LTR   2,2
         BZ    BACK
         LA    1,BACK              to 24 bits
         DC    X'0B01'
BACK     DS    0H
         L     13,XSAVE
         LM    14,12,12(13)
         SR    15,15
         BR    14
         DS    0F
         DC    Y(BAILN-WFAST,CEXIT-WFAST,CALLD-WFAST,CALLIN-WFAST)
         DC    Y(NCOPY-WFAST,NFILL-WFAST,CALLJ-WFAST,RETD-WFAST)
         DC    Y(CALD-WFAST,CALD2-WFAST,RETB-WFAST,RETI-WFAST)
         DC    A(WFAST)            for WFTAB: here,
         DC    A(OUT-WFAST)        those which go out,
TAB      EQU   *                   and each one, by number: WOPS H
         JS    40
         JT    B28                                          40
         JS    3
         JT    B2C,B2D                                      44
         JS    63
         JT    DIVS                                         109
         JS    82
         JT    EXT8,EXT16                                   192
         JS    16
         JT    COPY,FILL                                    210
         JS    7
         JT    ATOM                                         219
         JS    36
         JT    MOV,MOV2,C16,C32,C64,BR,BRN,BRZ              256
         JS    1
         JT    BRTAB,RET0,RET1                              265
         JS    1
         JT    CALL,CALLI                                   269
         JS    2
         JT    SEL1                                         273
         JS    1
         JT    GG1                                          275
         JS    1
         JT    GS1                                          277
         JS    1
         JT    LOOP,LDA,STA,MOVV                            279
         JS    5
         JT    LD28,LD29                                    288
         JS    2
         JT    LD2C,LD2D,LD2E,LD2F,ST36,ST37                292
         JS    2
         JT    ST3A,ST3B                                    300
         JS    18
         JT    REQ,RNE,RLS,RLU,RGS,RGU,RMS,RMU              320
         JT    RHS,RHU,RADD,RSUB,RMUL,RAND,ROR,RXOR         328
         JT    RSHL,RSAR,RSHR                               336
         JS    13
         JT    CEQ,CNE,CLS,CLU,CGS,CGU,CMS,CMU              352
         JT    CHS,CHU,CADD                                 360
         JS    1
         JT    CMUL,CAND,COR,CXOR,CSHL,CSAR,CSHR            364
         JS    13
         JT    JEQ,JNE,JLS,JLU,JGS,JGU,JMS,JMU              384
         JT    JHS,JHU                                      392
         JS    6
         JT    KEQ,KNE,KLS,KLU,KGS,KGU,KMS,KMU              400
         JT    KHS,KHU                                      408
         DS    0F
OUT      EQU   *
         OUTS  410
MOV      OP    256
         GET   0,4
         PUT   0,2
         NEXT  6
MOVV     OP    282
         GET   0,4                 to D, and to the next
         GET   3,6
         LH    2,2(,9)
         LA    2,0(2,7)
         ST    0,0(,2)
         ST    3,4(,2)
         NEXT  8
MOV2     OP    257
         LH    2,4(,9)
         LA    2,0(2,7)
         LH    3,2(,9)
         LA    3,0(3,7)
         MVC   0(8,3),0(2)
         NEXT  6
C16      OP    258
         LH    0,4(,9)
         PUT   0,2
         NEXT  6
C32      OP    259
         L     0,4(,9)
         PUT   0,2
         NEXT  8
C64      OP    260
         LH    2,2(,9)
         LA    2,0(2,7)
         MVC   0(8,2),4(9)
         NEXT  12
BR       OP    261
         A     9,2(,9)
         NEXT  2
BRN      OP    262
         GET   0,2
         LTR   0,0
         BZ    BRNN
BRNT     A     9,4(,9)
         NEXT  4
BRZ      OP    263
         GET   0,2
         LTR   0,0
         BZ    BRNT
BRNN     NEXT  8
BRTAB    OP    265
         GET   3,2
         CL    3,4(,9)
         BNH   *+8
         L     3,4(,9)
         MH    3,H10
         LA    3,8(3,9)            its entry
         CLC   0(2,3),H0           with values?
         BNE   SLOW
         CLC   6(4,3),FM1          a return?
         BE    SLOW
         LR    9,3
         A     9,6(,3)
         NEXT  6
SEL1     OP    273
         GET   0,8
         LTR   0,0
         GET   0,4
         BNZ   *+12
         GET   0,6
         PUT   0,2
         NEXT  10
GG1      OP    275
         LH    2,4(,9)
         SLL   2,2
         A     2,XGL
         L     3,0(,2)
         L     0,4(,3)
         PUT   0,2
         NEXT  6
GS1      OP    277
         GET   0,2
         LH    2,4(,9)
         SLL   2,2
         A     2,XGL
         L     3,0(,2)
         ST    0,4(,3)
         NEXT  6
LOOP     OP    279
         L     1,XQUANT
         BCT   1,*+8
         B     SLOW
         ST    1,XQUANT
         NEXT  2
* functions
* from the code that WJIT makes: R9 is its base, R1 at H(units) for the
* instruction which it leaves; or R9 is it, and R14 at H(its bytes) and
* at where to come back
BAILN    L     9,0(,9)
         LH    2,0(,1)
         N     2,FFFFF
         AR    9,2
         AR    9,2
         B     SLOW
CEXIT    PREP
         B     SLOW
* a call, to any; one to the same instance; and return, with
* the value in its place already, and R1 as in BAILN
CALLJ    LR    9,5
         S     9,F8
         B     CALLC
CALLD    PUSHF 8,CALD
CALD2    SR    4,7
CALD     LR    9,5
         S     9,F8
         B     CALLC
RETD     L     4,XFR
         C     4,XFRB
         BE    RETB
         S     4,F16
         L     14,12(,4)
         LTR   14,14
         BZ    RETI
         ST    4,XFR
         L     7,8(,4)
         B     RESUME
RETB     MVI   XRET+3,1            WEXEC returns; the value is there
         B     BAILN
RETI     L     5,0(,4)             to one which is interpreted
         L     0,4(,5)
         C     0,XIN
         BNE   RETB
         ST    4,XFR
         L     7,8(,4)
         L     9,4(,4)
         NEXT  0
NCOPY    PREP
         B     COPY
NFILL    PREP
         B     FILL
CALL     OP    269
         L     2,2(,9)
         SLL   2,2
         A     2,XFN
         L     3,0(,2)             the Fn
         LH    4,6(,9)             the new frame
         LA    5,8(,9)             where to come back
         SR    14,14               and R14, if it is to code of WJIT
CALLC    L     15,12(,3)           compiled, and not of the host?
         LTR   15,15
         BZ    CSLOW
         L     0,4(,3)             the same instance?
         C     0,XIN
         BNE   CSLOW
         L     2,XFR
         C     2,XFRL              the last frame?
         BE    CSLOW
         AR    4,7
         L     0,XLIM
         SR    0,4
         C     0,48(,3)            cells enough?
         BL    CSLOW
         L     1,56(,3)            bytes of locals to clear, less 1
         LTR   1,1
         BM    CALLN
         C     1,F255
         BH    CSLOW
         LR    0,14
         L     14,52(,3)
         AR    14,4
         EX    1,CLEAR
         LR    14,0
CALLN    ST    5,4(,2)
         ST    14,12(,2)
         LA    2,16(,2)
         ST    2,XFR
         ST    3,0(,2)
         ST    4,8(,2)
         LR    7,4
         L     9,60(,3)            is there code of the 370?
         LTR   9,9
         BNZ   6(,9)
         LR    9,15
         L     1,64(,3)            its calls, before there is
         BCT   1,CALLO
         ST    1,64(,3)
         B     SLOW                now: WEXEC sees it
CALLO    ST    1,64(,3)
         NEXT  0
CSLOW    LTR   14,14
         BZ    SLOW
         ST    5,XNPC
         ST    14,XNAT
         B     SLOW
CLEAR    XC    0(0,14),0(14)
CALLI    OP    270
         SR    14,14
CALLIN   CLC   6(2,9),H0           table 0
         BNE   SLOW
         GET   3,10
         CL    3,XTBN
         BNL   SLOW
         SLL   3,2
         A     3,XTBE
         L     3,0(,3)
         LTR   3,3
         BZ    SLOW
         SLL   3,2
         A     3,XFST
         L     3,0(,3)
         L     4,2(,9)
         MH    4,H24
         A     4,XTY
         C     4,0(,3)             its type, the very same?
         BNE   SLOW
         LH    4,8(,9)
         LA    5,12(,9)
         LTR   14,14
         BZ    CALLC
         L     0,4(,3)
         C     0,XIN
         BNE   CALLC
         PUSHF 12,CALE
CALE2    SR    4,7
CALE     B     CALLC
RET1     OP    267
         L     3,XFR
         C     3,XFRB              the first one?
         BE    SLOW
         LR    4,3
         S     4,F16
         L     5,0(,4)
         L     0,4(,5)
         C     0,XIN
         BNE   SLOW
         GET   0,2
         ST    0,0(,7)
         B     RETC
RET0     OP    266
         L     3,XFR
         C     3,XFRB
         BE    SLOW
         LR    4,3
         S     4,F16
         L     5,0(,4)
         L     0,4(,5)
         C     0,XIN
         BNE   SLOW
RETC     ST    4,XFR
         L     7,8(,4)
         L     14,12(,4)
         LTR   14,14
         BNZ   RESUME
         L     9,4(,4)
         NEXT  0
* memory: byte A is at A xor 3
LDA      OP    280
         L     3,4(,9)             d t: a fixed address
         CLR   3,8
         BH    SLOW
         LR    4,3
         NR    4,10
         BNZ   SLOW
         L     0,0(3,6)
         PUT   0,2
         NEXT  8
STA      OP    281
         L     3,4(,9)
         CLR   3,8
         BH    SLOW
         LR    4,3
         NR    4,10
         BNZ   SLOW
         GET   0,2
         ST    0,0(3,6)
         NEXT  8
LD28     OP    288
         ADDR  4,3
         L     0,0(3,6)
         PUT   0,2
         NEXT  8
LD29     OP    289
         ADDR  4,3
         LA    3,0(3,6)
         LM    4,5,0(3)
         LH    2,2(,9)
         LA    2,0(2,7)
         ST    5,0(,2)
         ST    4,4(,2)
         NEXT  8
LD2C     OP    292
         ADDR  4,0
         XR    3,10
         SR    0,0
         IC    0,0(3,6)
         SLL   0,24
         SRA   0,24
         PUT   0,2
         NEXT  8
LD2D     OP    293
         ADDR  4,0
         XR    3,10
         SR    0,0
         IC    0,0(3,6)
         PUT   0,2
         NEXT  8
LD2E     OP    294
         ADDR  4,1
         X     3,F2
         LH    0,0(3,6)
         PUT   0,2
         NEXT  8
LD2F     OP    295
         ADDR  4,1
         X     3,F2
         LH    0,0(3,6)
         N     0,FFFFF
         PUT   0,2
         NEXT  8
ST36     OP    296
         ADDR  2,3
         GET   0,4
         ST    0,0(3,6)
         NEXT  8
ST37     OP    297
         ADDR  2,3
         LH    2,4(,9)
         LA    2,0(2,7)
         LM    4,5,0(2)
         LA    3,0(3,6)
         ST    5,0(,3)
         ST    4,4(,3)
         NEXT  8
ST3A     OP    300
         ADDR  2,0
         XR    3,10
         GET   0,4
         STC   0,0(3,6)
         NEXT  8
ST3B     OP    301
         ADDR  2,1
         X     3,F2
         GET   0,4
         STH   0,0(3,6)
         NEXT  8
* the same with a distance of 32 bits, and others of the stack: S T
B28      OP    40
         BIG   3
         L     0,0(3,6)
         ST    0,0(,5)
         NEXT  8
B2C      OP    44
         BIG   0
         XR    3,10
         SR    0,0
         IC    0,0(3,6)
         SLL   0,24
         SRA   0,24
         ST    0,0(,5)
         NEXT  8
B2D      OP    45
         BIG   0
         XR    3,10
         SR    0,0
         IC    0,0(3,6)
         ST    0,0(,5)
         NEXT  8
EXT8     OP    192
         LH    5,2(,9)
         AR    5,7
         BCTR  5,0                 the last byte of the cell
         SR    0,0
         IC    0,0(,5)
         SLL   0,24
         SRA   0,24
         S     5,F3
         ST    0,0(,5)
         NEXT  4
EXT16    OP    193
         LH    5,2(,9)
         AR    5,7
         S     5,F4
         LH    0,2(,5)
         ST    0,0(,5)
         NEXT  4
DIVS     OP    109
         LH    5,2(,9)
         AR    5,7
         S     5,F8
         L     3,4(,5)
         LTR   3,3                 only by more than 0
         BNP   SLOW
         L     0,0(,5)
         SRDA  0,32
         DR    0,3
         ST    1,0(,5)
         NEXT  4
ATOM     OP    219                 S C T: only two loads
         LH    0,4(,9)
         CH    0,H18               i32.atomic.load8_u
         BE    ATOM8
         CH    0,H16               i32.atomic.load
         BNE   SLOW
         BIG   3,6
         L     0,0(3,6)
         ST    0,0(,5)
         NEXT  10
ATOM8    BIG   0,6
         XR    3,10
         SR    0,0
         IC    0,0(3,6)
         ST    0,0(,5)
         NEXT  10
* memory.copy and memory.fill: D S N, or D byte N. Whole words with
* MVC or MVCL, and what is left, byte by byte. R3 D, R4 S, R5 N
COPY     OP    210
         LH    15,2(,9)
         AR    15,7
         S     15,F12
         LM    3,5,0(15)
         LTR   5,5
         BZ    SLOW
         CLR   5,8
         BH    SLOW
         LIM   3
         LIM   4
         C     5,F4
         BL    COPB
         LR    0,3
         XR    0,4
         NR    0,10
         BNZ   COPB                not in step
         LR    0,3
         SLR   0,4
         CLR   0,5
         BL    COPD                D is inside of S: from the end
         LCR   2,3
         NR    2,10
         BZ    COPU
         SR    5,2
         BAL   14,BYUP
COPU     LR    2,5
         N     2,FM4
         BZ    COPT
         NR    5,10
         LA    1,0(3,6)
         LA    15,0(4,6)
         AR    3,2
         AR    4,2
COPL     C     2,F256
         BNH   COPE
         MVC   0(256,1),0(15)
         LA    1,256(,1)
         LA    15,256(,15)
         S     2,F256
         B     COPL
COPE     BCTR  2,0
         EX    2,COPM
COPT     LTR   2,5
         BZ    COPX
         BAL   14,BYUP
COPX     LA    9,4(,9)
         B     CNEXT
COPM     MVC   0(0,1),0(15)
COPB     LR    2,5                 all of it by bytes
         CLR   3,4
         BH    COPC
         BAL   14,BYUP
         B     COPX
COPC     AR    3,5
         AR    4,5
         BAL   14,BYDN
         B     COPX
COPD     AR    3,5
         AR    4,5
         LR    2,3
         NR    2,10
         BZ    COPV
         SR    5,2
         BAL   14,BYDN
COPV     LR    2,5
         SRL   2,2
         LTR   2,2
         BZ    COPZ
         NR    5,10
COPW     S     3,F4
         S     4,F4
         L     0,0(4,6)
         ST    0,0(3,6)
         BCT   2,COPW
COPZ     LTR   2,5
         BZ    COPX
         BAL   14,BYDN
         B     COPX
BYUP     LR    1,4                 R2 bytes, and D and S go on
         XR    1,10
         IC    0,0(1,6)
         LR    1,3
         XR    1,10
         STC   0,0(1,6)
         LA    3,1(,3)
         LA    4,1(,4)
         BCT   2,BYUP
         BR    14
BYDN     BCTR  3,0                 the same, backwards
         BCTR  4,0
         LR    1,4
         XR    1,10
         IC    0,0(1,6)
         LR    1,3
         XR    1,10
         STC   0,0(1,6)
         BCT   2,BYDN
         BR    14
FILL     OP    211
         LH    15,2(,9)
         AR    15,7
         S     15,F12
         LM    3,5,0(15)
         LTR   5,5
         BZ    SLOW
         CLR   5,8
         BH    SLOW
         C     5,F16M              the most of a MVCL
         BNL   SLOW
         LIM   3
         LR    2,5
         C     5,F4
         BL    FILT
         LCR   2,3
         NR    2,10
         BZ    FILW
         SR    5,2
         BAL   14,FIBY
FILW     LR    1,5
         N     1,FM4
         BZ    FILE
         LA    0,0(3,6)
         AR    3,1
         NR    5,10
         LR    15,4                the byte, and nothing to move
         SLL   15,24
         LR    14,0
         MVCL  0,14
FILE     LTR   2,5
         BZ    COPX
FILT     BAL   14,FIBY
         B     COPX
FIBY     LR    1,3
         XR    1,10
         STC   4,0(1,6)
         LA    3,1(,3)
         BCT   2,FIBY
         BR    14
* arithmetic: R with two places, C with a constant
RADD     OP    330
         ARR   AL
RSUB     OP    331
         ARR   SL
RAND     OP    333
         ARR   N
ROR      OP    334
         ARR   O
RXOR     OP    335
         ARR   X
RSHL     OP    336
         SHR   SLL
RSAR     OP    337
         SHR   SRA
RSHR     OP    338
         SHR   SRL
CADD     OP    362
         ARC   ALR
CAND     OP    365
         ARC   NR
COR      OP    366
         ARC   OR
CXOR     OP    367
         ARC   XR
CSHL     OP    368
         SHC   SLL
CSAR     OP    369
         SHC   SRA
CSHR     OP    370
         SHC   SRL
RMUL     OP    332
         GET   1,4
         LH    2,6(,9)
         M     0,0(2,7)
         PUT   1,2
         NEXT  8
CMUL     OP    364
         GET   1,4
         LH    3,6(,9)
         MR    0,3
         PUT   1,2
         NEXT  8
ONE      LR    0,10
         SRL   0,1
         PUT   0,2
         NEXT  8
ZERO     SR    0,0
         PUT   0,2
         NEXT  8
* comparisons: LS less, signed; LU, unsigned; M less or equal; H
* greater or equal. R and C give 1 or 0; J and K jump
REQ      OP    320
         VRR   CL,E
RNE      OP    321
         VRR   CL,NE
RLS      OP    322
         VRR   C,L
RLU      OP    323
         VRR   CL,L
RGS      OP    324
         VRR   C,H
RGU      OP    325
         VRR   CL,H
RMS      OP    326
         VRR   C,NH
RMU      OP    327
         VRR   CL,NH
RHS      OP    328
         VRR   C,NL
RHU      OP    329
         VRR   CL,NL
CEQ      OP    352
         VRC   CLR,E
CNE      OP    353
         VRC   CLR,NE
CLS      OP    354
         VRC   CR,L
CLU      OP    355
         VRC   CLR,L
CGS      OP    356
         VRC   CR,H
CGU      OP    357
         VRC   CLR,H
CMS      OP    358
         VRC   CR,NH
CMU      OP    359
         VRC   CLR,NH
CHS      OP    360
         VRC   CR,NL
CHU      OP    361
         VRC   CLR,NL
JEQ      OP    384
         JRR   CL,NE
JNE      OP    385
         JRR   CL,E
JLS      OP    386
         JRR   C,NL
JLU      OP    387
         JRR   CL,NL
JGS      OP    388
         JRR   C,NH
JGU      OP    389
         JRR   CL,NH
JMS      OP    390
         JRR   C,H
JMU      OP    391
         JRR   CL,H
JHS      OP    392
         JRR   C,L
JHU      OP    393
         JRR   CL,L
KEQ      OP    400
         JRC   CLR,NE
KNE      OP    401
         JRC   CLR,E
KLS      OP    402
         JRC   CR,NL
KLU      OP    403
         JRC   CLR,NL
KGS      OP    404
         JRC   CR,NH
KGU      OP    405
         JRC   CLR,NH
KMS      OP    406
         JRC   CR,H
KMU      OP    407
         JRC   CLR,H
KHS      OP    408
         JRC   CR,L
KHU      OP    409
         JRC   CLR,L
H0       DC    H'0'
H10      DC    H'10'
H16      DC    H'16'
H18      DC    H'18'
H24      DC    H'24'
FM1      DC    F'-1'
FM4      DC    F'-4'
F256     DC    F'256'
F16M     DC    X'01000000'
F2       DC    F'2'
F3       DC    F'3'
F4       DC    F'4'
F8       DC    F'8'
F12      DC    F'12'
F16      DC    F'16'
F31      DC    F'31'
F255     DC    F'255'
FFFFF    DC    X'0000FFFF'
* the Fst of WASM H
X        DSECT
XPC      DS    A
XFP      DS    A
XMB      DS    A
XMS8     DS    F
XFR      DS    A
XFRB     DS    A
XFRL     DS    A
XLIM     DS    A
XIN      DS    A
XFN      DS    A
XGL      DS    A
XTY      DS    A
XTBE     DS    A
XTBN     DS    F
XFST     DS    A
XQUANT   DS    F
XSAVE    DS    A
XHI      DS    F                   0, or X'80000000'
XMSN     DS    F                   R8 less 4096
XNPC     DS    A                   at this one, one can go
XNAT     DS    A                   to there
XRET     DS    F                   it is a return
         END   WFAST
