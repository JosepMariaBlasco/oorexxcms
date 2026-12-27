#!/bin/bash
# bench.sh DIR OPT : compiles on CMS the files of DIR that differ from project/src, and measures
cd /home/claude; D=$1; OPT=${2:-o1}; C=project/tools/vm370/cms.py; T=$(mktemp -d)
python3 project/cms/cards.py $T $D/*.c >/dev/null || exit 1
F=${3:-wexec}; for f in $F; do python3 -I project/cms/send.py $T/$f.c; done
A=(); for f in $F; do A+=("readcard $f c a"); done; for f in $F; do A+=("gcc $f (csect cms parm $OPT"); done
O="w64 wfloat wload wcomp wmem winst wexec wcode watom wsched wfile wcmd wasi wfast"
python3 -I $C -t 300 "${A[@]}" "global txtlib gccres" "load wmain $O (origin 200000" "genmod wasm" "wasm hello" "wasm primes 100000" "wasm rexx hello.rex" "wasm rexx cps.rex 10 30" "wasm rexx cps.rex 10 30" > $T/out; grep -vE "^(readcard|Ready; T=0.0|     |---| REXX|   )|^$" $T/out; grep Perf $T/out
