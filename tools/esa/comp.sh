#!/bin/bash
# comp.sh "wmem wexec" [asm]: compiles them in VM/370 and brings back their TEXT in hexadecimal (esa/punch.txt)
cd /home/claude; C=project/tools/vm370/cms.py; W=project; T=$(mktemp -d); P=${PUN:-$(ls -d vm370/dist/*/io/punch.txt)}
python3 $W/cms/cards.py $T $W/src/*.c $W/tests/wspec.c $W/kit/hexp.c >/dev/null || exit 1
python3 -I $C "purge reader all" >/dev/null
python3 -I $W/cms/send.py $W/cms/o2.parm $T/hexp.c; A=("readcard o2 parm a" "readcard hexp c a" "purge printer all" "gcc hexp (csect cms parm o2" "global txtlib gccres" "load hexp" "genmod hexp" "erase hexp out a")
[ "$2" ] && { python3 -I $W/cms/send.py $W/cms/wfast.asm; A+=("readcard wfast assemble a" "asmahl wfast (noterm" "listfile wfast * a (label"); }
for f in $1; do python3 -I $W/cms/send.py $T/$f.c; A+=("readcard $f c a"); done
for f in $1; do A+=("gcc $f (csect cms parm o2"); done
n=""; for f in $1 ${2:+wfast}; do A+=("hexp $f text a $n"); n=a; done
A+=("cp spool punch cl p off" "punch hexp out a (noheader")
: > $P; timeout 420 python3 -I $C -t 250 "${A[@]}" > esa/comp.log 2>&1; sleep 6; cp $P esa/punch.txt; grep -E 'Ready\(|rror|arning|\*\*\*' esa/comp.log; wc -l esa/punch.txt
