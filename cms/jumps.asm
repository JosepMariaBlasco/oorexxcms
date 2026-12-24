* What does each kind of instruction cost here? CPU of the virtual
* machine, DIAGNOSE C, for 19,200,000 of them: LOAD JUMPS (START
* LOADS and jumps go round 64 places which are in 1, 2... 64 pages:
* the same instructions, but in other pages
         MACRO
&L       MANY  &A,&X,&B,&Y         64 times two instructions
         LCLA  &I
         LCLC  &P,&Q
&P       SETC  '&X'(2,K'&X-2)
&Q       SETC  '&Y'(2,K'&Y-2)
&L       DS    0H
.L       AIF   (&I GE 64).E
         &A    &P
         &B    &Q
&I       SETA  &I+1
         AGO   .L
.E       MEND
         MACRO
&L       TEST  &T,&TX
&L       BAL   10,CLOCK
         ST    0,T0
         L     3,TIMES
         BAL   10,&T
         BAL   10,CLOCK
         S     0,T0
         MVC   LINE(28),=CL28&TX
         BAL   10,TELL
         MEND
         MACRO
&L       WALK  &K,&T,&TX           &T with the ring in &K pages
&L       LA    1,&K
         BAL   10,RING
         TEST  &T,&TX
         MEND
JUMPS    CSECT
         USING JUMPS,12,13
         LR    12,15
         LR    0,13
         LA    13,4095(,12)
         LA    13,1(,13)
         ST    14,BACK
         ST    0,BACK+4
         L     11,=A(AREA+4095)
         N     11,=X'FFFFF000'
         TEST  TADD,'add registers'
         TEST  TNOT,'compare, jump not taken'
         TEST  TBR,'jump, same page; add'
         TEST  TTM,'test byte; compare storage'
         TEST  TICM,'ICM; load address'
         WALK  1,TLOAD,'load, 1 page'
         WALK  64,TLOAD,'load, 64 pages'
         WALK  1,TSTO,'load and store, 1 page'
         WALK  64,TSTO,'load and store, 64 pages'
         WALK  1,TJMP,'load and jump, 1 page'
         WALK  2,TJMP,'load and jump, 2 pages'
         WALK  4,TJMP,'load and jump, 4 pages'
         WALK  16,TJMP,'load and jump, 16 pages'
         WALK  64,TJMP,'load and jump, 64 pages'
         L     14,BACK
         L     13,BACK+4
         SR    15,15
         BR    14
* the tests: R3 times, 128 instructions; the last one more is BCT
TADD     DS    0H
TADDL    MANY  AR,'0,1',AR,'2,1'
         BCT   3,TADDL
         BR    10
TNOT     DS    0H
TNOTL    MANY  CR,'0,0',BNE,'TNOT'
         BCT   3,TNOTL
         BR    10
TBR      DS    0H
TBRL     MANY  B,'*+4',AR,'0,1'
         BCT   3,TBRL
         BR    10
TTM      LA    5,LINE
         SR    0,0
TTML     MANY  TM,'3(5),3',CL,'0,4(,5)'
         BCT   3,TTML
         BR    10
TICM     LA    5,LINE
TICML    MANY  ICM,'0,15,0(5)',LA,'2,8(,5)'
         BCT   3,TICML
         BR    10
TLOAD    LR    5,11
TLOADL   MANY  L,'5,8(,5)',L,'0,12(,5)'
         BCT   3,TLOADL
         BR    10
TSTO     LR    5,11
TSTOL    MANY  L,'5,8(,5)',ST,'0,12(,5)'
         BCT   3,TSTOL
         BR    10
TJMP     LR    9,11
         BR    9
* 64 places in a ring, in R1 pages from R11. Each: L 9,8(,9), BR 9,
* and at 8 the address of the next one. The first one counts
RING     LR    8,1
         BCTR  8,0
         SR    4,4                 which one
RINGL    BAL   7,PLACE
         LR    6,5
         MVC   0(16,6),NODE
         LA    0,1(,4)
         LR    4,0
         N     4,=F'63'
         BAL   7,PLACE
         ST    5,8(,6)
         LTR   4,4
         BNZ   RINGL
         MVC   0(8,11),NODE0
         BR    10
PLACE    LR    5,4                 R5: page 4 and R8, and 16 times R4
         NR    5,8
         SLL   5,12
         LR    0,4
         SLL   0,4
         AR    5,0
         AR    5,11
         BR    7
NODE     DS    0F
         L     9,8(,9)
         BR    9
         NOPR  0
         DC    2F'0'
NODE0    L     9,8(,9)
         BCTR  3,9
         BR    10
CLOCK    LA    2,DBUF
         DC    X'8320000C'
         L     0,DBUF+20
         BR    10
TELL     CVD   0,DW
         MVC   LINE+28(12),=X'402020202020202020202120'
         ED    LINE+28(12),DW+2
         LA    1,PLIST
         SVC   202
         DC    AL4(1)
         BR    10
BACK     DS    2F
T0       DS    F
TIMES    DC    F'150000'
DW       DS    D
DBUF     DS    4D
PLIST    DS    0D
         DC    CL8'TYPLIN'
         DC    AL1(1),AL3(LINE)
         DC    C'B',X'00',AL2(40)
LINE     DS    0D
         DC    CL40' '
         LTORG
AREA     DS    66XL4096
         END   JUMPS
