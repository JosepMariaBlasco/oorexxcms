* GLOBALV for VM/370: variables that EXECs and programs share, and that
* can last.  As the command of VM/SP and later, from what the
* manual says (z/VM 7.5, SC24-6260): no code of IBM.  README.md
* says what is different.
*
* The module is in the transient area.  It copies itself to storage of
* the nucleus, and is a nucleus extension from then on: what SET keeps
* is there until IPL CMS.  It is one CSECT, with no address constants.
*
* R12, R11 the program   R9 WORK, after it   R13 the save area
* A group:    next, name (CL8), first variable
* A variable: next, doublewords, L'name, L'value, name, value
         MACRO
         REGS
.*       R0 to R15
         LCLA  &I
.L       ANOP
R&I      EQU   &I
&I       SETA  &I+1
         AIF   (&I LE 15).L
         MEND
         MACRO
&L       CALLX &S                  a subroutine: R14, and it comes back
&L       BAL   R14,&S
         MEND
         MACRO
&L       IN    &S                  its beginning
         DS    0H
&L       ST    R14,&S
         MEND
         MACRO
&L       OUT   &S                  its end
&L       L     R14,&S
         BR    R14
         MEND
         REGS
GLOBALV  CSECT
         USING GLOBALV,R12
         STM   R14,R12,12(R13)
         LR    R12,R15
         L     R0,DWORDS
         DMSFREE DWORDS=(0),TYPE=NUCLEUS,ERR=NOROOM
         LR    R5,R1               where we shall be
         LR    R2,R1
         L     R3,CODEL
         LR    R14,R12
         LR    R15,R3
         MVCL  R2,R14
         LR    R2,R5
         A     R2,CODEL
         L     R3,WORKL            and WORK, clean
         SR    R14,R14
         SR    R15,R15
         MVCL  R2,R14
         LA    R6,NUCENT-GLOBALV(,R5)
         L     R4,BYTES
         NUCEXT SET,NAME='GLOBALV',ENTRY=(R6),INTTYPE=NONE,            *
               KEY=NUCLEUS,ORIGIN=((R5),(R4)),SERVICE=YES,             *
               SYSTEM=YES,ERROR=1
         LTR   R7,R15
         BNZ   NOEXT
         LR    R15,R6
         LM    R0,R12,20(R13)
         L     R14,12(,R13)
         BR    R15
NOEXT    LR    R1,R5
         L     R0,DWORDS
         DMSFRET DWORDS=(0),LOC=(1)
         B     BOOTX
NOROOM   WRTERM 'GLV109S No storage for GLOBALV'
         LA    R7,104
BOOTX    LR    R15,R7
         L     R14,12(,R13)
         LM    R0,R12,20(R13)
         BR    R14
DWORDS   DC    A((ENDCODE-GLOBALV+WORKLEN+7)/8)
BYTES    DC    A(((ENDCODE-GLOBALV+WORKLEN+7)/8)*8)
WORKL    DC    A(WORKLEN)
CODEL    DC    A(ENDCODE-GLOBALV)
         LTORG                     here: only R12 is the base
         DROP  R12
*
* The nucleus extension
*
         USING NUCENT,R15
NUCENT   STM   R14,R12,12(R13)
         LR    R12,R15
         S     R12,OFFSET
         B     NUCENT2
OFFSET   DC    A(NUCENT-GLOBALV)
         DROP  R15
         USING GLOBALV,R12,R11
NUCENT2  LA    R11,2048(,R12)
         LA    R11,2048(,R11)
         LA    R9,ENDCODE
         USING WORK,R9
         ST    R13,SAVE+4
         LA    R13,SAVE
         XC    RC,RC
         XC    INITRC,INITRC
         CLM   R1,8,=X'FE'         a service call?
         BL    ARGS
         CLC   8(8,R1),=CL8'RESET'
         BNE   EXIT
GONE     CALLX PURGEALL            NUCXDROP
         B     EXIT
*
* The arguments go to LINE.  With no extended list, only tokens
*
ARGS     MVI   UPPER,1             names in capitals?
         LA    R3,LINE
         CLM   R1,8,=X'0B'
         BE    ARGE
         MVI   UPPER,0
         CLM   R1,8,=X'01'
         BE    ARGE
         CLM   R1,8,=X'02'
         BE    ARGE
         CLM   R1,8,=X'03'
         BE    ARGE
         CLM   R1,8,=X'05'
         BE    ARGE
         MVI   UPPER,1
         MVI   TOKENS,1
         LA    R2,8(,R1)
         LA    R0,LINEL/9
ARGT     CLI   0(R2),X'FF'
         BE    ARGX
         MVC   0(8,R3),0(R2)
         LA    R4,8
ARGT1    LA    R5,0(R4,R3)
         BCTR  R5,0
         CLI   0(R5),C' '
         BNE   ARGT2
         BCT   R4,ARGT1
ARGT2    AR    R3,R4
         MVI   0(R3),C' '
         LA    R3,1(,R3)
         LA    R2,8(,R2)
         BCT   R0,ARGT
         B     ARGX
ARGE     MVI   TOKENS,0
         LR    R2,R0
         LM    R4,R5,4(R2)         the arguments, and their end
         LA    R4,0(,R4)
         LA    R5,0(,R5)
         SR    R5,R4
         BNP   ARGX
         C     R5,=A(LINEL)
         BNH   *+8
         L     R5,=A(LINEL)
         LR    R2,R3
         LR    R14,R4
         AR    R3,R5
         LR    R15,R5
         LR    R4,R2
         MVCL  R4,R14
ARGX     ST    R3,LEND
         LA    R3,LINE
         ST    R3,LCUR
*
* What is asked
*
         CALLX WORD
         LTR   R6,R6
         BNZ   HASF
         LA    R2,M047
         LA    R3,L'M047
         LA    R4,24
         B     ERROR
HASF     CALLX TOKEN
         CLC   TOK,=CL8'RESET'     NUCXDROP: it has only tokens
         BNE   NOTRES
         CLI   TOKENS,0
         BNE   GONE
NOTRES   CLC   TOK,=CL8'INIT'
         BNE   NOTINIT
         CALLX PURGEALL
         CALLX INIT
         B     EXIT
NOTINIT  CLI   READY,0
         BNE   *+8
         CALLX INIT
         MVC   GROUP,DEFGRP
         CLC   TOK,=CL8'GRPLIST'
         BE    GRPLIST
         CLC   TOK,=CL8'GRPSTACK'
         BE    GRPSTACK
         CLC   TOK,=CL8'PURGE'
         BNE   NOTPURG
         CALLX PURGEALL
         B     EXIT
NOTPURG  CLC   TOK,=CL8'SELECT'
         BNE   SUBF
         MVC   DEFNEW,=CL8'UNNAMED'
         CALLX WORD
         LTR   R6,R6
         BZ    NEWDEF
         CALLX TOKEN
         MVC   GROUP,TOK
         MVC   DEFNEW,TOK
         CALLX WORD
         LTR   R6,R6
         BNZ   SUBT
NEWDEF   MVC   DEFGRP,DEFNEW       it is for the commands to come
         B     EXIT
SUBT     CALLX TOKEN
SUBF     LA    R2,TABLE
SUBL     CLC   0(8,R2),TOK
         BE    SUBOK
         LA    R2,12(,R2)
         CLI   0(R2),X'FF'
         BNE   SUBL
BADF     MVC   OUTB(L'M628),M628
         MVC   OUTB+L'M628(8),TOK
         LA    R2,OUTB
         LA    R3,L'M628+8
         LA    R4,4
         B     ERROR
SUBOK    MVC   LASTS,8(R2)         S, P or neither
         LH    R2,10(,R2)
         B     GLOBALV(R2)
TABLE    DC    CL8'SET',C' ',X'0',AL2(SET-GLOBALV)
         DC    CL8'SETS',C'S',X'0',AL2(SET-GLOBALV)
         DC    CL8'SETP',C'P',X'0',AL2(SET-GLOBALV)
         DC    CL8'SETL',C' ',X'0',AL2(SETL-GLOBALV)
         DC    CL8'SETLS',C'S',X'0',AL2(SETL-GLOBALV)
         DC    CL8'SETSL',C'S',X'0',AL2(SETL-GLOBALV)
         DC    CL8'SETLP',C'P',X'0',AL2(SETL-GLOBALV)
         DC    CL8'SETPL',C'P',X'0',AL2(SETL-GLOBALV)
         DC    CL8'GET',C' ',X'0',AL2(GET-GLOBALV)
         DC    CL8'PUT',C' ',X'0',AL2(PUT-GLOBALV)
         DC    CL8'PUTS',C'S',X'0',AL2(PUT-GLOBALV)
         DC    CL8'PUTP',C'P',X'0',AL2(PUT-GLOBALV)
         DC    CL8'LIST',C' ',X'0',AL2(LIST-GLOBALV)
         DC    CL8'STACK',C' ',X'0',AL2(STACK-GLOBALV)
         DC    CL8'PURGE',C' ',X'0',AL2(PURGE-GLOBALV)
         DC    X'FF'
         DS    0H
*
* ERROR: a message, R2 and R3, and its code, R4
*
ERROR    ST    R4,RC
         WRTERM (R2),(R3)
EXIT     L     R15,RC
         LTR   R15,R15
         BM    EXIT2
         L     R3,INITRC           the one of INIT, by 1000
         MH    R3,=H'1000'
         AR    R15,R3
EXIT2    L     R13,SAVE+4
         L     R14,12(,R13)
         LM    R0,R12,20(R13)
         BR    R14
*
* SET name value name value ...; SETL name and the rest of the line
*
SET      CALLX WORD
         LTR   R6,R6
         BZ    EXIT
         CALLX NAME
         CALLX WORD
         STM   R5,R6,VALP
         CALLX STORE
         B     SET
SETL     CLI   TOKENS,0            only 8, in capitals
         BNE   NEEDEP
         CALLX WORD
         LTR   R6,R6
         BZ    EXIT
         CALLX NAME
         L     R5,LCUR
         L     R6,LEND
         LA    R5,1(,R5)           the blank after the name
         SR    R6,R5
         BNM   *+6
         SR    R6,R6
         STM   R5,R6,VALP
         CALLX STORE
         B     EXIT
NEEDEP   LA    R2,M631
         LA    R3,L'M631
         LA    R4,4
         B     ERROR
*
* LIST, the names given or all of them
*
LIST     MVC   OUTB(19),=CL19'SELECTED TABLE IS:'
         MVC   OUTB+19(8),GROUP
         LA    R6,27
         CALLX TYPE
         CALLX WORD
         LTR   R6,R6
         BZ    LISTALL
LIST1    CALLX NAME
         CALLX FIND
         CALLX SHOW
         CALLX WORD
         LTR   R6,R6
         BNZ   LIST1
         B     EXIT
LISTALL  CALLX FINDG
         LTR   R2,R2
         BZ    EXIT
         L     R7,12(,R2)
LISTA1   LTR   R7,R7
         BZ    EXIT
         CLI   9(R7),0             not those that are null
         BE    LISTA2
         CALLX TAKE
         CALLX SHOW
LISTA2   L     R7,0(,R7)
         B     LISTA1
GRPLIST  L     R7,GROUPS
GRPL1    LTR   R7,R7
         BZ    EXIT
         MVC   OUTB(8),4(R7)
         LA    R6,8
         CALLX TYPE
         L     R7,0(,R7)
         B     GRPL1
*
* STACK: LIFO, the last name first, so that the first is read first
*
STACK    LA    R10,WORDS
         LA    R8,NWORDS
STACK1   CALLX WORD
         LTR   R6,R6
         BZ    STACK2
         STM   R5,R6,0(R10)
         LA    R10,8(,R10)
         BCT   R8,STACK1
STACK2   LA    R0,WORDS
         CR    R10,R0
         BNH   EXIT
         S     R10,=F'8'
         LM    R5,R6,0(R10)
         CALLX NAME
         CALLX FIND
         LM    R5,R6,VALP
         CALLX PUSH
         B     STACK2
GRPSTACK SR    R6,R6               a null line is the end
         CALLX PUSH
         SR    R8,R8               backwards: R8, the last one done
GRPS1    L     R7,GROUPS
         SR    R4,R4
GRPS2    CR    R7,R8
         BE    GRPS3
         LTR   R7,R7
         BZ    GRPS3
         LR    R4,R7
         L     R7,0(,R7)
         B     GRPS2
GRPS3    LTR   R4,R4
         BZ    EXIT
         LR    R8,R4
         LA    R5,4(,R4)
         LA    R6,8
GRPS4    LA    R1,0(R6,R5)
         BCTR  R1,0
         CLI   0(R1),C' '
         BNE   GRPS5
         BCT   R6,GRPS4
GRPS5    CALLX PUSH
         B     GRPS1
PURGE    CALLX FINDG               its variables; the group stays
         LTR   R2,R2
         BZ    EXIT
         CALLX PURGEG
         B     EXIT
*
* GET and PUT: the variables of the program that calls, by EXECCOMM
*
GET      CALLX WORD
         LTR   R6,R6
         BZ    EXIT
         CALLX NAME
         CALLX FIND
         MVI   SHVCODE,C'S'
         CALLX COMM
         B     GET
PUT      CALLX WORD
         LTR   R6,R6
         BZ    EXIT
         CALLX NAME
         LA    R5,VALB
         SR    R6,R6
         STM   R5,R6,VALP
         MVI   SHVCODE,C'F'
         CALLX COMM
         MVC   VALL,SHVVALL
         CALLX STORE
         B     PUT
* EXECCOMM, with NAMP and VALP.  An error is the end
COMM     IN    SCOMM
         XC    SHVNEXT(8),SHVNEXT
         XC    SHVRET(3),SHVRET
         MVC   SHVBUFL,=A(L'VALB)
         MVC   SHVNAMA(8),NAMP
         MVC   SHVVALA(8),VALP
         MVC   COMMPL,=CL8'EXECCOMM'
         LA    R1,COMMPL
         ST    R1,COMMEP
         XC    COMMEP+4(8),COMMEP+4
         LA    R1,SHVNEXT
         ST    R1,COMMEP+12
         LA    R0,COMMEP
         LA    R1,COMMPL
         ICM   R1,8,=X'02'
         SVC   202
         DC    AL4(1)
         LTR   R15,R15
         BM    COMMN
         TM    SHVRET,X'04'        cut
         BZ    *+10
         MVC   RC,=F'1'
         N     R15,=X'FFFFFFFA'    a new variable, or cut: good
         BZ    COMMX
         A     R15,=F'500'
         B     COMMR
COMMN    S     R15,=F'500'
COMMR    LR    R4,R15
         LA    R2,M631R
         LA    R3,L'M631R
         B     ERROR
COMMX    OUT   SCOMM
*
* WORD: the next one, R5 and R6; R6 is 0 if there are no more
*
WORD     L     R5,LCUR
         L     R1,LEND
WORD1    CR    R5,R1
         BNL   WORD0
         CLI   0(R5),C' '
         BNE   WORD2
         LA    R5,1(,R5)
         B     WORD1
WORD0    SR    R6,R6
         ST    R5,LCUR
         BR    R14
WORD2    LR    R6,R5
WORD3    LA    R6,1(,R6)
         CR    R6,R1
         BNL   WORD4
         CLI   0(R6),C' '
         BNE   WORD3
WORD4    ST    R6,LCUR
         SR    R6,R5
         BR    R14
* TOKEN: it, in TOK, 8 and in capitals
TOKEN    MVC   TOK,=CL8' '
         LA    R1,8
         CR    R6,R1
         BNH   *+6
         LR    R6,R1
         BCTR  R6,0
         EX    R6,TOKMVC
         TR    TOK,CAPITALS
         BR    R14
TOKMVC   MVC   TOK(0),0(R5)
* NAME: it is the name.  In capitals, if CMS does that with the line
NAME     C     R6,=F'255'
         BNH   NAME1
         LA    R6,255
         MVC   RC,=F'1'
NAME1    STM   R5,R6,NAMP
         CLI   UPPER,0
         BER   R14
         LR    R1,R6
         BCTR  R1,0
         EX    R1,NAMETR
         BR    R14
NAMETR   TR    0(0,R5),CAPITALS
* TYPE: R6 bytes of OUTB, in lines that fit
TYPE     IN    STYPE
         LA    R2,OUTB
TYPE1    LA    R3,120
         CR    R6,R3
         BNL   *+6
         LR    R3,R6
         WRTERM (R2),(R3)
         LA    R2,120(,R2)
         S     R6,=F'120'
         BP    TYPE1
         OUT   STYPE
* SHOW: the name and the value
SHOW     IN    SSHOW
         MVI   OUTB,C' '
         LA    R2,OUTB+1
         LM    R4,R5,NAMP
         LR    R3,R5
         MVCL  R2,R4
         MVI   0(R2),C'='
         LA    R2,1(,R2)
         LM    R4,R5,VALP
         LR    R3,R5
         MVCL  R2,R4
         LR    R6,R2
         LA    R0,OUTB
         SR    R6,R0
         CALLX TYPE
         OUT   SSHOW
* PUSH: a line for the stack, R5 and R6
PUSH     IN    SPUSH
         MVC   ATTNPL(12),=C'ATTN    LIFO'
         ST    R5,ATTNPL+12
         STC   R6,ATTNPL+12
         LA    R1,ATTNPL
         SVC   202
         DC    AL4(1)
         LTR   R15,R15
         BZ    PUSHX
         MVC   RC,=F'8'
         B     EXIT
PUSHX    OUT   SPUSH
*
* The storage.  FINDG: R2, the group GROUP, or 0; R3, where its address
* is, or would be
*
FINDG    LA    R3,GROUPS
FINDG1   L     R2,0(,R3)
         LTR   R2,R2
         BZR   R14
         CLC   4(8,R2),GROUP
         BER   R14
         LR    R3,R2
         B     FINDG1
* FINDV: R7, the variable NAMP of the group R2, or 0; R3, as above
FINDV    LA    R3,12(,R2)
FINDV1   L     R7,0(,R3)
         LTR   R7,R7
         BZR   R14
         CLC   8(1,R7),NAML+3
         BNE   FINDV2
         L     R1,NAMP
         L     R4,NAML
         BCTR  R4,0
         EX    R4,FINDCLC
         BER   R14
FINDV2   LR    R3,R7
         B     FINDV1
FINDCLC  CLC   10(0,R7),0(R1)
* TAKE: R7, a variable, is NAMP and VALP
TAKE     SR    R1,R1
         IC    R1,8(,R7)
         LA    R0,10(,R7)
         STM   R0,R1,NAMP
         AR    R0,R1
         IC    R1,9(,R7)
         STM   R0,R1,VALP
         BR    R14
* FIND: VALP is the value of NAMP in GROUP, or null
FIND     IN    SFIND
         LA    R0,VALB
         SR    R1,R1
         STM   R0,R1,VALP
         CALLX FINDG
         LTR   R2,R2
         BZ    FINDX
         CALLX FINDV
         LTR   R7,R7
         BZ    FINDX
         CALLX TAKE
FINDX    OUT   SFIND
* STORE: NAMP is VALP in GROUP, and in the file that LASTS says
STORE    IN    SSTORE
         L     R1,VALL
         C     R1,=F'255'
         BNH   STORE1
         MVC   VALL,=F'255'
         MVC   RC,=F'1'
STORE1   CALLX KEEP
         CLI   LASTS,C' '
         BE    STOREX
         MVC   FILEN,=CL8'SESSION'
         CLI   LASTS,C'S'
         BE    *+10
         MVC   FILEN,=CL8'LASTING'
         CALLX WRITE
         LTR   R15,R15
         BZ    STORE2
         A     R15,=F'100'
         ST    R15,RC
STORE2   CALLX CLOSE
STOREX   OUT   SSTORE
* KEEP: only in storage
KEEP     IN    SKEEP
         CALLX ADDG
         B     KEEP1
* ADDG: R2, the group GROUP, which is made if there is none
ADDG     IN    SADDG
         CALLX FINDG
         LTR   R2,R2
         BNZ   ADDGX
         LR    R8,R3
         LA    R0,2                a new group
         DMSFREE DWORDS=(0),TYPE=NUCLEUS,ERR=FULL
         LA    R0,2
         CALLX COUNT
         XC    0(16,R1),0(R1)
         MVC   4(8,R1),GROUP
         ST    R1,0(,R8)
         LR    R2,R1
ADDGX    OUT   SADDG
KEEP1    L     R0,NAML
         A     R0,VALL
         A     R0,=F'17'
         SRL   R0,3
         ST    R0,KDW
         DMSFREE DWORDS=(0),TYPE=NUCLEUS,ERR=FULL
         LR    R8,R1
         L     R0,KDW
         CALLX COUNT
         MVC   4(4,R8),KDW
         MVC   8(1,R8),NAML+3
         MVC   9(1,R8),VALL+3
         LA    R4,10(,R8)
         LM    R14,R15,NAMP
         LR    R5,R15
         MVCL  R4,R14
         LM    R14,R15,VALP
         LR    R5,R15
         MVCL  R4,R14
         CALLX FINDV
         XC    0(4,R8),0(R8)
         LTR   R7,R7
         BZ    KEEP2
         MVC   0(4,R8),0(R7)       in the place of the old one
KEEP2    ST    R8,0(,R3)
         LTR   R7,R7
         BZ    KEEPX
         CALLX FREE
KEEPX    OUT   SKEEP
FULL     LA    R2,M109
         LA    R3,L'M109
         LA    R4,12
         B     ERROR
* FREE: the variable R7
FREE     IN    SFREE
         L     R0,4(,R7)
         LCR   R0,R0
         CALLX COUNT
         LPR   R0,R0
         LR    R1,R7
         DMSFRET DWORDS=(0),LOC=(1)
         OUT   SFREE
* COUNT: R0 doublewords more.  CMS looks at it after an abend, to know
* which storage of the nucleus is of the extensions
COUNT    LR    R15,R0
         USING NUCON,0
         A     R15,NUCXFRES
         ST    R15,NUCXFRES
         DROP  0
         BR    R14
* PURGEG: the variables of the group R2
PURGEG   IN    SPURGEG
PURGEG1  L     R7,12(,R2)
         LTR   R7,R7
         BZ    PURGEGX
         MVC   12(4,R2),0(R7)
         CALLX FREE
         B     PURGEG1
PURGEGX  OUT   SPURGEG
PURGEALL IN    SPURGEA
PURGEA1  L     R2,GROUPS
         LTR   R2,R2
         BZ    PURGEAX
         CALLX PURGEG
         MVC   GROUPS,0(R2)
         L     R0,=F'-2'
         CALLX COUNT
         LA    R0,2
         LR    R1,R2
         DMSFRET DWORDS=(0),LOC=(1)
         B     PURGEA1
PURGEAX  OUT   SPURGEA
*
* INIT: LASTING, which is written again if it has names twice or null;
* INITIAL, only what is not there; SESSION
*
INIT     IN    SINIT
         MVI   READY,1
         CLC   DEFGRP,=XL8'0'
         BNE   *+10
         MVC   DEFGRP,=CL8'UNNAMED'
         MVC   SGROUP,GROUP
         MVC   GROUP,=CL8'UNNAMED' it is always there
         CALLX ADDG
         MVI   ONLYNEW,0
         MVC   FILEN,=CL8'LASTING'
         CALLX READF
         LTR   R15,R15
         BNZ   INITBAD
         CALLX CLEAN
         MVI   ONLYNEW,1
         MVC   FILEN,=CL8'INITIAL'
         CALLX READF
         LTR   R15,R15
         BNZ   INITBAD
         MVI   ONLYNEW,0
         MVC   FILEN,=CL8'SESSION'
         CALLX READF
         LTR   R15,R15
         BZ    INITX
INITBAD  A     R15,=F'100'
         ST    R15,INITRC
         CALLX PURGEALL
         LA    R2,M104
         LA    R3,L'M104
         WRTERM (R2),(R3)
         B     EXIT
INITX    MVC   GROUP,SGROUP
         OUT   SINIT
* READF: the file FILEN GLOBALV, if there is one.  R15: an error
READF    IN    SREADF
         XC    NREC,NREC
         MVI   FORMAT,C'V'
         LA    R2,=CL8'STATE'
         CALLX FILE
         LTR   R15,R15
         BNZ   READF0
         L     R1,FBUF
         MVC   FORMAT,30(R1)
READF1   LA    R2,=CL8'RDBUF'
         MVC   FSIZE,=F'520'
         CALLX FILE
         LTR   R15,R15
         BZ    READF2
         C     R15,=F'12'          the end
         BE    READF0A
         LR    R8,R15
         CALLX CLOSE
         LR    R15,R8
         B     READFX
READF0A  CALLX CLOSE
READF0   SR    R15,R15
READFX   L     R14,SREADF
         BR    R14
READF2   L     R1,NREC
         LA    R1,1(,R1)
         ST    R1,NREC
         L     R8,FREAD
         CLI   FORMAT,C'F'
         BE    READFF
         C     R8,=F'11'
         BL    READF1
         MVC   GROUP,REC
         CLC   GROUP,=CL8'DMSGLO'
         BE    READF1
         SR    R1,R1
         IC    R1,REC+8
         LTR   R1,R1
         BZ    READF1
         LA    R0,REC+9
         STM   R0,R1,NAMP
         LA    R2,10(,R1)          up to the length of the value
         SR    R8,R2
         BM    READF1
         LR    R3,R0
         AR    R3,R1
         IC    R1,0(,R3)
         LA    R0,1(,R3)
         CR    R1,R8
         BNH   *+6
         LR    R1,R8
         STM   R0,R1,VALP
         B     READFK
READFF   MVC   GROUP,=CL8'UNNAMED'
         C     R8,=F'16'
         BL    READF1
         LA    R1,REC
         BAL   R15,LEN8
         BZ    READF1
         LA    R0,REC
         STM   R0,R1,NAMP
         LA    R1,REC+8
         BAL   R15,LEN8
         LA    R0,REC+8
         STM   R0,R1,VALP
READFK   CLI   ONLYNEW,0
         BE    READFK1
         CALLX FINDG
         LTR   R2,R2
         BZ    READFK1
         CALLX FINDV
         LTR   R7,R7
         BNZ   READF1
READFK1  CALLX KEEP
         B     READF1
* LEN8: R1, how many of the 8 bytes at R1 there are up to the blanks
LEN8     LR    R2,R1
         LA    R1,8
LEN81    LA    R3,0(R1,R2)
         BCTR  R3,0
         CLI   0(R3),C' '
         BNE   LEN82
         BCT   R1,LEN81
LEN82    LTR   R1,R1
         BR    R15
*
* CLEAN: after LASTING.  The null ones go; and if there was any, or a
* name twice, or it was fixed, it is written again
*
CLEAN    IN    SCLEAN
         SR    R8,R8               those that stay
         L     R2,GROUPS
CLEAN1   LTR   R2,R2
         BZ    CLEAN4
         LA    R3,12(,R2)
CLEAN2   L     R7,0(,R3)
         LTR   R7,R7
         BZ    CLEAN3
         CLI   9(R7),0
         BE    CLEAN2A
         LA    R8,1(,R8)
         LR    R3,R7
         B     CLEAN2
CLEAN2A  MVC   0(4,R3),0(R7)
         CALLX FREE
         B     CLEAN2
CLEAN3   L     R2,0(,R2)
         B     CLEAN1
CLEAN4   C     R8,NREC
         BNE   CLEAN5
         CLI   FORMAT,C'F'
         BNE   CLEANX
CLEAN5   LA    R2,=CL8'STATEW'     can it be written?
         CALLX FILE
         LTR   R15,R15
         BNZ   CLEANX
         LTR   R8,R8
         BZ    CLEAN9
         MVC   FILEN,=CL8'TEMPFILE'
         LA    R2,=CL8'ERASE'
         CALLX FILE
         L     R8,GROUPS
CLEAN6   LTR   R8,R8
         BZ    CLEAN8
         MVC   GROUP,4(R8)
         L     R7,12(,R8)
CLEAN7   LTR   R7,R7
         BZ    CLEAN7A
         CALLX TAKE
         CALLX WRITE
         LTR   R15,R15
         BNZ   CLEANW
         L     R7,0(,R7)
         B     CLEAN7
CLEAN7A  L     R8,0(,R8)
         B     CLEAN6
CLEANW   A     R15,=F'200'
         ST    R15,INITRC
         CALLX CLOSE
         B     CLEANX
CLEAN8   CALLX CLOSE
         LTR   R15,R15
         BNZ   CLEANW
CLEAN9   MVC   FILEN,=CL8'LASTING'
         LA    R2,=CL8'ERASE'
         CALLX FILE
         L     R2,GROUPS
CLEANA   LTR   R2,R2               is there anything written?
         BZ    CLEANX
         OC    12(4,R2),12(R2)
         BNZ   CLEANB
         L     R2,0(,R2)
         B     CLEANA
CLEANB   LA    R1,RENAMEPL
         SVC   202
         DC    AL4(1)
         LTR   R15,R15
         BZ    CLEANX
         A     R15,=F'300'
         ST    R15,INITRC
CLEANX   OUT   SCLEAN
* WRITE: GROUP, NAMP and VALP, at the end of FILEN.  R15, of CMS
WRITE    IN    SWRITE
         MVC   REC(8),GROUP
         MVC   REC+8(1),NAML+3
         LA    R2,REC+9
         LM    R4,R5,NAMP
         LR    R3,R5
         MVCL  R2,R4
         MVC   0(1,R2),VALL+3
         LA    R2,1(,R2)
         LM    R4,R5,VALP
         LR    R3,R5
         MVCL  R2,R4
         LA    R0,REC
         SR    R2,R0
         ST    R2,FSIZE
         LA    R2,=CL8'WRBUF'
         CALLX FILE
         OUT   SWRITE
CLOSE    IN    SCLOSE
         LA    R2,=CL8'FINIS'
         CALLX FILE
         OUT   SCLOSE
* FILE: the function at R2 of CMS, on FILEN GLOBALV A.  R15
FILE     IN    SFILE
         MVC   FPL(8),0(R2)
         MVC   FPL+8(8),FILEN
         MVC   FPL+16(8),=CL8'GLOBALV'
         MVC   FPL+24(2),=C'A1'
         CLI   0(R2),C'W'          only to write is the number needed
         BE    *+10
         MVC   FPL+24(2),=C'A '
         XC    FITEM,FITEM
         LA    R1,REC
         ST    R1,FBUF
         MVC   FNO,=H'1'
         MVC   FFORM,=C'V '
         CLI   0(R2),C'E'          ERASE has tokens
         BNE   FILE1
         MVC   FPL+24(8),=CL8'A1'
         MVC   FPL+32(8),=8X'FF'
FILE1    LA    R1,FPL
         SVC   202
         DC    AL4(1)
         OUT   SFILE
*
RENAMEPL DS    0D
         DC    CL8'RENAME',CL8'TEMPFILE',CL8'GLOBALV',CL8'A1'
         DC    CL8'LASTING',CL8'GLOBALV',CL8'A1',8X'FF'
M047     DC    C'GLV047E No function: INIT, SELECT, GRPLIST...'
M104     DC    C'GLV104S A file GLOBALV cannot be read'
M109     DC    C'GLV109S There is no more storage'
M628     DC    C'GLV628E Not a function of GLOBALV: '
M631     DC    C'GLV631E SETL: not from an EXEC of CMS, only from REXX'
M631R    DC    C'GLV631E GET and PUT are for a program in REXX'
CAPITALS DC    256AL1(*-CAPITALS)
         ORG   CAPITALS+X'81'
         DC    C'ABCDEFGHI'
         ORG   CAPITALS+X'91'
         DC    C'JKLMNOPQR'
         ORG   CAPITALS+X'A2'
         DC    C'STUVWXYZ'
         ORG
         LTORG
ENDCODE  DS    0D
WORK     DSECT
SAVE     DS    18F
GROUPS   DS    A                   the first one
READY    DS    X                   INIT is done
UPPER    DS    X
TOKENS   DS    X
ONLYNEW  DS    X
LASTS    DS    C
FORMAT   DS    C
DEFGRP   DS    CL8                 SELECT with nothing more
DEFNEW   DS    CL8
GROUP    DS    CL8
SGROUP   DS    CL8
TOK      DS    CL8
RC       DS    F
INITRC   DS    F
LCUR     DS    A
LEND     DS    A
NAMP     DS    A
NAML     DS    F
VALP     DS    A
VALL     DS    F
KDW      DS    F
NREC     DS    F
SCOMM    DS    A                   R14 of each subroutine
STYPE    DS    A
SSHOW    DS    A
SPUSH    DS    A
SFIND    DS    A
SSTORE   DS    A
SKEEP    DS    A
SADDG    DS    A
SFREE    DS    A
SPURGEG  DS    A
SPURGEA  DS    A
SINIT    DS    A
SREADF   DS    A
SCLEAN   DS    A
SWRITE   DS    A
SCLOSE   DS    A
SFILE    DS    A
FILEN    DS    CL8
FPL      DS    0D                  command, name, type, mode
         DS    CL26
FITEM    DS    H
FBUF     DS    A
FSIZE    DS    F
FFORM    DS    CL2
FNO      DS    H
FREAD    DS    F
ATTNPL   DS    2D
COMMPL   DS    CL8
COMMEP   DS    4A
SHVNEXT  DS    A
SHVUSER  DS    F
SHVCODE  DS    C
SHVRET   DS    X
         DS    H
SHVBUFL  DS    F
SHVNAMA  DS    A
SHVNAML  DS    F
SHVVALA  DS    A
SHVVALL  DS    F
VALB     DS    CL255
OUTB     DS    CL520
REC      DS    CL520
         DS    0F
NWORDS   EQU   200
WORDS    DS    (NWORDS)CL8
LINEL    EQU   1000
LINE     DS    CL(LINEL+16)
WORKLEN  EQU   *-WORK
         NUCON
         END   GLOBALV
